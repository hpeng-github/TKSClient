/**
 *  CFutureMirrorDecoder.cpp — 期货镜像全推数据解码器实现
 *
 *  包装 CMirrorDecoder 进行基础解码 (zlib+p4delta 解压 + 公共字段映射)，
 *  再从 StockSnap::rawFields 提取期货特有字段:
 *    "3" → 持仓量 (openInterest, 直接 int)
 *    "4" → 昨结算 (preSettlementPrice, tickVal × priceTick)
 *    "b" → 今结算 (settlementPrice, tickVal × priceTick)
 *    "q" → 估结算 (estimateSettlementPrice, tickVal × priceTick)
 *
 *  涨跌停价不从镜像数据解码, 由 CInstrumentCenter 合约列表提供。
 *
 *  @since  2026-11-30
 */

#include "CFutureMirrorDecoder.h"
#include "CMirrorDecoder.h"
#include "XtMetaDef.h"

#include <Quote/tks_QuoteStructs.h>
#include <DataCenter/CInstrumentCenter.h>
#include <utils/Log/CLogCenter.h>
#include <utils/Func/commonFunc.h>

namespace tksc
{
    // 无效值标记 (对齐 demo: invalid = -5000)
    static constexpr r_int32 INVALID_TICK = -5000;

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

        // 1. 委托内部股票解码器进行基础解码
        std::unordered_map<r_uint64, tks::CStockInstrumentPricePtr> stockPrices =
            m_pInnerDecoder->decode(strMarket, params);

        // 2. 合并遍历: 从 snap 提取期货特有字段 → 转换价格 → 填充 → 输出
        const std::unordered_map<r_int64, CMirrorDecoder::StockSnap>& snapMap = m_pInnerDecoder->getSnapMap();
        const std::unordered_map<r_uint64, r_int64>& keyToId = m_pInnerDecoder->getKeyToId();

        for (const std::pair<const r_uint64, tks::CStockInstrumentPricePtr>& kv : stockPrices)
        {
            // 从 snap 提取期货特有字段
            double dOpenInterest = 0;
            double dPreSettlement = 0;
            double dSettlement = 0;
            double dEstSettlement = 0;

            std::unordered_map<r_uint64, r_int64>::const_iterator idIt = keyToId.find(kv.first);
            if (idIt != keyToId.end())
            {
                std::unordered_map<r_int64, CMirrorDecoder::StockSnap>::const_iterator snapIt = snapMap.find(idIt->second);
                if (snapIt != snapMap.end())
                {
                    const CMirrorDecoder::StockSnap& snap = snapIt->second;
                    double dPT = snap.m_dPT;

                    if (snap.rawFields.bHasOI)
                        dOpenInterest = static_cast<double>(snap.rawFields.nOpenInterest);
                    if (snap.rawFields.bHasPreSettle && snap.rawFields.nLastSettlement != INVALID_TICK)
                        dPreSettlement = static_cast<double>(snap.rawFields.nLastSettlement) * dPT;
                    if (snap.rawFields.bHasSettle && snap.rawFields.nSettlement != INVALID_TICK)
                        dSettlement = static_cast<double>(snap.rawFields.nSettlement) * dPT;
                    if (snap.rawFields.bHasEstSettle && snap.rawFields.nEstSettlement != INVALID_TICK)
                        dEstSettlement = static_cast<double>(snap.rawFields.nEstSettlement) * dPT;
                }
            }

            // 转换为期货价格
            tks::CFutureInstrumentPricePtr pFuture = convertPrice(kv.second);

            // 填充期货特有字段
            pFuture->m_dOpenInterest = dOpenInterest;
            if (dPreSettlement > 0)
                pFuture->m_dPreSettlementPrice = dPreSettlement;
            if (dSettlement > 0)
                pFuture->m_dSettlementPrice = dSettlement;
            if (dEstSettlement > 0)
                pFuture->m_dEstimateSettlementPrice = dEstSettlement;

            // 涨跌停价 + 分类信息: 从合约列表获取
            tks::CFutureInstrumentDetailPtr ptrDetail =
                tkd::CInstrumentCenter::instance()->getFutureInstrument(kv.first);
            if (ptrDetail)
            {
                pFuture->m_stock.m_uSecurityID = ptrDetail->m_stock.m_uSecurityID;
                pFuture->m_stock.m_strInstrumentName = ptrDetail->m_stock.m_strInstrumentName;
                pFuture->m_dUpperLimitPrice = ptrDetail->m_dLimitUpPrice;
                pFuture->m_dLowerLimitPrice = ptrDetail->m_dLimitDownPrice;
                // 昨结算无效时用合约列表的前结算价补 (未推送时值为 max_double, 不是 0)
                if (tku::isInvalidValue(pFuture->m_dPreSettlementPrice) || pFuture->m_dPreSettlementPrice <= 0)
                    pFuture->m_dPreSettlementPrice = ptrDetail->m_dPrevSettlementPrice;
                // 涨跌/涨跌幅无效时 (服务器未推前收价), 用昨结算价补算
                if (tku::isInvalidValue(pFuture->m_dUpDown) &&
                    !tku::isInvalidValue(pFuture->m_dPreSettlementPrice) && pFuture->m_dPreSettlementPrice > 0 &&
                    !tku::isInvalidValue(pFuture->m_dLastPrice) && pFuture->m_dLastPrice > 0)
                {
                    pFuture->m_dUpDown = pFuture->m_dLastPrice - pFuture->m_dPreSettlementPrice;
                    pFuture->m_dUpDownRate = (pFuture->m_dUpDown / pFuture->m_dPreSettlementPrice) * 100.0;
                }
            }

            outPrices[kv.first] = pFuture;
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

        // 复制 CInstrument 字段 (operator= 已由生成器修复)
        pFuture->m_stock = pStockPrice->m_stock;

        // 复制 CInstrumentPrice 公共字段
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

        return pFuture;
    }
}
