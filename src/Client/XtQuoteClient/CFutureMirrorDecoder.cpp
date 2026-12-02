/**
 *  CFutureMirrorDecoder.cpp — 期货镜像全推数据解码器实现
 *
 *  包装 CMirrorDecoder 进行基础解码，将 CStockInstrumentPrice 转换为 CFutureInstrumentPrice。
 *  期货特有字段（持仓量/结算价/虚实度等）的完整映射待后续实现。
 *
 *  @since  2026-11-30
 */

#include "CFutureMirrorDecoder.h"
#include "CMirrorDecoder.h"
#include "XtMetaDef.h"

#include <Quote/tks_QuoteStructs.h>

namespace tksc
{
    CFutureMirrorDecoder::CFutureMirrorDecoder()
        : m_pInnerDecoder(boost::make_shared<CMirrorDecoder>())
    {
    }

    bool CFutureMirrorDecoder::isInitialized() const
    {
        return m_pInnerDecoder->isInitialized();
    }

    std::unordered_map<r_uint64, tks::CFutureInstrumentPricePtr>
    CFutureMirrorDecoder::decode(const std::string& strMarket, const jsoncons::json& params)
    {
        std::unordered_map<r_uint64, tks::CFutureInstrumentPricePtr> outPrices;

        // 委托内部股票解码器进行基础解码
        std::unordered_map<r_uint64, tks::CStockInstrumentPricePtr> stockPrices =
            m_pInnerDecoder->decode(strMarket, params);

        // 转换为期货价格
        for (const std::pair<const r_uint64, tks::CStockInstrumentPricePtr>& kv : stockPrices)
        {
            outPrices[kv.first] = convertPrice(kv.second);
        }

        return outPrices;
    }

    tks::CFutureInstrumentPricePtr CFutureMirrorDecoder::convertPrice(
        const tks::CStockInstrumentPricePtr& pStockPrice) const
    {
        tks::CFutureInstrumentPricePtr pFuture = boost::make_shared<tks::CFutureInstrumentPrice>();
        if (!pStockPrice || !pFuture)
        {
            return pFuture;
        }

        // 复制 CInstrumentPrice 字段 (operator= 为空，需逐字段复制)
        pFuture->m_stock             = pStockPrice->m_stock;
        pFuture->m_dLastPrice        = pStockPrice->m_dLastPrice;
        pFuture->m_dUpDownRate       = pStockPrice->m_dUpDownRate;
        pFuture->m_dUpDown           = pStockPrice->m_dUpDown;
        pFuture->m_dLowestPrice      = pStockPrice->m_dLowestPrice;
        pFuture->m_dHighestPrice     = pStockPrice->m_dHighestPrice;
        pFuture->m_dOpenPrice        = pStockPrice->m_dOpenPrice;
        pFuture->m_dVolume           = pStockPrice->m_dVolume;
        pFuture->m_dAmount           = pStockPrice->m_dAmount;
        pFuture->m_dBidPrice1        = pStockPrice->m_dBidPrice1;
        pFuture->m_dBidVolume1       = pStockPrice->m_dBidVolume1;
        pFuture->m_dBidPrice2        = pStockPrice->m_dBidPrice2;
        pFuture->m_dBidVolume2       = pStockPrice->m_dBidVolume2;
        pFuture->m_dBidPrice3        = pStockPrice->m_dBidPrice3;
        pFuture->m_dBidVolume3       = pStockPrice->m_dBidVolume3;
        pFuture->m_dBidPrice4        = pStockPrice->m_dBidPrice4;
        pFuture->m_dBidVolume4       = pStockPrice->m_dBidVolume4;
        pFuture->m_dBidPrice5        = pStockPrice->m_dBidPrice5;
        pFuture->m_dBidVolume5       = pStockPrice->m_dBidVolume5;
        pFuture->m_dAskPrice1        = pStockPrice->m_dAskPrice1;
        pFuture->m_dAskVolume1       = pStockPrice->m_dAskVolume1;
        pFuture->m_dAskPrice2        = pStockPrice->m_dAskPrice2;
        pFuture->m_dAskVolume2       = pStockPrice->m_dAskVolume2;
        pFuture->m_dAskPrice3        = pStockPrice->m_dAskPrice3;
        pFuture->m_dAskVolume3       = pStockPrice->m_dAskVolume3;
        pFuture->m_dAskPrice4        = pStockPrice->m_dAskPrice4;
        pFuture->m_dAskVolume4       = pStockPrice->m_dAskVolume4;
        pFuture->m_dAskPrice5        = pStockPrice->m_dAskPrice5;
        pFuture->m_dAskVolume5       = pStockPrice->m_dAskVolume5;

        // 期货特有字段 (持仓量/前结算/结算价/昨持仓/虚实度/预估结算/涨跌停板)
        // 当前从基础解码结果中未提取，留为默认值
        // TODO: 后续从 CMirrorDecoder 的原始字段映射中提取期货特有字段
        // 持仓量("3")、前结算("4")、今结算("b")、估结算("q")

        return pFuture;
    }
}
