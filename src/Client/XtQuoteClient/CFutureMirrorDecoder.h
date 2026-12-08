/**
 *  CFutureMirrorDecoder.h — XtServer 期货镜像全推数据解码器
 *
 *  包装 CMirrorDecoder，输出 CFutureInstrumentPricePtr。
 *  解码管线与股票相同 (zlib→BSON→p4delta)，区别在于：
 *    - 期货特有字段映射：持仓量("3")、前结算("4")、今结算("b")、估结算("q")
 *    - 输出类型为 CFutureInstrumentPrice (继承自 CInstrumentPrice)
 *
 *  隔离原则：股票 CMirrorDecoder 完全独立，互不影响。
 *
 *  @since  2026-11-30
 */
#ifndef __TKSC_XTQUOTECLIENT_CFUTUREMIRRORDECODER_H__
#define __TKSC_XTQUOTECLIENT_CFUTUREMIRRORDECODER_H__

#include <jsoncons/json.hpp>
#include <utils/Func/CTypes.h>
#include <Quote/tks_QuoteStructs_Def.h>
#include <boost/shared_ptr.hpp>
#include <string>
#include <unordered_map>
#include <mutex>

namespace tksc
{
    class CMirrorDecoder;

    /// 期货镜像解码器 — 包装 CMirrorDecoder，输出 CFutureInstrumentPricePtr
    class CFutureMirrorDecoder
    {
    public:
        CFutureMirrorDecoder();

        /// 解码 B/T 推送格式，输出期货价格
        std::unordered_map<r_uint64, tks::CFutureInstrumentPricePtr> decode(
            const std::string& strMarket, const jsoncons::json& params);

        bool isInitialized() const;

        /// per-decoder 互斥锁 (CXtQuoteClient 缩小 WriteLock 范围用)
        mutable std::mutex m_decodeMutex;

    private:
        /// 内部复用股票解码器进行基础解码
        boost::shared_ptr<CMirrorDecoder> m_pInnerDecoder;

        /// 将股票价格转换为期货价格 (复制基类字段)
        tks::CFutureInstrumentPricePtr convertPrice(
            const tks::CStockInstrumentPricePtr& pStockPrice) const;
    };
}

#endif // __TKSC_XTQUOTECLIENT_CFUTUREMIRRORDECODER_H__
