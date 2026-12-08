#include "CClientManager.h"
#include "CDataInitializer.h"
#include <Client/XtQuoteClient/CXtQuoteClient.h>
#include <quoter/QuoteMeta.h>
#include <utils/Template/CAutoSingletonT.hpp>
#include <utils/Func/STLHelper.h>
#include <utils/Concurrency/CExecutorHub.h>
#include <utils/Concurrency/CThreadPool.h>
#include <Env/CUserSettings.h>
#include <utils/Log/CLogCenter.h>
#include <thread>
#include <chrono>

IMPL_AUTOSINGLETONT(tksc::CClientManager);

namespace tksc
{
    /************************************************************************/
    /* class CClientManagerPrivate                                          */
    /************************************************************************/
    class CClientManagerPrivate
    {
    public:
        CClientManagerPrivate(CClientManager* _this)
            : impl(_this)
            , m_pQuoteClientNormal(nullptr)
            , m_pQuoteClientCentralized(nullptr)
            , m_nActiveProvider(QP_XUNTOU)
            , m_nActiveNormalIndex(-1)
            , m_nActiveCentralizedIndex(-1)
        {
        }

        CClientManager*                     impl;
        CXtQuoteClient*                     m_pQuoteClientNormal;        // 普通行情客户端
        CXtQuoteClient*                     m_pQuoteClientCentralized;   // 集中行情客户端
        QuoteSourceConfig                   m_quoteConfig;               // 当前激活普通行情配置（兼容）
        std::vector<QuoteSourceItem>        m_quoteSources;              // 全部行情源（普通+集中）
        r_int32                                 m_nActiveProvider;           // 当前激活服务商
        r_int32                                 m_nActiveNormalIndex;        // 激活的普通行情源索引（在 m_quoteSources 中）
        r_int32                                 m_nActiveCentralizedIndex;   // 激活的集中行情源索引
    };

    /************************************************************************/
    /* class CClientManager                                                 */
    /************************************************************************/
    CClientManager::CClientManager()
        : m_eSecurityDomain(tkq::TKSD_EQUITY)
    {
        impl = boost::make_shared<CClientManagerPrivate>(this);
    }

    CClientManager::~CClientManager()
    {
        shutdown();
    }

    void CClientManager::init()
    {
        LOGI("[MGR] init() called");

        // 线程池初始化已挪到 CBootstrap::initBeforeLogin()（基础设施层）
        // 行情源配置加载由 CBootstrap::initAfterLogin() 在加载用户配置后显式调用
        // loadQuoteSourcesFromSettings()

        _initQuoteClient();

        LOGI("[MGR] provider={}, normalIdx={}, centralizedIdx={}, quoteSources={}",
             impl->m_nActiveProvider, impl->m_nActiveNormalIndex,
             impl->m_nActiveCentralizedIndex, impl->m_quoteSources.size());

        // 迅投模式 + 普通行情已配置 → 延迟自动初始化数据
        if (impl->m_nActiveProvider == QP_XUNTOU && impl->m_nActiveNormalIndex >= 0)
        {
            // 设置日志进度/完成回调
            CDataInitializer::instance()->setProgressCallback([](const DataInitProgress& p) {
                LOGI("[INIT] ({}/{}) {}: {}", p.nStep, p.nTotalSteps, p.strStage, p.strMessage);
            });
            CDataInitializer::instance()->setCompleteCallback([](bool bSuccess, const string& strErr) {
                if (bSuccess)
                {
                    LOGI("[INIT] === Data Init Complete ===");
                    CClientManager::instance()->notifyStatusMessage("数据初始化完成", 0, MSG_CAT_SYSTEM);
                }
                else
                {
                    LOGE("[INIT] === Data Init Failed: {} ===", strErr);
                    CClientManager::instance()->notifyStatusMessage("数据初始化失败: " + strErr, 2, MSG_CAT_SYSTEM);
                }
            });

            // 连接成功信号触发数据初始化 (替代定时器轮询)
            // connectOnConnected 内部: 若已连接则立即触发 slot
            if (impl->m_pQuoteClientNormal)
            {
                impl->m_pQuoteClientNormal->connectOnConnected([this]() {
                    tku::CExecutorHub::instance()->submit(tku::POOL_DATA_INIT, [this]() {
                        if (!CDataInitializer::instance()->isDone())
                            CDataInitializer::instance()->start();
                    });
                });
            }

            // 集中行情(proxy): 登录成功后自动订阅全市场日线K线推送
            // connectOnLogined 内部: 若已登录则立即触发 slot
            if (impl->m_pQuoteClientCentralized)
            {
                // K线全推订阅移至 CDataInitializer::doInitialize 完成时执行
                // (需要 maxTradeDate, 登录时交易日尚未加载)
            }
        }

        // TODO: 未来扩展
        // _initTradeClient();
    }

    void CClientManager::shutdown()
    {
        if (impl->m_pQuoteClientNormal)
        {
            impl->m_pQuoteClientNormal->disconnect();
            delete impl->m_pQuoteClientNormal;
            impl->m_pQuoteClientNormal = nullptr;
        }
        if (impl->m_pQuoteClientCentralized)
        {
            impl->m_pQuoteClientCentralized->disconnect();
            delete impl->m_pQuoteClientCentralized;
            impl->m_pQuoteClientCentralized = nullptr;
        }
    }

    CXtQuoteClient* CClientManager::quoteClient()
    {
        return impl->m_pQuoteClientNormal;
    }

    CXtQuoteClient* CClientManager::quoteClientNormal()
    {
        return impl->m_pQuoteClientNormal;
    }

    CXtQuoteClient* CClientManager::quoteClientCentralized()
    {
        return impl->m_pQuoteClientCentralized;
    }

    bool CClientManager::isQuoteConnected() const
    {
        // 普通行情必须连接
        if (!impl->m_pQuoteClientNormal || !impl->m_pQuoteClientNormal->isConnected())
            return false;
        // 集中行情配置了则要求登录成功 (未配置则不要求)
        if (impl->m_nActiveCentralizedIndex >= 0 && impl->m_pQuoteClientCentralized)
        {
            if (!impl->m_pQuoteClientCentralized->isConnected() || !impl->m_pQuoteClientCentralized->isLogined())
                return false;
        }
        return true;
    }

    bool CClientManager::isNormalQuoteConnected() const
    {
        return impl->m_pQuoteClientNormal && impl->m_pQuoteClientNormal->isConnected();
    }

    bool CClientManager::isCentralizedQuoteConnected() const
    {
        if (impl->m_nActiveCentralizedIndex < 0)
            return false;
        return impl->m_pQuoteClientCentralized &&
               impl->m_pQuoteClientCentralized->isConnected() &&
               impl->m_pQuoteClientCentralized->isLogined();
    }

    void CClientManager::onQuoteConnChanged(std::function<void()> slot)
    {
        // 普通行情: 连接成功(立即触发) + 断开
        if (impl->m_pQuoteClientNormal)
        {
            impl->m_pQuoteClientNormal->connectOnConnected(slot);
            impl->m_pQuoteClientNormal->connectOnDisconnected(slot);
        }
        // 集中行情: 连接成功 + 登录成功(立即触发) + 断开
        if (impl->m_pQuoteClientCentralized)
        {
            impl->m_pQuoteClientCentralized->connectOnConnected(slot);
            impl->m_pQuoteClientCentralized->connectOnLogined(slot);
            impl->m_pQuoteClientCentralized->connectOnDisconnected(slot);
        }
    }

    void CClientManager::notifyStatusMessage(const std::string& strText, r_int32 severity, r_int32 category)
    {
        m_sigStatusMessage(strText, severity, category);
    }

    boost::signals2::connection CClientManager::onStatusMessage(std::function<void(const std::string&, r_int32, r_int32)> slot)
    {
        return m_sigStatusMessage.connect(slot);
    }

    void CClientManager::reconnectQuote()
    {
        // 同时重连普通 + 集中两路
        _connectByMode(XTQM_NORMAL, impl->m_nActiveNormalIndex);
        _connectByMode(XTQM_CENTRALIZED, impl->m_nActiveCentralizedIndex);
    }

    void CClientManager::setQuoteConfig(const QuoteSourceConfig& config)
    {
        impl->m_quoteConfig = config;
    }

    const QuoteSourceConfig& CClientManager::quoteConfig() const
    {
        return impl->m_quoteConfig;
    }

    void CClientManager::setQuoteSources(const std::vector<QuoteSourceItem>& sources)
    {
        impl->m_quoteSources = sources;
    }

    const std::vector<QuoteSourceItem>& CClientManager::quoteSources() const
    {
        return impl->m_quoteSources;
    }

    r_int32 CClientManager::activeProvider() const
    {
        return impl->m_nActiveProvider;
    }

    void CClientManager::setActiveProvider(r_int32 nProvider)
    {
        impl->m_nActiveProvider = nProvider;
    }

    r_int32 CClientManager::activeNormalIndex() const
    {
        return impl->m_nActiveNormalIndex;
    }

    void CClientManager::setActiveNormalIndex(r_int32 nIndex)
    {
        impl->m_nActiveNormalIndex = nIndex;
        // 同步更新 m_quoteConfig（兼容旧接口）
        if (nIndex >= 0 && nIndex < (r_int32)impl->m_quoteSources.size())
        {
            impl->m_quoteConfig = impl->m_quoteSources[nIndex].config;
        }
    }

    r_int32 CClientManager::activeCentralizedIndex() const
    {
        return impl->m_nActiveCentralizedIndex;
    }

    void CClientManager::setActiveCentralizedIndex(r_int32 nIndex)
    {
        impl->m_nActiveCentralizedIndex = nIndex;
    }

    r_int32 CClientManager::activeQuoteSourceIndex() const
    {
        return impl->m_nActiveNormalIndex;
    }

    void CClientManager::setActiveQuoteSourceIndex(r_int32 nIndex)
    {
        setActiveNormalIndex(nIndex);
    }

    /************************************************************************/
    /* 持久化                                                                */
    /************************************************************************/
    void CClientManager::loadQuoteSourcesFromSettings()
    {
        tksc::CUserSettings& cfg = *tksc::CUserSettings::instance();

        // 从 JSON 配置文件读取 sources 数组
        QJsonArray arr = cfg.getArray("quote", "sources");
        impl->m_quoteSources.clear();
        for (const QJsonValue& v : arr)
        {
            if (!v.isObject()) continue;
            QJsonObject o = v.toObject();
            QuoteSourceItem item;
            item.eProvider = static_cast<QuoteProviderType>(o.value("provider").toInt(QP_XUNTOU));
            item.nSubMode  = o.value("sub_mode").toInt(XTQM_NORMAL);
            item.strName   = o.value("name").toString().toStdString();
            item.config.strHost     = o.value("host").toString().toStdString();
            item.config.nPort       = o.value("port").toInt(0);
            item.config.strUser     = o.value("user").toString().toStdString();
            item.config.strPassword = o.value("password").toString().toStdString();
            impl->m_quoteSources.push_back(item);
        }

        impl->m_nActiveProvider         = cfg.getInt("quote/active", "provider", QP_XUNTOU);
        impl->m_nActiveNormalIndex      = cfg.getInt("quote/active", "normal_idx", -1);
        impl->m_nActiveCentralizedIndex = cfg.getInt("quote/active", "centralized_idx", -1);

        // 无配置时创建默认普通行情源
        if (impl->m_quoteSources.empty())
        {
            LOGI("[MGR] No quote sources in settings, creating default (111.202.66.195:50887)");
            QuoteSourceItem item;
            item.eProvider = QP_XUNTOU;
            item.nSubMode  = XTQM_NORMAL;
            item.strName   = "主行情";
            item.config.strHost = "111.202.66.195";
            item.config.nPort   = 50887;
            impl->m_quoteSources.push_back(item);
            impl->m_nActiveNormalIndex = 0;
        }

        LOGI("[MGR] loadQuoteSources: {} sources, normalIdx={}, centralizedIdx={}",
             impl->m_quoteSources.size(), impl->m_nActiveNormalIndex, impl->m_nActiveCentralizedIndex);

        // 同步 m_quoteConfig
        if (impl->m_nActiveNormalIndex >= 0 &&
            impl->m_nActiveNormalIndex < (r_int32)impl->m_quoteSources.size())
        {
            impl->m_quoteConfig = impl->m_quoteSources[impl->m_nActiveNormalIndex].config;
        }
    }

    void CClientManager::saveQuoteSourcesToSettings()
    {
        tksc::CUserSettings& cfg = *tksc::CUserSettings::instance();

        // 序列化 sources 为 JSON 数组
        QJsonArray arr;
        for (const QuoteSourceItem& item : impl->m_quoteSources)
        {
            QJsonObject o;
            o["provider"] = static_cast<r_int32>(item.eProvider);
            o["sub_mode"] = item.nSubMode;
            o["name"]     = QString::fromStdString(item.strName);
            o["host"]     = QString::fromStdString(item.config.strHost);
            o["port"]     = item.config.nPort;
            o["user"]     = QString::fromStdString(item.config.strUser);
            o["password"] = QString::fromStdString(item.config.strPassword);
            arr.append(o);
        }
        cfg.setArray("quote", "sources", arr);
        cfg.setInt("quote/active", "provider", impl->m_nActiveProvider);
        cfg.setInt("quote/active", "normal_idx", impl->m_nActiveNormalIndex);
        cfg.setInt("quote/active", "centralized_idx", impl->m_nActiveCentralizedIndex);
        cfg.save();
    }

    /************************************************************************/
    /* 私有实现                                                              */
    /************************************************************************/
    void CClientManager::_initQuoteClient()
    {
        // 创建双路客户端（去单例后可直接 new）
        impl->m_pQuoteClientNormal      = new CXtQuoteClient(XTQM_NORMAL);
        impl->m_pQuoteClientCentralized = new CXtQuoteClient(XTQM_CENTRALIZED);

        // 同时连接两路（按激活索引取配置）
        _connectByMode(XTQM_NORMAL, impl->m_nActiveNormalIndex);
        _connectByMode(XTQM_CENTRALIZED, impl->m_nActiveCentralizedIndex);
    }

    void CClientManager::_connectByMode(XunTouQuoteMode eMode, r_int32 nIndex)
    {
        CXtQuoteClient* pClient = (eMode == XTQM_CENTRALIZED)
            ? impl->m_pQuoteClientCentralized
            : impl->m_pQuoteClientNormal;
        if (!pClient)
            return;

        // 先断开
        pClient->disconnect();

        // nIndex < 0 表示仅断开不重连
        if (nIndex < 0)
        {
            LOGI("[MGR] _connectByMode({}): nIndex<0, skip connect", eMode == XTQM_CENTRALIZED ? "centralized" : "normal");
            return;
        }

        // 找到对应配置项（subMode 匹配）— 拷贝出来避免 vector 修改后悬垂指针
        QuoteSourceItem itemCopy;
        bool bFound = false;
        if (nIndex >= 0 && nIndex < (r_int32)impl->m_quoteSources.size())
        {
            const QuoteSourceItem& item = impl->m_quoteSources[nIndex];
            if (item.nSubMode == eMode && item.eProvider == impl->m_nActiveProvider)
            {
                itemCopy = item;
                bFound = true;
            }
        }
        // 若索引无效，扫描第一个匹配项作为兜底
        if (!bFound)
        {
            for (const QuoteSourceItem& item : impl->m_quoteSources)
            {
                if (item.nSubMode == eMode && item.eProvider == impl->m_nActiveProvider)
                {
                    itemCopy = item;
                    bFound = true;
                    break;
                }
            }
        }

        // 无配置则用默认值
        XtQuoteClientConfig xtConfig;
        if (bFound)
        {
            xtConfig.strHost      = itemCopy.config.strHost;
            xtConfig.nPort        = itemCopy.config.nPort;
            xtConfig.strProxyHost = itemCopy.config.strProxyHost;
            xtConfig.nProxyPort   = itemCopy.config.nProxyPort;
            xtConfig.strUser      = itemCopy.config.strUser;
            xtConfig.strPassword  = itemCopy.config.strPassword;
        }
        else
        {
            xtConfig.strHost = "111.202.66.195";
            xtConfig.nPort   = 50887;
        }

        pClient->setConfig(xtConfig);
        if (!pClient->connect())
            LOGE("[MGR] _connectByMode({}): connect() failed for {}:{}",
                 eMode == XTQM_CENTRALIZED ? "centralized" : "normal",
                 xtConfig.strHost, xtConfig.nPort);
    }

    // ── 市场类型切换 ──
    tkq::ESecurityDomain CClientManager::getSecurityDomain() const
    {
        return m_eSecurityDomain;
    }

    void CClientManager::setSecurityDomain(tkq::ESecurityDomain ESecurityDomain)
    {
        if (m_eSecurityDomain == ESecurityDomain) return;
        m_eSecurityDomain = ESecurityDomain;
        m_sigSecurityDomainChanged();
    }

    boost::signals2::connection CClientManager::connectSecurityDomainChanged(std::function<void()> slot)
    {
        return m_sigSecurityDomainChanged.connect(slot);
    }
}
