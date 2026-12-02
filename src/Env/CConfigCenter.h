#ifndef __TKSC_ENV_CCONFIGCENTER_H__
#define __TKSC_ENV_CCONFIGCENTER_H__

#include <utils/Template/CAutoSingletonT.h>
#include <utils/Func/commonFunc.h>
#include <utils/Concurrency/CExecutorHub.h>
#include <string>
#include <map>

namespace tksc
{
    TK_CLS_PTR_DECL(CConfigCenterPrivate);

    /// 配置中心 — 单例，从 JSON 文件加载静态配置（日志/行情/交易/线程池等）。
    /// 配置文件由开发者/运维维护，运行时不修改。
    class DLL_TRANS_ENV CConfigCenter : public tku::CAutoSingletonT<CConfigCenter>
    {
        TK_CLS_IMPL_DECL(CConfigCenterPrivate, CConfigCenter)
    public:
        CConfigCenter();
        ~CConfigCenter();

        struct LogConfig
        {
            std::string strDir;
            std::string strLevel;
            r_int32         nMaxSizeMB;
            r_int32         nMaxFiles;
            LogConfig() : strDir("_runtime/userdata/log"), strLevel("info"), nMaxSizeMB(500), nMaxFiles(10) {}
        };

        struct QuoteConfig
        {
            std::string strHost;
            r_int32         nPort;
            r_int32         nReconnectIntervalMs;
            QuoteConfig() : strHost("127.0.0.1"), nPort(9999), nReconnectIntervalMs(3000) {}
        };

        struct TradeConfig
        {
            std::string strHost;
            r_int32         nPort;
            TradeConfig() : strHost("127.0.0.1"), nPort(8888) {}
        };

        bool load(const std::string& strFilePath);
        bool loadFromString(const std::string& strJson);
        bool reload();

        const LogConfig&     log()         const;
        const QuoteConfig&   quote()       const;
        const TradeConfig&   trade()       const;
        const std::map<std::string, tku::CExecutorHub::PoolConfig>& threadPools() const;
    };
}

#endif
