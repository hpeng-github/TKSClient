#include "CFutureStatsCollector.h"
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
    static tkq::TKSecuClass makeSegFilter(r_uint64 major, r_uint64 market)
    {
        tkq::SecurityType t;
        t.setMajorKind(major);
        if (market) t.setMarket(market);
        return t.value();
    }

    static inline r_uint64 priceKey(const tks::CInstrument& stock)
    {
        return tkq::stockHash(stock.m_strExchangeID, stock.m_strInstrumentID);
    }

    std::vector<SegmentDef> CFutureStatsCollector::s_segments = {
        { 0,                                                                      "全市场" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_FUTURE, tkq::SecurityType::MARKET_CFFEX), "中金所" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_FUTURE, tkq::SecurityType::MARKET_SHFE),  "上期所" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_FUTURE, tkq::SecurityType::MARKET_DCE),   "大商所" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_FUTURE, tkq::SecurityType::MARKET_CZCE),  "郑商所" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_FUTURE, tkq::SecurityType::MARKET_INE),   "能源中心" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_FUTURE, tkq::SecurityType::MARKET_GFEX),  "广期所" },
        { 0,                                                                      "自选" },
    };

    CFutureStatsCollector* CFutureStatsCollector::instance()
    {
        static CFutureStatsCollector s_inst;
        return &s_inst;
    }

    CFutureStatsCollector::CFutureStatsCollector()
    {
        m_segmentStats.resize(s_segments.size());
    }

    CFutureStatsCollector::~CFutureStatsCollector()
    {
        m_priceConn.disconnect();
        m_watchlistConn.disconnect();
        m_instrumentsConn.disconnect();
    }

    const std::vector<SegmentDef>& CFutureStatsCollector::segments()
    {
        return s_segments;
    }

    void CFutureStatsCollector::init()
    {
        // 0. 创建 strand (POOL_QUOTE 上串行执行)
        m_pStrand = tku::CExecutorHub::instance()->createStrand(tku::POOL_QUOTE);

        // 1. 订阅期货全推价格变更
        m_priceConn = CQuotePriceCenter::instance()->connectFuturePriceChanged(
            [this](const std::vector<tks::CFutureInstrumentPricePtr>& prices) {
                onPriceChanged(prices);
            });

        // 2. 订阅自选变更
        m_watchlistConn = CWatchlistManager::instance()->connectChanged([this]() {
            std::vector<r_uint64> keys = CWatchlistManager::instance()->getWatchlist();
            m_pStrand->post([this, keys]() { onWatchlistChanged(keys); });
        });

        // 3. 订阅期货合约列表变更
        m_instrumentsConn = CInstrumentCenter::instance()->connectFutureInstrumentsChanged([this]() {
            m_pStrand->post([this]() { initialSnapshot(); });
        });

        // 4. 异步投递初始快照 (含自选初始化)
        std::vector<r_uint64> initKeys = CWatchlistManager::instance()->getWatchlist();
        m_pStrand->post([this, initKeys]() {
            onWatchlistChanged(initKeys);
            initialSnapshot();
        });
    }

    MarketStats CFutureStatsCollector::getStats() const
    {
        std::lock_guard<std::mutex> lock(m_cacheMutex);
        return m_stats;
    }

    std::vector<MarketStats> CFutureStatsCollector::getSegmentStats() const
    {
        std::lock_guard<std::mutex> lock(m_cacheMutex);
        return m_segmentStats;
    }

    void CFutureStatsCollector::onPriceChanged(const std::vector<tks::CFutureInstrumentPricePtr>& prices)
    {
        // IO线程: 仅 copy + post, 不持锁不计算
        m_pStrand->post([this, copy = prices]() { processBatch(std::move(copy)); });
    }

    void CFutureStatsCollector::processBatch(std::vector<tks::CFutureInstrumentPricePtr> prices)
    {
        std::lock_guard<std::mutex> lock(m_cacheMutex);

        for (const tks::CFutureInstrumentPricePtr& p : prices)
        {
            if (!p) continue;

            r_uint64 key = priceKey(p->m_stock);

            std::unordered_map<r_uint64, tks::CFutureInstrumentPricePtr>::iterator it = m_prices.find(key);
            if (it != m_prices.end())
                undoContribution(it->second);  // undo 旧贡献
            addContribution(p);                  // add 新贡献
            m_prices[key] = p;
        }
    }

    void CFutureStatsCollector::initialSnapshot()
    {
        // 异步: 从 CQuotePriceCenter 期货缓存全量取一次
        CQuotePriceCenter* pPriceCenter = CQuotePriceCenter::instance();
        CInstrumentCenter* pInsCenter = CInstrumentCenter::instance();
        if (!pPriceCenter || !pInsCenter)
            return;

        boost::shared_ptr<const std::unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> > pFutures =
            pInsCenter->getFutureInstruments();
        if (!pFutures || pFutures->empty())
            return;

        std::lock_guard<std::mutex> lock(m_cacheMutex);
        for (const auto& pair : *pFutures)
        {
            r_uint64 key = pair.first;
            if (m_prices.find(key) != m_prices.end())
                continue;  // 已有推送数据, 不重复加

            // 仅统计期货, 不含期权/套利
            if (!tkq::isFutureNormal(pair.second->m_stock.m_uSecurityID))
                continue;

            tks::CFutureInstrumentPricePtr pPrice = pPriceCenter->getFuturePrice(key);
            if (!pPrice || !tku::isGreaterThanZero(pPrice->m_dLastPrice))
                continue;

            addContribution(pPrice);
            m_prices[key] = pPrice;
        }
    }

    r_int32 CFutureStatsCollector::segmentIndex(tkq::TKSecuClass securityID)
    {
        tkq::SecurityType t(securityID);

        // 仅统计期货, 不含期权/套利 (期权合约数量大, 大多无涨跌幅, 会撑爆平盘数)
        if (t.majorKind() != tkq::SecurityType::MAJOR_KIND_FUTURE)
            return -1;

        r_uint64 market = t.market();
        if (market == tkq::SecurityType::MARKET_CFFEX) return SEG_CFFEX;
        if (market == tkq::SecurityType::MARKET_SHFE)  return SEG_SHFE;
        if (market == tkq::SecurityType::MARKET_DCE)   return SEG_DCE;
        if (market == tkq::SecurityType::MARKET_CZCE)  return SEG_CZCE;
        if (market == tkq::SecurityType::MARKET_INE)   return SEG_INE;
        if (market == tkq::SecurityType::MARKET_GFEX)  return SEG_GFEX;
        return -1;
    }

    void CFutureStatsCollector::addContribution(const tks::CFutureInstrumentPricePtr& p)
    {
        if (!tku::isGreaterThanZero(p->m_dLastPrice)) return;

        // 仅统计期货, 不含期权/套利 (同期货表格过滤逻辑)
        if (!tkq::isFutureNormal(p->m_stock.m_uSecurityID)) return;

        // 期货涨跌停价直接从 CFutureInstrumentPrice 获取
        bool bLimitUp   = tku::isGreaterThanZero(p->m_dUpperLimitPrice) && tku::isGreaterEqual(p->m_dLastPrice, p->m_dUpperLimitPrice);
        bool bLimitDown = tku::isGreaterThanZero(p->m_dLowerLimitPrice) && tku::isLessEqual(p->m_dLastPrice, p->m_dLowerLimitPrice);
        // 逻辑校验
        if (tku::isLess(p->m_dUpDownRate, 0.0))   bLimitUp = false;
        if (tku::isGreater(p->m_dUpDownRate, 0.0)) bLimitDown = false;

        r_int32 nBucket = distBucket(p->m_dUpDownRate, bLimitUp, bLimitDown);

        // 全市场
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
            MarketStats& seg0 = m_segmentStats[SEG_ALL];
            seg0.nDist[nBucket]++;
            if (tku::isGreater(p->m_dUpDownRate, 0.0)) seg0.nUp++;
            else if (tku::isLess(p->m_dUpDownRate, 0.0)) seg0.nDown++;
            else seg0.nFlat++;
            if (bLimitUp)   seg0.nLimitUp++;
            if (bLimitDown) seg0.nLimitDown++;
            seg0.dTotalAmount += p->m_dAmount;
            seg0.dTotalVolume += p->m_dVolume;
        }

        // 特定板块 (中金所/上期所/大商所/郑商所/能源中心/广期所)
        r_int32 nSeg = segmentIndex(p->m_stock.m_uSecurityID);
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
        r_uint64 key = priceKey(p->m_stock);
        if (m_watchlistKeys.count(key))
            addWatchlistContribution(p);
    }

    void CFutureStatsCollector::undoContribution(const tks::CFutureInstrumentPricePtr& p)
    {
        if (!tku::isGreaterThanZero(p->m_dLastPrice)) return;

        // 仅统计期货, 不含期权/套利
        if (!tkq::isFutureNormal(p->m_stock.m_uSecurityID)) return;

        bool bLimitUp   = tku::isGreaterThanZero(p->m_dUpperLimitPrice) && tku::isGreaterEqual(p->m_dLastPrice, p->m_dUpperLimitPrice);
        bool bLimitDown = tku::isGreaterThanZero(p->m_dLowerLimitPrice) && tku::isLessEqual(p->m_dLastPrice, p->m_dLowerLimitPrice);
        if (tku::isLess(p->m_dUpDownRate, 0.0))   bLimitUp = false;
        if (tku::isGreater(p->m_dUpDownRate, 0.0)) bLimitDown = false;

        r_int32 nBucket = distBucket(p->m_dUpDownRate, bLimitUp, bLimitDown);

        // 全市场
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
            MarketStats& seg0 = m_segmentStats[SEG_ALL];
            seg0.nDist[nBucket]--;
            if (tku::isGreater(p->m_dUpDownRate, 0.0)) seg0.nUp--;
            else if (tku::isLess(p->m_dUpDownRate, 0.0)) seg0.nDown--;
            else seg0.nFlat--;
            if (bLimitUp)   seg0.nLimitUp--;
            if (bLimitDown) seg0.nLimitDown--;
            seg0.dTotalAmount -= p->m_dAmount;
            seg0.dTotalVolume -= p->m_dVolume;
        }

        // 特定板块
        r_int32 nSeg = segmentIndex(p->m_stock.m_uSecurityID);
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
        r_uint64 key = priceKey(p->m_stock);
        if (m_watchlistKeys.count(key))
            undoWatchlistContribution(p);
    }

    void CFutureStatsCollector::addWatchlistContribution(const tks::CFutureInstrumentPricePtr& p)
    {
        if (WATCHLIST_SEG >= (r_int32)m_segmentStats.size()) return;
        MarketStats& seg = m_segmentStats[WATCHLIST_SEG];

        bool bLimitUp   = tku::isGreaterThanZero(p->m_dUpperLimitPrice) && tku::isGreaterEqual(p->m_dLastPrice, p->m_dUpperLimitPrice);
        bool bLimitDown = tku::isGreaterThanZero(p->m_dLowerLimitPrice) && tku::isLessEqual(p->m_dLastPrice, p->m_dLowerLimitPrice);
        if (tku::isLess(p->m_dUpDownRate, 0.0))   bLimitUp = false;
        if (tku::isGreater(p->m_dUpDownRate, 0.0)) bLimitDown = false;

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

    void CFutureStatsCollector::undoWatchlistContribution(const tks::CFutureInstrumentPricePtr& p)
    {
        if (WATCHLIST_SEG >= (r_int32)m_segmentStats.size()) return;
        MarketStats& seg = m_segmentStats[WATCHLIST_SEG];

        bool bLimitUp   = tku::isGreaterThanZero(p->m_dUpperLimitPrice) && tku::isGreaterEqual(p->m_dLastPrice, p->m_dUpperLimitPrice);
        bool bLimitDown = tku::isGreaterThanZero(p->m_dLowerLimitPrice) && tku::isLessEqual(p->m_dLastPrice, p->m_dLowerLimitPrice);
        if (tku::isLess(p->m_dUpDownRate, 0.0))   bLimitUp = false;
        if (tku::isGreater(p->m_dUpDownRate, 0.0)) bLimitDown = false;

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

    void CFutureStatsCollector::onWatchlistChanged(const std::vector<r_uint64>& newKeys)
    {
        std::lock_guard<std::mutex> lock(m_cacheMutex);

        // 找出移除的: 旧集合中有, 新集合中没有
        std::unordered_set<r_uint64> newSet(newKeys.begin(), newKeys.end());
        for (r_uint64 oldKey : m_watchlistKeys)
        {
            if (newSet.count(oldKey) == 0)
            {
                std::unordered_map<r_uint64, tks::CFutureInstrumentPricePtr>::iterator it = m_prices.find(oldKey);
                if (it != m_prices.end())
                    undoWatchlistContribution(it->second);
            }
        }

        // 找出新增的: 新集合中有, 旧集合中没有
        for (r_uint64 newKey : newKeys)
        {
            if (m_watchlistKeys.count(newKey) == 0)
            {
                std::unordered_map<r_uint64, tks::CFutureInstrumentPricePtr>::iterator it = m_prices.find(newKey);
                if (it != m_prices.end())
                    addWatchlistContribution(it->second);
            }
        }

        // 更新自选键集合
        m_watchlistKeys = std::move(newSet);
    }

    r_int32 CFutureStatsCollector::distBucket(double dRate, bool bLimitUp, bool bLimitDown)
    {
        // 期货涨跌幅分布区间 (比股票宽: 2%/4%/6%)
        if (bLimitUp)    return 0;   // LmtUp
        if (bLimitDown)  return 10;  // LmtDn
        if (tku::isGreaterEqual(dRate, 6.0))  return 1; // 6%~LmtUp
        if (tku::isGreaterEqual(dRate, 4.0))  return 2; // 4~6%
        if (tku::isGreaterEqual(dRate, 2.0))  return 3; // 2~4%
        if (tku::isGreater(dRate, 0.0))       return 4; // 0~2%
        if (tku::isEqual(dRate, 0.0))         return 5; // Flat
        if (tku::isGreater(dRate, -2.0))      return 6; // -2~0%
        if (tku::isGreater(dRate, -4.0))      return 7; // -4~-2%
        if (tku::isGreater(dRate, -6.0))      return 8; // -6~-4%
        return 9;                    // -6%~LmtDn
    }
}
