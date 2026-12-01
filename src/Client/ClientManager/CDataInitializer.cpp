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
                    tks::CInstrumentDetailPtr ptrIns = tkd::CInstrumentCenter::instance()->getInstrument(uKey);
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
                    tks::CInstrumentDetailPtr ptrIns = tkd::CInstrumentCenter::instance()->getInstrument(uKey);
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

        const int nTotalSteps = 5;
        int nStep = 0;
        tkd::CInstrumentCenter* pCenter = tkd::CInstrumentCenter::instance();

        // Step 1: 交易日历
        if (m_bCancel) return false;
        reportProgress(++nStep, nTotalSteps, "trade_dates", "trade dates...");
        LOGI("[INIT] {}/{} trade dates requesting...", nStep, nTotalSteps);
        {
            auto t0 = std::chrono::steady_clock::now();
            if (!pQuoteClient->requestTradeDates(MARKET_SHANGHAI.str))
            {
                reportComplete(false, "requestTradeDates failed");
                return false;
            }
            auto t1 = std::chrono::steady_clock::now();
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
            auto dates = pCenter->getTradeDates();
            pCenter->recordRequestStat("交易日历", static_cast<int>(dates.size()), ms);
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
            auto t0 = std::chrono::steady_clock::now();
            // 先尝试本地缓存, 最大交易日不变则跳过网络请求
            bool bFromCache = loadStockListCache(MARKET_SHANGHAI.str, nMaxDate);
            // 始终向服务器请求股票列表 — 触发服务器推送全量L1快照
            if (!pQuoteClient->requestStockList(MARKET_SHANGHAI.str, nMaxDate))
            {
                if (!bFromCache)
                {
                    reportComplete(false, "requestStockList SH failed");
                    return false;
                }
                LOGW("[INIT] requestStockList SH failed, using cached data");
            }
            else
            {
                saveStockListCache(MARKET_SHANGHAI.str, nMaxDate);
            }
            auto t1 = std::chrono::steady_clock::now();
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
            pCenter->recordRequestStat("沪市合约列表", pCenter->getInstrumentCount(), ms);
            LOGI("[INIT] SH stock list done, instruments={} ms={} source={}", pCenter->getInstrumentCount(), ms, bFromCache ? "cache" : "server");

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
            auto t0 = std::chrono::steady_clock::now();
            bool bFromCache = loadStockListCache(MARKET_SHENZHEN.str, nMaxDate);
            // 始终向服务器请求股票列表 — 触发服务器推送全量L1快照
            if (!pQuoteClient->requestStockList(MARKET_SHENZHEN.str, nMaxDate))
            {
                if (!bFromCache)
                {
                    reportComplete(false, "requestStockList SZ failed");
                    return false;
                }
                LOGW("[INIT] requestStockList SZ failed, using cached data");
            }
            else
            {
                saveStockListCache(MARKET_SHENZHEN.str, nMaxDate);
            }
            auto t1 = std::chrono::steady_clock::now();
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
            pCenter->recordRequestStat("深市合约列表", pCenter->getInstrumentCount(), ms);
            LOGI("[INIT] SZ stock list done, instruments={} ms={} source={}", pCenter->getInstrumentCount(), ms, bFromCache ? "cache" : "server");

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
            auto t0 = std::chrono::steady_clock::now();
            if (!pQuoteClient->requestETFList(MARKET_SHANGHAI.str, nMaxDate))
                LOGW("[INIT] requestETFList SH failed, skipping");
            auto t1 = std::chrono::steady_clock::now();
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
            pCenter->recordRequestStat("沪市ETF清单", pCenter->getETFCount(), ms);
            LOGI("[INIT] SH ETF list done, etfs={} ms={}", pCenter->getETFCount(), ms);
        }

        // Step 5: 深圳 ETF 列表 (非致命: 失败则跳过)
        if (m_bCancel) return false;
        reportProgress(++nStep, nTotalSteps, "etf_list_sz", "SZ ETF list...");
        LOGI("[INIT] {}/{} SZ ETF list requesting...", nStep, nTotalSteps);
        {
            auto t0 = std::chrono::steady_clock::now();
            if (!pQuoteClient->requestETFList(MARKET_SHENZHEN.str, nMaxDate))
                LOGW("[INIT] requestETFList SZ failed, skipping");
            auto t1 = std::chrono::steady_clock::now();
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
            pCenter->recordRequestStat("深市ETF清单", pCenter->getETFCount(), ms);
            LOGI("[INIT] SZ ETF list done, etfs={} ms={}", pCenter->getETFCount(), ms);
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
            reportProgress(static_cast<int>(nStep), static_cast<int>(nTotalSteps),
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
            reportProgress(static_cast<int>(nStep), static_cast<int>(nTotalSteps),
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

    void CDataInitializer::reportProgress(int nStep, int nTotalSteps,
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

    string CDataInitializer::cacheFilePath(const string& strMarket, r_int64 nDate) const
    {
        namespace fs = std::filesystem;
        fs::path dir = tkc::userdataDir().toStdString() + "/cache";
        fs::create_directories(dir);
        return (dir / fmt::format("stock_list_{}_{}.bin", strMarket, nDate)).string();
    }

    bool CDataInitializer::saveStockListCache(const string& strMarket, r_int64 nDate)
    {
        string strPath = cacheFilePath(strMarket, nDate);
        tkd::CInstrumentCenter* pCenter = tkd::CInstrumentCenter::instance();
        auto pInstruments = pCenter->getInstruments();
        if (!pInstruments || pInstruments->empty())
            return false;

        // 筛选当前市场的合约
        std::vector<tks::CInstrumentDetailPtr> vMarketInsts;
        for (const auto& pair : *pInstruments)
        {
            if (pair.second && pair.second->m_stock.m_strExchangeID == strMarket)
                vMarketInsts.push_back(pair.second);
        }

        std::ofstream ofs(strPath, std::ios::binary);
        if (!ofs.is_open())
        {
            LOGE("[INIT] saveStockListCache: cannot open {}", strPath);
            return false;
        }

        // Header
        const char szMagic[4] = {'T', 'K', 'S', 'L'};
        r_int32 nVersion = 1;
        r_int32 nCount = static_cast<r_int32>(vMarketInsts.size());
        ofs.write(szMagic, 4);
        ofs.write(reinterpret_cast<const char*>(&nVersion), sizeof(nVersion));
        ofs.write(reinterpret_cast<const char*>(&nDate), sizeof(nDate));
        ofs.write(reinterpret_cast<const char*>(&nCount), sizeof(nCount));

        // Records
        for (const auto& ptr : vMarketInsts)
        {
            // string: length(u16) + data
            auto writeStr = [&](const string& s)
            {
                r_uint16 nLen = static_cast<r_uint16>(s.size());
                ofs.write(reinterpret_cast<const char*>(&nLen), sizeof(nLen));
                if (nLen > 0)
                    ofs.write(s.data(), nLen);
            };
            writeStr(ptr->m_stock.m_strExchangeID);
            writeStr(ptr->m_stock.m_strInstrumentID);
            writeStr(ptr->m_stock.m_strInstrumentName);
            ofs.write(reinterpret_cast<const char*>(&ptr->m_stock.m_uSecurityID), sizeof(r_uint64));
            ofs.write(reinterpret_cast<const char*>(&ptr->m_dPrevClosePrice), sizeof(double));
            ofs.write(reinterpret_cast<const char*>(&ptr->m_dLimitUpPrice), sizeof(double));
            ofs.write(reinterpret_cast<const char*>(&ptr->m_dLimitDownPrice), sizeof(double));
            ofs.write(reinterpret_cast<const char*>(&ptr->m_dTotalVolume), sizeof(double));
            ofs.write(reinterpret_cast<const char*>(&ptr->m_dFloatVolume), sizeof(double));
            ofs.write(reinterpret_cast<const char*>(&ptr->m_nIpoDate), sizeof(r_int32));
            ofs.write(reinterpret_cast<const char*>(&ptr->m_nSuspend), sizeof(r_int32));
        }

        ofs.close();
        LOGI("[INIT] saveStockListCache: count={} path={}", nCount, strPath);
        return true;
    }

    bool CDataInitializer::loadStockListCache(const string& strMarket, r_int64 nDate)
    {
        string strPath = cacheFilePath(strMarket, nDate);
        std::ifstream ifs(strPath, std::ios::binary);
        if (!ifs.is_open())
            return false;

        // Header
        char szMagic[4] = {0};
        r_int32 nVersion = 0;
        r_int64 nFileDate = 0;
        r_int32 nCount = 0;
        ifs.read(szMagic, 4);
        if (memcmp(szMagic, "TKSL", 4) != 0)
        {
            LOGW("[INIT] loadStockListCache: bad magic in {}", strPath);
            return false;
        }
        ifs.read(reinterpret_cast<char*>(&nVersion), sizeof(nVersion));
        ifs.read(reinterpret_cast<char*>(&nFileDate), sizeof(nFileDate));
        ifs.read(reinterpret_cast<char*>(&nCount), sizeof(nCount));
        if (nFileDate != nDate || nCount <= 0)
        {
            LOGW("[INIT] loadStockListCache: date mismatch or empty (file={} expected={})", nFileDate, nDate);
            return false;
        }

        // Records
        unordered_map<r_uint64, tks::CInstrumentDetailPtr> instruments;
        auto readStr = [&](string& s) -> bool
        {
            r_uint16 nLen = 0;
            ifs.read(reinterpret_cast<char*>(&nLen), sizeof(nLen));
            if (nLen > 0)
            {
                s.resize(nLen);
                ifs.read(&s[0], nLen);
            }
            else
                s.clear();
            return ifs.good();
        };

        for (r_int32 i = 0; i < nCount; ++i)
        {
            tks::CInstrumentDetailPtr ptr = boost::make_shared<tks::CInstrumentDetail>();
            if (!readStr(ptr->m_stock.m_strExchangeID)) break;
            if (!readStr(ptr->m_stock.m_strInstrumentID)) break;
            if (!readStr(ptr->m_stock.m_strInstrumentName)) break;
            ifs.read(reinterpret_cast<char*>(&ptr->m_stock.m_uSecurityID), sizeof(r_uint64));
            ifs.read(reinterpret_cast<char*>(&ptr->m_dPrevClosePrice), sizeof(double));
            ifs.read(reinterpret_cast<char*>(&ptr->m_dLimitUpPrice), sizeof(double));
            ifs.read(reinterpret_cast<char*>(&ptr->m_dLimitDownPrice), sizeof(double));
            ifs.read(reinterpret_cast<char*>(&ptr->m_dTotalVolume), sizeof(double));
            ifs.read(reinterpret_cast<char*>(&ptr->m_dFloatVolume), sizeof(double));
            ifs.read(reinterpret_cast<char*>(&ptr->m_nIpoDate), sizeof(r_int32));
            ifs.read(reinterpret_cast<char*>(&ptr->m_nSuspend), sizeof(r_int32));
            if (!ifs.good()) break;
            r_uint64 uKey = tkq::stockHash(ptr->m_stock.m_strExchangeID, ptr->m_stock.m_strInstrumentID);
            instruments[uKey] = ptr;
        }

        if (instruments.empty())
        {
            LOGW("[INIT] loadStockListCache: no instruments loaded from {}", strPath);
            return false;
        }

        // 按市场独立存储, 无需手动合并 (setInstruments 内部按市场分桶)
        tkd::CInstrumentCenter::instance()->setInstruments(instruments);
        LOGI("[INIT] loadStockListCache: instruments={} date={}", instruments.size(), nDate);
        return true;
    }
}
