/**
 *  CMirrorDecoder.cpp — XtServer 镜像全推数据解码器实现
 *
 *  对齐 demo XtDecompress3000/XtDecompress 的解压逻辑:
 *    1. 从 params["B"] 提取 zlib 压缩字节
 *    2. zlib uncompress → 内层 BSON 字节
 *    3. jsoncons bson::decode_bson → JSON 对象
 *    4. 全量 (含 "F"): 解析字段元数据(name/bInc/b64/refField) + 解压全量列 + 缓存快照
 *       增量 (无 "F"): 复制快照 + 按字段级 bInc 标志做 += 累加或 = 替换
 *    5. 转换为 CStockInstrumentPrice
 *
 *  @since  2026-11-20
 */

#include "CMirrorDecoder.h"
#include "XtMetaDef.h"

#include <jsoncons/json.hpp>
#include <jsoncons_ext/bson/bson.hpp>
#include <utils/Log/CLogCenter.h>
#include <quoter/QuoteFunc.h>
#include <Quote/tks_QuoteStructs.h>

// Qt6Core 导出 zlib 函数带 z_ 前缀
#define uncompress z_uncompress
#include <zlib.h>

#include <DataCenter/CInstrumentCenter.h>
#include "p4delta/p4delta.h"

#include <cstring>
#include <cstdio>
#include <cmath>

namespace tksc
{
    using json = jsoncons::json;

    // ── Xt 协议常量 ──
    static constexpr const char* XT_KEY_BIN          = "B";
    static constexpr const char* XT_KEY_META_INFO    = "F";
    static constexpr const char* XT_KEY_CONTENT      = "C";
    static constexpr const char* XT_KEY_FIELDS       = "fields";
    static constexpr const char* XT_KEY_CONTENT_SIZE = "SIZE";
    static constexpr const char* XT_KEY_CODELEN      = "CODELEN";

    // ── p4delta 字段类型 (对齐 demo MetaType.h) ──
    static constexpr r_int32 XT_FIELD_TYPE_INT32  = 1;
    static constexpr r_int32 XT_FIELD_TYPE_INT64  = 2;
    static constexpr r_int32 XT_FIELD_TYPE_DOUBLE = 3;

    // ── 已知字段名 (对齐 demo MetaType.h META_FIELD_L1_*) ──
    static constexpr const char* FN_LAST_PRICE  = "0";  // 最新价 (DOUBLE)
    static constexpr const char* FN_VOLUME      = "1";  // 成交量 (INT64)
    static constexpr const char* FN_AVG_PRICE   = "2";  // 均价 (DOUBLE, amount/vol编码)
    static constexpr const char* FN_OPEN_INT    = "3";  // 持仓量 (INT64)
    static constexpr const char* FN_AMOUNT2     = "i";  // 成交额(保留百位, 还原×100)
    static constexpr const char* FN_OPEN        = "8";  // 开盘价 (DOUBLE)
    static constexpr const char* FN_HIGH        = "9";  // 最高价 (DOUBLE)
    static constexpr const char* FN_LOW         = "a";  // 最低价 (DOUBLE)
    static constexpr const char* FN_LAST_CLOSE  = "c";  // 前收价 (DOUBLE)
    static constexpr const char* FN_BID_PRICE   = "d";  // 申买价 (多档 DOUBLE)
    static constexpr const char* FN_BID_VOLUME  = "e";  // 申买量 (多档 INT64)
    static constexpr const char* FN_ASK_PRICE   = "f";  // 申卖价 (多档 DOUBLE)
    static constexpr const char* FN_ASK_VOLUME  = "g";  // 申卖量 (多档 INT64)

    CMirrorDecoder::CMirrorDecoder()
        : m_size(5)
        , m_nPT(10000)
        , m_bHasFieldInfo(false)
    {

    }

    // ═══════════════════════════════════════════════════════════════════
    //  zlib 解压 (保持不变)
    // ═══════════════════════════════════════════════════════════════════

    bool CMirrorDecoder::zlibDecompress(const r_uint8* pSrc, r_uint32 nSrcLen,
                                        std::vector<r_uint8>& outBuf)
    {
        static const char ZIP_HEADER[] = "ZiPeDiT";
        static const r_uint32 ZIP_HEADER_LEN = 7;

        const r_uint8* pZlibData = pSrc;
        r_uint32 nZlibLen = nSrcLen;

        if (nSrcLen >= ZIP_HEADER_LEN &&
            std::memcmp(pSrc, ZIP_HEADER, ZIP_HEADER_LEN) == 0)
        {
            pZlibData = pSrc + ZIP_HEADER_LEN;
            nZlibLen = nSrcLen - ZIP_HEADER_LEN;
        }

        if (nZlibLen == 0)
            return false;

        r_uint32 nOutCap = nZlibLen * 4;
        if (nOutCap < 1024)
            nOutCap = 1024;

        for (r_int32 retry = 0; retry < 4; ++retry)
        {
            outBuf.resize(nOutCap);
            uLongf nOutLen = nOutCap;
            r_int32 nRet = uncompress(outBuf.data(), &nOutLen, pZlibData, nZlibLen);
            if (nRet == Z_OK)
            {
                outBuf.resize(nOutLen);
                return true;
            }
            if (nRet == Z_BUF_ERROR)
            {
                nOutCap *= 4;
                continue;
            }
            LOGE("[DECODE] zlibDecompress: zlib error={}, zlibLen={}", nRet, nZlibLen);
            return false;
        }
        return false;
    }

    // ═══════════════════════════════════════════════════════════════════
    //  p4delta 列解压 V32
    //
    //  和 demo 完全一致的调用:
    //    V32: decompressNewLenT<r_int32>
    //    V64: decompressP4deltaLen<r_int64>
    //
    //  jsoncons BSON 不含 subtype 字节 (源码确认 bson_parser.hpp:602-621)
    //  我们服务器全量用 new_t 格式, 增量可能用 new_len_t/64_len_t 格式
    //  所以先试 demo 的函数, 不行再回退 decompressNewT
    // ═══════════════════════════════════════════════════════════════════

    bool CMirrorDecoder::decompressV32(const json& content, const std::string& fieldName,
                                       std::vector<r_int32>& outVec)
    {
        if (!content.contains(fieldName) || !content[fieldName].is_byte_string())
            return false;

        jsoncons::byte_string_view bsv = content[fieldName].as_byte_string_view();
        r_uint32 nLen = static_cast<r_uint32>(bsv.size());
        if (nLen < 12)
            return false;

        // padded buffer (jsoncons 不含 subtype, offset=0 即可)
        std::vector<r_uint8> padded(nLen + 4096, 0);
        memcpy(padded.data(), bsv.data(), nLen);
        const r_uint8* pData = padded.data();

        // 方法1: decompressNewT (我们服务器全量用此格式, 先试避免误读)
        {
            r_uint16 src_len16 = *reinterpret_cast<const r_uint16*>(pData + 4);
            r_uint8 ext_len8 = pData[8];
            r_uint32 count = (src_len16 << 4) + ((ext_len8 >> 4) & 15);
            if (count > 0 && count <= 1000000)
            {
                outVec.assign(count * 2, 0);
                r_uint32 dlen = 0;
                p4delta::decompressNewT<r_int32>(pData, nLen, outVec.data(), dlen);
                if (dlen > 0 && dlen <= count * 2)
                {
                    outVec.resize(dlen);
                    return true;
                }
            }
        }

        // 方法2: decompressNewLenT (demo 做法, 增量数据可能用此格式)
        {
            r_uint32 count = p4delta::decompressNewLenT<r_int32>(pData);
            if (count > 0 && count <= 1000000 && count <= nLen)
            {
                outVec.resize(count, 0);
                r_uint32 dlen = 0;
                p4delta::decompressNewLenT<r_int32>(pData, nLen, outVec.data(), dlen, outVec.size());
                if (dlen > 0)
                {
                    outVec.resize(dlen);
                    return true;
                }
            }
        }

        return false;
    }

    // ═══════════════════════════════════════════════════════════════════
    //  p4delta 列解压 V64 — 对齐 demo decompressV64
    //  v64: decompressP4deltaLen<r_int64>
    //  回退: decompressNewLenT → decompressNewT
    // ═══════════════════════════════════════════════════════════════════

    bool CMirrorDecoder::decompressV64(const json& content, const std::string& fieldName,
                                       std::vector<r_int64>& outVec)
    {
        if (!content.contains(fieldName) || !content[fieldName].is_byte_string())
            return false;

        jsoncons::byte_string_view bsv = content[fieldName].as_byte_string_view();
        r_uint32 nLen = static_cast<r_uint32>(bsv.size());
        if (nLen < 12)
            return false;

        // padded buffer (jsoncons 不含 subtype, offset=0)
        std::vector<r_uint8> padded(nLen + 4096, 0);
        memcpy(padded.data(), bsv.data(), nLen);
        const r_uint8* pData = padded.data();

        // 方法1: decompressNewT (我们服务器全量用此格式, 先试避免误读)
        {
            r_uint16 src_len16 = *reinterpret_cast<const r_uint16*>(pData + 4);
            r_uint8 ext_len8 = pData[8];
            r_uint32 count = (src_len16 << 4) + ((ext_len8 >> 4) & 15);
            if (count > 0 && count <= 1000000)
            {
                outVec.assign(count * 2, 0);
                r_uint32 dlen = 0;
                p4delta::decompressNewT<r_int64>(pData, nLen, outVec.data(), dlen);
                if (dlen > 0 && dlen <= count * 2)
                {
                    outVec.resize(dlen);
                    return true;
                }
            }
        }

        // 方法2: decompressP4deltaLen (demo 做法, 增量数据可能用此格式)
        {
            r_uint32 count = p4delta::decompressP4deltaLen<r_int64>(pData);
            if (count > 0 && count <= 1000000 && count <= nLen)
            {
                outVec.resize(count, 0);
                r_uint32 dlen = 0;
                p4delta::decompressP4deltaLen<r_int64>(pData, nLen, outVec.data(), dlen, outVec.size());
                if (dlen > 0)
                {
                    outVec.resize(dlen);
                    return true;
                }
            }
        }

        return false;
    }

    // ═══════════════════════════════════════════════════════════════════
    //  IDs 解压 (兼容 32/64 位, 保留旧逻辑)
    // ═══════════════════════════════════════════════════════════════════

    bool CMirrorDecoder::decompressIDs(const json& content, std::vector<r_int64>& outIds,
                                       r_uint32 nExpectCount)
    {
        if (!content.contains("I") || !content["I"].is_byte_string())
            return false;

        // 先试 V32 (demo 用 decompressV32 解 IDs, 内部有头格式校验)
        {
            std::vector<r_int32> v32;
            if (decompressV32(content, "I", v32) && !v32.empty())
            {
                outIds.resize(v32.size());
                for (size_t i = 0; i < v32.size(); ++i)
                    outIds[i] = v32[i];
                return true;
            }
        }

        // 回退: V64 (内部有头格式校验)
        if (decompressV64(content, "I", outIds) && !outIds.empty())
            return true;

        LOGW("[DECODE] decompressIDs: all methods failed");
        return false;
    }

    // ═══════════════════════════════════════════════════════════════════
    //  decompressField — 按 b64 选择 V32 或 V64 (Bug 7)
    //  b64=true:  V64 (decompressP4deltaLen / decompressNewT)
    //  b64=false: V32 (decompressNewLenT / decompressNewT), 结果转 r_int64
    // ═══════════════════════════════════════════════════════════════════

    bool CMirrorDecoder::decompressField(const FieldInfo& fi, const json& content,
                                         std::vector<r_int64>& out64,
                                         std::vector<r_int32>& out32)
    {
        if (fi.b64)
        {
            return decompressV64(content, fi.name, out64);
        }
        else
        {
            bool bOk = decompressV32(content, fi.name, out32);
            if (bOk && !out32.empty())
            {
                out64.resize(out32.size());
                for (size_t k = 0; k < out32.size(); ++k)
                    out64[k] = static_cast<r_int64>(out32[k]);
            }
            return bOk;
        }
    }

    // ═══════════════════════════════════════════════════════════════════
    //  restoreInvalid — 无效值检查 (Bug 10)
    //  当 raw tick == INVALID_TICK (-5000) 时, 价格无效, 返回 0
    // ═══════════════════════════════════════════════════════════════════

    double CMirrorDecoder::restoreInvalid(r_int64 tickVal, double dPT)
    {
        if (tickVal == INVALID_TICK)
            return 0;
        return static_cast<double>(tickVal) * dPT;
    }

    // ═══════════════════════════════════════════════════════════════════
    //  decode 入口 (保持不变)
    // ═══════════════════════════════════════════════════════════════════

    std::unordered_map<r_uint64, tks::CStockInstrumentPricePtr> CMirrorDecoder::decode(
        const std::string& strMarket, const json& params)
    {
        std::unordered_map<r_uint64, tks::CStockInstrumentPricePtr> result;

        if (!params.contains(XT_KEY_BIN) || !params[XT_KEY_BIN].is_byte_string())
        {
            LOGE("[DECODE] decode: no 'B' byte_string in params");
            return result;
        }

        jsoncons::byte_string_view bsv = params[XT_KEY_BIN].as_byte_string_view();
        if (bsv.size() == 0)
            return result;

        // zlib 解压
        std::vector<r_uint8> bsonBuf;
        if (!zlibDecompress(bsv.data(), static_cast<r_uint32>(bsv.size()), bsonBuf))
        {
            LOGE("[DECODE] decode: zlib failed, market={}", strMarket);
            return result;
        }

        // BSON 解析
        json bsonObj;
        try
        {
            jsoncons::byte_string_view view(bsonBuf.data(), bsonBuf.size());
            bsonObj = jsoncons::bson::decode_bson<json>(view);
        }
        catch (const std::exception& e)
        {
            LOGE("[DECODE] decode: decode_bson failed: {}", e.what());
            return result;
        }

        bool bHasF = bsonObj.contains(XT_KEY_META_INFO);

        // 全量 or 增量
        if (bHasF)
        {
            try
            {
                decodeFull(strMarket, bsonObj, result);
            }
            catch (const std::exception& e)
            {
                LOGE("[DECODE] decode: decodeFull exception: {}", e.what());
            }
        }
        else
        {
            if (!m_bHasFieldInfo)
            {
                return result;
            }
            decodeInc(strMarket, bsonObj, result);
        }

        return result;
    }

    // ═══════════════════════════════════════════════════════════════════
    //  applyFields — 对齐 demo handler 循环
    //  bIncremental=false: 全量/新股票, 所有字段直接赋值 (bInc=false)
    //  bIncremental=true:  增量, 按字段级 field.bInc 决定累加/替换 (Bug 1)
    //
    //  修复清单:
    //    Bug 1:  按字段级 bInc 决定累加/替换 (不再全局 bUseFieldInc)
    //    Bug 2:  增量模式循环所有 m_size 档位 (不再只更新 level 0)
    //    Bug 3:  成交额 ×100 因子 (amount = tick * dPT * vol * 100)
    //    Bug 4:  增量成交额: 累积 raw tick 到 snap.m_nAmountPriceTick, 再计算 amount
    //    Bug 6:  delta-from-any refField (不再只处理 refField=="a")
    //    Bug 10: INVALID_TICK (-5000) 检查
    // ═══════════════════════════════════════════════════════════════════

    void CMirrorDecoder::applyFields(bool bIncremental, r_int64 id, r_int32 index,
                                     StockSnap& snap, tks::CStockInstrumentPricePtr& ptrPrice,
                                     const std::map<std::string, std::vector<r_int32> >& v32Map,
                                     const std::map<std::string, std::vector<r_int64> >& v64Map)
    {
        // 全部 per-stock 状态直接从 snap 取 (一次 find 搞定)
        double dPT = snap.m_dPT;
        double dLastClose = snap.m_dLastClose;

        // Bug 5: 档位数来自 m_size (从 F["N"] 解析), 限制为 CStockInstrumentPrice 的 5 档
        r_int32 nLevels = (m_size < 5) ? m_size : 5;

        // 全量模式: 初始化买卖盘为 0 (CStockInstrumentPrice 不保证零初始化)
        if (!bIncremental)
        {
            ptrPrice->m_dBidPrice1 = 0; ptrPrice->m_dBidPrice2 = 0;
            ptrPrice->m_dBidPrice3 = 0; ptrPrice->m_dBidPrice4 = 0;
            ptrPrice->m_dBidPrice5 = 0;
            ptrPrice->m_dBidVolume1 = 0; ptrPrice->m_dBidVolume2 = 0;
            ptrPrice->m_dBidVolume3 = 0; ptrPrice->m_dBidVolume4 = 0;
            ptrPrice->m_dBidVolume5 = 0;
            ptrPrice->m_dAskPrice1 = 0; ptrPrice->m_dAskPrice2 = 0;
            ptrPrice->m_dAskPrice3 = 0; ptrPrice->m_dAskPrice4 = 0;
            ptrPrice->m_dAskPrice5 = 0;
            ptrPrice->m_dAskVolume1 = 0; ptrPrice->m_dAskVolume2 = 0;
            ptrPrice->m_dAskVolume3 = 0; ptrPrice->m_dAskVolume4 = 0;
            ptrPrice->m_dAskVolume5 = 0;
            ptrPrice->m_dAmount = 0;
        }

        // 买卖盘指针
        double* pBidP[5] = {&ptrPrice->m_dBidPrice1, &ptrPrice->m_dBidPrice2,
                            &ptrPrice->m_dBidPrice3, &ptrPrice->m_dBidPrice4, &ptrPrice->m_dBidPrice5};
        double* pBidV[5] = {&ptrPrice->m_dBidVolume1, &ptrPrice->m_dBidVolume2,
                            &ptrPrice->m_dBidVolume3, &ptrPrice->m_dBidVolume4, &ptrPrice->m_dBidVolume5};
        double* pAskP[5] = {&ptrPrice->m_dAskPrice1, &ptrPrice->m_dAskPrice2,
                            &ptrPrice->m_dAskPrice3, &ptrPrice->m_dAskPrice4, &ptrPrice->m_dAskPrice5};
        double* pAskV[5] = {&ptrPrice->m_dAskVolume1, &ptrPrice->m_dAskVolume2,
                            &ptrPrice->m_dAskVolume3, &ptrPrice->m_dAskVolume4, &ptrPrice->m_dAskVolume5};

        // 成交额追踪 (Bug 3 & 4)
        // field "2": 存储 amount / (dPT * volume * 100) 的 tick 值
        //   全量: amount = tick * dPT * volume * 100
        //   增量: snap.m_nAmountPriceTick += delta_tick; amount = snap.m_nAmountPriceTick * dPT * volume * 100
        // field "i": 存储 amount / 100 的 tick 值
        //   全量: amount = tick * 100
        //   增量: amount += delta_tick * 100
        r_int64 avgPriceTickAbs = 0;     // field "2": 绝对值 (raw tick)
        r_int64 avgPriceTickDelta = 0;   // field "2": 增量 delta (raw tick)
        bool bHasAvgPrice = false;
        bool bAvgPriceInc = false;

        double amountDirectAbs = 0;      // field "i": 绝对值 (已 ×100)
        double amountDirectDelta = 0;    // field "i": 增量 delta (已 ×100)
        bool bHasAmountDirect = false;
        bool bAmountDirectInc = false;

        for (const FieldInfo& field : m_fields)
        {
            const std::string& name = field.name;

            // Bug 1: 按字段级 bInc 决定累加/替换
            // bIncremental=false (全量): bInc 始终 false → 直接赋值
            // bIncremental=true  (增量): bInc = field.bInc → 该字段是否为增量
            bool bInc = bIncremental ? field.bInc : false;

            // 查找字段数据
            std::map<std::string, std::vector<r_int64> >::const_iterator it = v64Map.find(name);
            if (it == v64Map.end() || index >= (r_int32)it->second.size())
                continue;
            r_int64 tickVal = it->second[index];

            // Bug 6: delta-from-any refField — 查找参考字段的 raw tick 值
            r_int64 nRef = 0;
            if (!field.refField.empty())
            {
                std::map<std::string, std::vector<r_int64> >::const_iterator refIt = v64Map.find(field.refField);
                if (refIt != v64Map.end() && index < (r_int32)refIt->second.size())
                    nRef = refIt->second[index];
            }

            // ── delta-from-other 价格字段 (lastPrice "0", open "8", high "9") ──
            // 全量: price = (nRef + tickVal) * dPT
            // 增量+bInc:    price += tickVal * dPT  (不加 nRef, 纯 delta)
            // 增量+!bInc:   price = (nRef + tickVal) * dPT  (绝对值, 需 nRef)
            if (name == FN_LAST_PRICE)  // "0"
            {
                // Bug 10: 无效值检查
                if (tickVal == INVALID_TICK)
                    continue;
                if (bInc)
                    ptrPrice->m_dLastPrice += tickVal * dPT;
                else
                    ptrPrice->m_dLastPrice = (nRef + tickVal) * dPT;
            }
            else if (name == FN_OPEN)  // "8"
            {
                if (tickVal == INVALID_TICK)
                    continue;
                if (bInc)
                    ptrPrice->m_dOpenPrice += tickVal * dPT;
                else
                    ptrPrice->m_dOpenPrice = (nRef + tickVal) * dPT;
            }
            else if (name == FN_HIGH)  // "9"
            {
                if (tickVal == INVALID_TICK)
                    continue;
                if (bInc)
                    ptrPrice->m_dHighestPrice += tickVal * dPT;
                else
                    ptrPrice->m_dHighestPrice = (nRef + tickVal) * dPT;
            }
            // ── 绝对值价格字段 (low "a", lastClose "c") ──
            // 这些字段没有 refField, 直接 tickVal * dPT
            else if (name == FN_LOW)  // "a"
            {
                // Bug 10: restoreInvalid 返回 0 表示无效
                double val = restoreInvalid(tickVal, dPT);
                if (bInc)
                    ptrPrice->m_dLowestPrice += val;
                else
                    ptrPrice->m_dLowestPrice = val;
            }
            else if (name == FN_LAST_CLOSE)  // "c"
            {
                double val = restoreInvalid(tickVal, dPT);
                if (bInc)
                    dLastClose += val;
                else
                    dLastClose = val;
            }
            // ── 成交额字段 "2" — amount/(dPT*vol*100) 编码的 tick 值 ──
            else if (name == FN_AVG_PRICE)  // "2"
            {
                if (bInc)
                    avgPriceTickDelta += tickVal;
                else
                    avgPriceTickAbs = tickVal;
                bHasAvgPrice = true;
                bAvgPriceInc = bInc;
            }
            // ── 成交额字段 "i" — amount/100 编码的 tick 值 ──
            else if (name == FN_AMOUNT2)  // "i"
            {
                double val = static_cast<double>(tickVal) * 100.0;
                if (bInc)
                    amountDirectDelta += val;
                else
                    amountDirectAbs = val;
                bHasAmountDirect = true;
                bAmountDirectInc = bInc;
            }
            // ── 成交量 (INT64) ──
            else if (name == FN_VOLUME)  // "1"
            {
                double val = static_cast<double>(tickVal);
                if (bInc)
                    ptrPrice->m_dVolume += val;
                else
                    ptrPrice->m_dVolume = val;
            }
            // ── NewMirror 交错格式: 字段 "d" 包含 [bidP,askP,bidV,askV] × N档 ──
            // packSize=4, 每只股票占 PACK * nLevels 个元素
            // Level 0: 绝对值; Level j>0: 价格=前档±delta, 量=绝对值
            else if (name == FN_BID_PRICE)  // "d"
            {
                const r_int32 PACK = 4;    // bidP, askP, bidV, askV
                const r_int32 STRIDE = PACK * nLevels;

                r_int32 base = index * STRIDE;

                if (bInc)
                {
                    // Bug 2: 增量模式循环所有档位 (不再只更新 level 0)
                    for (r_int32 lv = 0; lv < nLevels; ++lv)
                    {
                        r_int32 off = base + lv * PACK;
                        if (off + PACK > (r_int32)it->second.size())
                            break;
                        *pBidP[lv] += restoreInvalid(it->second[off + 0], dPT);
                        *pAskP[lv] += restoreInvalid(it->second[off + 1], dPT);
                        *pBidV[lv] += static_cast<double>(it->second[off + 2]);
                        *pAskV[lv] += static_cast<double>(it->second[off + 3]);
                    }
                }
                else
                {
                    // 全量: 解码全部 nLevels 档
                    if (base + STRIDE <= (r_int32)it->second.size())
                    {
                        r_int64 bidP = it->second[base + 0];
                        r_int64 askP = it->second[base + 1];

                        *pBidP[0] = restoreInvalid(bidP, dPT);
                        *pAskP[0] = restoreInvalid(askP, dPT);
                        *pBidV[0] = static_cast<double>(it->second[base + 2]);
                        *pAskV[0] = static_cast<double>(it->second[base + 3]);

                        for (r_int32 lv = 1; lv < nLevels; ++lv)
                        {
                            r_int32 off = base + lv * PACK;
                            bidP -= it->second[off + 0];  // 买价递减
                            askP += it->second[off + 1];  // 卖价递增
                            *pBidP[lv] = restoreInvalid(bidP, dPT);
                            *pAskP[lv] = restoreInvalid(askP, dPT);
                            *pBidV[lv] = static_cast<double>(it->second[off + 2]);
                            *pAskV[lv] = static_cast<double>(it->second[off + 3]);
                        }
                    }
                }
            }
            // 其他字段 (stockStatus "h", openInt "3", PE2 "7", iopv "n", priceEx "j" 等) 忽略
        }

        // ── 成交额结算 (Bug 3 & 4) ──
        // field "i" 优先 (非零时覆盖), field "2" 回退
        double amountDirectVal = bAmountDirectInc ? amountDirectDelta : amountDirectAbs;
        if (bHasAmountDirect && amountDirectVal != 0)
        {
            if (bAmountDirectInc)
                ptrPrice->m_dAmount += amountDirectDelta;
            else
                ptrPrice->m_dAmount = amountDirectAbs;
        }
        else if (bHasAvgPrice)
        {
            if (bAvgPriceInc)
            {
                // Bug 4: 累积 raw tick 到 snap.m_nAmountPriceTick, 再用最新 volume 计算 amount
                snap.m_nAmountPriceTick += avgPriceTickDelta;
                if (ptrPrice->m_dVolume > 0)
                    ptrPrice->m_dAmount = static_cast<double>(snap.m_nAmountPriceTick) * dPT * ptrPrice->m_dVolume * 100.0;
            }
            else
            {
                // Bug 3: amount = field2_tick * dPT * volume * 100
                snap.m_nAmountPriceTick = avgPriceTickAbs;
                if (ptrPrice->m_dVolume > 0)
                    ptrPrice->m_dAmount = static_cast<double>(avgPriceTickAbs) * dPT * ptrPrice->m_dVolume * 100.0;
            }
        }

        // 更新 lastClose 缓存
        snap.m_dLastClose = dLastClose;

        // 计算 upDown
        if (dLastClose > 0)
        {
            ptrPrice->m_dUpDown = ptrPrice->m_dLastPrice - dLastClose;
            ptrPrice->m_dUpDownRate = (ptrPrice->m_dUpDown / dLastClose) * 100.0;
        }
    }

    // ═══════════════════════════════════════════════════════════════════
    //  decodeFull — 对齐 demo doDecompressFull
    //  全量快照: 解析元数据 → 解压所有列 → 创建 CStockInstrumentPrice → 缓存
    //
    //  修复清单:
    //    Bug 1:  "f" → bInc (不再 isFloat)
    //    Bug 5:  "N" → m_size (不再 "gear" → m_gear)
    //    Bug 7:  "h" → b64, 使用 decompressField 选择 V32/V64
    //    字段分组: m_fieldsFirst (无 refField) + m_fieldsSecond (有 refField)
    // ═══════════════════════════════════════════════════════════════════

    bool CMirrorDecoder::decodeFull(const std::string& strMarket, const json& bsonObj,
                                    std::unordered_map<r_uint64, tks::CStockInstrumentPricePtr>& outPrices)
    {
        const json& info = bsonObj[XT_KEY_META_INFO];
        const json& content = bsonObj[XT_KEY_CONTENT];

        // ── 1. 解析字段元数据 ──
        // 服务器发 {"n":"0","f":true,"i":"a","h":false} 格式:
        //   n = 字段名, f = bInc (是否增量), i = 参考字段, h = b64 (是否64位)
        m_fields.clear();
        m_fieldsFirst.clear();
        m_fieldsSecond.clear();
        if (info.contains(XT_KEY_FIELDS) && info[XT_KEY_FIELDS].is_array())
        {
            for (const json& f : info[XT_KEY_FIELDS].array_range())
            {
                FieldInfo fi;
                if (f.is_object())
                {
                    fi.name = f.contains("n") ? f["n"].as<std::string>() : "";
                    // Bug 1: "f" = bInc (是否增量), 非 isFloat
                    fi.bInc = f.contains("f") ? f["f"].as<bool>() : false;
                    // Bug 7: "h" = b64 (是否64位解压)
                    fi.b64 = f.contains("h") ? f["h"].as<bool>() : false;
                    // "i" = 参考字段名 (delta-from-other)
                    fi.refField = f.contains("i") ? f["i"].as<std::string>() : "";
                }
                else if (f.is_string())
                {
                    fi.name = f.as<std::string>();
                }
                if (!fi.name.empty())
                {
                    // 字段分组: 无 refField → first, 有 refField → second
                    if (fi.refField.empty())
                        m_fieldsFirst.push_back(fi);
                    else
                        m_fieldsSecond.push_back(fi);
                }
            }
        }

        // 合并: m_fields = m_fieldsFirst + m_fieldsSecond
        m_fields = m_fieldsFirst;
        m_fields.insert(m_fields.end(), m_fieldsSecond.begin(), m_fieldsSecond.end());

        if (m_fields.empty())
        {
            LOGE("[DECODE] decodeFull: no fields metadata, cannot decode");
            return false;
        }

        // ── 2. 解析 PT (价格乘数) ──
        if (info.contains("PT"))
            m_nPT = info["PT"].as<r_int64>();

        // Bug 5: 解析 "N" → m_size (不再 "gear" → m_gear)
        m_size = info.contains("N") ? info["N"].as<r_int32>() : 5;

        // ── 3. 解析 code 映射 ──
        bool bCodeToInt = false;
        char cFormat[32] = "%06d";
        if (info.contains(XT_KEY_CODELEN))
        {
            bCodeToInt = true;
            r_int32 nCodeLen = info[XT_KEY_CODELEN].as<r_int32>();
            std::snprintf(cFormat, sizeof(cFormat), "%%0%dd", nCodeLen);
        }

        // ── 4. 解压 IDs ──
        r_uint32 codeSize = content.contains(XT_KEY_CONTENT_SIZE)
            ? content[XT_KEY_CONTENT_SIZE].as<r_uint32>() : 0;
        if (codeSize == 0)
        {
            LOGE("[DECODE] decodeFull: SIZE=0");
            return false;
        }

        std::vector<r_int64> vIds;
        if (!decompressIDs(content, vIds, codeSize))
        {
            LOGE("[DECODE] decodeFull: IDs decompress failed");
            return false;
        }
        r_uint32 idCount = static_cast<r_uint32>(vIds.size());
        // 校验: idCount 应该与 codeSize 一致
        if (idCount != codeSize)
        {
            LOGE("[DECODE] decodeFull: idCount={} != codeSize={}, offset misread", idCount, codeSize);
            return false;
        }
        LOGI("[DECODE] decodeFull: market={} codeSize={} idCount={}", strMarket, codeSize, idCount);

        // ── 5. 解压 P 列 (per-stock priceTick) ──
        m_vPriceTicks.clear();
        if (content.contains("P"))
            decompressV64(content, "P", m_vPriceTicks);

        // ── 6. 解压所有字段列 (Bug 7: 使用 decompressField 按 b64 选择 V32/V64) ──
        std::map<std::string, std::vector<r_int32> > v32Map;
        std::map<std::string, std::vector<r_int64> > v64Map;

        for (const FieldInfo& field : m_fields)
        {
            std::vector<r_int64> out64;
            std::vector<r_int32> out32;
            if (decompressField(field, content, out64, out32) && !out64.empty())
                v64Map[field.name] = std::move(out64);
            // ref 字段 (i/v/k/l 等) 可能不在 content 中, demo 同样静默跳过
        }

        // ── 7. 构建 CStockInstrumentPrice (对齐 demo doDecompressFull 循环) ──
        m_idToKey.clear();
        m_snapMap.clear();

        char cBuf[32];
        for (r_uint32 i = 0; i < idCount; ++i)
        {
            r_int64 id = vIds[i];

            // 创建 StockSnap, 缓存 per-id priceTick (增量推送时按 id 取, 不依赖 index 位置)
            StockSnap& snap = m_snapMap[id];
            if (!m_vPriceTicks.empty() && i < m_vPriceTicks.size() && m_nPT > 0)
                snap.m_dPT = static_cast<double>(m_vPriceTicks[i]) / static_cast<double>(m_nPT);

            // code 字符串
            std::string strCode;
            if (bCodeToInt)
            {
                std::snprintf(cBuf, sizeof(cBuf), cFormat, static_cast<r_int32>(id));
                strCode = cBuf;
            }
            else
            {
                std::snprintf(cBuf, sizeof(cBuf), "%lld", static_cast<r_int64>(id));
                strCode = cBuf;
            }

            r_uint64 uKey = tkq::stockHash(strMarket, strCode);
            m_idToKey[id] = uKey;

            // 创建 CStockInstrumentPrice
            tks::CStockInstrumentPricePtr ptrPrice = boost::make_shared<tks::CStockInstrumentPrice>();
            ptrPrice->m_stock.m_strExchangeID = strMarket;
            ptrPrice->m_stock.m_strInstrumentID = strCode;

            // 从合约信息赋值分类ID和名称
            tks::CStockInstrumentDetailPtr ptrIns = tkd::CInstrumentCenter::instance()->getInstrument(uKey);
            if (ptrIns)
            {
                ptrPrice->m_stock.m_uSecurityID = ptrIns->m_stock.m_uSecurityID;
                ptrPrice->m_stock.m_strInstrumentName = ptrIns->m_stock.m_strInstrumentName;
            }

            // 应用字段 (全量: bIncremental=false)
            applyFields(false, id, static_cast<r_int32>(i), snap, ptrPrice, v32Map, v64Map);

            // 如果 lastClose 没有从字段获取, 用合约信息的前收价
            if (snap.m_dLastClose <= 0 && ptrIns && ptrIns->m_dPrevClosePrice > 0)
            {
                snap.m_dLastClose = ptrIns->m_dPrevClosePrice;
                ptrPrice->m_dUpDown = ptrPrice->m_dLastPrice - ptrIns->m_dPrevClosePrice;
                ptrPrice->m_dUpDownRate = (ptrPrice->m_dUpDown / ptrIns->m_dPrevClosePrice) * 100.0;
            }

            // 缓存快照 (对齐 demo m_mapQuoterAll[code] = quoterInfo)
            snap.m_pPrice = ptrPrice;

            outPrices[uKey] = ptrPrice;
        }

        m_bHasFieldInfo = true;
        return true;
    }

    // ═══════════════════════════════════════════════════════════════════
    //  decodeInc — 对齐 demo doDecompressInc
    //  增量推送: 复制快照 → 按字段级 bInc 累加/替换 → 更新缓存
    //
    //  修复清单:
    //    Bug 7: 使用 decompressField 按 b64 选择 V32/V64
    //    Bug 4: snap.m_nAmountPriceTick 跨增量累积 (不在 decodeInc 中清除)
    // ═══════════════════════════════════════════════════════════════════

    bool CMirrorDecoder::decodeInc(const std::string& strMarket, const json& bsonObj,
                                   std::unordered_map<r_uint64, tks::CStockInstrumentPricePtr>& outPrices)
    {
        const json& content = bsonObj[XT_KEY_CONTENT];

        r_uint32 codeSize = content.contains(XT_KEY_CONTENT_SIZE)
            ? content[XT_KEY_CONTENT_SIZE].as<r_uint32>() : 0;
        if (codeSize == 0)
            return false;

        // IDs
        std::vector<r_int64> vIds;
        if (!decompressIDs(content, vIds, codeSize))
        {
            LOGE("[DECODE] decodeInc: IDs decompress failed");
            return false;
        }
        r_uint32 idCount = static_cast<r_uint32>(vIds.size());

        // 解压所有字段列 (Bug 7: 使用 decompressField 按 b64 选择 V32/V64)
        std::map<std::string, std::vector<r_int32> > v32Map;
        std::map<std::string, std::vector<r_int64> > v64Map;

        for (const FieldInfo& field : m_fields)
        {
            std::vector<r_int64> out64;
            std::vector<r_int32> out32;
            if (decompressField(field, content, out64, out32) && !out64.empty())
                v64Map[field.name] = std::move(out64);
        }

        // 遍历每条记录 (对齐 demo doDecompressInc 循环)
        // 注意: ptrPrice 更新在循环后批量执行, 避免同一条推送内重复累加
        std::unordered_map<r_int64, tks::CStockInstrumentPricePtr> newPriceMap;

        for (r_uint32 i = 0; i < idCount; ++i)
        {
            r_int64 id = vIds[i];

            // 查找缓存快照 (一次 find 取全部状态: ptrPrice + dPT + dLastClose + nAmountPriceTick)
            std::unordered_map<r_int64, StockSnap>::iterator snapIt = m_snapMap.find(id);
            tks::CStockInstrumentPricePtr ptrPrice;

            if (snapIt != m_snapMap.end())
            {
                StockSnap& snap = snapIt->second;

                // 已知股票: 复制上次快照 (对齐 demo makeQuoter)
                ptrPrice = boost::make_shared<tks::CStockInstrumentPrice>(*snap.m_pPrice);

                // 按字段级 bInc 标志应用 (Bug 1: bIncremental=true)
                applyFields(true, id, static_cast<r_int32>(i), snap, ptrPrice, v32Map, v64Map);
            }
            else
            {
                // 新股票 (增量推送中首次出现): 创建新 snap, bIncremental=false
                std::unordered_map<r_int64, r_uint64>::const_iterator keyIt = m_idToKey.find(id);
                if (keyIt == m_idToKey.end())
                    continue;

                StockSnap& snap = m_snapMap[id];

                ptrPrice = boost::make_shared<tks::CStockInstrumentPrice>();
                ptrPrice->m_stock.m_strExchangeID = strMarket;

                tks::CStockInstrumentDetailPtr ptrIns = tkd::CInstrumentCenter::instance()->getInstrument(keyIt->second);
                if (ptrIns)
                {
                    ptrPrice->m_stock.m_strInstrumentID = ptrIns->m_stock.m_strInstrumentID;
                    ptrPrice->m_stock.m_strInstrumentName = ptrIns->m_stock.m_strInstrumentName;
                    ptrPrice->m_stock.m_uSecurityID = ptrIns->m_stock.m_uSecurityID;
                }

                applyFields(false, id, static_cast<r_int32>(i), snap, ptrPrice, v32Map, v64Map);
            }

            // 存入本地 map (批量更新, 避免同一条推送内重复累加)
            newPriceMap[id] = ptrPrice;

            // 输出
            std::unordered_map<r_int64, r_uint64>::const_iterator keyIt = m_idToKey.find(id);
            if (keyIt != m_idToKey.end())
                outPrices[keyIt->second] = ptrPrice;
        }

        // 批量更新快照 ptrPrice (对齐 demo m_mapQuoterInc = m_mapQuoterAll)
        for (std::pair<const r_int64, tks::CStockInstrumentPricePtr>& kv : newPriceMap)
            m_snapMap[kv.first].m_pPrice = kv.second;

        return true;
    }
}
