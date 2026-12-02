#include "CMarketStatsCollector.h"
#include "CQuotePriceCenter.h"
#include "CInstrumentCenter.h"
#include "CWatchlistManager.h"

#include <quoter/QuoteFunc.h>
#include <quoter/QuoteMeta.h>
#include <utils/Func/CMathex.h>
#include <utils/Concurrency/CExecutorHub.h>

namespace tkd
{
    // ── 板块定义 ──
    static tkq::TKSecuClass makeSegFilter(r_uint64 major, r_uint64 market, r_uint64 board)
    {
        tkq::SecurityType t;
        t.setMajorKind(major);
        if (market) t.setMarket(market);
        if (board)  t.setBoard(board);
        return t.value();
    }

    // 统一使用 stockHash 作为价格键 (与 CQuotePriceCenter 存储一致)
    static inline r_uint64 priceKey(const tks::CInstrument& stock)
    {
        return tkq::stockHash(stock.m_strExchangeID, stock.m_strInstrumentID);
    }

    std::vector<SegmentDef> CMarketStatsCollector::s_segments = {
        { 0,                                                         "全市场" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_STOCK, tkq::SecurityType::MARKET_SH, tkq::SecurityType::BOARD_ZHU_BAN_A),      "沪A" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_STOCK, tkq::SecurityType::MARKET_SZ, tkq::SecurityType::BOARD_ZHONG_XIAO_BAN), "深A" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_STOCK, tkq::SecurityType::MARKET_SZ, tkq::SecurityType::BOARD_CHUANG_YE_BAN),  "创业板" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_STOCK, tkq::SecurityType::MARKET_SH, tkq::SecurityType::BOARD_KE_CHUANG_BAN),  "科创板" },
        { 0,                                                         "ETF" },
        { 0,                                                         "可转债" },
        { 0,                                                         "自选" },
    };

    std::vector<SegmentDef> CMarketStatsCollector::s_futureSegments = {
        { 0,                                                                    "全市场" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_FUTURE, tkq::SecurityType::MARKET_CFFEX, 0), "中金所" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_FUTURE, tkq::SecurityType::MARKET_SHFE, 0),  "上期所" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_FUTURE, tkq::SecurityType::MARKET_DCE, 0),   "大商所" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_FUTURE, tkq::SecurityType::MARKET_CZCE, 0),  "郑商所" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_FUTURE, tkq::SecurityType::MARKET_INE, 0),   "能源中心" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_FUTURE, tkq::SecurityType::MARKET_GFEX, 0),  "广期所" },
        { 0,                                                                    "自选" },
    };

    // 白名单: 全市场包含的可交易证券 (股票+基金+可转债+REITs)
    // 使用 SecurityType::isTradeable() 判断

    CMarketStatsCollector* CMarketStatsCollector::instance()
    {
        static CMarketStatsCollector s_inst;
        return &s_inst;
    }

    CMarketStatsCollector::CMarketStatsCollector()
    {
        m_segmentStats.resize(s_segments.size());
    }

    CMarketStatsCollector::~CMarketStatsCollector()
    {
        m_priceConn.disconnect();
        m_watchlistConn.disconnect();
        m_watchlistConn.disconnect();
    }

    const std::vector<SegmentDef>& CMarketStatsCollector::segments()
    {
        return s_segments;
    }

    const std::vector<SegmentDef>& CMarketStatsCollector::futureSegments()
    {
        return s_futureSegments;
    }

    // ── 期货假数据生成 ──
    // 各交易所基础合约数 (用于生成合理的涨跌统计)
    static const r_int32 s_futureBaseCounts[] = {
        0,   // 全市场 (计算得出)
        48,  // 中金所 (IF/IH/IC/IM/T/TF/TS × 各月份合约)
        72,  // 上期所 (CU/AL/ZN/... × 各月份合约)
        68,  // 大商所 (A/B/M/... × 各月份合约)
        56,  // 郑商所 (SR/CF/TA/... × 各月份合约)
        20,  // 能源中心 (SC/LU/BC/NR/EU × 各月份合约)
        12,  // 广期所 (SI/LC × 各月份合约)
        0,   // 自选
    };

    std::vector<MarketStats> CMarketStatsCollector::getFutureSegmentStats() const
    {
        // 假数据: 基于固定种子生成, 每次调用有微小变化模拟实时行情
        static r_uint32 s_seed = 42;
        s_seed = (s_seed * 1103515245 + 12345) & 0x7FFFFFFF;

        std::vector<MarketStats> stats(s_futureSegments.size());

        // 各交易所独立生成
        for (size_t i = 1; i < s_futureSegments.size() - 1; ++i) // 跳过全市场和自选
        {
            r_int32 nTotal = s_futureBaseCounts[i];
            MarketStats& seg = stats[i];

            // 随机涨跌分布 (约 40-55% 上涨, 35-50% 下跌, 5-15% 平盘)
            r_int32 nUp   = (r_int32)(nTotal * (0.40 + (s_seed % 15) / 100.0));
            r_int32 nDown = (r_int32)(nTotal * (0.35 + ((s_seed >> 4) % 15) / 100.0));
            r_int32 nFlat = nTotal - nUp - nDown;
            if (nFlat < 0) { nDown += nFlat; nFlat = 0; }

            seg.nUp   = nUp;
            seg.nDown = nDown;
            seg.nFlat = nFlat;

            // 涨停/跌停 (少量)
            seg.nLimitUp   = (s_seed >> 8) % 3;
            seg.nLimitDown = (s_seed >> 12) % 2;

            // 分布 (11 buckets)
            r_int32 nRemaining = nUp;
            seg.nDist[0] = seg.nLimitUp;                          // LU
            seg.nDist[1] = (r_int32)(nRemaining * 0.05);              // 9%~LU
            seg.nDist[2] = (r_int32)(nRemaining * 0.10);              // 5~9%
            seg.nDist[3] = (r_int32)(nRemaining * 0.20);              // 3~5%
            seg.nDist[4] = nRemaining - seg.nDist[0] - seg.nDist[1] - seg.nDist[2] - seg.nDist[3]; // 0~3%
            nRemaining = nDown;
            seg.nDist[10] = seg.nLimitDown;                       // LD
            seg.nDist[9]  = (r_int32)(nRemaining * 0.05);             // -9%~LD
            seg.nDist[8]  = (r_int32)(nRemaining * 0.10);             // -9~-5%
            seg.nDist[7]  = (r_int32)(nRemaining * 0.20);             // -5~-3%
            seg.nDist[6]  = nRemaining - seg.nDist[9] - seg.nDist[10] - seg.nDist[8] - seg.nDist[7]; // -3~0%
            seg.nDist[5]  = nFlat;                                // FT

            // 成交额/成交量 (假数据, 各交易所量级不同)
            double dBaseAmount[] = { 0, 8500e8, 12000e8, 9500e8, 7800e8, 3200e8, 1500e8 };
            double dBaseVolume[] = { 0, 280e4, 420e4, 350e4, 290e4, 95e4, 55e4 };
            seg.dTotalAmount = dBaseAmount[i] * (0.9 + ((s_seed >> 16) % 20) / 100.0);
            seg.dTotalVolume = dBaseVolume[i] * (0.9 + ((s_seed >> 20) % 20) / 100.0);
        }

        // 全市场 = 各交易所之和
        for (size_t i = 1; i < s_futureSegments.size() - 1; ++i)
        {
            stats[0].nUp   += stats[i].nUp;
            stats[0].nDown += stats[i].nDown;
            stats[0].nFlat += stats[i].nFlat;
            stats[0].nLimitUp   += stats[i].nLimitUp;
            stats[0].nLimitDown += stats[i].nLimitDown;
            stats[0].dTotalAmount += stats[i].dTotalAmount;
            stats[0].dTotalVolume += stats[i].dTotalVolume;
            for (r_int32 b = 0; b < 11; ++b)
                stats[0].nDist[b] += stats[i].nDist[b];
        }

        // 自选 (少量假数据)
        stats[7].nUp = 3;
        stats[7].nDown = 2;
        stats[7].nFlat = 1;
        stats[7].nDist[4] = 3;
        stats[7].nDist[6] = 2;
        stats[7].nDist[5] = 1;
        stats[7].dTotalAmount = 125e8;
        stats[7].dTotalVolume = 8e4;

        return stats;
    }

    void CMarketStatsCollector::init()
    {
        // 0. 创建 strand (POOL_QUOTE 上串行执行)
        m_pStrand = tku::CExecutorHub::instance()->createStrand(tku::POOL_QUOTE);

        // 1. 从合约中心构建涨跌停价表
        {
            boost::shared_ptr<const std::vector<tks::CStockInstrumentDetailPtr> > pAll =
                CInstrumentCenter::instance()->getInstrumentsByCategory(0);
            if (pAll)
            {
                for (const tks::CStockInstrumentDetailPtr& pDetail : *pAll)
                {
                    if (!pDetail) continue;
                    r_uint64 key = priceKey(pDetail->m_stock);
                    m_limitPrices[key] = { pDetail->m_dLimitUpPrice, pDetail->m_dLimitDownPrice };
                }
            }
        }

        // 2. 订阅全推价格变更
        m_priceConn = CQuotePriceCenter::instance()->connectPriceChanged(
            [this](const std::vector<tks::CStockInstrumentPricePtr>& prices) {
                onPriceChanged(prices);
            });

        // 3. 订阅自选变更
        m_watchlistConn = CWatchlistManager::instance()->connectChanged([this]() {
            std::vector<r_uint64> keys = CWatchlistManager::instance()->getWatchlist();
            m_pStrand->post([this, keys]() { onWatchlistChanged(keys); });
        });

        // 3b. 订阅合约列表变更 (SH/SZ 分批到达时重建涨跌停价表)
        m_instrumentsConn = CInstrumentCenter::instance()->connectInstrumentsChanged([this]() {
            m_pStrand->post([this]() { rebuildLimitPrices(); });
        });

        // 4. 异步投递初始快照 (含自选初始化)
        std::vector<r_uint64> initKeys = CWatchlistManager::instance()->getWatchlist();
        m_pStrand->post([this, initKeys]() {
            onWatchlistChanged(initKeys);
            initialSnapshot();
        });
    }

    MarketStats CMarketStatsCollector::getStats() const
    {
        std::lock_guard<std::mutex> lock(m_cacheMutex);
        return m_stats;
    }

    std::vector<MarketStats> CMarketStatsCollector::getSegmentStats() const
    {
        return m_segmentStats;
    }

    void CMarketStatsCollector::onPriceChanged(const std::vector<tks::CStockInstrumentPricePtr>& prices)
    {
        // IO线程: 仅 copy + post, 不持锁不计算
        m_pStrand->post([this, copy = prices]() { processBatch(std::move(copy)); });
    }

    void CMarketStatsCollector::rebuildLimitPrices()
    {
        std::lock_guard<std::mutex> lock(m_cacheMutex);
        m_limitPrices.clear();
        boost::shared_ptr<const std::vector<tks::CStockInstrumentDetailPtr> > pAll =
            CInstrumentCenter::instance()->getInstrumentsByCategory(0);
        if (pAll)
        {
            for (const tks::CStockInstrumentDetailPtr& pDetail : *pAll)
            {
                if (!pDetail) continue;
                r_uint64 key = priceKey(pDetail->m_stock);
                m_limitPrices[key] = { pDetail->m_dLimitUpPrice, pDetail->m_dLimitDownPrice };
            }
        }
    }

    void CMarketStatsCollector::processBatch(std::vector<tks::CStockInstrumentPricePtr> prices)
    {
        std::lock_guard<std::mutex> lock(m_cacheMutex);

        // 如果涨跌停价表为空 (init 时合约列表尚未返回), 延迟重建
        if (m_limitPrices.empty())
        {
            rebuildLimitPrices();
        }

        for (const tks::CStockInstrumentPricePtr& p : prices)
        {
            if (!p) continue;

            r_uint64 key = priceKey(p->m_stock);

            std::unordered_map<r_uint64, tks::CStockInstrumentPricePtr>::iterator it = m_prices.find(key);
            if (it != m_prices.end())
                undoContribution(it->second);  // undo 旧贡献
            addContribution(p);                  // add 新贡献
            m_prices[key] = p;
        }
    }

    void CMarketStatsCollector::initialSnapshot()
    {
        // 异步: 从 CQuotePriceCenter 缓存全量取一次
        CQuotePriceCenter* pPriceCenter = CQuotePriceCenter::instance();

        std::lock_guard<std::mutex> lock(m_cacheMutex);
        for (const std::pair<const r_uint64, std::pair<double, double> >& kv : m_limitPrices)
        {
            r_uint64 key = kv.first;
            tks::CStockInstrumentPricePtr pPrice = pPriceCenter->getPrice(key);
            if (!pPrice || !tku::isGreaterThanZero(pPrice->m_dLastPrice)) continue;

            // 若已在缓存中 (推送batch先到), 不重复加
            if (m_prices.find(key) != m_prices.end()) continue;

            addContribution(pPrice);
            m_prices[key] = pPrice;
        }
    }

    r_int32 CMarketStatsCollector::segmentIndex(tkq::TKSecuClass securityID)
    {
        tkq::SecurityType t(securityID);
        r_uint64 mk = t.majorKind();

        // 股票 → 1-4
        if (mk == tkq::SecurityType::MAJOR_KIND_STOCK)
        {
            r_uint64 market = t.market();
            r_uint64 board  = t.board();
            if (market == tkq::SecurityType::MARKET_SH && board == tkq::SecurityType::BOARD_ZHU_BAN_A)
                return 1; // 沪A
            if (market == tkq::SecurityType::MARKET_SZ && board == tkq::SecurityType::BOARD_ZHONG_XIAO_BAN)
                return 2; // 深A
            if (market == tkq::SecurityType::MARKET_SZ && board == tkq::SecurityType::BOARD_CHUANG_YE_BAN)
                return 3; // 创业板
            if (market == tkq::SecurityType::MARKET_SH && board == tkq::SecurityType::BOARD_KE_CHUANG_BAN)
                return 4; // 科创板
            return -1;
        }

        // ETF → 5
        if (mk == tkq::SecurityType::MAJOR_KIND_FUND)
        {
            r_uint64 minor = t.minorKind();
            if (minor == tkq::SecurityType::SH_MINOR_KIND_FUND_EBS ||
                minor == tkq::SecurityType::SZ_MINOR_KIND_FUND_ETF)
                return 5;
            return -1;
        }

        // 可转债 → 6
        if (mk == tkq::SecurityType::MAJOR_KIND_BOND)
        {
            r_uint64 minor = t.minorKind();
            if (minor == tkq::SecurityType::SH_MINOR_KIND_BOND_CCF ||
                minor == tkq::SecurityType::SZ_MINOR_KIND_BOND_CONV)
                return 6;
            return -1;
        }

        return -1;
    }

    void CMarketStatsCollector::addContribution(const tks::CStockInstrumentPricePtr& p)
    {
        if (!tku::isGreaterThanZero(p->m_dLastPrice)) return;

        r_uint64 key = priceKey(p->m_stock);
        std::unordered_map<r_uint64, std::pair<double, double> >::iterator it = m_limitPrices.find(key);
        bool bLimitUp = false, bLimitDown = false;
        if (it != m_limitPrices.end())
        {
            bLimitUp   = tku::isGreaterThanZero(it->second.first) && tku::isGreaterEqual(p->m_dLastPrice, it->second.first);
            bLimitDown = tku::isGreaterThanZero(it->second.second) && tku::isLessEqual(p->m_dLastPrice, it->second.second);
            // 逻辑校验: 涨的股票不可能是跌停, 跌的股票不可能是涨停
            if (tku::isLess(p->m_dUpDownRate, 0.0))   bLimitUp = false;
            if (tku::isGreater(p->m_dUpDownRate, 0.0)) bLimitDown = false;
        }

        tkq::TKSecuClass secID = p->m_stock.m_uSecurityID;
        tkq::SecurityType secType(secID);
        bool bIsStock = secType.majorKind() == tkq::SecurityType::MAJOR_KIND_STOCK;
        if (!bIsStock)
        {
            bLimitUp = false;
            bLimitDown = false;
        }

        r_int32 nBucket = distBucket(p->m_dUpDownRate, bLimitUp, bLimitDown);

        // 全市场 (白名单: 股票+基金+可转债+REITs)
        if (secType.isTradeable())
        {
            m_stats.nDist[nBucket]++;
            if (tku::isGreater(p->m_dUpDownRate, 0.0)) m_stats.nUp++;
            else if (tku::isLess(p->m_dUpDownRate, 0.0)) m_stats.nDown++;
            else m_stats.nFlat++;

            if (bLimitUp)   m_stats.nLimitUp++;
            if (bLimitDown) m_stats.nLimitDown++;
            m_stats.dTotalAmount += p->m_dAmount;
            m_stats.dTotalVolume += p->m_dVolume;

            // 全市场板块 (seg0)
            {
                MarketStats& seg0 = m_segmentStats[0];
                seg0.nDist[nBucket]++;
                if (tku::isGreater(p->m_dUpDownRate, 0.0)) seg0.nUp++;
                else if (tku::isLess(p->m_dUpDownRate, 0.0)) seg0.nDown++;
                else seg0.nFlat++;
                if (bLimitUp)   seg0.nLimitUp++;
                if (bLimitDown) seg0.nLimitDown++;
                seg0.dTotalAmount += p->m_dAmount;
                seg0.dTotalVolume += p->m_dVolume;
            }
        }

        // 特定板块 (沪A/深A/创业板/科创板/ETF/可转债)
        r_int32 nSeg = segmentIndex(secID);
        if (nSeg > 0 && nSeg < (r_int32)m_segmentStats.size())
        {
            MarketStats& seg = m_segmentStats[nSeg];
            seg.nDist[nBucket]++;
            if (tku::isGreater(p->m_dUpDownRate, 0.0)) seg.nUp++;
            else if (tku::isLess(p->m_dUpDownRate, 0.0)) seg.nDown++;
            else seg.nFlat++;

            if (bLimitUp)   seg.nLimitUp++;
            if (bLimitDown) seg.nLimitDown++;
            seg.dTotalAmount += p->m_dAmount;
            seg.dTotalVolume += p->m_dVolume;
        }

        // 自选板块
        if (m_watchlistKeys.count(key))
            addWatchlistContribution(p);
    }

    void CMarketStatsCollector::undoContribution(const tks::CStockInstrumentPricePtr& p)
    {
        if (!tku::isGreaterThanZero(p->m_dLastPrice)) return;

        r_uint64 key = priceKey(p->m_stock);
        std::unordered_map<r_uint64, std::pair<double, double> >::iterator it = m_limitPrices.find(key);
        bool bLimitUp = false, bLimitDown = false;
        if (it != m_limitPrices.end())
        {
            bLimitUp   = tku::isGreaterThanZero(it->second.first) && tku::isGreaterEqual(p->m_dLastPrice, it->second.first);
            bLimitDown = tku::isGreaterThanZero(it->second.second) && tku::isLessEqual(p->m_dLastPrice, it->second.second);
            // 逻辑校验: 涨的股票不可能是跌停, 跌的股票不可能是涨停
            if (tku::isLess(p->m_dUpDownRate, 0.0))   bLimitUp = false;
            if (tku::isGreater(p->m_dUpDownRate, 0.0)) bLimitDown = false;
        }

        tkq::TKSecuClass secID = p->m_stock.m_uSecurityID;
        tkq::SecurityType secType(secID);
        bool bIsStock = secType.majorKind() == tkq::SecurityType::MAJOR_KIND_STOCK;
        if (!bIsStock)
        {
            bLimitUp = false;
            bLimitDown = false;
        }

        r_int32 nBucket = distBucket(p->m_dUpDownRate, bLimitUp, bLimitDown);

        // 全市场 (白名单: 股票+基金+可转债+REITs)
        if (secType.isTradeable())
        {
            m_stats.nDist[nBucket]--;
            if (tku::isGreater(p->m_dUpDownRate, 0.0)) m_stats.nUp--;
            else if (tku::isLess(p->m_dUpDownRate, 0.0)) m_stats.nDown--;
            else m_stats.nFlat--;

            if (bLimitUp)   m_stats.nLimitUp--;
            if (bLimitDown) m_stats.nLimitDown--;
            m_stats.dTotalAmount -= p->m_dAmount;
            m_stats.dTotalVolume -= p->m_dVolume;

            // 全市场板块 (seg0)
            {
                MarketStats& seg0 = m_segmentStats[0];
                seg0.nDist[nBucket]--;
                if (tku::isGreater(p->m_dUpDownRate, 0.0)) seg0.nUp--;
                else if (tku::isLess(p->m_dUpDownRate, 0.0)) seg0.nDown--;
                else seg0.nFlat--;
                if (bLimitUp)   seg0.nLimitUp--;
                if (bLimitDown) seg0.nLimitDown--;
                seg0.dTotalAmount -= p->m_dAmount;
                seg0.dTotalVolume -= p->m_dVolume;
            }
        }

        // 特定板块 (沪A/深A/创业板/科创板/ETF/可转债)
        r_int32 nSeg = segmentIndex(secID);
        if (nSeg > 0 && nSeg < (r_int32)m_segmentStats.size())
        {
            MarketStats& seg = m_segmentStats[nSeg];
            seg.nDist[nBucket]--;
            if (tku::isGreater(p->m_dUpDownRate, 0.0)) seg.nUp--;
            else if (tku::isLess(p->m_dUpDownRate, 0.0)) seg.nDown--;
            else seg.nFlat--;

            if (bLimitUp)   seg.nLimitUp--;
            if (bLimitDown) seg.nLimitDown--;
            seg.dTotalAmount -= p->m_dAmount;
            seg.dTotalVolume -= p->m_dVolume;
        }

        // 自选板块
        if (m_watchlistKeys.count(key))
            undoWatchlistContribution(p);
    }

    void CMarketStatsCollector::addWatchlistContribution(const tks::CStockInstrumentPricePtr& p)
    {
        if (WATCHLIST_SEG >= (r_int32)m_segmentStats.size()) return;
        MarketStats& seg = m_segmentStats[WATCHLIST_SEG];

        r_uint64 key = priceKey(p->m_stock);
        std::unordered_map<r_uint64, std::pair<double, double> >::iterator it = m_limitPrices.find(key);
        bool bLimitUp = false, bLimitDown = false;
        if (it != m_limitPrices.end())
        {
            bLimitUp   = tku::isGreaterThanZero(it->second.first) && tku::isGreaterEqual(p->m_dLastPrice, it->second.first);
            bLimitDown = tku::isGreaterThanZero(it->second.second) && tku::isLessEqual(p->m_dLastPrice, it->second.second);
            // 逻辑校验: 涨的股票不可能是跌停, 跌的股票不可能是涨停
            if (tku::isLess(p->m_dUpDownRate, 0.0))   bLimitUp = false;
            if (tku::isGreater(p->m_dUpDownRate, 0.0)) bLimitDown = false;
        }

        tkq::SecurityType secType(p->m_stock.m_uSecurityID);
        bool bIsStock = secType.majorKind() == tkq::SecurityType::MAJOR_KIND_STOCK;
        if (!bIsStock)
        {
            bLimitUp = false;
            bLimitDown = false;
        }

        r_int32 nBucket = distBucket(p->m_dUpDownRate, bLimitUp, bLimitDown);
        seg.nDist[nBucket]++;
        if (p->m_dUpDownRate > 0) seg.nUp++;
        else if (p->m_dUpDownRate < 0) seg.nDown++;
        else seg.nFlat++;

        if (bLimitUp)   seg.nLimitUp++;
        if (bLimitDown) seg.nLimitDown++;
        seg.dTotalAmount += p->m_dAmount;
        seg.dTotalVolume += p->m_dVolume;
    }

    void CMarketStatsCollector::undoWatchlistContribution(const tks::CStockInstrumentPricePtr& p)
    {
        if (WATCHLIST_SEG >= (r_int32)m_segmentStats.size()) return;
        MarketStats& seg = m_segmentStats[WATCHLIST_SEG];

        r_uint64 key = priceKey(p->m_stock);
        std::unordered_map<r_uint64, std::pair<double, double> >::iterator it = m_limitPrices.find(key);
        bool bLimitUp = false, bLimitDown = false;
        if (it != m_limitPrices.end())
        {
            bLimitUp   = tku::isGreaterThanZero(it->second.first) && tku::isGreaterEqual(p->m_dLastPrice, it->second.first);
            bLimitDown = tku::isGreaterThanZero(it->second.second) && tku::isLessEqual(p->m_dLastPrice, it->second.second);
            // 逻辑校验: 涨的股票不可能是跌停, 跌的股票不可能是涨停
            if (tku::isLess(p->m_dUpDownRate, 0.0))   bLimitUp = false;
            if (tku::isGreater(p->m_dUpDownRate, 0.0)) bLimitDown = false;
        }

        tkq::SecurityType secType(p->m_stock.m_uSecurityID);
        bool bIsStock = secType.majorKind() == tkq::SecurityType::MAJOR_KIND_STOCK;
        if (!bIsStock)
        {
            bLimitUp = false;
            bLimitDown = false;
        }

        r_int32 nBucket = distBucket(p->m_dUpDownRate, bLimitUp, bLimitDown);
        seg.nDist[nBucket]--;
        if (p->m_dUpDownRate > 0) seg.nUp--;
        else if (p->m_dUpDownRate < 0) seg.nDown--;
        else seg.nFlat--;

        if (bLimitUp)   seg.nLimitUp--;
        if (bLimitDown) seg.nLimitDown--;
        seg.dTotalAmount -= p->m_dAmount;
        seg.dTotalVolume -= p->m_dVolume;
    }

    void CMarketStatsCollector::onWatchlistChanged(const std::vector<r_uint64>& newKeys)
    {
        std::lock_guard<std::mutex> lock(m_cacheMutex);

        // 找出移除的: 旧集合中有, 新集合中没有
        std::unordered_set<r_uint64> newSet(newKeys.begin(), newKeys.end());
        for (r_uint64 oldKey : m_watchlistKeys)
        {
            if (newSet.count(oldKey) == 0)
            {
                // 从自选板块移除贡献
                std::unordered_map<r_uint64, tks::CStockInstrumentPricePtr>::iterator it = m_prices.find(oldKey);
                if (it != m_prices.end())
                    undoWatchlistContribution(it->second);
            }
        }

        // 找出新增的: 新集合中有, 旧集合中没有
        for (r_uint64 newKey : newKeys)
        {
            if (m_watchlistKeys.count(newKey) == 0)
            {
                // 加入自选板块贡献
                std::unordered_map<r_uint64, tks::CStockInstrumentPricePtr>::iterator it = m_prices.find(newKey);
                if (it != m_prices.end())
                    addWatchlistContribution(it->second);
            }
        }

        // 更新自选键集合
        m_watchlistKeys = std::move(newSet);
    }

    r_int32 CMarketStatsCollector::distBucket(double dRate, bool bLimitUp, bool bLimitDown)
    {
        if (bLimitUp)    return 0;   // LmtUp
        if (bLimitDown)  return 10;  // LmtDn
        if (tku::isGreaterEqual(dRate, 9.0))  return 1; // 9%~LmtUp
        if (tku::isGreaterEqual(dRate, 5.0))  return 2; // 5~9%
        if (tku::isGreaterEqual(dRate, 3.0))  return 3; // 3~5%
        if (tku::isGreater(dRate, 0.0))       return 4; // 0~3%
        if (tku::isEqual(dRate, 0.0))         return 5; // Flat
        if (tku::isGreater(dRate, -3.0))      return 6; // -3~0%
        if (tku::isGreater(dRate, -5.0))      return 7; // -5~-3%
        if (tku::isGreater(dRate, -9.0))      return 8; // -9~-5%
        return 9;                    // -9%~LmtDn
    }
}
