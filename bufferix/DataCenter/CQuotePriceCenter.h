/****************************************************************************
 *  @brief  ：行情价格中心 — 管理全部价格数据 + 订阅式分发
 *           CXtQuoteClient 全推写入, UI 面板按过滤条件订阅 (分类/自选/全部)
 *  @author  hxp
 *  @date   : 2026.11.20
 *  @notices：
 *     - 1.0：从 CInstrumentCenter 分离价格管理, 支持订阅式分发
 ****************************************************************************/

#ifndef __TKD_BUFFERIX_CQUOTEPRICECENTER_H__
#define __TKD_BUFFERIX_CQUOTEPRICECENTER_H__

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
    TK_CLS_PTR_DECL(CQuotePriceCenterPrivate);

    /// 行情价格中心
    /// - 存储全部价格数据 (来自 CXtQuoteClient 全推)
    /// - UI 面板按过滤条件订阅: 分类(沪A/深A/...) / 自选股列表 / 全部
    /// - setPrices 时按订阅过滤, 只推送匹配的变更价格给订阅者
    class DLL_TRANS_DATACENTER CQuotePriceCenter : public tku::CAutoSingletonT<CQuotePriceCenter>
    {
        TK_CLS_IMPL_DECL(CQuotePriceCenterPrivate, CQuotePriceCenter)
    public:
        CQuotePriceCenter();
        virtual ~CQuotePriceCenter();

        /// 订阅全部价格变更
        boost::signals2::connection connectPriceChanged(
            std::function<void(const std::vector<tks::CStockInstrumentPricePtr>&)> slot);

        /// 按分类订阅价格变更 (只推送匹配分类的价格)
        boost::signals2::connection connectPriceChanged(
            tkq::TKSecuClass categoryFilter,
            std::function<void(const std::vector<tks::CStockInstrumentPricePtr>&)> slot);

        /// 按股票列表订阅价格变更 (只推送指定股票的价格)
        boost::signals2::connection connectPriceChanged(
            const std::vector<r_uint64>& stockKeys,
            std::function<void(const std::vector<tks::CStockInstrumentPricePtr>&)> slot);

        /// 批量更新价格 (合并到存储, 然后按订阅过滤分发)
        /// changedPrices: 本次变更的价格 (仅变更部分, 非全量)
        void updatePrices(const unordered_map<r_uint64, tks::CStockInstrumentPricePtr>& changedPrices);

        /// 读取单个价格
        tks::CStockInstrumentPricePtr getPrice(r_uint64 uKey) const;

        /// 按交易所+代码读取价格 (内部计算hash key)
        tks::CStockInstrumentPricePtr getPrice(const std::string& strMarket, const std::string& strCode) const;

        /// 价格总数
        r_int32 getPriceCount() const;

        /// 清除全部价格数据 (交易日切换时调用, UI 会收到空价格推送)
        void clearAllPrices();

        /// 仅清除股票价格 (股票交易日切换时调用, 不影响期货)
        void clearStockPrices();

        /// 仅清除期货价格 (期货交易日切换时调用, 不影响股票)
        void clearFuturePrices();

        // ── 期货价格存储 (独立于股票) ────────────────────────────────
        void updateFuturePrices(const unordered_map<r_uint64, tks::CFutureInstrumentPricePtr>& changedPrices);
        tks::CFutureInstrumentPricePtr getFuturePrice(r_uint64 uKey) const;
        tks::CFutureInstrumentPricePtr getFuturePrice(const std::string& strMarket, const std::string& strCode) const;
        boost::signals2::connection connectFuturePriceChanged(
            std::function<void(const std::vector<tks::CFutureInstrumentPricePtr>&)> slot);
        r_int32 getFuturePriceCount() const;
    };
}

#endif // __TKD_BUFFERIX_CQUOTEPRICECENTER_H__
