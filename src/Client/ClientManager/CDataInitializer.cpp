#include "CDataInitializer.h"
#include "CClientManager.h"
#include <Client/XtQuoteClient/CXtQuoteClient.h>
#include <DataCenter/CInstrumentCenter.h>
#include <DataCenter/CQuotePriceCenter.h>
#include <Env/CPathProvider.h>
#include <Env/CUserSettings.h>
#include <filesystem>
#include <fstream>
#include <quoter/QuoteFunc.h>
#include <utils/Concurrency/CExecutorHub.h>
#include <utils/Concurrency/CThreadPool.h>
#include <utils/Log/CLogCenter.h>
#include <utils/Template/CAutoSingletonT.hpp>

IMPL_AUTOSINGLETONT(tksc::CDataInitializer);

namespace tksc
{
    /// 合约列表缓存版本 (格式变更时递增, 旧缓存自动失效)
    static constexpr r_uint16 STOCK_LIST_CACHE_VERSION = 3;
    /// ETF 清单缓存版本
    static constexpr r_uint16 ETF_LIST_CACHE_VERSION = 1;
    /// 期货合约列表缓存版本
    static constexpr r_uint16 FUTURE_LIST_CACHE_VERSION = 2;  // v2: 加品种代码/品种名称/交割日/最小变动价位

    /************************************************************************/
    /* class CDataInitializer                                              */
    /************************************************************************/
    CDataInitializer::CDataInitializer()
        : m_eState(DS_IDLE)
        , m_bCancel(false)
        , m_bOfflineMode(false)
        , m_bServerRefreshTried(false)
    {
    }

    CDataInitializer::~CDataInitializer()
    {
        cancel();
    }

    void CDataInitializer::setProgressCallback(ProgressCallback cb)
    {
        m_onProgress = std::move(cb);
    }

    void CDataInitializer::setCompleteCallback(CompleteCallback cb)
    {
        m_onComplete = std::move(cb);
    }

    void CDataInitializer::start()
    {
        // DONE 不重复, RUNNING 不重入; CACHE_LOADED 允许 start() 刷新服务器数据
        if (m_eState == DS_DONE || m_eState == DS_RUNNING)
            return;

        m_bCancel = false;
        m_eState = DS_RUNNING;

        tku::CExecutorHub::instance()->submit(tku::POOL_DATA_INIT, [this]() {
            bool bSuccess = doInitialize();
            if (bSuccess)
            {
                if (m_bOfflineMode)
                {
                    // 缓存加载成功. 若服务器已连上且未尝试过刷新, 则从服务器拉最新数据
                    if (!m_bServerRefreshTried)
                    {
                        CXtQuoteClient* pQC = CClientManager::instance()->quoteClientNormal();
                        if (pQC && pQC->isConnected())
                        {
                            m_bServerRefreshTried = true;
                            LOGI("[INIT] server connected during cache init, refreshing from server");
                            m_eState = DS_IDLE;
                            start();
                            return;
                        }
                        // 服务器未连上 → 已尝试过一次缓存初始化, 标记为已尝试,
                        // 避免重连反复触发 start() 导致重复读 cache
                        m_bServerRefreshTried = true;
                        m_eState = DS_DONE;
                        reportComplete(true, "cache loaded, server unreachable");
                    }
                    else
                    {
                        // 已尝试过服务器刷新但仍回退缓存 → 服务器不通, 缓存够用
                        m_eState = DS_DONE;
                        reportComplete(true, "cache loaded (server unreachable)");
                    }
                }
                else
                {
                    // 服务器数据加载成功
                    m_bServerRefreshTried = false;
                    m_eState = DS_DONE;
                    reportComplete(true, "");
                }
            }
            else
            {
                m_eState = DS_FAILED;
                reportComplete(false, "data initialization failed");
            }
        });
    }

    bool CDataInitializer::run()
    {
        // DONE 不重复, RUNNING 不重入; CACHE_LOADED 允许 run() 刷新服务器数据
        if (m_eState == DS_DONE || m_eState == DS_RUNNING)
            return false;

        m_bCancel = false;
        m_eState = DS_RUNNING;
        bool bSuccess = doInitialize();
        if (bSuccess)
        {
            if (m_bOfflineMode)
            {
                if (!m_bServerRefreshTried)
                {
                    CXtQuoteClient* pQC = CClientManager::instance()->quoteClientNormal();
                    if (pQC && pQC->isConnected())
                    {
                        m_bServerRefreshTried = true;
                        LOGI("[INIT] server connected during cache init, refreshing from server");
                        m_eState = DS_IDLE;
                        return run();
                    }
                    m_eState = DS_CACHE_LOADED;
                    reportComplete(true, "cache loaded, waiting for server");
                }
                else
                {
                    m_eState = DS_DONE;
                    reportComplete(true, "cache loaded (server unreachable)");
                }
            }
            else
            {
                m_bServerRefreshTried = false;
                m_eState = DS_DONE;
                reportComplete(true, "");
            }
        }
        else
        {
            m_eState = DS_FAILED;
            reportComplete(false, "data initialization failed");
        }
        return bSuccess;
    }

    DataInitState CDataInitializer::state() const
    {
        return m_eState;
    }

    bool CDataInitializer::isDone() const
    {
        return m_eState == DS_DONE;
    }

    bool CDataInitializer::isCacheLoaded() const
    {
        return m_eState == DS_CACHE_LOADED;
    }

    bool CDataInitializer::isRunning() const
    {
        return m_eState == DS_RUNNING;
    }

    void CDataInitializer::cancel()
    {
        m_bCancel = true;
        if (m_eState == DS_RUNNING)
            m_eState = DS_CANCELED;
    }

    void CDataInitializer::reset()
    {
        m_eState = DS_IDLE;
        m_bCancel = false;
        m_bServerRefreshTried = false;
    }

    bool CDataInitializer::doInitialize()
    {
        CXtQuoteClient* pQuoteClient = CClientManager::instance()->quoteClientNormal();
        if (!pQuoteClient || !pQuoteClient->isConnected())
        {
            LOGE("[INIT] quote client not connected, aborting");
            reportComplete(false, "quote client not connected");
            return false;
        }

        LOGI("[INIT] doInitialize() started, quote client connected");

        // 尽早连接日线请求信号: UI 选股可能在数据初始化期间就发生
        // 先断开旧连接, 防止 doInitialize() 被重复调用时信号连两遍
        m_dailyKLineReqConn.disconnect();
        m_dailyKLineReqConn = tkd::CInstrumentCenter::instance()->connectRequestDailyKLine(
            [](const string& strMarket, const string& strCode, r_int64 nStartDate, r_int64 nEndDate) {
                tku::CExecutorHub::instance()->submit(tku::POOL_DATA_INIT, [strMarket, strCode, nStartDate, nEndDate]() {
                    CXtQuoteClient* pProxy = CClientManager::instance()->quoteClientCentralized();
                    if (!pProxy || !pProxy->isLogined())
                    {
                        LOGW("[INIT] requestDailyKLine skipped (proxy={} logined={})",
                             (bool)pProxy, pProxy ? pProxy->isLogined() : false);
                        return;
                    }
                    pProxy->requestDailyKLine(strMarket, strCode, nStartDate, nEndDate);
                });
            });

        // 尽早连接分时订阅信号: UI 选股可能在数据初始化期间就发生
        // 先断开旧连接, 防止 doInitialize() 被重复调用时信号连两遍
        m_timeShareSubConn.disconnect();
        m_timeShareSubConn = tkd::CInstrumentCenter::instance()->connectSubscribeTimeShare(
            [](const string& strMarket, const string& strCode, bool bSubscribe) {
                tku::CExecutorHub::instance()->submit(tku::POOL_DATA_INIT, [strMarket, strCode, bSubscribe]() {
                    CXtQuoteClient* pQuoteClient = CClientManager::instance()->quoteClientCentralized();
                    if (!pQuoteClient || !pQuoteClient->isLogined())
                    {
                        LOGW("[INIT] subscribeTimeShare: centralized client not ready");
                        return;
                    }
                    if (bSubscribe)
                        pQuoteClient->subscribeTimeShareKLine(strMarket, strCode);
                    else
                        pQuoteClient->unsubscribeTimeShareKLine(strMarket, strCode);
                });
            });

        // 尽早连接日线订阅信号: UI 选股时订阅日线推送
        m_dailyKLineSubConn.disconnect();
        m_dailyKLineSubConn = tkd::CInstrumentCenter::instance()->connectSubscribeDailyKLine(
            [](const string& strMarket, const string& strCode, bool bSubscribe) {
                tku::CExecutorHub::instance()->submit(tku::POOL_DATA_INIT, [strMarket, strCode, bSubscribe]() {
                    CXtQuoteClient* pQuoteClient = CClientManager::instance()->quoteClientCentralized();
                    if (!pQuoteClient || !pQuoteClient->isLogined())
                    {
                        LOGW("[INIT] subscribeDailyKLine: centralized client not ready");
                        return;
                    }
                    if (bSubscribe)
                        pQuoteClient->subscribeDailyKLine(strMarket, strCode);
                    else
                        pQuoteClient->unsubscribeDailyKLine(strMarket, strCode);
                });
            });

        const r_int32 nTotalSteps = 12;  // 5 stock/ettf + 6 futures markets + 1 trade_date_signal
        r_int32 nStep = 0;
        tkd::CInstrumentCenter* pCenter = tkd::CInstrumentCenter::instance();

        // Step 1: 交易日历
        if (m_bCancel) return false;
        reportProgress(++nStep, nTotalSteps, "trade_dates", "trade dates...");
        LOGI("[INIT] {}/{} trade dates requesting...", nStep, nTotalSteps);

        bool bOfflineMode = false;  // 离线模式: 仅用缓存, 不请求服务器
        m_bOfflineMode = false;     // 重置 (上次可能离线, 这次连上了)
        {
            // 如果上次已经是离线模式 (缓存已加载), 跳过 requestTradeDates 的30秒超时
            if (m_bServerRefreshTried)
            {
                LOGI("[INIT] skipping requestTradeDates (server already tried, using cached date)");
                bOfflineMode = true;
                m_bOfflineMode = true;
            }
            else
            {
                std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
                if (!pQuoteClient->requestTradeDates(MARKET_SHANGHAI.str))
                {
                    LOGW("[INIT] requestTradeDates failed, trying cache fallback");
                    bOfflineMode = true;
                    m_bOfflineMode = true;
                }
                else
                {
                    std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
                    r_int64 ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
                    std::set<r_int64> dates = pCenter->getStockTradeDates();
                    pCenter->recordRequestStat("交易日历", static_cast<r_int32>(dates.size()), ms);
                    LOGI("[INIT] trade dates done, entries={} ms={}", dates.size(), ms);
                }
            }
        }

        r_int64 nMaxDate = tkd::CInstrumentCenter::instance()->getMaxStockTradeDate();
        if (nMaxDate == 0)
        {
            if (bOfflineMode)
            {
                // 交易日获取失败, 从缓存目录中找最新日期
                nMaxDate = findLatestCacheDate(MARKET_SHANGHAI.str, "stock_list");
                if (nMaxDate == 0)
                    nMaxDate = findLatestCacheDate(MARKET_SHENZHEN.str, "stock_list");
                if (nMaxDate == 0)
                {
                    reportComplete(false, "no trade date available and no cache found");
                    return false;
                }
                LOGW("[INIT] offline mode: using cached date {}", nMaxDate);
            }
            else
            {
                reportComplete(false, "no trade date available");
                return false;
            }
        }

        // 期货交易日 (独立于股票, 期货有夜盘, 交易日划分不同)
        r_int64 nMaxFutureDate = 0;
        {
            if (!bOfflineMode)
            {
                LOGI("[INIT] requesting future trade dates...");
                if (pQuoteClient->requestTradeDates(MARKET_CFFEX.str))
                    nMaxFutureDate = pCenter->getMaxFutureTradeDate();
            }
            // 若期货交易日请求失败或离线模式, 回退到股票交易日
            if (nMaxFutureDate == 0)
            {
                nMaxFutureDate = nMaxDate;
                // 回退时必须写入 CInstrumentCenter, 否则 getMaxFutureTradeDate() 返回 0
                // 导致期货分时订阅参数无效 + 数据过滤全部丢弃
                pCenter->notifyFutureTradeDateChanged(nMaxDate);
                if (bOfflineMode)
                    LOGW("[INIT] offline mode: future trade date fallback to {}", nMaxFutureDate);
                else
                    LOGW("[INIT] future trade dates not available, falling back to stock date: {}", nMaxFutureDate);
            }
            else
                LOGI("[INIT] future max trade date: {}", nMaxFutureDate);
        }

        // Step 2: 上海股票列表 + 订阅SH全推 (合约加载后立刻订阅, 界面更早看到价格)
        if (m_bCancel) return false;
        reportProgress(++nStep, nTotalSteps, "stock_list_sh", "SH stock list + L1 quotes...");
        LOGI("[INIT] {}/{} SH stock list requesting...", nStep, nTotalSteps);
        {
            std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
            // 先尝试本地缓存, 交易日+版本不变则直接用缓存
            r_int32 nBefore = pCenter->getInstrumentCount();
            bool bFromCache = loadStockListCache(MARKET_SHANGHAI.str, nMaxDate);
            if (!bFromCache && !bOfflineMode && pQuoteClient->isConnected())
            {
                if (!pQuoteClient->requestStockList(MARKET_SHANGHAI.str, nMaxDate))
                {
                    LOGW("[INIT] requestStockList SH failed, trying latest cache");
                    r_int64 nCacheDate = findLatestCacheDate(MARKET_SHANGHAI.str, "stock_list");
                    if (nCacheDate > 0)
                        bFromCache = loadStockListCache(MARKET_SHANGHAI.str, nCacheDate);
                    if (!bFromCache)
                    {
                        reportComplete(false, "requestStockList SH failed and no cache");
                        return false;
                    }
                }
                else
                {
                    saveStockListCache(MARKET_SHANGHAI.str, nMaxDate);
                }
            }
            else if (!bFromCache)
            {
                // 离线模式: 尝试最新缓存
                r_int64 nCacheDate = findLatestCacheDate(MARKET_SHANGHAI.str, "stock_list");
                if (nCacheDate > 0)
                    bFromCache = loadStockListCache(MARKET_SHANGHAI.str, nCacheDate);
                if (!bFromCache)
                    LOGW("[INIT] no SH stock cache, skipping");
            }
            std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
            r_int64 ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
            r_int32 nLoaded = pCenter->getInstrumentCount() - nBefore;
            pCenter->recordRequestStat("沪市合约列表", nLoaded, ms);
            LOGI("[INIT] SH stock list done, instruments={} ms={} source={}", nLoaded, ms, bFromCache ? "cache" : "server");
            tksc::CClientManager::instance()->notifyStatusMessage(
                fmt::format("上交所初始化 交易日{} 合约{}条 用时{}ms", nMaxDate, nLoaded, ms), 0, MSG_CAT_INIT);

            // 合约列表已加载, 立刻订阅 SH L1 全推 (离线模式跳过)
            if (!bOfflineMode && pQuoteClient->isConnected())
            {
                if (!pQuoteClient->subscribeMirrorQuoter(MARKET_SHANGHAI.str))
                    LOGW("[INIT] subscribeMirrorQuoter SH failed, skipping");
                else
                    LOGI("[INIT] SH L1 subscribed");
            }
        }

        // Step 3: 深圳股票列表 + 订阅SZ全推
        if (m_bCancel) return false;
        reportProgress(++nStep, nTotalSteps, "stock_list_sz", "SZ stock list + L1 quotes...");
        LOGI("[INIT] {}/{} SZ stock list requesting...", nStep, nTotalSteps);
        {
            std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
            r_int32 nBefore = pCenter->getInstrumentCount();
            bool bFromCache = loadStockListCache(MARKET_SHENZHEN.str, nMaxDate);
            if (!bFromCache && !bOfflineMode && pQuoteClient->isConnected())
            {
                if (!pQuoteClient->requestStockList(MARKET_SHENZHEN.str, nMaxDate))
                {
                    LOGW("[INIT] requestStockList SZ failed, trying latest cache");
                    r_int64 nCacheDate = findLatestCacheDate(MARKET_SHENZHEN.str, "stock_list");
                    if (nCacheDate > 0)
                        bFromCache = loadStockListCache(MARKET_SHENZHEN.str, nCacheDate);
                    if (!bFromCache)
                    {
                        reportComplete(false, "requestStockList SZ failed and no cache");
                        return false;
                    }
                }
                else
                {
                    saveStockListCache(MARKET_SHENZHEN.str, nMaxDate);
                }
            }
            else if (!bFromCache)
            {
                r_int64 nCacheDate = findLatestCacheDate(MARKET_SHENZHEN.str, "stock_list");
                if (nCacheDate > 0)
                    bFromCache = loadStockListCache(MARKET_SHENZHEN.str, nCacheDate);
                if (!bFromCache)
                    LOGW("[INIT] no SZ stock cache, skipping");
            }
            std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
            r_int64 ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
            r_int32 nLoaded = pCenter->getInstrumentCount() - nBefore;
            pCenter->recordRequestStat("深市合约列表", nLoaded, ms);
            LOGI("[INIT] SZ stock list done, instruments={} ms={} source={}", nLoaded, ms, bFromCache ? "cache" : "server");
            tksc::CClientManager::instance()->notifyStatusMessage(
                fmt::format("深交所初始化 交易日{} 合约{}条 用时{}ms", nMaxDate, nLoaded, ms), 0, MSG_CAT_INIT);

            if (!bOfflineMode && pQuoteClient->isConnected())
            {
                if (!pQuoteClient->subscribeMirrorQuoter(MARKET_SHENZHEN.str))
                    LOGW("[INIT] subscribeMirrorQuoter SZ failed, skipping");
                else
                    LOGI("[INIT] SZ L1 subscribed");
            }
        }

        // Step 4: 上海 ETF 列表 (非致命: 失败则跳过)
        if (m_bCancel) return false;
        reportProgress(++nStep, nTotalSteps, "etf_list_sh", "SH ETF list...");
        LOGI("[INIT] {}/{} SH ETF list requesting...", nStep, nTotalSteps);
        {
            std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
            // 先尝试本地缓存, 交易日+版本不变则直接用缓存
            r_int32 nBefore = pCenter->getETFCount();
            bool bFromCache = loadETFListCache(MARKET_SHANGHAI.str, nMaxDate);
            if (!bFromCache && !bOfflineMode && pQuoteClient->isConnected())
            {
                if (!pQuoteClient->requestETFList(MARKET_SHANGHAI.str, nMaxDate))
                    LOGW("[INIT] requestETFList SH failed, skipping");
                else
                    saveETFListCache(MARKET_SHANGHAI.str, nMaxDate);
            }
            else if (!bFromCache)
            {
                r_int64 nCacheDate = findLatestCacheDate(MARKET_SHANGHAI.str, "etf_list");
                if (nCacheDate > 0)
                    bFromCache = loadETFListCache(MARKET_SHANGHAI.str, nCacheDate);
            }
            std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
            r_int64 ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
            r_int32 nLoaded = pCenter->getETFCount() - nBefore;
            pCenter->recordRequestStat("沪市ETF清单", nLoaded, ms);
            LOGI("[INIT] SH ETF list done, etfs={} ms={} source={}", nLoaded, ms, bFromCache ? "cache" : "server");
            tksc::CClientManager::instance()->notifyStatusMessage(
                fmt::format("上交所初始化 交易日{} ETF详情{}条 用时{}ms", nMaxDate, nLoaded, ms), 0, MSG_CAT_INIT);
        }

        // Step 5: 深圳 ETF 列表 (非致命: 失败则跳过)
        if (m_bCancel) return false;
        reportProgress(++nStep, nTotalSteps, "etf_list_sz", "SZ ETF list...");
        LOGI("[INIT] {}/{} SZ ETF list requesting...", nStep, nTotalSteps);
        {
            std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
            r_int32 nBefore = pCenter->getETFCount();
            bool bFromCache = loadETFListCache(MARKET_SHENZHEN.str, nMaxDate);
            if (!bFromCache && !bOfflineMode && pQuoteClient->isConnected())
            {
                if (!pQuoteClient->requestETFList(MARKET_SHENZHEN.str, nMaxDate))
                    LOGW("[INIT] requestETFList SZ failed, skipping");
                else
                    saveETFListCache(MARKET_SHENZHEN.str, nMaxDate);
            }
            else if (!bFromCache)
            {
                r_int64 nCacheDate = findLatestCacheDate(MARKET_SHENZHEN.str, "etf_list");
                if (nCacheDate > 0)
                    bFromCache = loadETFListCache(MARKET_SHENZHEN.str, nCacheDate);
            }
            std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
            r_int64 ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
            r_int32 nLoaded = pCenter->getETFCount() - nBefore;
            pCenter->recordRequestStat("深市ETF清单", nLoaded, ms);
            LOGI("[INIT] SZ ETF list done, etfs={} ms={} source={}", nLoaded, ms, bFromCache ? "cache" : "server");
            tksc::CClientManager::instance()->notifyStatusMessage(
                fmt::format("深交所初始化 交易日{} ETF详情{}条 用时{}ms", nMaxDate, nLoaded, ms), 0, MSG_CAT_INIT);
        }

        // Step 6-11: 期货合约列表 + 订阅 L1 全推 (中金所/上期所/大商所/郑商所/能源中心/广期所)
        if (m_bCancel) return false;
        {
            static const char* s_futureMarkets[] = { "IF", "SF", "DF", "ZF", "INE", "GF" };
            static const char* s_futureNames[] = { "中金所", "上期所", "大商所", "郑商所", "能源中心", "广期所" };
            const r_int32 nFutureCount = 6;
            for (r_int32 i = 0; i < nFutureCount; ++i)
            {
                if (m_bCancel) return false;
                string strMarket = s_futureMarkets[i];
                reportProgress(++nStep, nTotalSteps,
                               fmt::format("future_list_{}", strMarket),
                               fmt::format("{} ({}) 期货合约列表...", s_futureNames[i], strMarket));

                std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
                r_int32 nBefore = pCenter->getFutureInstrumentCount();
                r_int64 nFutDate = tkd::CInstrumentCenter::instance()->getMaxFutureTradeDate();
                if (nFutDate == 0) nFutDate = nMaxDate;

                // 优先尝试本地缓存
                bool bFromCache = loadFutureListCache(strMarket, nFutDate);
                if (!bFromCache && !bOfflineMode && pQuoteClient->isConnected())
                {
                    if (!pQuoteClient->requestFutureList(strMarket, nFutDate))
                    {
                        LOGW("[INIT] requestFutureList {} failed, trying latest cache", strMarket);
                        r_int64 nCacheDate = findLatestCacheDate(strMarket, "future_list");
                        if (nCacheDate > 0)
                            bFromCache = loadFutureListCache(strMarket, nCacheDate);
                    }
                    else
                    {
                        saveFutureListCache(strMarket, nFutDate);
                    }
                }
                else if (!bFromCache)
                {
                    r_int64 nCacheDate = findLatestCacheDate(strMarket, "future_list");
                    if (nCacheDate > 0)
                        bFromCache = loadFutureListCache(strMarket, nCacheDate);
                }

                std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
                r_int64 ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
                r_int32 nLoaded = pCenter->getFutureInstrumentCount() - nBefore;
                pCenter->recordRequestStat(fmt::format("{}期货合约列表", strMarket), nLoaded, ms);
                LOGI("[INIT] future list {} done, instruments={} ms={} source={}", strMarket, nLoaded, ms, bFromCache ? "cache" : "server");
                tksc::CClientManager::instance()->notifyStatusMessage(
                    fmt::format("期货{}初始化 交易日{} 合约{}条 用时{}ms", strMarket, nFutDate, nLoaded, ms), 0, MSG_CAT_INIT);

                if (!bOfflineMode && pQuoteClient->isConnected())
                {
                    if (!pQuoteClient->subscribeFutureQuoter(strMarket))
                        LOGW("[INIT] subscribeFutureQuoter {} failed, skipping", strMarket);
                    else
                        LOGI("[INIT] future {} L1 subscribed", strMarket);
                }
            }
        }

        // Step 7: 交易日变更信号连接 (合约+ETF+期货自动重请求)
        if (m_bCancel) return false;
        reportProgress(++nStep, nTotalSteps, "trade_date_signal", "trade date signal...");
        LOGI("[INIT] {}/{} trade date signal connecting...", nStep, nTotalSteps);

        // ── 股票交易日变更: 只触发股票相关数据初始化 ──
        m_stockTradeDateConn = tkd::CInstrumentCenter::instance()->connectStockTradeDateChanged(
            [](r_int64 nDate) {
                tksc::CClientManager::instance()->notifyStatusMessage(
                    fmt::format("股票交易日切换到 {}, 正在重新加载股票数据...", nDate), 0, MSG_CAT_INIT);

                tku::CExecutorHub::instance()->submit(tku::POOL_DATA_INIT, [nDate]() {
                    CXtQuoteClient* pQuoteClient = CClientManager::instance()->quoteClientNormal();
                    if (!pQuoteClient || !pQuoteClient->isConnected())
                        return;
                    LOGI("[INIT] stock trade date changed to {}, re-requesting stock list + ETF", nDate);

                    // 清除股票价格数据 (不影响期货)
                    tkd::CQuotePriceCenter::instance()->clearStockPrices();

                    // 重新请求股票列表 + ETF (使用股票交易日)
                    pQuoteClient->requestStockList(MARKET_SHANGHAI.str, nDate);
                    pQuoteClient->requestStockList(MARKET_SHENZHEN.str, nDate);
                    pQuoteClient->requestETFList(MARKET_SHANGHAI.str, nDate);
                    pQuoteClient->requestETFList(MARKET_SHENZHEN.str, nDate);

                    // 保存股票交易日缓存
                    CDataInitializer::instance()->saveStockListCache(MARKET_SHANGHAI.str, nDate);
                    CDataInitializer::instance()->saveStockListCache(MARKET_SHENZHEN.str, nDate);
                    CDataInitializer::instance()->saveETFListCache(MARKET_SHANGHAI.str, nDate);
                    CDataInitializer::instance()->saveETFListCache(MARKET_SHENZHEN.str, nDate);

                    tksc::CClientManager::instance()->notifyStatusMessage(
                        fmt::format("股票交易日 {} 数据加载完成", nDate), 0, MSG_CAT_INIT);
                });
            });

        // ── 期货交易日变更: 只触发期货相关数据初始化 ──
        m_futureTradeDateConn = tkd::CInstrumentCenter::instance()->connectFutureTradeDateChanged(
            [](r_int64 nDate) {
                tksc::CClientManager::instance()->notifyStatusMessage(
                    fmt::format("期货交易日切换到 {}, 正在重新加载期货数据...", nDate), 0, MSG_CAT_INIT);

                tku::CExecutorHub::instance()->submit(tku::POOL_DATA_INIT, [nDate]() {
                    CXtQuoteClient* pQuoteClient = CClientManager::instance()->quoteClientNormal();
                    if (!pQuoteClient || !pQuoteClient->isConnected())
                        return;
                    LOGI("[INIT] future trade date changed to {}, re-requesting futures", nDate);

                    // 重新请求期货合约列表 (使用期货交易日) + 保存缓存
                    static const char* s_futureMarkets[] = { "IF", "SF", "DF", "ZF", "INE", "GF" };
                    for (const char* pMkt : s_futureMarkets)
                    {
                        if (pQuoteClient->requestFutureList(string(pMkt), nDate))
                            CDataInitializer::instance()->saveFutureListCache(string(pMkt), nDate);
                    }

                    tksc::CClientManager::instance()->notifyStatusMessage(
                        fmt::format("期货交易日 {} 数据加载完成", nDate), 0, MSG_CAT_INIT);
                });
            });

        // ── 全局交易日变更: 重新订阅分时K线 (取所有市场最大交易日) ──
        m_globalTradeDateConn = tkd::CInstrumentCenter::instance()->connectGlobalTradeDateChanged(
            [](r_int64 nDate) {
                LOGI("[INIT] global trade date changed to {}, resubscribing time share", nDate);
                tku::CExecutorHub::instance()->submit(tku::POOL_DATA_INIT, []() {
                    CXtQuoteClient* pCentralized = CClientManager::instance()->quoteClientCentralized();
                    if (pCentralized && pCentralized->isConnected())
                        pCentralized->resubscribeTimeShare();
                });
            });

        LOGI("[INIT] All steps completed");
        return true;
    }

    void CDataInitializer::doInitializeByMarkets()
    {
        CXtQuoteClient* pQuoteClient = CClientManager::instance()->quoteClientNormal();
        if (!pQuoteClient || !pQuoteClient->isConnected())
        {
            LOGE("[INIT] doInitializeByMarkets: quote client not connected, aborting");
            reportComplete(false, "quote client not connected");
            return;
        }

        LOGI("[INIT] doInitializeByMarkets() started, quote client connected");

        // 交易日历 (合约列表请求需要最大交易日)
        if (!pQuoteClient->requestTradeDates(MARKET_SHANGHAI.str))
            LOGW("[INIT] doInitializeByMarkets: requestTradeDates failed");

        r_int64 nMaxDate = tkd::CInstrumentCenter::instance()->getMaxStockTradeDate();
        if (nMaxDate == 0)
        {
            LOGE("[INIT] doInitializeByMarkets: no trade date available");
            reportComplete(false, "no trade date available");
            return;
        }

        // 读取市场选择
        std::vector<tksc::MarketSelectionItem> vMarkets =
            tksc::CUserSettings::instance()->getMarketSelection();

        // 统计需要初始化的市场数量 (已勾选且未初始化)
        r_int32 nTotalSteps = 0;
        for (std::size_t i = 0; i < vMarkets.size(); ++i)
        {
            if (vMarkets[i].bSelected && !vMarkets[i].bInitialized)
                ++nTotalSteps;
        }

        if (nTotalSteps == 0)
        {
            LOGI("[INIT] doInitializeByMarkets: no selected uninitialized markets");
            reportComplete(true, "");
            return;
        }

        r_int32 nStep = 0;
        for (std::size_t i = 0; i < vMarkets.size(); ++i)
        {
            tksc::MarketSelectionItem& item = vMarkets[i];
            if (!item.bSelected || item.bInitialized)
                continue;

            ++nStep;
            string strStage = "market_" + item.strMarket;
            reportProgress(static_cast<r_int32>(nStep), static_cast<r_int32>(nTotalSteps),
                           strStage, item.strDisplayName + " initializing...");
            LOGI("[INIT] {}/{} market {} ({}) initializing...",
                 nStep, nTotalSteps, item.strMarket, item.strDisplayName);

            if (item.bIsFuture)
            {
                // 期货市场: requestFutureList + subscribeFutureQuoter
                if (!pQuoteClient->requestFutureList(item.strMarket, nMaxDate))
                    LOGW("[INIT] requestFutureList {} failed, skipping", item.strMarket);
                else
                    LOGI("[INIT] future list {} done", item.strMarket);

                if (!pQuoteClient->subscribeFutureQuoter(item.strMarket))
                    LOGW("[INIT] subscribeFutureQuoter {} failed, skipping", item.strMarket);
                else
                    LOGI("[INIT] future {} L1 subscribed", item.strMarket);
            }
            else
            {
                // 股票市场: requestStockList + subscribeMirrorQuoter + requestETFList (SH/SZ)
                if (!pQuoteClient->requestStockList(item.strMarket, nMaxDate))
                    LOGW("[INIT] requestStockList {} failed, skipping", item.strMarket);
                else
                    LOGI("[INIT] stock list {} done", item.strMarket);

                if (!pQuoteClient->subscribeMirrorQuoter(item.strMarket))
                    LOGW("[INIT] subscribeMirrorQuoter {} failed, skipping", item.strMarket);
                else
                    LOGI("[INIT] stock {} L1 subscribed", item.strMarket);

                // ETF 列表仅对 SH/SZ
                if (isStockMarket(item.strMarket))
                {
                    if (!pQuoteClient->requestETFList(item.strMarket, nMaxDate))
                        LOGW("[INIT] requestETFList {} failed, skipping", item.strMarket);
                    else
                        LOGI("[INIT] ETF list {} done", item.strMarket);
                }
            }

            markMarketInitialized(item.strMarket);
            LOGI("[INIT] {}/{} market {} initialized", nStep, nTotalSteps, item.strMarket);
        }

        LOGI("[INIT] doInitializeByMarkets() completed");
        reportComplete(true, "");
    }

    void CDataInitializer::initializeMarkets(const std::vector<string>& markets)
    {
        CXtQuoteClient* pQuoteClient = CClientManager::instance()->quoteClientNormal();
        if (!pQuoteClient || !pQuoteClient->isConnected())
        {
            LOGE("[INIT] initializeMarkets: quote client not connected");
            reportComplete(false, "quote client not connected");
            return;
        }

        r_int64 nMaxDate = tkd::CInstrumentCenter::instance()->getMaxStockTradeDate();
        if (nMaxDate == 0)
        {
            LOGE("[INIT] initializeMarkets: no trade date available");
            reportComplete(false, "no trade date available");
            return;
        }

        r_int32 nTotalSteps = static_cast<r_int32>(markets.size());
        if (nTotalSteps == 0)
        {
            LOGI("[INIT] initializeMarkets: empty market list");
            reportComplete(true, "");
            return;
        }

        r_int32 nStep = 0;
        for (std::size_t i = 0; i < markets.size(); ++i)
        {
            const string& strMarket = markets[i];
            ++nStep;
            string strStage = "market_" + strMarket;
            reportProgress(static_cast<r_int32>(nStep), static_cast<r_int32>(nTotalSteps),
                           strStage, strMarket + " initializing...");
            LOGI("[INIT] {}/{} market {} initializing...", nStep, nTotalSteps, strMarket);

            if (isFutureMarket(strMarket))
            {
                // 期货市场: 先尝试缓存, 失败走网络 + subscribeFutureQuoter
                r_int64 nFutDate = tkd::CInstrumentCenter::instance()->getMaxFutureTradeDate();
                if (nFutDate == 0) nFutDate = nMaxDate;
                bool bFromCache = loadFutureListCache(strMarket, nFutDate);
                if (!bFromCache)
                {
                    if (!pQuoteClient->requestFutureList(strMarket, nFutDate))
                        LOGW("[INIT] requestFutureList {} failed, skipping", strMarket);
                    else
                        saveFutureListCache(strMarket, nFutDate);
                }
                LOGI("[INIT] future list {} done, source={}", strMarket, bFromCache ? "cache" : "server");

                if (!pQuoteClient->subscribeFutureQuoter(strMarket))
                    LOGW("[INIT] subscribeFutureQuoter {} failed, skipping", strMarket);
                else
                    LOGI("[INIT] future {} L1 subscribed", strMarket);
            }
            else
            {
                // 股票市场: requestStockList + subscribeMirrorQuoter + requestETFList (SH/SZ)
                if (!pQuoteClient->requestStockList(strMarket, nMaxDate))
                    LOGW("[INIT] requestStockList {} failed, skipping", strMarket);
                else
                    LOGI("[INIT] stock list {} done", strMarket);

                if (!pQuoteClient->subscribeMirrorQuoter(strMarket))
                    LOGW("[INIT] subscribeMirrorQuoter {} failed, skipping", strMarket);
                else
                    LOGI("[INIT] stock {} L1 subscribed", strMarket);

                // ETF 列表仅对 SH/SZ
                if (isStockMarket(strMarket))
                {
                    if (!pQuoteClient->requestETFList(strMarket, nMaxDate))
                        LOGW("[INIT] requestETFList {} failed, skipping", strMarket);
                    else
                        LOGI("[INIT] ETF list {} done", strMarket);
                }
            }

            markMarketInitialized(strMarket);
            LOGI("[INIT] {}/{} market {} initialized", nStep, nTotalSteps, strMarket);
        }

        LOGI("[INIT] initializeMarkets() completed");
        reportComplete(true, "");
    }

    void CDataInitializer::markMarketInitialized(const string& strMarket)
    {
        std::vector<tksc::MarketSelectionItem> vMarkets =
            tksc::CUserSettings::instance()->getMarketSelection();

        bool bFound = false;
        for (std::size_t i = 0; i < vMarkets.size(); ++i)
        {
            if (vMarkets[i].strMarket == strMarket)
            {
                vMarkets[i].bInitialized = true;
                bFound = true;
                break;
            }
        }

        if (!bFound)
        {
            LOGW("[INIT] markMarketInitialized: market {} not found in selection", strMarket);
            return;
        }

        tksc::CUserSettings::instance()->setMarketSelection(vMarkets);
        tksc::CUserSettings::instance()->save();
        LOGI("[INIT] markMarketInitialized: {} marked as initialized", strMarket);
    }

    void CDataInitializer::reportProgress(r_int32 nStep, r_int32 nTotalSteps,
                                           const string& strStage, const string& strMessage)
    {
        if (m_onProgress)
        {
            DataInitProgress progress;
            progress.nStep       = nStep;
            progress.nTotalSteps = nTotalSteps;
            progress.strStage    = strStage;
            progress.strMessage  = strMessage;
            m_onProgress(progress);
        }
    }

    void CDataInitializer::reportComplete(bool bSuccess, const string& strError)
    {
        if (m_onComplete)
            m_onComplete(bSuccess, strError);
    }

    // ── 合约列表本地缓存 ──────────────────────────────────────────

    string CDataInitializer::cacheFilePath(const string& strMarket, r_int64 nDate, const string& strType) const
    {
        namespace fs = std::filesystem;
        fs::path dir = tkc::userdataDir().toStdString() + "/cache/" + strMarket;
        fs::create_directories(dir);
        return (dir / fmt::format("{}_{}.bin", strType, nDate)).string();
    }

    void CDataInitializer::cleanOldCacheFiles(const string& strMarket, r_int64 nDate) const
    {
        namespace fs = std::filesystem;
        fs::path dir = tkc::userdataDir().toStdString() + "/cache/" + strMarket;
        if (!fs::exists(dir))
            return;
        std::string strDateTag = fmt::format("_{}.bin", nDate);
        std::error_code ec;
        for (const fs::directory_entry& entry : fs::directory_iterator(dir, ec))
        {
            if (ec)
                break;
            if (!entry.is_regular_file())
                continue;
            std::string strName = entry.path().filename().string();
            // 只清理 .bin 文件, 且文件名不含当前日期
            if (strName.size() > 4 &&
                strName.compare(strName.size() - 4, 4, ".bin") == 0 &&
                strName.find(strDateTag) == std::string::npos)
            {
                fs::remove(entry.path(), ec);
            }
        }
    }

    r_int64 CDataInitializer::findLatestCacheDate(const string& strMarket, const string& strTypePrefix) const
    {
        namespace fs = std::filesystem;
        fs::path dir = tkc::userdataDir().toStdString() + "/cache/" + strMarket;
        if (!fs::exists(dir))
            return 0;
        r_int64 nMaxDate = 0;
        std::error_code ec;
        std::string strPrefix = strTypePrefix + "_";
        for (const fs::directory_entry& entry : fs::directory_iterator(dir, ec))
        {
            if (ec)
                break;
            if (!entry.is_regular_file())
                continue;
            std::string strName = entry.path().filename().string();
            // 匹配 {prefix}_{date}.bin
            if (strName.size() > strPrefix.size() + 4 &&
                strName.compare(0, strPrefix.size(), strPrefix) == 0 &&
                strName.compare(strName.size() - 4, 4, ".bin") == 0)
            {
                std::string strDate = strName.substr(strPrefix.size(), strName.size() - strPrefix.size() - 4);
                try
                {
                    r_int64 nDate = std::stoll(strDate);
                    if (nDate > nMaxDate)
                        nMaxDate = nDate;
                }
                catch (...) {}
            }
        }
        return nMaxDate;
    }

    bool CDataInitializer::saveStockListCache(const string& strMarket, r_int64 nDate)
    {
        string strPath = cacheFilePath(strMarket, nDate, "stock_list");
        tkd::CInstrumentCenter* pCenter = tkd::CInstrumentCenter::instance();
        boost::shared_ptr<const unordered_map<r_uint64, tks::CStockInstrumentDetailPtr> > pInstruments = pCenter->getInstruments();
        if (!pInstruments || pInstruments->empty())
            return false;

        // 筛选当前市场的合约
        std::vector<tks::CStockInstrumentDetailPtr> vMarketInsts;
        for (const std::pair<const r_uint64, tks::CStockInstrumentDetailPtr>& pair : *pInstruments)
        {
            if (pair.second && pair.second->m_stock.m_strExchangeID == strMarket)
                vMarketInsts.push_back(pair.second);
        }

        // 构建二进制数据
        tku::ByteBuffer buf;

        // File Header
        buf.writeRaw("TKSB", 4);
        buf.writeUInt16(STOCK_LIST_CACHE_VERSION);
        buf.writeUInt32(tks::TKS_CStockInstrumentDetail);
        buf.writeInt64(nDate);
        buf.writeUInt32(static_cast<r_uint32>(vMarketInsts.size()));

        // Schema Header
        tks::CStockInstrumentDetail::writeSchemaHeader(buf);

        // Records
        for (const tks::CStockInstrumentDetailPtr& ptr : vMarketInsts)
            ptr->serialize(buf);

        // 写入文件
        std::ofstream ofs(strPath, std::ios::binary);
        if (!ofs.is_open())
        {
            LOGE("[INIT] saveStockListCache[{}]: cannot open {}", strMarket, strPath);
            return false;
        }
        ofs.write(buf.data(), static_cast<std::streamsize>(buf.size()));
        ofs.close();
        return true;
    }

    bool CDataInitializer::loadStockListCache(const string& strMarket, r_int64 nDate)
    {
        // 清理旧日期缓存, 只保留当前交易日
        cleanOldCacheFiles(strMarket, nDate);

        string strPath = cacheFilePath(strMarket, nDate, "stock_list");

        // 读取整个文件到内存
        std::ifstream ifs(strPath, std::ios::binary);
        if (!ifs.is_open())
            return false;
        std::string strFileData((std::istreambuf_iterator<char>(ifs)),
                              std::istreambuf_iterator<char>());
        ifs.close();

        tku::ByteBuffer buf(strFileData.data(), strFileData.size());

        // File Header
        char szMagic[4] = {0};
        buf.readRaw(szMagic, 4);
        if (memcmp(szMagic, "TKSB", 4) != 0)
        {
            LOGW("[INIT] loadStockListCache[{}]: bad magic in {}", strMarket, strPath);
            return false;
        }
        r_uint16 nVersion = buf.readUInt16();
        if (nVersion != STOCK_LIST_CACHE_VERSION)
        {
            LOGW("[INIT] loadStockListCache[{}]: version mismatch (file={} expected={})", strMarket, nVersion, STOCK_LIST_CACHE_VERSION);
            return false;
        }
        /* r_uint32 classID = */ buf.readUInt32();
        r_int64 nFileDate = buf.readInt64();
        r_uint32 nCount = buf.readUInt32();
        if (nFileDate != nDate || nCount == 0)
        {
            LOGW("[INIT] loadStockListCache[{}]: date mismatch or empty (file={} expected={})", strMarket, nFileDate, nDate);
            return false;
        }

        // Schema Header
        tku::SchemaContext ctx = tks::CStockInstrumentDetail::readSchemaHeader(buf);

        // Records
        unordered_map<r_uint64, tks::CStockInstrumentDetailPtr> instruments;
        for (r_uint32 i = 0; i < nCount && buf.good(); ++i)
        {
            tks::CStockInstrumentDetailPtr ptr = boost::make_shared<tks::CStockInstrumentDetail>();
            ctx.m_nCurLevel = 0;  // 每条记录重置层级计数器
            ptr->deserialize(buf, ctx);
            if (!buf.good()) break;
            r_uint64 uKey = tkq::stockHash(ptr->m_stock.m_strExchangeID, ptr->m_stock.m_strInstrumentID);
            instruments[uKey] = ptr;
        }

        if (instruments.empty())
        {
            LOGW("[INIT] loadStockListCache[{}]: no instruments loaded from {}", strMarket, strPath);
            return false;
        }

        // 按市场独立存储, 无需手动合并 (setInstruments 内部按市场分桶)
        tkd::CInstrumentCenter::instance()->setInstruments(instruments);
        return true;
    }

    // ── ETF 清单本地缓存 ──────────────────────────────────────────

    bool CDataInitializer::saveETFListCache(const string& strMarket, r_int64 nDate)
    {
        string strPath = cacheFilePath(strMarket, nDate, "etf_list");
        tkd::CInstrumentCenter* pCenter = tkd::CInstrumentCenter::instance();

        // 获取全部 ETF, 筛选当前市场
        boost::shared_ptr<const unordered_map<r_uint64, tks::CETFDetailPtr> > pETFs = pCenter->getETFDetails();
        if (!pETFs || pETFs->empty())
            return false;

        std::vector<tks::CETFDetailPtr> vMarketETFs;
        for (const std::pair<const r_uint64, tks::CETFDetailPtr>& pair : *pETFs)
        {
            if (pair.second && pair.second->m_etfExchID == strMarket)
                vMarketETFs.push_back(pair.second);
        }

        if (vMarketETFs.empty())
            return false;

        // 获取成分股快照
        boost::shared_ptr<const unordered_map<r_uint64, vector<tkd::CInstrumentCenter::SETFComponentStock> > > pAllComps =
            pCenter->getAllETFComponents();

        // 构建二进制数据
        tku::ByteBuffer buf;

        // File Header
        buf.writeRaw("TKSB", 4);
        buf.writeUInt16(ETF_LIST_CACHE_VERSION);
        buf.writeUInt32(tks::TKS_CETFDetail);
        buf.writeInt64(nDate);
        buf.writeUInt32(static_cast<r_uint32>(vMarketETFs.size()));

        // Schema Header
        tks::CETFDetail::writeSchemaHeader(buf);

        // ETF Records
        for (const tks::CETFDetailPtr& ptr : vMarketETFs)
            ptr->serialize(buf);

        // Component Section
        r_uint32 nCompGroups = 0;
        tku::ByteBuffer compBuf;  // 先写成分股到临时 buffer, 再统计组数
        for (const tks::CETFDetailPtr& ptr : vMarketETFs)
        {
            r_uint64 uKey = tks::CETFDetail::genHashKey(ptr->m_etfExchID, ptr->m_etfCode);
            if (!pAllComps)
                continue;
            unordered_map<r_uint64, vector<tkd::CInstrumentCenter::SETFComponentStock> >::const_iterator it =
                pAllComps->find(uKey);
            if (it == pAllComps->end() || it->second.empty())
                continue;
            compBuf.writeUInt64(uKey);
            compBuf.writeUInt32(static_cast<r_uint32>(it->second.size()));
            for (const tkd::CInstrumentCenter::SETFComponentStock& cs : it->second)
            {
                compBuf.writeString(cs.strCode);
                compBuf.writeString(cs.strName);
                compBuf.writeString(cs.strMarket);
                compBuf.writeInt32(cs.nVolume);
                compBuf.writeInt32(cs.nCashSubFlag);
            }
            ++nCompGroups;
        }
        buf.writeUInt32(nCompGroups);
        if (nCompGroups > 0)
            buf.writeRaw(compBuf.data(), compBuf.size());

        // 写入文件
        std::ofstream ofs(strPath, std::ios::binary);
        if (!ofs.is_open())
        {
            LOGE("[INIT] saveETFListCache[{}]: cannot open {}", strMarket, strPath);
            return false;
        }
        ofs.write(buf.data(), static_cast<std::streamsize>(buf.size()));
        ofs.close();
        return true;
    }

    bool CDataInitializer::loadETFListCache(const string& strMarket, r_int64 nDate)
    {
        // 清理旧日期缓存
        cleanOldCacheFiles(strMarket, nDate);

        string strPath = cacheFilePath(strMarket, nDate, "etf_list");

        std::ifstream ifs(strPath, std::ios::binary);
        if (!ifs.is_open())
            return false;
        std::string strFileData((std::istreambuf_iterator<char>(ifs)),
                              std::istreambuf_iterator<char>());
        ifs.close();

        tku::ByteBuffer buf(strFileData.data(), strFileData.size());

        // File Header
        char szMagic[4] = {0};
        buf.readRaw(szMagic, 4);
        if (memcmp(szMagic, "TKSB", 4) != 0)
        {
            LOGW("[INIT] loadETFListCache[{}]: bad magic in {}", strMarket, strPath);
            return false;
        }
        r_uint16 nVersion = buf.readUInt16();
        if (nVersion != ETF_LIST_CACHE_VERSION)
        {
            LOGW("[INIT] loadETFListCache[{}]: version mismatch (file={} expected={})", strMarket, nVersion, ETF_LIST_CACHE_VERSION);
            return false;
        }
        /* r_uint32 classID = */ buf.readUInt32();
        r_int64 nFileDate = buf.readInt64();
        r_uint32 nCount = buf.readUInt32();
        if (nFileDate != nDate || nCount == 0)
        {
            LOGW("[INIT] loadETFListCache[{}]: date mismatch or empty (file={} expected={})", strMarket, nFileDate, nDate);
            return false;
        }

        // Schema Header
        tku::SchemaContext ctx = tks::CETFDetail::readSchemaHeader(buf);

        // ETF Records
        unordered_map<r_uint64, tks::CETFDetailPtr> etfList;
        for (r_uint32 i = 0; i < nCount && buf.good(); ++i)
        {
            tks::CETFDetailPtr ptr = boost::make_shared<tks::CETFDetail>();
            ctx.m_nCurLevel = 0;
            ptr->deserialize(buf, ctx);
            if (!buf.good()) break;
            r_uint64 uKey = tks::CETFDetail::genHashKey(ptr->m_etfExchID, ptr->m_etfCode);
            etfList[uKey] = ptr;
        }

        if (etfList.empty())
        {
            LOGW("[INIT] loadETFListCache[{}]: no ETFs loaded from {}", strMarket, strPath);
            return false;
        }

        // Component Section
        unordered_map<r_uint64, vector<tkd::CInstrumentCenter::SETFComponentStock> > allComponents;
        if (buf.good())
        {
            r_uint32 nCompGroups = buf.readUInt32();
            for (r_uint32 g = 0; g < nCompGroups && buf.good(); ++g)
            {
                r_uint64 uKey = buf.readUInt64();
                r_uint32 nComp = buf.readUInt32();
                vector<tkd::CInstrumentCenter::SETFComponentStock> components;
                components.reserve(nComp);
                for (r_uint32 c = 0; c < nComp && buf.good(); ++c)
                {
                    tkd::CInstrumentCenter::SETFComponentStock cs;
                    cs.strCode       = buf.readString();
                    cs.strName       = buf.readString();
                    cs.strMarket     = buf.readString();
                    cs.nVolume       = buf.readInt32();
                    cs.nCashSubFlag  = buf.readInt32();
                    components.push_back(std::move(cs));
                }
                allComponents[uKey] = std::move(components);
            }
        }

        // 写入 CInstrumentCenter
        tkd::CInstrumentCenter* pCenter = tkd::CInstrumentCenter::instance();
        pCenter->setETFList(strMarket, etfList);
        pCenter->setETFComponentsBatch(allComponents);
        pCenter->notifyETFDataChanged();
        return true;
    }

    // ── 期货合约列表本地缓存 ──

    bool CDataInitializer::saveFutureListCache(const string& strMarket, r_int64 nDate)
    {
        string strPath = cacheFilePath(strMarket, nDate, "future_list");
        tkd::CInstrumentCenter* pCenter = tkd::CInstrumentCenter::instance();
        boost::shared_ptr<const unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> > pFutures = pCenter->getFutureInstruments();
        if (!pFutures || pFutures->empty())
            return false;

        // 筛选当前市场的合约
        std::vector<tks::CFutureInstrumentDetailPtr> vMarketInsts;
        for (const std::pair<const r_uint64, tks::CFutureInstrumentDetailPtr>& pair : *pFutures)
        {
            if (pair.second && pair.second->m_stock.m_strExchangeID == strMarket)
                vMarketInsts.push_back(pair.second);
        }
        if (vMarketInsts.empty())
            return false;

        tku::ByteBuffer buf;
        // File Header
        buf.writeRaw("TKSB", 4);
        buf.writeUInt16(FUTURE_LIST_CACHE_VERSION);
        buf.writeUInt32(tks::TKS_CFutureInstrumentDetail);
        buf.writeInt64(nDate);
        buf.writeUInt32(static_cast<r_uint32>(vMarketInsts.size()));

        // Schema Header
        tks::CFutureInstrumentDetail::writeSchemaHeader(buf);

        // Records
        for (const tks::CFutureInstrumentDetailPtr& ptr : vMarketInsts)
            ptr->serialize(buf);

        // 写入文件
        std::ofstream ofs(strPath, std::ios::binary);
        if (!ofs.is_open())
        {
            LOGE("[INIT] saveFutureListCache[{}]: cannot open {}", strMarket, strPath);
            return false;
        }
        ofs.write(buf.data(), static_cast<std::streamsize>(buf.size()));
        ofs.close();
        return true;
    }

    bool CDataInitializer::loadFutureListCache(const string& strMarket, r_int64 nDate)
    {
        cleanOldCacheFiles(strMarket, nDate);

        string strPath = cacheFilePath(strMarket, nDate, "future_list");

        std::ifstream ifs(strPath, std::ios::binary);
        if (!ifs.is_open())
            return false;
        std::string strFileData((std::istreambuf_iterator<char>(ifs)),
                              std::istreambuf_iterator<char>());
        ifs.close();

        tku::ByteBuffer buf(strFileData.data(), strFileData.size());

        // File Header
        char szMagic[4] = {0};
        buf.readRaw(szMagic, 4);
        if (memcmp(szMagic, "TKSB", 4) != 0)
        {
            LOGW("[INIT] loadFutureListCache[{}]: bad magic in {}", strMarket, strPath);
            return false;
        }
        r_uint16 nVersion = buf.readUInt16();
        if (nVersion != FUTURE_LIST_CACHE_VERSION)
        {
            LOGW("[INIT] loadFutureListCache[{}]: version mismatch (file={} expected={})", strMarket, nVersion, FUTURE_LIST_CACHE_VERSION);
            return false;
        }
        /* r_uint32 classID = */ buf.readUInt32();
        r_int64 nFileDate = buf.readInt64();
        r_uint32 nCount = buf.readUInt32();
        if (nFileDate != nDate || nCount == 0)
        {
            LOGW("[INIT] loadFutureListCache[{}]: date mismatch or empty (file={} expected={})", strMarket, nFileDate, nDate);
            return false;
        }

        // Schema Header
        tku::SchemaContext ctx = tks::CFutureInstrumentDetail::readSchemaHeader(buf);

        // Records
        unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> instruments;
        for (r_uint32 i = 0; i < nCount && buf.good(); ++i)
        {
            tks::CFutureInstrumentDetailPtr ptr = boost::make_shared<tks::CFutureInstrumentDetail>();
            ctx.m_nCurLevel = 0;
            ptr->deserialize(buf, ctx);
            if (!buf.good()) break;
            r_uint64 uKey = tkq::stockHash(ptr->m_stock.m_strExchangeID, ptr->m_stock.m_strInstrumentID);
            instruments[uKey] = ptr;
        }

        if (instruments.empty())
        {
            LOGW("[INIT] loadFutureListCache[{}]: no instruments loaded from {}", strMarket, strPath);
            return false;
        }

        // 写入 CInstrumentCenter (setFutureInstruments 内部按市场合并)
        tkd::CInstrumentCenter::instance()->setFutureInstruments(instruments);
        return true;
    }
}
