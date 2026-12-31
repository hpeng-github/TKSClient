#ifndef __TKU_UTILS_LOG_CLOGCENTER_H__
#define __TKU_UTILS_LOG_CLOGCENTER_H__

#include <utils/UtilsCommon.h>
#include <utils/Template/CAutoSingletonT.h>
#include <utils/Func/commonFunc.h>
#include <string>

// Debug 构建启用 TRACE/DEBUG 级别宏，Release 只保留 INFO 及以上
#ifndef SPDLOG_ACTIVE_LEVEL
#ifdef _DEBUG
#define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_TRACE
#else
#define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_INFO
#endif
#endif

#include <spdlog/spdlog.h>
#include <fmt/format.h>

namespace tku
{
    TK_CLS_PTR_DECL(CLogCenterPrivate);

    enum ELogLevel { LOG_TRACE, LOG_DEBUG, LOG_INFO, LOG_WARN, LOG_ERROR };

    struct DLL_TRANS_UTILS LogConfig
    {
        std::string strLogDir   = "userdata/log";  // 相对于 exe 上一层目录
        std::string strAppName  = "tks_client";
        ELogLevel   eMinLevel   = LOG_DEBUG;
        ELogLevel   eFlushLevel = LOG_WARN;
        r_int32         nMaxFiles   = 10;      // 保留天数
        r_int32         nQueueSize  = 8192;    // 异步队列大小
    };

    /// 日志中心 — 单例，封装 spdlog 异步日志
    /// 用法：CLogCenter::instance()->init();  LOGI("hello {}", x);
    class DLL_TRANS_UTILS CLogCenter : public tku::CAutoSingletonT<CLogCenter>
    {
        TK_CLS_IMPL_DECL(CLogCenterPrivate, CLogCenter)
    public:
        CLogCenter();
        ~CLogCenter();
        void init(const LogConfig& config = LogConfig());
        void shutdown();
        void flush();
        void setLevel(ELogLevel eLevel);

        /// 获取底层 logger (DLL 导出, 确保跨 DLL 边界用同一个 logger)
        static spdlog::logger* logger();
    };
}

//======================================================================
// 日志宏 — include 本头文件后即可使用
//
// 三组宏，按需选择附加信息：
//   LOGI(...)        基础：只有消息内容
//   LOGI_FUNC(...)   函数日志：消息前自动加 [函数名]
//   LOGI_OBJ(...)    对象日志：消息前自动加 [this指针] [函数名]
//======================================================================

// 基础日志 — 直接调 CLogCenter::logger()，跨 DLL 边界用同一个 logger
#define LOGT(...) do { spdlog::logger* pLogger = tku::CLogCenter::logger(); if (pLogger) pLogger->trace(__VA_ARGS__); } while(0)
#define LOGD(...) do { spdlog::logger* pLogger = tku::CLogCenter::logger(); if (pLogger) pLogger->debug(__VA_ARGS__); } while(0)
#define LOGI(...) do { spdlog::logger* pLogger = tku::CLogCenter::logger(); if (pLogger) pLogger->info(__VA_ARGS__); } while(0)
#define LOGW(...) do { spdlog::logger* pLogger = tku::CLogCenter::logger(); if (pLogger) pLogger->warn(__VA_ARGS__); } while(0)
#define LOGE(...) do { spdlog::logger* pLogger = tku::CLogCenter::logger(); if (pLogger) pLogger->error(__VA_ARGS__); } while(0)

// 函数日志 — 消息前自动加 [函数名]
#define LOGT_FUNC(...) do { spdlog::logger* pLogger = tku::CLogCenter::logger(); if (pLogger) pLogger->trace("[{}] {}", __FUNCTION__, fmt::format(__VA_ARGS__)); } while(0)
#define LOGD_FUNC(...) do { spdlog::logger* pLogger = tku::CLogCenter::logger(); if (pLogger) pLogger->debug("[{}] {}", __FUNCTION__, fmt::format(__VA_ARGS__)); } while(0)
#define LOGI_FUNC(...) do { spdlog::logger* pLogger = tku::CLogCenter::logger(); if (pLogger) pLogger->info("[{}] {}", __FUNCTION__, fmt::format(__VA_ARGS__)); } while(0)
#define LOGW_FUNC(...) do { spdlog::logger* pLogger = tku::CLogCenter::logger(); if (pLogger) pLogger->warn("[{}] {}", __FUNCTION__, fmt::format(__VA_ARGS__)); } while(0)
#define LOGE_FUNC(...) do { spdlog::logger* pLogger = tku::CLogCenter::logger(); if (pLogger) pLogger->error("[{}] {}", __FUNCTION__, fmt::format(__VA_ARGS__)); } while(0)

// 对象日志 — 消息前自动加 [this指针] [函数名]（仅限成员函数中使用）
#define LOGT_OBJ(...)  do { spdlog::logger* pLogger = tku::CLogCenter::logger(); if (pLogger) pLogger->trace("[{:p}] [{}] {}", (void*)this, __FUNCTION__, fmt::format(__VA_ARGS__)); } while(0)
#define LOGD_OBJ(...)  do { spdlog::logger* pLogger = tku::CLogCenter::logger(); if (pLogger) pLogger->debug("[{:p}] [{}] {}", (void*)this, __FUNCTION__, fmt::format(__VA_ARGS__)); } while(0)
#define LOGI_OBJ(...)  do { spdlog::logger* pLogger = tku::CLogCenter::logger(); if (pLogger) pLogger->info("[{:p}] [{}] {}", (void*)this, __FUNCTION__, fmt::format(__VA_ARGS__)); } while(0)
#define LOGW_OBJ(...)  do { spdlog::logger* pLogger = tku::CLogCenter::logger(); if (pLogger) pLogger->warn("[{:p}] [{}] {}", (void*)this, __FUNCTION__, fmt::format(__VA_ARGS__)); } while(0)
#define LOGE_OBJ(...)  do { spdlog::logger* pLogger = tku::CLogCenter::logger(); if (pLogger) pLogger->error("[{:p}] [{}] {}", (void*)this, __FUNCTION__, fmt::format(__VA_ARGS__)); } while(0)

#endif
