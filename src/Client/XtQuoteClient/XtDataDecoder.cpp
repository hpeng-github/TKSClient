/**
 *  XtDataDecoder.cpp — XtServer 压缩行情数据解码器实现
 *
 *  实现 XtDataDecoder.h 声明的解码接口, 完整流程:
 *    1. 从 resp[XT_RSP_ZLIB] 提取 zlib 压缩字节
 *    2. zlib uncompress 还原内层 BSON 字节
 *    3. BSON 流式解析 (零拷贝, 直接提取字段二进制指针)
 *    4. 逐字段 p4delta 解压 (5 种格式自动分派)
 *    5. 列式转行式, 返回 {"C": [行对象,...]} JSON
 *
 *  精度规则 (与 p4deltaApi.cpp 压缩端匹配):
 *    INT32   — 原始值, 不乘精度
 *    INT64   — 原始值, 不乘精度 (压缩时截断为 int32)
 *    DOUBLE  — vData[i] * precision (压缩时除以精度)
 *    DOUBLE+tail — (vData[i] << 20) + vTail[i] (成交额移位拼接)
 *
 *  @author  hxp
 *  @since   2026-11-16
 */

#include "XtDataDecoder.h"
#include "XtMetaDef.h"

#include <jsoncons/json.hpp>
#include <jsoncons_ext/bson/bson.hpp>

#include <utils/Log/CLogCenter.h>

// Qt6Core 导出 zlib 函数带 z_ 前缀, 通过宏映射为标准名
#define uncompress z_uncompress
#include <zlib.h>

#include "p4delta/p4delta.h"

#include <string>
#include <vector>
#include <cstring>
#include <chrono>
#include <functional>

namespace tksc
{
    using json = jsoncons::json;

    // ── 字段列缓存 (解压期间暂存每个字段的列数据) ──────────────────────
    struct FieldDataCache
    {
        std::string                 strName;       // "M" 字段名
        r_int32                     nType;         // "T" 类型 (FieldType 枚举值)
        double                      dPrecision;    // "P" 精度
        std::vector<r_int32>        vData;         // "D" 主数据列
        std::vector<r_int32>        vDataIndex;    // "I" 索引列 (向量类型)
        std::vector<r_int32>        vDataTail;     // "at" 尾数列 (成交额)
        std::vector<std::string>    vDataStr;      // "S" 字符串列
        bool                        bHasTail;      // 是否带成交额尾数
        r_uint32                    nCurrentIndex; // 向量类型游标

        FieldDataCache()
            : nType(0), dPrecision(1.0), bHasTail(false), nCurrentIndex(0) {}
    };

    // ====================================================================
    //  BSON 流式解析器 (零拷贝, 替换 jsoncons decode_bson)
    //  BSON 格式: int32 size + [type + cstring key + value] + 0x00
    //  内层结构: {"D": [{ "M","T","P","DS","D","at","I","IS","S" }, ...]}
    // ====================================================================
    namespace
    {
        // 读取小端 int32
        inline r_int32 bsonReadI32(const r_uint8* p)
        {
            return static_cast<r_int32>(p[0])
                 | (static_cast<r_int32>(p[1]) << 8)
                 | (static_cast<r_int32>(p[2]) << 16)
                 | (static_cast<r_int32>(p[3]) << 24);
        }

        // 读取小端 uint32
        inline r_uint32 bsonReadU32(const r_uint8* p)
        {
            return static_cast<r_uint32>(p[0])
                 | (static_cast<r_uint32>(p[1]) << 8)
                 | (static_cast<r_uint32>(p[2]) << 16)
                 | (static_cast<r_uint32>(p[3]) << 24);
        }

        // 读取 cstring 长度 (不含 0x00 终止符)
        inline r_uint32 bsonCStrLen(const r_uint8* p, const r_uint8* pEnd)
        {
            const r_uint8* pStart = p;
            while (p < pEnd && *p != 0) ++p;
            return static_cast<r_uint32>(p - pStart);
        }

        // BSON 元素类型
        enum BsonType : r_uint8
        {
            BSON_DOUBLE   = 0x01,
            BSON_STRING   = 0x02,
            BSON_DOCUMENT = 0x03,
            BSON_ARRAY    = 0x04,
            BSON_BINARY   = 0x05,
            BSON_BOOL     = 0x08,
            BSON_INT32    = 0x10,
            BSON_INT64    = 0x12,
        };

        // 跳过一个 BSON 元素的 value (已读过 type 和 key)
        void bsonSkipValue(const r_uint8*& p, const r_uint8* pEnd, r_uint8 type)
        {
            switch (type)
            {
            case BSON_DOUBLE: case BSON_INT64:   p += 8;  break;
            case BSON_STRING:
            {
                r_uint32 len = bsonReadU32(p); p += 4;
                p += len; // string bytes + 0x00
            } break;
            case BSON_DOCUMENT: case BSON_ARRAY:
            {
                r_uint32 size = bsonReadU32(p);
                p += size; // size 包含自身 4 字节 + 内容 + 0x00
            } break;
            case BSON_BINARY:
            {
                r_uint32 len = bsonReadU32(p); p += 4;
                p += 1; // subtype
                p += len;
            } break;
            case BSON_BOOL:  p += 1; break;
            case BSON_INT32: p += 4; break;
            default: p = pEnd; break; // 未知类型, 跳到结尾
            }
        }

        // 解析单个字段文档, 填充 RawFieldDesc
        void parseFieldDoc(const r_uint8*& p, const r_uint8* pEnd,
                           XtDataDecoder::RawFieldDesc& desc)
        {
            r_uint32 docSize = bsonReadU32(p); p += 4;
            const r_uint8* docEnd = p + docSize - 4;

            while (p < docEnd && *p != 0x00)
            {
                r_uint8 type = *p; ++p;
                const char* key = reinterpret_cast<const char*>(p);
                r_uint32 keyLen = bsonCStrLen(p, docEnd);
                p += keyLen + 1; // key + 0x00

                switch (type)
                {
                case BSON_STRING:
                {
                    r_uint32 len = bsonReadU32(p); p += 4;
                    if (keyLen == 1 && key[0] == 'M')
                        desc.strName.assign(reinterpret_cast<const char*>(p), len - 1);
                    p += len; // string + 0x00
                } break;
                case BSON_INT32:
                {
                    r_int32 val = bsonReadI32(p); p += 4;
                    if (keyLen == 1 && key[0] == 'T')
                        desc.nType = val;
                    else if (keyLen == 2 && key[0] == 'D' && key[1] == 'S')
                        desc.nDataSize = static_cast<r_uint32>(val);
                    else if (keyLen == 2 && key[0] == 'I' && key[1] == 'S')
                        desc.nIndexSize = static_cast<r_uint32>(val);
                } break;
                case BSON_DOUBLE:
                {
                    double val;
                    memcpy(&val, p, 8); p += 8;
                    if (keyLen == 1 && key[0] == 'P')
                        desc.dPrecision = val;
                } break;
                case BSON_BINARY:
                {
                    r_uint32 len = bsonReadU32(p); p += 4;
                    p += 1; // subtype
                    const r_uint8* binPtr = p;
                    p += len;
                    if (keyLen == 1 && key[0] == 'D')
                    {
                        desc.pData = binPtr;
                        desc.nDataLen = len;
                    }
                    else if (keyLen == 1 && key[0] == 'I')
                    {
                        desc.pIndex = binPtr;
                        desc.nIndexLen = len;
                    }
                    else if (keyLen == 2 && key[0] == 'a' && key[1] == 't')
                    {
                        desc.pAmountTail = binPtr;
                        desc.nAmountTailLen = len;
                    }
                } break;
                case BSON_ARRAY:
                {
                    r_uint32 arrSize = bsonReadU32(p); p += 4;
                    if (keyLen == 1 && key[0] == 'S')
                    {
                        // 字符串数组
                        while (p < pEnd && *p != 0x00)
                        {
                            r_uint8 sType = *p; ++p;
                            p += bsonCStrLen(p, pEnd) + 1; // 跳过 array key ("0","1",...)
                            if (sType == BSON_STRING)
                            {
                                r_uint32 sLen = bsonReadU32(p); p += 4;
                                desc.vStrings.emplace_back(reinterpret_cast<const char*>(p), sLen - 1);
                                p += sLen;
                            }
                            else
                            {
                                bsonSkipValue(p, pEnd, sType);
                            }
                        }
                        p += 1; // 0x00 终止符
                    }
                    else
                    {
                        p += arrSize - 4; // 跳过数组内容 + 0x00
                    }
                } break;
                default:
                    bsonSkipValue(p, pEnd, type);
                    break;
                }
            }
            if (p < pEnd && *p == 0x00) ++p; // 文档终止符
        }
    } // anonymous namespace

    std::vector<XtDataDecoder::RawFieldDesc>
    XtDataDecoder::parseBsonFields(const r_uint8* pBuf, r_uint32 nLen)
    {
        std::vector<RawFieldDesc> result;
        if (pBuf == nullptr || nLen < 5)
            return result;

        const r_uint8* p = pBuf;
        const r_uint8* pEnd = pBuf + nLen;

        // 文档头: int32 total size
        r_uint32 docSize = bsonReadU32(p); p += 4;

        // 诊断: 收集顶层 key 名 (解析失败时打印)
        std::string strTopKeys;

        // 遍历顶层元素, 找 "D" 数组
        while (p < pEnd && *p != 0x00)
        {
            r_uint8 type = *p; ++p;
            const char* key = reinterpret_cast<const char*>(p);
            r_uint32 keyLen = bsonCStrLen(p, pEnd);

            if (strTopKeys.size() < 256)
            {
                if (!strTopKeys.empty()) strTopKeys += ",";
                strTopKeys.append(key, keyLen);
            }

            p += keyLen + 1;

            if (type == BSON_ARRAY && keyLen == 1 && key[0] == 'D')
            {
                // "D" 数组: 遍历元素 (每个是 embedded document)
                r_uint32 arrSize = bsonReadU32(p); p += 4;

                while (p < pEnd && *p != 0x00)
                {
                    r_uint8 elemType = *p; ++p;
                    p += bsonCStrLen(p, pEnd) + 1; // 跳过 array key

                    if (elemType == BSON_DOCUMENT)
                    {
                        RawFieldDesc desc;
                        parseFieldDoc(p, pEnd, desc);
                        result.push_back(std::move(desc));
                    }
                    else
                    {
                        bsonSkipValue(p, pEnd, elemType);
                    }
                }
                p += 1; // 数组终止符
            }
            else if (type == BSON_DOCUMENT)
            {
                // ETF 格式: 字段描述文档直接在顶层, key 就是字段名 (无 "M" 字段, 无 "D" 数组包裹)
                RawFieldDesc desc;
                desc.strName.assign(key, keyLen);

                // 强制按 docSize 跳过整个文档 (parseFieldDoc 内部可能未正确推进 p)
                const r_uint8* pDocStart = p;
                r_uint32 nDocSize = bsonReadU32(p);

                parseFieldDoc(p, pEnd, desc);

                // 确保 p 跳过整个文档
                p = pDocStart + nDocSize;

                result.push_back(std::move(desc));
            }
            else
            {
                bsonSkipValue(p, pEnd, type);
            }
        }

        if (result.empty())
        {
            LOGW("parseBsonFields: no 'D' array found, docSize={} nLen={} topKeys=[{}]",
                 docSize, nLen, strTopKeys);
        }

        return result;
    }

    // ====================================================================
    //  公开入口
    // ====================================================================

    json XtDataDecoder::decode(const json& resp)
    {
        using clock = std::chrono::steady_clock;

        if (!resp.contains("Z") || !resp[XT_RSP_ZLIB].is_byte_string())
        {
            LOGE("XtDataDecoder::decode: resp has no 'Z' byte_string field");
            return json::object();
        }

        jsoncons::byte_string_view bsv = resp[XT_RSP_ZLIB].as_byte_string_view();
        const r_uint8* pSrc = reinterpret_cast<const r_uint8*>(bsv.data());
        r_uint32 nSrcLen = static_cast<r_uint32>(bsv.size());
        if (pSrc == nullptr || nSrcLen == 0)
        {
            LOGE("XtDataDecoder::decode: Z field empty, nSrcLen={}", nSrcLen);
            return json::object();
        }

        // ── zlib 解压 ────────────────────────────────────────────────────
        std::vector<r_uint8> outBuf;
        clock::time_point tZlib = clock::now();
        bool bZlibOk = zlibDecompress(pSrc, nSrcLen, outBuf);
        clock::time_point tZlibEnd = clock::now();

        // BSON 字节源: zlib 成功用 outBuf, 否则直接用原始数据
        const r_uint8* pBson = nullptr;
        r_uint32 nBsonLen = 0;
        if (bZlibOk && !outBuf.empty())
        {
            pBson = outBuf.data();
            nBsonLen = static_cast<r_uint32>(outBuf.size());
        }
        else
        {
            LOGW("XtDataDecoder::decode: zlib failed ({}ms), trying raw BSON",
                 std::chrono::duration_cast<std::chrono::milliseconds>(tZlibEnd - tZlib).count());
            pBson = pSrc;
            nBsonLen = nSrcLen;
        }

        // ── BSON 流式解析 (零拷贝, 替换 jsoncons decode_bson) ──────────
        std::vector<RawFieldDesc> rawFields = parseBsonFields(pBson, nBsonLen);

        if (rawFields.empty())
        {
            LOGE("XtDataDecoder::decode: parseBsonFields returned empty");
            return json::object();
        }

        // ── p4delta 解压 + 列转行 ───────────────────────────────────────
        json content;
        if (!decodeFields(rawFields, content))
        {
            LOGE("XtDataDecoder::decode: decodeFields failed");
            return json::object();
        }

        json result = json::object();
        result[XT_RSP_CONTENT] = std::move(content);

        return result;
    }

    // ====================================================================
    //  行式 BSON 解码 (ETF 列表格式)
    //  ETF 响应是 zlib 压缩的行式 BSON, 无 p4delta 列压缩:
    //    { "0": {row0}, "1": {row1}, ... } → { "C": [row0, row1, ...] }
    // ====================================================================
    json XtDataDecoder::decodeRows(const json& resp)
    {
        if (resp.empty())
            return json::object();

        // 已是行式 JSON (无 "Z" 压缩)
        if (resp.contains(XT_RSP_CONTENT) && resp[XT_RSP_CONTENT].is_array())
            return resp;

        if (!resp.contains(XT_RSP_ZLIB))
            return json::object();

        // Step 1: zlib 解压
        const jsoncons::byte_string_view& zData = resp[XT_RSP_ZLIB].as_byte_string_view();
        std::vector<r_uint8> bsonBuf;
        if (!zlibDecompress(reinterpret_cast<const r_uint8*>(zData.data()),
                           static_cast<r_uint32>(zData.size()), bsonBuf))
        {
            LOGE("XtDataDecoder::decodeRows: zlibDecompress failed");
            return json::object();
        }

        // Step 2: jsoncons bson::decode_bson 解析行式 BSON
        json bsonObj;
        try
        {
            bsonObj = jsoncons::bson::decode_bson<jsoncons::json>(
                bsonBuf.data(), bsonBuf.data() + bsonBuf.size());
        }
        catch (const std::exception& e)
        {
            LOGE("XtDataDecoder::decodeRows: decode_bson failed: {}", e.what());
            return json::object();
        }

        // Step 3: 转换为 { "C": [rows] } 格式
        // BSON 顶层是 { "0": {row}, "1": {row}, ... } (数组编码)
        json content = json::array();
        for (const json::key_value_type& kv : bsonObj.object_range())
        {
            if (kv.value().is_object())
                content.push_back(kv.value());
        }

        json result = json::object();
        result[XT_RSP_CONTENT] = std::move(content);

        return result;
    }

    bool XtDataDecoder::decompressZlib(const json& resp, std::vector<r_uint8>& outBuf)
    {
        if (resp.empty() || !resp.contains(XT_RSP_ZLIB))
            return false;

        const jsoncons::byte_string_view& zData = resp[XT_RSP_ZLIB].as_byte_string_view();
        const r_uint8* pSrc = reinterpret_cast<const r_uint8*>(zData.data());
        r_uint32 nSrcLen = static_cast<r_uint32>(zData.size());
        if (nSrcLen == 0)
            return false;

        return zlibDecompress(pSrc, nSrcLen, outBuf);
    }
    //  适用于调用方只需要少数字段的场景 (如 stock_list 只需 9/51 字段),
    //  避免 pass2 列转行构造 26765 行 JSON 的开销 (~15s → ~0s)
    // ====================================================================

    std::unordered_map<std::string, XtDataDecoder::DecodedColumn>
    XtDataDecoder::decodeColumnsFiltered(const json& resp,
        const std::unordered_set<std::string>& fieldNames)
    {
        std::unordered_map<std::string, DecodedColumn> result;

        if (!resp.contains(XT_RSP_ZLIB) || !resp[XT_RSP_ZLIB].is_byte_string())
        {
            LOGE("XtDataDecoder::decodeColumnsFiltered: resp has no 'Z' byte_string field");
            return result;
        }

        jsoncons::byte_string_view bsv = resp[XT_RSP_ZLIB].as_byte_string_view();
        const r_uint8* pSrc = reinterpret_cast<const r_uint8*>(bsv.data());
        r_uint32 nSrcLen = static_cast<r_uint32>(bsv.size());
        if (pSrc == nullptr || nSrcLen == 0)
        {
            LOGE("XtDataDecoder::decodeColumnsFiltered: Z field empty, nSrcLen={}", nSrcLen);
            return result;
        }

        // ── zlib 解压 ────────────────────────────────────────────────────
        std::vector<r_uint8> outBuf;
        bool bZlibOk = zlibDecompress(pSrc, nSrcLen, outBuf);

        const r_uint8* pBson = nullptr;
        r_uint32 nBsonLen = 0;
        if (bZlibOk && !outBuf.empty())
        {
            pBson = outBuf.data();
            nBsonLen = static_cast<r_uint32>(outBuf.size());
        }
        else
        {
            LOGW("XtDataDecoder::decodeColumnsFiltered: zlib failed, trying raw BSON");
            pBson = pSrc;
            nBsonLen = nSrcLen;
        }

        // ── BSON 流式解析 ────────────────────────────────────────────────
        std::vector<RawFieldDesc> rawFields = parseBsonFields(pBson, nBsonLen);
        if (rawFields.empty())
        {
            LOGE("XtDataDecoder::decodeColumnsFiltered: parseBsonFields returned empty");
            return result;
        }

        // ── 过滤 + 只解压需要的字段 ──────────────────────────────────────
        for (const RawFieldDesc& desc : rawFields)
        {
            if (desc.strName.empty())
                continue;
            if (fieldNames.find(desc.strName) == fieldNames.end())
                continue;

            DecodedColumn col;
            col.nType      = desc.nType;
            col.dPrecision = desc.dPrecision;

            r_uint32 nDataSize = desc.nDataSize;

            // 成交额尾数列: "at" 压缩数据, 条数同 "DS"
            if (nDataSize > 0 && desc.pAmountTail != nullptr && desc.nAmountTailLen > 0)
            {
                if (decompressInt32Column(desc.pAmountTail, desc.nAmountTailLen,
                                          nDataSize, col.vDataTail))
                    col.bHasTail = true;
            }

            FieldType eType = static_cast<FieldType>(desc.nType);
            switch (eType)
            {
            // 数值类型: "D" 压缩二进制 -> p4delta 解压
            case FIELD_TYPE_INT32:
            case FIELD_TYPE_INT64:
            case FIELD_TYPE_DOUBLE:
            case FIELD_TYPE_VINT32:
            case FIELD_TYPE_VINT64:
            case FIELD_TYPE_VDOUBLE:
                {
                    if (nDataSize == 0 || desc.pData == nullptr || desc.nDataLen == 0)
                        continue;
                    if (!decompressInt32Column(desc.pData, desc.nDataLen,
                                               nDataSize, col.vData))
                        continue;
                }
                break;

            // 字符串类型: 直接从 "S" 数组读取
            case FIELD_TYPE_STRING:
            case FIELD_TYPE_VSTRING:
                {
                    if (desc.vStrings.empty())
                        continue;
                    col.vStrings = desc.vStrings;
                }
                break;

            default:
                continue;
            }

            result[desc.strName] = std::move(col);
        }

        if (result.empty() && !rawFields.empty())
        {
            std::string strNames;
            for (size_t i = 0; i < rawFields.size() && i < 15; ++i)
            {
                if (i > 0) strNames += ",";
                strNames += rawFields[i].strName;
            }
            LOGW("decodeColumnsFiltered: 0 of {} fields matched, firstNames=[{}]",
                 rawFields.size(), strNames);
        }

        return result;
    }

    // ====================================================================
    //  zlib 解压 (循环扩容)
    // ====================================================================
    bool XtDataDecoder::zlibDecompress(const r_uint8* pSrc, r_uint32 nSrcLen,
                                       std::vector<r_uint8>& outBuf)
    {
        if (pSrc == nullptr || nSrcLen == 0)
            return false;

        // 跳过 "ZiPeDiT" 7 字节魔数
        static const r_uint8 kMagic[7] = { 'Z','i','P','e','D','i','T' };
        const r_uint8* pData = pSrc;
        r_uint32 nDataLen = nSrcLen;
        if (nSrcLen >= 7 && memcmp(pSrc, kMagic, 7) == 0)
        {
            pData += 7;
            nDataLen -= 7;
        }

        if (nDataLen == 0)
            return false;

        const uLongf maxLen = 64 * 1024 * 1024;

        // 方式1: 标准 zlib (uncompress, 含 2 字节 header)
        {
            uLongf destLen = static_cast<uLongf>(nDataLen) * 4;
            if (destLen < 256) destLen = 256;
            for (;;)
            {
                outBuf.resize(destLen);
                r_int32 ret = uncompress(reinterpret_cast<Bytef*>(outBuf.data()), &destLen,
                                         reinterpret_cast<const Bytef*>(pData),
                                         static_cast<uLong>(nDataLen));
                if (ret == Z_OK)
                {
                    outBuf.resize(destLen);
                    return true;
                }
                if (ret != Z_BUF_ERROR || destLen >= maxLen)
                    break;
                destLen *= 2;
                if (destLen > maxLen) destLen = maxLen;
            }
        }

        // 方式2: raw deflate / gzip (用 inflate + 自动检测 header)
        {
            z_stream strm;
            memset(&strm, 0, sizeof(strm));
            // 15 + 32 = 自动检测 zlib/gzip header; -15 = raw deflate
            if (inflateInit2(&strm, 15 + 32) != Z_OK)
                return false;

            strm.next_in  = const_cast<Bytef*>(reinterpret_cast<const Bytef*>(pData));
            strm.avail_in = static_cast<uInt>(nDataLen);

            uLongf destLen = static_cast<uLongf>(nDataLen) * 4;
            if (destLen < 256) destLen = 256;

            bool bOk = false;
            for (;;)
            {
                outBuf.resize(destLen);
                strm.next_out  = reinterpret_cast<Bytef*>(outBuf.data());
                strm.avail_out = static_cast<uInt>(destLen);

                r_int32 ret = inflate(&strm, Z_NO_FLUSH);
                if (ret == Z_STREAM_END)
                {
                    outBuf.resize(strm.total_out);
                    bOk = true;
                    break;
                }
                if (ret != Z_OK)
                    break;
                if (strm.avail_out == 0)
                {
                    destLen *= 2;
                    if (destLen > maxLen)
                        break;
                }
                else
                {
                    break;
                }
            }
            inflateEnd(&strm);
            if (bOk)
                return true;
        }

        return false;
    }

    // ====================================================================
    //  p4delta 解压自动分派
    //  策略: 先尝试旧格式(最常见), 再依次尝试新格式
    // ====================================================================

    template <typename T>
    r_uint32 XtDataDecoder::decompressAuto(const r_uint8* pData, r_uint32 nDataLen,
                                           T* pDst, r_uint32 nDstCap)
    {
        if (pData == nullptr || nDataLen == 0 || pDst == nullptr || nDstCap == 0)
            return 0;

        r_uint32 dlen = 0;
        r_uint32 ret = 0;

        // 1) 旧格式: 20 字节头 — p4deltaApi.cpp 默认使用此格式
        if (nDataLen >= sizeof(p4delta_block_head_t))
        {
            dlen = 0;
            ret = p4delta::decompressT<T>(pData, nDataLen, pDst, dlen);
            if (ret == P4DELTA_OK && dlen > 0 && dlen <= nDstCap)
                return dlen;
        }

        // 2) 新格式: 12 字节头
        if (nDataLen >= sizeof(p4delta_block_head_new_t))
        {
            dlen = 0;
            ret = p4delta::decompressNewT<T>(pData, nDataLen, pDst, dlen);
            if (ret == P4DELTA_OK && dlen > 0 && dlen <= nDstCap)
                return dlen;
        }

        // 3) 新格式带长度: 14 字节头
        if (nDataLen >= sizeof(p4delta_block_head_new_len_t))
        {
            dlen = 0;
            ret = p4delta::decompressNewLenT<T>(pData, nDataLen, pDst, dlen,
                                                static_cast<r_uint64>(nDstCap));
            if (ret == P4DELTA_OK && dlen > 0 && dlen <= nDstCap)
                return dlen;
        }

        // 4) 64 位格式: 16 字节头
        if (nDataLen >= sizeof(p4delta_block_head_64_t))
        {
            dlen = 0;
            ret = p4delta::decompressP4delta<T>(pData, nDataLen, pDst, dlen);
            if (ret == P4DELTA_OK && dlen > 0 && dlen <= nDstCap)
                return dlen;
        }

        // 5) 64 位带长度: 18 字节头
        if (nDataLen >= sizeof(p4delta_block_head_64_len_t))
        {
            dlen = 0;
            ret = p4delta::decompressP4deltaLen<T>(pData, nDataLen, pDst, dlen,
                                                   static_cast<r_uint64>(nDstCap));
            if (ret == P4DELTA_OK && dlen > 0 && dlen <= nDstCap)
                return dlen;
        }

        return 0;
    }

    // ====================================================================
    //  数值列解压
    // ====================================================================

    bool XtDataDecoder::decompressInt32Column(
        const r_uint8* pData, r_uint32 nDataLen,
        r_uint32 nExpectCount,
        std::vector<r_int32>& outVec)
    {
        if (nExpectCount == 0)
        {
            outVec.clear();
            return false;
        }
        outVec.assign(nExpectCount, 0);
        r_uint32 nGot = decompressAuto<r_int32>(pData, nDataLen,
                                                outVec.data(), nExpectCount);
        return nGot > 0;
    }

    // ====================================================================
    //  INT64 列解压 (用于 K线 time/volume/openInterest)
    // ====================================================================

    bool XtDataDecoder::decompressInt64Column(
        const r_uint8* pData, r_uint32 nDataLen,
        r_uint32 nExpectCount,
        std::vector<r_int64>& outVec)
    {
        if (nExpectCount == 0)
        {
            outVec.clear();
            return false;
        }
        outVec.assign(nExpectCount, 0);
        r_uint32 nGot = decompressAuto<r_int64>(pData, nDataLen,
                                                outVec.data(), nExpectCount);
        return nGot > 0;
    }

    // ====================================================================
    //  K线解码 (metaId=3001)
    //  复用 parseBsonFields + decompressAuto, 按字段类型选择 32/64 位解压
    //  INT64 字段 (time/volume/openInterest) 使用 64 位解压
    //  DOUBLE 字段使用 32 位解压 + 精度乘法, 成交额支持 tail 移位拼接
    // ====================================================================

    std::vector<XtDataDecoder::KLineRow>
    XtDataDecoder::decodeKLine(const json& resp)
    {
        std::vector<KLineRow> result;

        // Step 1: 取压缩数据 (优先 "Z" zlib, 其次 "B" 非zlib)
        const char* pCompKey = nullptr;
        if (resp.contains("Z") && resp["Z"].is_byte_string())
            pCompKey = "Z";
        else if (resp.contains("B") && resp["B"].is_byte_string())
            pCompKey = "B";
        else
        {
            LOGE("XtDataDecoder::decodeKLine: resp has no 'Z' or 'B' byte_string field");
            return result;
        }

        jsoncons::byte_string_view bsv = resp[pCompKey].as_byte_string_view();
        const r_uint8* pSrc = reinterpret_cast<const r_uint8*>(bsv.data());
        r_uint32 nSrcLen = static_cast<r_uint32>(bsv.size());
        if (pSrc == nullptr || nSrcLen == 0)
        {
            LOGE("XtDataDecoder::decodeKLine: comp field empty");
            return result;
        }

        // Step 2: zlib 解压 (含 ZiPeDiT 头, "Z" 和 "B" 字段都走此路径)
        std::vector<r_uint8> bsonBuf;
        bool bZlibOk = zlibDecompress(pSrc, nSrcLen, bsonBuf);
        if (!bZlibOk || bsonBuf.empty())
        {
            // zlib 解压失败时, 尝试直接作为 BSON 解析 (某些推送不含压缩头)
            // 需要跳过 ZiPeDiT 7 字节魔数头, 否则 BSON 解析器会将 "ZiPe" 误读为文档长度
            static const r_uint8 kMagic[7] = { 'Z','i','P','e','D','i','T' };
            if (nSrcLen >= 7 && memcmp(pSrc, kMagic, 7) == 0)
                bsonBuf.assign(pSrc + 7, pSrc + nSrcLen);
            else
                bsonBuf.assign(pSrc, pSrc + nSrcLen);
        }

        // Step 3: 解析内层 BSON (jsoncons)
        json inner;
        try {
            jsoncons::byte_string_view view(bsonBuf.data(), bsonBuf.size());
            inner = jsoncons::bson::decode_bson<json>(view);
        } catch (...) {
            // 推送服务可能发空/心跳包 (bsonLen<=100), 无有效数据, 静默返回
            if (bsonBuf.size() > 100)
                LOGE("XtDataDecoder::decodeKLine: BSON parse failed, bsonLen={}", bsonBuf.size());
            return result;
        }

        if (!inner.contains("L") || !inner["L"].is_int64())
        {
            LOGE("XtDataDecoder::decodeKLine: no 'L' count field in BSON");
            return result;
        }

        r_int32 elemCount = inner["L"].as<r_int32>();
        if (elemCount < 1)
        {
            LOGW("XtDataDecoder::decodeKLine: elemCount={} < 1", elemCount);
            return result;
        }

        // priceTick (dPrecision): 从 resp 的 "PT" 字段取
        double dPrecision = 1.0;
        if (resp.contains("PT") && resp["PT"].is_number())
            dPrecision = resp["PT"].as<double>();

        // Step 4: 逐字段 p4delta 解压 (字段 0-12, r_int64)
        // 字段映射 (与 p4deltaApi.cpp p4deltaDecompressKline2 对齐):
        //   0: time(秒), 2: low, 3: [open-low, high-low, close-low] (3x),
        //   4: volume, 5: amount因子, 6: openInterest, 8: 附加成交额
        //   注: preClose 不在 p4delta K线字段中, 由 handleKLinePush 从合约详情补充
        std::function<std::vector<r_int64>(r_int32, r_int32)> decompressField = [&](r_int32 fieldIdx, r_int32 expectCount) -> std::vector<r_int64> {
            std::vector<r_int64> vdata(expectCount, 0);
            std::string key = std::to_string(fieldIdx);
            if (!inner.contains(key) || !inner[key].is_byte_string())
                return vdata;
            jsoncons::byte_string_view bsv2 = inner[key].as_byte_string_view();
            const r_uint8* pData = reinterpret_cast<const r_uint8*>(bsv2.data());
            r_uint32 nDataLen = static_cast<r_uint32>(bsv2.size());
            if (nDataLen < 12)
                return vdata;
            r_uint32 dlen = 0;
            p4delta::decompressNewT<r_int64>(pData, nDataLen, vdata.data(), dlen);
            return vdata;
        };

        std::vector<r_int64> vTime = decompressField(0, elemCount);
        std::vector<r_int64> vLow  = decompressField(2, elemCount);
        std::vector<r_int64> vOHC  = decompressField(3, elemCount * 3);  // open-low, high-low, close-low
        std::vector<r_int64> vVol  = decompressField(4, elemCount);
        std::vector<r_int64> vAmt  = decompressField(5, elemCount);
        std::vector<r_int64> vOI   = decompressField(6, elemCount);
        std::vector<r_int64> vAmt2 = decompressField(8, elemCount);

        // Step 5: 列式转行式
        result.resize(elemCount);
        for (r_int32 j = 0; j < elemCount; ++j)
        {
            KLineRow& row = result[j];
            row.time   = static_cast<r_int64>(vTime[j]) * 1000;      // 秒 → 毫秒
            row.low    = static_cast<double>(vLow[j]) * dPrecision;
            row.open   = static_cast<double>(vOHC[j * 3])     * dPrecision + row.low;
            row.high   = static_cast<double>(vOHC[j * 3 + 1]) * dPrecision + row.low;
            row.close  = static_cast<double>(vOHC[j * 3 + 2]) * dPrecision + row.low;
            row.volume = static_cast<double>(vVol[j]);
            row.amount = static_cast<double>(vAmt[j]) * (dPrecision * row.volume)
                       + static_cast<double>(vAmt2[j]) * dPrecision;
            row.openInterest = static_cast<double>(vOI[j]);
            row.preClose = 0;  // 由 handleKLinePush 从合约详情补充
        }

        return result;
    }

    // ====================================================================
    //  逐字段 p4delta 解压 + 列式转行式
    // ====================================================================

    bool XtDataDecoder::decodeFields(const std::vector<RawFieldDesc>& rawFields,
                                     json& outContent)
    {
        if (rawFields.empty())
            return false;

        std::vector<FieldDataCache> caches;
        caches.reserve(rawFields.size());

        r_uint32 nRowCount = 0;
        bool bHasIndex = false;

        // ── 第一遍: 解压所有字段到列缓存 (直接从 RawFieldDesc 指针解压) ──
        for (const RawFieldDesc& desc : rawFields)
        {
            if (desc.strName.empty())
                continue;

            FieldDataCache cache;
            cache.strName     = desc.strName;
            cache.nType       = desc.nType;
            cache.dPrecision  = desc.dPrecision;

            r_uint32 nDataSize = desc.nDataSize;

            // 索引列 (向量类型): "IS" 条数 + "I" 压缩数据
            if (desc.nIndexSize > 0 && nDataSize > 0 &&
                desc.pIndex != nullptr && desc.nIndexLen > 0)
            {
                if (decompressInt32Column(desc.pIndex, desc.nIndexLen,
                                          desc.nIndexSize, cache.vDataIndex))
                {
                    nRowCount = desc.nIndexSize;
                    bHasIndex = true;
                }
            }

            // 成交额尾数列: "at" 压缩数据, 条数同 "DS"
            if (nDataSize > 0 && desc.pAmountTail != nullptr && desc.nAmountTailLen > 0)
            {
                if (decompressInt32Column(desc.pAmountTail, desc.nAmountTailLen,
                                          nDataSize, cache.vDataTail))
                    cache.bHasTail = true;
            }

            // 主数据列: 按类型分流
            FieldType eType = static_cast<FieldType>(cache.nType);
            switch (eType)
            {
            // 数值类型: "D" 压缩二进制 → p4delta 解压
            case FIELD_TYPE_INT32:
            case FIELD_TYPE_INT64:
            case FIELD_TYPE_DOUBLE:
            case FIELD_TYPE_VINT32:
            case FIELD_TYPE_VINT64:
            case FIELD_TYPE_VDOUBLE:
                {
                    if (nDataSize == 0 || desc.pData == nullptr || desc.nDataLen == 0)
                        continue;
                    if (!decompressInt32Column(desc.pData, desc.nDataLen,
                                               nDataSize, cache.vData))
                        continue;
                    if (!bHasIndex)
                        nRowCount = nDataSize;
                }
                break;

            // 字符串类型: 直接从 "S" 数组读取
            case FIELD_TYPE_STRING:
            case FIELD_TYPE_VSTRING:
                {
                    if (desc.vStrings.empty())
                        continue;
                    cache.vDataStr = desc.vStrings;
                    if (!bHasIndex && eType == FIELD_TYPE_STRING)
                        nRowCount = static_cast<r_uint32>(cache.vDataStr.size());
                }
                break;

            default:
                continue;
            }

            caches.push_back(std::move(cache));
        }

        if (caches.empty() || nRowCount == 0)
        {
            outContent = json::array();
            return true;
        }

        // ── 第二遍: 列式转行式 ───────────────────────────────────────────
        //  精度规则:
        //    INT32/INT64 — 原始值, 不乘精度 (压缩端未做精度转换)
        //    DOUBLE      — vData[i] * precision (压缩端除以精度)
        //    DOUBLE+tail — (vData[i] << 20) + vTail[i] (移位拼接, 无精度)
        //    VINT32      — 原始值
        //    VINT64      — 原始值
        //    VDOUBLE     — vData[j] * precision
        json content = json::array();
        content.reserve(nRowCount);

        for (r_uint32 i = 0; i < nRowCount; ++i)
        {
            json row = json::object();

            for (FieldDataCache& c : caches)
            {
                switch (static_cast<FieldType>(c.nType))
                {
                case FIELD_TYPE_INT32:
                    if (i < c.vData.size())
                        row[c.strName] = c.vData[i];
                    break;

                case FIELD_TYPE_INT64:
                    if (i < c.vData.size())
                        row[c.strName] = static_cast<r_int64>(c.vData[i]);
                    break;

                case FIELD_TYPE_DOUBLE:
                    if (i < c.vData.size())
                    {
                        if (c.bHasTail && i < c.vDataTail.size())
                        {
                            // 成交额: 高 20 位 + 低 20 位, 用 int64 拼接保持精度
                            r_int64 nCombined =
                                (static_cast<r_int64>(c.vData[i]) << AMOUNT_SHIFT_BITS)
                                + c.vDataTail[i];
                            row[c.strName] = nCombined;
                        }
                        else
                        {
                            row[c.strName] = c.vData[i] * c.dPrecision;
                        }
                    }
                    break;

                case FIELD_TYPE_STRING:
                    if (i < c.vDataStr.size())
                        row[c.strName] = c.vDataStr[i];
                    break;

                case FIELD_TYPE_VINT32:
                    if (i < c.vDataIndex.size())
                    {
                        r_uint32 nCount = static_cast<r_uint32>(c.vDataIndex[i]);
                        json arr = json::array();
                        for (r_uint32 j = 0; j < nCount && c.nCurrentIndex + j < c.vData.size(); ++j)
                            arr.push_back(c.vData[c.nCurrentIndex + j]);
                        c.nCurrentIndex += nCount;
                        row[c.strName] = std::move(arr);
                    }
                    break;

                case FIELD_TYPE_VINT64:
                    if (i < c.vDataIndex.size())
                    {
                        r_uint32 nCount = static_cast<r_uint32>(c.vDataIndex[i]);
                        json arr = json::array();
                        for (r_uint32 j = 0; j < nCount && c.nCurrentIndex + j < c.vData.size(); ++j)
                            arr.push_back(static_cast<r_int64>(c.vData[c.nCurrentIndex + j]));
                        c.nCurrentIndex += nCount;
                        row[c.strName] = std::move(arr);
                    }
                    break;

                case FIELD_TYPE_VDOUBLE:
                    if (i < c.vDataIndex.size())
                    {
                        r_uint32 nCount = static_cast<r_uint32>(c.vDataIndex[i]);
                        json arr = json::array();
                        for (r_uint32 j = 0; j < nCount && c.nCurrentIndex + j < c.vData.size(); ++j)
                            arr.push_back(c.vData[c.nCurrentIndex + j] * c.dPrecision);
                        c.nCurrentIndex += nCount;
                        row[c.strName] = std::move(arr);
                    }
                    break;

                case FIELD_TYPE_VSTRING:
                    if (i < c.vDataIndex.size())
                    {
                        r_uint32 nCount = static_cast<r_uint32>(c.vDataIndex[i]);
                        json arr = json::array();
                        for (r_uint32 j = 0; j < nCount && c.nCurrentIndex + j < c.vDataStr.size(); ++j)
                            arr.push_back(c.vDataStr[c.nCurrentIndex + j]);
                        c.nCurrentIndex += nCount;
                        row[c.strName] = std::move(arr);
                    }
                    break;

                default:
                    break;
                }
            }

            content.push_back(std::move(row));
        }

        outContent = std::move(content);
        return true;
    }

} // namespace tksc
