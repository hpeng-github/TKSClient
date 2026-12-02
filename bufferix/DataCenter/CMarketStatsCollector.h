#ifndef __TKD_BUFFERIX_CMARKETSTATSCOLLECTOR_H__
#define __TKD_BUFFERIX_CMARKETSTATSCOLLECTOR_H__

#include <utils/Func/CTypes.h>
#include <Quote/tks_QuoteStructs_Def.h>
#include <quoter/SecurityCategory.h>
#include <utils/Concurrency/CStrand.h>

#include <boost/signals2.hpp>
#include <functional>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <string>
#include <atomic>

namespace tkd
{
    /// 市场统计数据
    struct DLL_TRANS_DATACENTER MarketStats
    {
        r_int32 nUp       = 0;  // 上涨家数
        r_int32 nDown     = 0;  // 下跌家数
        r_int32 nFlat     = 0;  // 平盘家数
        r_int32 nLimitUp  = 0;  // 涨停家数
        r_int32 nLimitDown = 0; // 跌停家数

        // 涨跌幅分布 (11 buckets)
        // [0]:LmtUp [1]:9%~LmtUp [2]:5~9% [3]:3~5% [4]:0~3%
        // [5]:Flat
        // [6]:-3~0% [7]:-5~-3% [8]:-9~-5% [9]:-9%~LmtDn [10]:LmtDn
        r_int32 nDist[11] = {};

        double dTotalAmount = 0;  // 总成交额(元)
        double dTotalVolume = 0;  // 总成交量(手)
    };

    /// 板块定义
    struct DLL_TRANS_DATACENTER SegmentDef
    {
        tkq::TKSecuClass filter;  // 0 = 全市场
        std::string name;
    };

    /// 市场统计采集器 — 订阅全推价格, 增量统计, 异步线程处理
    class DLL_TRANS_DATACENTER CMarketStatsCollector
    {
    public:
        static CMarketStatsCollector* instance();

        /// 初始化: 构建涨跌停价表, 订阅价格变更, 订阅自选变更, 异步投递初始快照
        void init();

        /// 获取全市场统计 (线程安全, 返回 copy)
        MarketStats getStats() const;

        /// 获取分板块统计 (含自选)
        std::vector<MarketStats> getSegmentStats() const;

        /// 获取板块定义列表
        static const std::vector<SegmentDef>& segments();

        /// 获取期货板块定义列表 (按交易所)
        static const std::vector<SegmentDef>& futureSegments();

        /// 获取期货板块统计 (假数据, 按交易所统计)
        std::vector<MarketStats> getFutureSegmentStats() const;

        /// 自选板块索引
        static const r_int32 WATCHLIST_SEG = 7;
        /// ETF板块索引
        static const r_int32 ETF_SEG = 5;
        /// 可转债板块索引
        static const r_int32 CONV_BOND_SEG = 6;
        /// 期货自选板块索引
        static const r_int32 FUTURE_WATCHLIST_SEG = 7;

    private:
        CMarketStatsCollector();
        ~CMarketStatsCollector();

        // 板块定义
        static std::vector<SegmentDef> s_segments;
        // 期货板块定义 (按交易所)
        static std::vector<SegmentDef> s_futureSegments;

        // 涨跌停价表: key -> {limitUp, limitDown}
        std::unordered_map<r_uint64, std::pair<double, double> > m_limitPrices;

        // 自选键集合 (m_cacheMutex 保护)
        std::unordered_set<r_uint64> m_watchlistKeys;

        // 本地价格缓存 (异步线程读写, m_cacheMutex 保护)
        mutable std::mutex m_cacheMutex;
        std::unordered_map<r_uint64, tks::CStockInstrumentPricePtr> m_prices;
        MarketStats m_stats;                    // 全市场
        std::vector<MarketStats> m_segmentStats; // 分板块 (与 s_segments 一一对应)

        // 价格订阅连接
        boost::signals2::connection m_priceConn;
        // 自选变更连接
        boost::signals2::connection m_watchlistConn;
        // 合约列表变更连接
        boost::signals2::connection m_instrumentsConn;

        // strand: 串行化异步处理 (替代 std::thread detach)
        tku::CStrandPtr m_pStrand;

        // IO线程回调: 仅 copy + post, 不持锁不计算
        void onPriceChanged(const std::vector<tks::CStockInstrumentPricePtr>& prices);

        // 重建涨跌停价表 (合约列表变更时调用)
        void rebuildLimitPrices();

        // 异步处理: 增量更新 stats
        void processBatch(std::vector<tks::CStockInstrumentPricePtr> prices);

        // 初始快照: 从 CQuotePriceCenter 缓存全量取一次
        void initialSnapshot();

        // 增量统计: 加/减单只股票的贡献 (同时更新全市场 + 分板块 + 自选)
        void addContribution(const tks::CStockInstrumentPricePtr& p);
        void undoContribution(const tks::CStockInstrumentPricePtr& p);

        // 自选板块增量: 仅更新 segment[WATCHLIST_SEG]
        void addWatchlistContribution(const tks::CStockInstrumentPricePtr& p);
        void undoWatchlistContribution(const tks::CStockInstrumentPricePtr& p);

        // 自选变更回调
        void onWatchlistChanged(const std::vector<r_uint64>& newKeys);

        // 判断股票属于哪个板块 (返回板块索引, -1=不属于任何跟踪板块)
        static r_int32 segmentIndex(tkq::TKSecuClass securityID);

        // 涨跌幅分桶
        static r_int32 distBucket(double dRate, bool bLimitUp, bool bLimitDown);
    };
}

#endif // __TKD_BUFFERIX_CMARKETSTATSCOLLECTOR_H__
