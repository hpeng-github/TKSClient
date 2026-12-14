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
    static tkq::TKSecuClass makeSegFilter(r_uint64 major, r_uint64 market, r_uint64 minor)
    {
        tkq::SecurityType t;
        t.setMajorKind(major);
        if (market) t.setMarket(market);
        if (minor)  t.setMinorKind(minor);
        return t.value();
    }

    // 统一使用 stockHash 作为价格键 (与 CQuotePriceCenter 存储一致)
    static inline r_uint64 priceKey(const tks::CInstrument& stock)
    {
        return tkq::stockHash(stock.m_strExchangeID, stock.m_strInstrumentID);
    }

    std::vector<SegmentDef> CMarketStatsCollector::s_segments = {
        { 0,                                                         "全市场" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_STOCK, tkq::SecurityType::MARKET_SH, tkq::SecurityType::STOCK_MAIN_A),      "沪A" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_STOCK, tkq::SecurityType::MARKET_SZ, tkq::SecurityType::STOCK_SME),        "深A" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_STOCK, tkq::SecurityType::MARKET_SZ, tkq::SecurityType::STOCK_CHINEXT),    "创业板" },
        { makeSegFilter(tkq::SecurityType::MAJOR_KIND_STOCK, tkq::SecurityType::MARKET_SH, tkq::SecurityType::STOCK_STAR),       "科创板" },
        { 0,                                                         "ETF" },
        { 0,                                                         "可转债" },
        { 0,                                                         "自选" },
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
        m_instrumentsConn.disconnect();
    }

    const std::vector<SegmentDef>& CMarketStatsCollector::segments()
    {
        return s_segments;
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
        std::lock_guard<std::mutex> lock(m_cacheMutex);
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
        rebuildLimitPricesLocked();
    }

    void CMarketStatsCollector::rebuildLimitPricesLocked()
    {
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
            rebuildLimitPricesLocked();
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
            r_uint64 minor  = t.minorKind();
            if (market == tkq::SecurityType::MARKET_SH && minor == tkq::SecurityType::STOCK_MAIN_A)
                return 1; // 沪A
            if (market == tkq::SecurityType::MARKET_SZ && minor == tkq::SecurityType::STOCK_SME)
                return 2; // 深A
            if (market == tkq::SecurityType::MARKET_SZ && minor == tkq::SecurityType::STOCK_CHINEXT)
                return 3; // 创业板
            if (market == tkq::SecurityType::MARKET_SH && minor == tkq::SecurityType::STOCK_STAR)
                return 4; // 科创板
            return -1;
        }

        // ETF → 5
        if (mk == tkq::SecurityType::MAJOR_KIND_ETF)
            return 5;

        // 可转债 → 6
        if (mk == tkq::SecurityType::MAJOR_KIND_BOND)
        {
            r_uint64 minor = t.minorKind();
            if (minor == tkq::SecurityType::BOND_CONV)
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
