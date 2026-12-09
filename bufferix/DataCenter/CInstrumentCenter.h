/****************************************************************************
 *  @brief  ：合约中心
 *  @author  hxp
 *  @date   : 2025.07.10
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKD_BUFFERIX_CINSTRUMENTCENTER_H__
#define __TKD_BUFFERIX_CINSTRUMENTCENTER_H__

#include <utils/Template/CAutoSingletonT.h>
#include <utils/Func/commonFunc.h>
#include <utils/Func/CTypes.h>
#include <Quote/tks_QuoteStructs_Def.h>
#include <quoter/SecurityCategory.h>
#include <functional>
#include <boost/signals2.hpp>
#include <vector>

namespace tkd
{
    /// 请求统计项
    struct DLL_TRANS_DATACENTER SRequestStat
    {
        string      strName;        // 请求名称
        r_int32         nCount = 0;     // 返回条数
        r_int64     nTimeMs = 0;    // 耗时(ms)
        r_int64     nTimestamp = 0; // 完成时间戳
    };

    TK_CLS_PTR_DECL(CInstrumentCenterPrivate);

    class DLL_TRANS_DATACENTER CInstrumentCenter : public tku::CAutoSingletonT<CInstrumentCenter>
    {
        TK_CLS_IMPL_DECL(CInstrumentCenterPrivate, CInstrumentCenter)
    public:
        CInstrumentCenter();
        virtual ~CInstrumentCenter();

        void setInstruments(const unordered_map<r_uint64, tks::CStockInstrumentDetailPtr>& instruments);

        /// 连接合约列表变更信号 (setInstruments 完成后触发, 调用方线程)
        boost::signals2::connection connectInstrumentsChanged(std::function<void()> slot);

        tks::CStockInstrumentDetailPtr getInstrument(r_uint64 uKey) const;
        tks::CStockInstrumentDetailPtr getInstrument(const string& strMarket, const string& strCode) const;

        /// 获取合约列表快照（线程安全，返回 immutable shared_ptr，持有期间不会被写操作影响）
        boost::shared_ptr<const unordered_map<r_uint64, tks::CStockInstrumentDetailPtr> > getInstruments() const;

        /// 按分类过滤获取合约列表 (预分桶索引, 无需遍历全部)
        /// filter==0 返回全部; 三字段全非零 O(1); 只 majorKind 非零 O(1); 部分字段 O(桶大小)
        boost::shared_ptr<const std::vector<tks::CStockInstrumentDetailPtr> > getInstrumentsByCategory(tkq::TKSecuClass filter) const;

        // ── 期货合约存储 (独立于股票, 互不影响) ────────────────────────
        void setFutureInstruments(const unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr>& instruments);
        tks::CFutureInstrumentDetailPtr getFutureInstrument(r_uint64 uKey) const;
        tks::CFutureInstrumentDetailPtr getFutureInstrument(const string& strMarket, const string& strCode) const;
        boost::shared_ptr<const unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> > getFutureInstruments() const;
        /// 按交易所获取期货合约列表 (预分桶, 无需遍历全部交易所)
        boost::shared_ptr<const std::vector<tks::CFutureInstrumentDetailPtr> > getFutureInstrumentsByExchange(const std::string& strExchange) const;
        boost::signals2::connection connectFutureInstrumentsChanged(std::function<void()> slot);
        r_int32 getFutureInstrumentCount() const;

        // ── ETF 申赎清单 (独立存储, 不覆盖合约列表) ────────────────────
        void setETFList(const string& strMarket, const unordered_map<r_uint64, tks::CETFDetailPtr>& etfList);
        /// 连接 ETF 数据变更信号 (notifyETFDataChanged 触发)
        boost::signals2::connection connectETFDataChanged(std::function<void()> slot);
        /// 通知 ETF 数据变更 (setETFList + setETFComponentsBatch 完成后调用一次)
        void notifyETFDataChanged();
        tks::CETFDetailPtr getETFDetail(r_uint64 uKey) const;
        tks::CETFDetailPtr getETFDetail(const string& strMarket, const string& strCode) const;
        boost::shared_ptr<const unordered_map<r_uint64, tks::CETFDetailPtr> > getETFDetails() const;

        // ── ETF 成分股 (从申赎清单 field 13 MEM_INFO 解析) ──────────────
        // 现金替代标志 (协议 rpc_Enums.h XT_REPLACE_FLAG_*, 值为字符 '0'-'8')
        enum ECashSubFlag : r_int32
        {
            CASH_SUB_UNKNOWN        = -1,  // 未知
            CASH_SUB_FORBID         = '0', // 禁止现金替代（必须有股票）
            CASH_SUB_ENABLE         = '1', // 允许现金替代（先用股票，不足用现金）
            CASH_SUB_REQUIRED       = '2', // 必须现金替代
            CASH_SUB_NO_SH_FILL     = '3', // 非沪市退补现金替代
            CASH_SUB_NO_SH_REQ      = '4', // 非沪市必须现金替代
            CASH_SUB_NO_SH_SZ_FILL  = '5', // 非沪深退补现金替代
            CASH_SUB_NO_SH_SZ_REQ   = '6', // 非沪深必须现金替代
            CASH_SUB_HK_FILL        = '7', // 港市退补现金替代
            CASH_SUB_HK_REQ         = '8', // 港市必须现金替代
        };

        struct SETFComponentStock
        {
            string strCode;           // 成分股代码
            string strName;           // 成分股名称
            string strMarket;         // 成分股市场 (SH/SZ)
            r_int32    nVolume = 0;       // 成分股数量 (手)
            r_int32    nCashSubFlag = CASH_SUB_UNKNOWN; // 现金替代标志 (ECashSubFlag)
        };
        /// 批量设置 ETF 成分股 (一次加锁, 替代循环中逐条调 setETFComponents)
        void setETFComponentsBatch(const unordered_map<r_uint64, vector<SETFComponentStock> >& allComponents);
        /// 获取 ETF 的成分股列表
        vector<SETFComponentStock> getETFComponents(r_uint64 uETFKey) const;
        /// 获取全部 ETF 成分股快照 (缓存序列化用)
        boost::shared_ptr<const unordered_map<r_uint64, vector<SETFComponentStock> > > getAllETFComponents() const;
        /// 反向查询: 包含指定股票的 ETF 列表
        vector<r_uint64> getETFsByStock(r_uint64 uStockKey) const;
        /// 判断指定股票是否为某 ETF 的成分股
        bool isETFComponent(r_uint64 uStockKey) const;

        void setKLineDatas(const unordered_map<r_uint64, map<r_int32, tks::CDailyKLinePtr> >& klines);
        map<r_int32, tks::CDailyKLinePtr> getKLine(r_uint64 uKey) const;
        map<r_int32, tks::CDailyKLinePtr> getKLine(const string& strMarket, const string& strCode) const;

        /// 日线增量合并 (不替换已有数据, 按 tradeDate 合并到已有 map)
        /// 适用于 K线推送场景: 收到增量日线后合并到缓存
        void updateDailyKLines(const unordered_map<r_uint64, map<r_int32, tks::CDailyKLinePtr> >& klines);

        // ── 分时K线存储 (1分钟K线, proxy集中行情) ──────────────────────
        /// 设置分时K线 (替换该 stock 的全部分时数据)
        void setTimeShareKLine(r_uint64 uKey, const vector<tks::CTimeShareKLinePtr>& klines);
        /// 追加/合并分时K线 (按 m_nTime 去重, 保持时间有序)
        void updateTimeShareKLine(r_uint64 uKey, const vector<tks::CTimeShareKLinePtr>& klines);
        vector<tks::CTimeShareKLinePtr> getTimeShareKLine(r_uint64 uKey) const;
        vector<tks::CTimeShareKLinePtr> getTimeShareKLine(const string& strMarket, const string& strCode) const;

        /// 连接分时K线变更信号 (setTimeShareKLine/updateTimeShareKLine 完成后触发)
        /// slot 参数: (uKey, market, code)
        boost::signals2::connection connectTimeShareKLine(
            std::function<void(r_uint64, const string&, const string&)> slot);

        /// 连接日线K线变更信号 (setKLineDatas/updateDailyKLines 完成后触发)
        /// slot 参数: uKey
        boost::signals2::connection connectDailyKLineChanged(std::function<void(r_uint64)> slot);

        void setStockTradeDates(const set<r_int64>& tradeDates);
        set<r_int64> getStockTradeDates() const;
        r_int64 getMaxStockTradeDate() const;       // 股票最大交易日
        void setMaxStockTradeDate(r_int64 nDate);

        /// 连接股票交易日变更信号
        /// slot 参数: nDate
        boost::signals2::connection connectStockTradeDateChanged(std::function<void(r_int64)> slot);

        /// 通知股票交易日变更
        void notifyStockTradeDateChanged(r_int64 nDate);

        // ── 期货交易日 (独立于股票, 期货有夜盘, 交易日划分不同) ──
        void setFutureTradeDates(const set<r_int64>& tradeDates);
        set<r_int64> getFutureTradeDates() const;
        r_int64 getMaxFutureTradeDate() const;  // 期货最大交易日
        boost::signals2::connection connectFutureTradeDateChanged(std::function<void(r_int64)> slot);
        void notifyFutureTradeDateChanged(r_int64 nDate);

        // ── 全局最大交易日 (取股票/期货中最大的, 用于全局UI) ──
        r_int64 getMaxGlobalTradeDate() const;
        boost::signals2::connection connectGlobalTradeDateChanged(std::function<void(r_int64)> slot);

        /// 连接分时订阅请求信号 (UI 层经此请求订阅/退订, Client 层接信号执行)
        /// slot 参数: (strMarket, strCode, bSubscribe=true订阅/false退订)
        boost::signals2::connection connectSubscribeTimeShare(std::function<void(const string&, const string&, bool)> slot);
        /// 订阅/退订某合约分时 (emit 信号, 由 Client 层执行实际订阅)
        void subscribeTimeShare(const string& strMarket, const string& strCode, bool bSubscribe);

        /// 连接日线请求信号 (UI 层经此请求日线数据, Client 层接信号执行网络请求)
        /// slot 参数: (strMarket, strCode, nStartDate, nEndDate)
        boost::signals2::connection connectRequestDailyKLine(
            std::function<void(const string&, const string&, r_int64, r_int64)> slot);
        /// 请求某合约日线数据 (emit 信号, 由 Client 层执行 requestByCount)
        void requestDailyKLine(const string& strMarket, const string& strCode, r_int64 nStartDate, r_int64 nEndDate);

        /// 连接日线订阅信号 (UI 层经此请求订阅/退订, Client 层接信号执行)
        /// slot 参数: (strMarket, strCode, bSubscribe=true订阅/false退订)
        boost::signals2::connection connectSubscribeDailyKLine(std::function<void(const string&, const string&, bool)> slot);
        /// 订阅/退订某合约日线 (emit 信号, 由 Client 层执行实际订阅)
        void subscribeDailyKLine(const string& strMarket, const string& strCode, bool bSubscribe);

        // ── 请求统计 ────────────────────────────────────────────────
        void recordRequestStat(const string& strName, r_int32 nCount, r_int64 nTimeMs);
        std::vector<SRequestStat> getRequestStats() const;
        r_int32 getInstrumentCount() const;
        r_int32 getETFCount() const;
        r_int32 getKLineCount() const;
        /// 获取某合约日线数据条数 (不拷贝 map, 比 getKLine().size() 高效)
        r_int32 getKLineCount(r_uint64 uKey) const;
        r_int32 getTimeShareKLineCount() const;

    private:
    };
}
#endif // __TKD_BUFFERIX_CINSTRUMENTCENTER_H__