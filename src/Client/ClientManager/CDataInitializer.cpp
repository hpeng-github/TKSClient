#include "CDataInitializer.h"
#include "CClientManager.h"
#include <Client/XtQuoteClient/CXtQuoteClient.h>
#include <DataCenter/CInstrumentCenter.h>
#include <quoter/QuoteMeta.h>
#include <quoter/QuoteFunc.h>
#include <utils/Template/CAutoSingletonT.hpp>
#include <utils/Concurrency/CExecutorHub.h>
#include <utils/Concurrency/CThreadPool.h>
#include <utils/Log/CLogCenter.h>
#include <Env/CPathProvider.h>
#include <Env/CUserSettings.h>
#include <chrono>
#include <fstream>
#include <filesystem>
#include <thread>

IMPL_AUTOSINGLETONT(tksc::CDataInitializer);

namespace tksc
{
    /// 合约列表缓存版本 (格式变更时递增, 旧缓存自动失效)
    static constexpr r_uint16 STOCK_LIST_CACHE_VERSION = 3;
    /// ETF 清单缓存版本
    static constexpr r_uint16 ETF_LIST_CACHE_VERSION = 1;

    /************************************************************************/
    /* class CDataInitializer                                              */
    /************************************************************************/
    CDataInitializer::CDataInitializer()
        : m_eState(DS_IDLE)
        , m_bCancel(false)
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
        // 状态机：DONE 不重复，RUNNING 不重入
        if (m_eState == DS_DONE || m_eState == DS_RUNNING)
            return;

        m_bCancel = false;
        m_eState = DS_RUNNING;

        // 提交到 POOL_DATA_INIT 线程池，不阻塞主线程
        tku::CExecutorHub::instance()->submit(tku::POOL_DATA_INIT, [this]() {
            bool bSuccess = doInitialize();
            m_eState = bSuccess ? DS_DONE : DS_FAILED;
            reportComplete(bSuccess, bSuccess ? "" : "data initialization failed");
        });
    }

    bool CDataInitializer::run()
    {
        if (m_eState == DS_DONE || m_eState == DS_RUNNING)
            return false;

        m_bCancel = false;
        m_eState = DS_RUNNING;
        bool bSuccess = doInitialize();
        m_eState = bSuccess ? DS_DONE : DS_FAILED;
        reportComplete(bSuccess, bSuccess ? "" : "data initialization failed");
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
            [](r_uint64 uKey, r_int64 nStartDate, r_int64 nEndDate) {
                std::thread([uKey, nStartDate, nEndDate]() {
                    CXtQuoteClient* pProxy = CClientManager::instance()->quoteClientCentralized();
                    if (!pProxy || !pProxy->isLogined())
                    {
                        LOGW("[INIT] requestDailyKLine skipped (proxy={} logined={})",
                             (bool)pProxy, pProxy ? pProxy->isLogined() : false);
                        return;
                    }
                    tks::CStockInstrumentDetailPtr ptrIns = tkd::CInstrumentCenter::instance()->getInstrument(uKey);
                    if (!ptrIns)
                        return;
                    const string& strMarket = ptrIns->m_stock.m_strExchangeID;
                    const string& strCode   = ptrIns->m_stock.m_strInstrumentID;
                    pProxy->requestDailyKLine(strMarket, strCode, nStartDate, nEndDate);
                }).detach();
            });

        // 尽早连接分时订阅信号: UI 选股可能在数据初始化期间就发生
        // 先断开旧连接, 防止 doInitialize() 被重复调用时信号连两遍
        m_timeShareSubConn.disconnect();
        m_timeShareSubConn = tkd::CInstrumentCenter::instance()->connectSubscribeTimeShare(
            [](r_uint64 uKey, bool bSubscribe) {
                std::thread([uKey, bSubscribe]() {
                    CXtQuoteClient* pQuoteClient = CClientManager::instance()->quoteClientCentralized();
                    if (!pQuoteClient || !pQuoteClient->isLogined())
                    {
                        LOGW("[INIT] subscribeTimeShare: centralized client not ready (client={} logined={})",
                             (bool)pQuoteClient, pQuoteClient ? pQuoteClient->isLogined() : false);
                        return;
                    }
                    tks::CStockInstrumentDetailPtr ptrIns = tkd::CInstrumentCenter::instance()->getInstrument(uKey);
                    if (!ptrIns)
                    {
                        LOGW("[INIT] subscribeTimeShare: instrument not found uKey={}", uKey);
                        return;
                    }
                    const string& strMarket = ptrIns->m_stock.m_strExchangeID;
                    const string& strCode   = ptrIns->m_stock.m_strInstrumentID;
                    if (bSubscribe)
                        pQuoteClient->subscribeTimeShareKLine(strMarket, strCode);
                    else
                        pQuoteClient->unsubscribeTimeShareKLine(strMarket, strCode);
                }).detach();
            });

        const r_int32 nTotalSteps = 5;
        r_int32 nStep = 0;
        tkd::CInstrumentCenter* pCenter = tkd::CInstrumentCenter::instance();

        // Step 1: 交易日历
        if (m_bCancel) return false;
        reportProgress(++nStep, nTotalSteps, "trade_dates", "trade dates...");
        LOGI("[INIT] {}/{} trade dates requesting...", nStep, nTotalSteps);
        {
            std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
            if (!pQuoteClient->requestTradeDates(MARKET_SHANGHAI.str))
            {
                reportComplete(false, "requestTradeDates failed");
                return false;
            }
            std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
            r_int64 ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
            std::set<r_int64> dates = pCenter->getTradeDates();
            pCenter->recordRequestStat("交易日历", static_cast<r_int32>(dates.size()), ms);
            LOGI("[INIT] trade dates done, entries={} ms={}", dates.size(), ms);
        }

        r_int64 nMaxDate = tkd::CInstrumentCenter::instance()->getMaxTradeDate();
        if (nMaxDate == 0)
        {
            reportComplete(false, "no trade date available");
            return false;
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
            if (!bFromCache)
            {
                if (!pQuoteClient->requestStockList(MARKET_SHANGHAI.str, nMaxDate))
                {
                    reportComplete(false, "requestStockList SH failed");
                    return false;
                }
                saveStockListCache(MARKET_SHANGHAI.str, nMaxDate);
            }
            std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
            r_int64 ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
            r_int32 nLoaded = pCenter->getInstrumentCount() - nBefore;
            pCenter->recordRequestStat("沪市合约列表", nLoaded, ms);
            LOGI("[INIT] SH stock list done, instruments={} ms={} source={}", nLoaded, ms, bFromCache ? "cache" : "server");

            // 合约列表已加载, 立刻订阅 SH L1 全推
            if (!pQuoteClient->subscribeMirrorQuoter(MARKET_SHANGHAI.str))
                LOGW("[INIT] subscribeMirrorQuoter SH failed, skipping");
            else
                LOGI("[INIT] SH L1 subscribed");
        }

        // Step 3: 深圳股票列表 + 订阅SZ全推
        if (m_bCancel) return false;
        reportProgress(++nStep, nTotalSteps, "stock_list_sz", "SZ stock list + L1 quotes...");
        LOGI("[INIT] {}/{} SZ stock list requesting...", nStep, nTotalSteps);
        {
            std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
            r_int32 nBefore = pCenter->getInstrumentCount();
            bool bFromCache = loadStockListCache(MARKET_SHENZHEN.str, nMaxDate);
            if (!bFromCache)
            {
                if (!pQuoteClient->requestStockList(MARKET_SHENZHEN.str, nMaxDate))
                {
                    reportComplete(false, "requestStockList SZ failed");
                    return false;
                }
                saveStockListCache(MARKET_SHENZHEN.str, nMaxDate);
            }
            std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
            r_int64 ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
            r_int32 nLoaded = pCenter->getInstrumentCount() - nBefore;
            pCenter->recordRequestStat("深市合约列表", nLoaded, ms);
            LOGI("[INIT] SZ stock list done, instruments={} ms={} source={}", nLoaded, ms, bFromCache ? "cache" : "server");

            // 合约列表已加载, 立刻订阅 SZ L1 全推
            if (!pQuoteClient->subscribeMirrorQuoter(MARKET_SHENZHEN.str))
                LOGW("[INIT] subscribeMirrorQuoter SZ failed, skipping");
            else
                LOGI("[INIT] SZ L1 subscribed");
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
            if (!bFromCache)
            {
                if (!pQuoteClient->requestETFList(MARKET_SHANGHAI.str, nMaxDate))
                    LOGW("[INIT] requestETFList SH failed, skipping");
                else
                    saveETFListCache(MARKET_SHANGHAI.str, nMaxDate);
            }
            std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
            r_int64 ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
            r_int32 nLoaded = pCenter->getETFCount() - nBefore;
            pCenter->recordRequestStat("沪市ETF清单", nLoaded, ms);
            LOGI("[INIT] SH ETF list done, etfs={} ms={} source={}", nLoaded, ms, bFromCache ? "cache" : "server");
        }

        // Step 5: 深圳 ETF 列表 (非致命: 失败则跳过)
        if (m_bCancel) return false;
        reportProgress(++nStep, nTotalSteps, "etf_list_sz", "SZ ETF list...");
        LOGI("[INIT] {}/{} SZ ETF list requesting...", nStep, nTotalSteps);
        {
            std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
            r_int32 nBefore = pCenter->getETFCount();
            bool bFromCache = loadETFListCache(MARKET_SHENZHEN.str, nMaxDate);
            if (!bFromCache)
            {
                if (!pQuoteClient->requestETFList(MARKET_SHENZHEN.str, nMaxDate))
                    LOGW("[INIT] requestETFList SZ failed, skipping");
                else
                    saveETFListCache(MARKET_SHENZHEN.str, nMaxDate);
            }
            std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
            r_int64 ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
            r_int32 nLoaded = pCenter->getETFCount() - nBefore;
            pCenter->recordRequestStat("深市ETF清单", nLoaded, ms);
            LOGI("[INIT] SZ ETF list done, etfs={} ms={} source={}", nLoaded, ms, bFromCache ? "cache" : "server");
        }

        LOGI("[INIT] All steps completed");

        // 日线和分时均为单只请求, 不做全市场订阅
        // K线widget选股时经 CInstrumentCenter::requestDailyKLine 信号触发网络请求

        // 连接交易日变更信号: 服务器通知 trade_date_changed 后重请求合约+ETF
        m_tradeDateConn = tkd::CInstrumentCenter::instance()->connectTradeDateChanged(
            [](r_int64 nDate) {
                std::thread([nDate]() {
                    CXtQuoteClient* pQuoteClient = CClientManager::instance()->quoteClientNormal();
                    if (!pQuoteClient || !pQuoteClient->isConnected())
                        return;
                    LOGI("[INIT] trade date changed to {}, re-requesting stock list + ETF", nDate);
                    pQuoteClient->requestStockList(MARKET_SHANGHAI.str, nDate);
                    pQuoteClient->requestStockList(MARKET_SHENZHEN.str, nDate);
                    pQuoteClient->requestETFList(MARKET_SHANGHAI.str, nDate);
                    pQuoteClient->requestETFList(MARKET_SHENZHEN.str, nDate);
                    // 保存新交易日缓存
                    CDataInitializer::instance()->saveStockListCache(MARKET_SHANGHAI.str, nDate);
                    CDataInitializer::instance()->saveStockListCache(MARKET_SHENZHEN.str, nDate);
                    CDataInitializer::instance()->saveETFListCache(MARKET_SHANGHAI.str, nDate);
                    CDataInitializer::instance()->saveETFListCache(MARKET_SHENZHEN.str, nDate);
                }).detach();
            });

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

        r_int64 nMaxDate = tkd::CInstrumentCenter::instance()->getMaxTradeDate();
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

        r_int64 nMaxDate = tkd::CInstrumentCenter::instance()->getMaxTradeDate();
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
                // 期货市场: requestFutureList + subscribeFutureQuoter
                if (!pQuoteClient->requestFutureList(strMarket, nMaxDate))
                    LOGW("[INIT] requestFutureList {} failed, skipping", strMarket);
                else
                    LOGI("[INIT] future list {} done", strMarket);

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
}
