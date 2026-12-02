#include "CLogCenter.h"
#include <utils/Template/CAutoSingletonT.hpp>

#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/daily_file_sink.h>
#include <spdlog/async.h>

#include <vector>
#include <mutex>
#include <filesystem>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

IMPL_AUTOSINGLETONT(tku::CLogCenter);

namespace tku
{
    /************************************************************************/
    /* CLogCenterPrivate                                                    */
    /************************************************************************/
    class CLogCenterPrivate
    {
    public:
        CLogCenterPrivate(CLogCenter* _this)
            : impl(_this)
        {}

        CLogCenter*     impl;
        LogConfig       m_config;
        std::mutex      m_mutex;

        static spdlog::level::level_enum toSpdlog(ELogLevel e)
        {
            return static_cast<spdlog::level::level_enum>(e);
        }

        static std::string getExeDir()
        {
#ifdef _WIN32
            char buf[MAX_PATH] = {0};
            GetModuleFileNameA(nullptr, buf, MAX_PATH);
            std::string path(buf);
            size_t pos = path.find_last_of("\\/");
            return (pos != std::string::npos) ? path.substr(0, pos) : ".";
#else
            char buf[4096] = {0};
            ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
            if (n > 0) {
                std::string path(buf, n);
                size_t pos = path.find_last_of('/');
                return (pos != std::string::npos) ? path.substr(0, pos) : ".";
            }
            return ".";
#endif
        }
    };

    /************************************************************************/
    /* CLogCenter                                                           */
    /************************************************************************/
    CLogCenter::CLogCenter()
    {
        impl = boost::make_shared<CLogCenterPrivate>(this);
    }

    CLogCenter::~CLogCenter()
    {
        shutdown();
    }

    void CLogCenter::init(const LogConfig& config)
    {
        std::lock_guard<std::mutex> lock(impl->m_mutex);
        impl->m_config = config;

#ifdef _WIN32
        // Windows 控制台默认 GBK，spdlog 输出 UTF-8，需切换控制台编码避免中文乱码
        SetConsoleOutputCP(CP_UTF8);
#endif

        // 日志目录：exe 上一层目录 + strLogDir
        namespace fs = std::filesystem;
        fs::path exeDir(CLogCenterPrivate::getExeDir());
        fs::path logDir = exeDir.parent_path() / config.strLogDir;
        std::filesystem::create_directories(logDir);

        std::string strLogPath = (logDir / (config.strAppName + ".log")).string();

        // 创建 sinks
        std::vector<spdlog::sink_ptr> sinks;

        // 控制台 sink（带颜色）
        std::shared_ptr<spdlog::sinks::stdout_color_sink_mt> consoleSink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        consoleSink->set_level(spdlog::level::trace);
        sinks.push_back(consoleSink);

        // 每日滚动文件 sink（每天 0:00 新建，自动加日期后缀）
        // 参数顺序: base_filename, rotation_hour, rotation_minute, truncate, max_files
        std::shared_ptr<spdlog::sinks::daily_file_sink_mt> fileSink = std::make_shared<spdlog::sinks::daily_file_sink_mt>(
            strLogPath,             // base filename
            0,                      // rotation hour
            0,                      // rotation minute
            false,                  // truncate: 不清空已有文件
            static_cast<r_uint16>(config.nMaxFiles)  // max files (保留天数)
        );
        fileSink->set_level(spdlog::level::trace);
        sinks.push_back(fileSink);

        // 初始化异步线程池
        spdlog::init_thread_pool(
            static_cast<size_t>(config.nQueueSize),
            1  // 后台线程数
        );

        // 创建异步 logger
        std::shared_ptr<spdlog::async_logger> logger = std::make_shared<spdlog::async_logger>(
            "main",
            sinks.begin(), sinks.end(),
            spdlog::thread_pool(),
            spdlog::async_overflow_policy::block
        );

        // 日志格式: [时间] [级别] [t-线程号] 消息内容
        logger->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [t-%06t] [%=7l] %v");
        logger->set_level(CLogCenterPrivate::toSpdlog(config.eMinLevel));
        logger->flush_on(spdlog::level::info);  // info 及以上立即 flush

        // 注册为默认 logger
        spdlog::set_default_logger(logger);
        spdlog::set_level(CLogCenterPrivate::toSpdlog(config.eMinLevel));

        // 周期性 flush: 每 1 秒强制刷新 (兜底, 防止 crash 丢日志)
        spdlog::flush_every(std::chrono::seconds(1));

        spdlog::info("[SYS] === Log System Ready, dir: {} ===", strLogPath);
    }

    void CLogCenter::shutdown()
    {
        spdlog::default_logger()->flush();
        spdlog::shutdown();
    }

    void CLogCenter::flush()
    {
        spdlog::default_logger()->flush();
    }

    void CLogCenter::setLevel(ELogLevel eLevel)
    {
        spdlog::set_level(CLogCenterPrivate::toSpdlog(eLevel));
    }

    spdlog::logger* CLogCenter::logger()
    {
        std::shared_ptr<spdlog::logger> pLogger = spdlog::get("main");
        return pLogger ? pLogger.get() : nullptr;
    }
}
