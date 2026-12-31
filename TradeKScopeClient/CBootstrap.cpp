#include "CBootstrap.h"
#include "CMetaTypeRegister.h"
#include <UiResource/CThemeManager.h>
#include <DataCenter/DataCenter.h>
#include <Client/ClientManager/CClientManager.h>
#include <Ui/UiMain/CUiMainDef.h>
#include <Ui/UiMain/CUiManager.h>
#include <utils/Template/CAutoSingletonT.hpp>
#include <utils/Log/CLogCenter.h>
#include <utils/Concurrency/CExecutorHub.h>
#include <Env/CConfigCenter.h>
#include <Env/CUserSettings.h>
#include <Env/CPathProvider.h>
#include <map>
#include <string>

IMPL_AUTOSINGLETONT(tkc::CBootstrap);

namespace tkc
{
    void messageOutput(QtMsgType eType, const QMessageLogContext& context, const QString& qsMsg)
    {
        QByteArray localMsg = qsMsg.toLocal8Bit();
        switch (eType) {
        case QtDebugMsg:
            fprintf(stdout, "Debug: %s (%s:%u, %s)\n", localMsg.constData(), context.file, context.line, context.function);
            break;
        case QtInfoMsg:
            fprintf(stdout, "Info: %s (%s:%u, %s)\n", localMsg.constData(), context.file, context.line, context.function);
            break;
        case QtWarningMsg:
            fprintf(stderr, "Warning: %s (%s:%u, %s)\n", localMsg.constData(), context.file, context.line, context.function);
            break;
        case QtCriticalMsg:
            fprintf(stderr, "Critical: %s (%s:%u, %s)\n", localMsg.constData(), context.file, context.line, context.function);
            break;
        case QtFatalMsg:
            fprintf(stderr, "Fatal: %s (%s:%u, %s)\n", localMsg.constData(), context.file, context.line, context.function);
            abort();
        }

        fflush(stderr);
        fflush(stdout);
    }

    /************************************************************************/
    /* class CBootstrap                                                    */
    /************************************************************************/
    CBootstrap::CBootstrap()
    {
    }

    CBootstrap::~CBootstrap()
    {
    }

    /************************************************************************/
    /* 4 阶段初始化                                                          */
    /************************************************************************/
    void CBootstrap::initBeforeLogin()
    {
        //【阶段1】加载系统配置（程序级，read-only）
        _loadSystemConfig();

        //【阶段2】按系统配置初始化各 center（基础设施层）
        _initCenters();
    }

    void CBootstrap::initAfterLogin(const QString& qsUsername)
    {
        //【阶段3】加载用户配置（用户级，按用户名隔离）
        _loadUserConfig(qsUsername);

        //【阶段4】初始化各 manager（业务层）
        _initManagers();
    }

    /************************************************************************/
    /* 阶段1：加载系统配置                                                   */
    /************************************************************************/
    void CBootstrap::_loadSystemConfig()
    {
        QString qsPath = tkc::configDir() + QDir::separator() + "tks_system_config.json";
        if (!tksc::CConfigCenter::instance()->load(qsPath.toStdString()))
        {
            // 日志系统尚未初始化，用 qDebug 输出
            qDebug() << "Warning: System config not found at" << qsPath << ", using defaults";
        }
        else
        {
            qDebug() << "System config loaded from" << qsPath;
        }
    }

    /************************************************************************/
    /* 阶段2：按系统配置初始化各 center                                      */
    /************************************************************************/
    void CBootstrap::_initCenters()
    {
        tksc::CConfigCenter* pCfg = tksc::CConfigCenter::instance();

        // --- 日志系统（从系统配置读取参数）---
        {
            tku::LogConfig logCfg;
            const tksc::CConfigCenter::LogConfig& sysLog = pCfg->log();
            logCfg.strAppName = "tks_client";
            logCfg.strLogDir  = sysLog.strDir;
            // 字符串级别 → 枚举
            static const std::map<std::string, tku::ELogLevel> kLevelMap = {
                {"trace", tku::LOG_TRACE}, {"debug", tku::LOG_DEBUG},
                {"info",  tku::LOG_INFO},  {"warn",  tku::LOG_WARN},
                {"error", tku::LOG_ERROR},
            };
            std::map<std::string, tku::ELogLevel>::const_iterator it = kLevelMap.find(sysLog.strLevel);
            logCfg.eMinLevel   = (it != kLevelMap.end()) ? it->second : tku::LOG_DEBUG;
            logCfg.eFlushLevel = tku::LOG_WARN;
            logCfg.nMaxFiles   = sysLog.nMaxFiles;
            tku::CLogCenter::instance()->init(logCfg);
        }

        LOGI("[SYS] === TradeKScope Started ===");

        // --- 线程池（从系统配置读取）---
        {
            std::map<tku::EThreadPoolType, tku::CExecutorHub::PoolConfig> poolCfg;
            static const std::map<std::string, tku::EThreadPoolType> kPoolMap = {
                {"quote",       tku::POOL_QUOTE},
                {"quote_parse", tku::POOL_QUOTE_PARSE},
                {"trade",       tku::POOL_TRADE},
                {"data",      tku::POOL_DATA},
                {"data_init", tku::POOL_DATA_INIT},
                {"net",       tku::POOL_NET},
                {"general",   tku::POOL_GENERAL},
                {"ai",        tku::POOL_AI},
            };
            for (const std::pair<const std::string, tku::CExecutorHub::PoolConfig>& pair : pCfg->threadPools())
            {
                std::map<std::string, tku::EThreadPoolType>::const_iterator it = kPoolMap.find(pair.first);
                if (it != kPoolMap.end())
                    poolCfg[it->second] = pair.second;
            }
            // 确保关键池子一定被初始化（系统配置未指定时用默认值）
            if (poolCfg.find(tku::POOL_DATA_INIT) == poolCfg.end())
            {
                tku::CExecutorHub::PoolConfig cfg;
                cfg.nThreadCount = 2;
                poolCfg[tku::POOL_DATA_INIT] = cfg;
            }
            if (poolCfg.find(tku::POOL_GENERAL) == poolCfg.end())
            {
                tku::CExecutorHub::PoolConfig cfg;
                cfg.nThreadCount = 2;
                poolCfg[tku::POOL_GENERAL] = cfg;
            }
            if (poolCfg.find(tku::POOL_QUOTE_PARSE) == poolCfg.end())
            {
                tku::CExecutorHub::PoolConfig cfg;
                cfg.nThreadCount = 4;  // 解码线程: 平衡吞吐与 CPU 占用
                poolCfg[tku::POOL_QUOTE_PARSE] = cfg;
            }
            if (poolCfg.find(tku::POOL_QUOTE) == poolCfg.end())
            {
                tku::CExecutorHub::PoolConfig cfg;
                cfg.nThreadCount = 2;
                poolCfg[tku::POOL_QUOTE] = cfg;
            }
            if (poolCfg.find(tku::POOL_AI) == poolCfg.end())
            {
                tku::CExecutorHub::PoolConfig cfg;
                cfg.nThreadCount = 4;
                poolCfg[tku::POOL_AI] = cfg;
            }
            tku::CExecutorHub::instance()->init(poolCfg);
        }

        // --- Qt 类型注册 / 消息处理 / 主题资源 / 样式表 ---
        _register();
        _initMessageHandler();
        _initResource();
        _initStyleSheet();
    }

    /************************************************************************/
    /* 阶段3：加载用户配置                                                   */
    /************************************************************************/
    void CBootstrap::_loadUserConfig(const QString& qsUsername)
    {
        QString qsLoaded = tksc::CUserSettings::instance()->loadUserConfig(qsUsername);
        LOGI("[SYS] User config loaded: {} (user={})", qsLoaded.toStdString(), qsUsername.toStdString());
    }

    /************************************************************************/
    /* 阶段4：初始化各 manager                                               */
    /************************************************************************/
    void CBootstrap::_initManagers()
    {
        // 先加载行情源配置（从已加载的用户配置中读取，灌入 CClientManager）
        tksc::CClientManager::instance()->loadQuoteSourcesFromSettings();

        tkd::DataCenter::instance()->init();
        tksc::CClientManager::instance()->init();
        tkc::CUiManager::instance()->init();
    }

    /************************************************************************/
    /* 私有：各 center 初始化辅助                                            */
    /************************************************************************/
    void CBootstrap::_register()
    {
        _registerMetaTypes();
        _registerMetaTypesQml();
    }

    void CBootstrap::_initResource()
    {
        // Qt 资源已改为二进制 .rcc 方式，在 main.cpp 中通过 QResource::registerResource() 加载
        // initResources() 内部已调用 CThemeManager::init() + setCurrentTheme + initPostfix
        initResources();
    }

    void CBootstrap::_initStyleSheet()
    {
        // 所有 QSS 加载 + @import 展开 + {{CLR_xxx}} Token 替换，
        // 统一由 CThemeManager → CStyleSheetCenter 负责
        QString qss = TK_MAIN_QSS();

        if (qss.isEmpty())
        {
            qDebug() << "Warning: main QSS is empty, using fallback";
            qss = QString("QMainWindow { background: #0d1117; }\nQWidget { color: #f0f6fc; background: #0d1117; }\n");
        }

        qApp->setStyleSheet(qss);
    }

    void CBootstrap::_initMessageHandler()
    {
        qInstallMessageHandler(messageOutput);
    }
}
