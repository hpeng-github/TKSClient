#ifndef __TKD_BUFFERIX_CFUTURESTATSCOLLECTOR_H__
#define __TKD_BUFFERIX_CFUTURESTATSCOLLECTOR_H__

#include "CMarketStatsCollector.h"  // MarketStats, SegmentDef
#include <Quote/tks_QuoteStructs_Def.h>
#include <quoter/SecurityCategory.h>
#include <utils/Concurrency/CStrand.h>

#include <boost/signals2.hpp>
#include <functional>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace tkd
{
    /// 期货市场统计采集器 — 独立于 CMarketStatsCollector
    /// 订阅期货全推价格, 增量统计, 异步线程处理
    /// 使用期货适用的涨跌幅分布区间 (1%/2%/4%)
    class DLL_TRANS_DATACENTER CFutureStatsCollector
    {
    public:
        static CFutureStatsCollector* instance();

        /// 初始化: 订阅期货价格变更, 订阅自选变更, 异步投递初始快照
        void init();

        /// 获取全市场统计 (线程安全, 返回 copy)
        MarketStats getStats() const;

        /// 获取分板块统计 (含自选)
        std::vector<MarketStats> getSegmentStats() const;

        /// 获取期货板块定义列表 (按交易所)
        static const std::vector<SegmentDef>& segments();

        /// 板块索引常量
        static const r_int32 SEG_ALL          = 0;
        static const r_int32 SEG_CFFEX        = 1;  // 中金所
        static const r_int32 SEG_SHFE         = 2;  // 上期所
        static const r_int32 SEG_DCE          = 3;  // 大商所
        static const r_int32 SEG_CZCE         = 4;  // 郑商所
        static const r_int32 SEG_INE          = 5;  // 能源中心
        static const r_int32 SEG_GFEX         = 6;  // 广期所
        static const r_int32 WATCHLIST_SEG    = 7;  // 自选

    private:
        CFutureStatsCollector();
        ~CFutureStatsCollector();

        // 板块定义 (按交易所)
        static std::vector<SegmentDef> s_segments;

        // 自选键集合 (m_cacheMutex 保护)
        std::unordered_set<r_uint64> m_watchlistKeys;

        // 本地价格缓存 (异步线程读写, m_cacheMutex 保护)
        mutable std::mutex m_cacheMutex;
        std::unordered_map<r_uint64, tks::CFutureInstrumentPricePtr> m_prices;
        MarketStats m_stats;                    // 全市场
        std::vector<MarketStats> m_segmentStats; // 分板块

        // 价格订阅连接
        boost::signals2::connection m_priceConn;
        // 自选变更连接
        boost::signals2::connection m_watchlistConn;
        // 合约列表变更连接
        boost::signals2::connection m_instrumentsConn;

        // strand: 串行化异步处理
        tku::CStrandPtr m_pStrand;

        // IO线程回调: 仅 copy + post
        void onPriceChanged(const std::vector<tks::CFutureInstrumentPricePtr>& prices);

        // 异步处理: 增量更新 stats
        void processBatch(std::vector<tks::CFutureInstrumentPricePtr> prices);

        // 初始快照: 从 CQuotePriceCenter 期货缓存全量取一次
        void initialSnapshot();

        // 增量统计: 加/减单只期货的贡献 (同时更新全市场 + 分板块 + 自选)
        void addContribution(const tks::CFutureInstrumentPricePtr& p);
        void undoContribution(const tks::CFutureInstrumentPricePtr& p);

        // 自选板块增量
        void addWatchlistContribution(const tks::CFutureInstrumentPricePtr& p);
        void undoWatchlistContribution(const tks::CFutureInstrumentPricePtr& p);

        // 自选变更回调
        void onWatchlistChanged(const std::vector<r_uint64>& newKeys);

        // 判断期货属于哪个交易所板块 (返回板块索引, -1=不属于)
        static r_int32 segmentIndex(tkq::TKSecuClass securityID);

        // 期货涨跌幅分桶 (区间: 1%/2%/4%)
        static r_int32 distBucket(double dRate, bool bLimitUp, bool bLimitDown);
    };
}

#endif // __TKD_BUFFERIX_CFUTURESTATSCOLLECTOR_H__
