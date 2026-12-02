/**
 *  XtDataDecoder.h — XtServer 压缩行情数据解码器
 *
 *  将 XtServer 返回的 "Z" 字段（zlib 压缩的 p4delta 列式数据）
 *  解码为 jsoncons::json 的 "C" 数组格式（行式数据）。
 *
 *  解压流程:
 *    resp["Z"] (byte_string)
 *      → zlib uncompress → 内层 BSON 字节
 *      → jsoncons::bson::decode_bson → JSON { "D": [字段描述...] }
 *      → 逐字段 p4delta 解压 (decompressT / decompressNewLenT)
 *      → 列式转行式 → JSON { "C": [ {字段:值}, ... ] }
 *
 *  @since  2026-11-16
 */
#ifndef __TKSC_XTQUOTECLIENT_XTDATADECODER_H__
#define __TKSC_XTQUOTECLIENT_XTDATADECODER_H__

#include <jsoncons/json.hpp>
#include <utils/Func/CTypes.h>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>

namespace tksc
{
    /// XtServer 压缩数据解码器 (p4delta + zlib)
    class XtDataDecoder
    {
    public:
        /// 解码压缩响应, 返回包含 "C" 数组的 JSON
        /// @param resp 包含 "Z" 字段的响应 JSON (rpcRequest 返回的 params)
        /// @return 解码后的 JSON; 失败返回空 object
        static jsoncons::json decode(const jsoncons::json& resp);

        /// 解码行式 BSON (ETF 列表格式: zlib 压缩的行式 BSON, 无 p4delta 列压缩)
        /// 顶层是 { "0": {row}, "1": {row}, ... } 的 BSON 对象 (数组编码)
        /// 转换为 { "C": [row0, row1, ...] } 格式
        /// @param resp 包含 "Z" 字段的响应 JSON
        /// @return 解码后的 JSON; 失败返回空 object
        static jsoncons::json decodeRows(const jsoncons::json& resp);

        /// 仅解压 "Z" 字段, 返回原始 BSON 字节 (不做 BSON 解析)
        /// 调用方自行流式解析 BSON, 避免 jsoncons JSON 树构建开销
        /// @return true 成功; false 无 "Z" 字段或解压失败
        static bool decompressZlib(const jsoncons::json& resp,
                                   std::vector<r_uint8>& outBuf);

        // ── 零拷贝 BSON 字段描述 (二进制字段只存指针) ──
        struct RawFieldDesc
        {
            std::string              strName;        // "M" 字段名
            r_int32                      nType = 0;      // "T" 类型 (FieldType 枚举)
            double                   dPrecision = 1.0;// "P" 精度
            r_uint32                 nDataSize = 0;  // "DS" 数据条数
            const r_uint8*           pData = nullptr;// "D" 压缩数据指针
            r_uint32                 nDataLen = 0;   // "D" 压缩数据长度
            const r_uint8*           pIndex = nullptr;// "I" 索引数据指针
            r_uint32                 nIndexLen = 0;  // "I" 索引数据长度
            r_uint32                 nIndexSize = 0; // "IS" 索引条数
            const r_uint8*           pAmountTail = nullptr; // "at" 成交额尾数指针
            r_uint32                 nAmountTailLen = 0;    // "at" 尾数长度
            std::vector<std::string> vStrings;       // "S" 字符串数组
        };

        // ── 字段类型枚举 (与 p4deltaApi.h P4FieldDATA_TYPE 一致) ──
        enum FieldType
        {
            FIELD_TYPE_NODEF   = 0,
            FIELD_TYPE_INT32   = 1,
            FIELD_TYPE_INT64   = 2,
            FIELD_TYPE_DOUBLE  = 3,
            FIELD_TYPE_STRING  = 4,
            FIELD_TYPE_VINT32  = 5,
            FIELD_TYPE_VINT64  = 6,
            FIELD_TYPE_VDOUBLE = 7,
            FIELD_TYPE_VSTRING = 8,
        };

        static constexpr r_int32 AMOUNT_SHIFT_BITS = 20;       // 成交额移位数

        // ── 快速路径: 解码后的单列数据 (不做列转行) ─────────────────────
        struct DecodedColumn
        {
            r_int32                      nType = 0;       // FieldType 枚举
            double                   dPrecision = 1.0;// "P" 精度
            std::vector<r_int32>     vData;           // 主数据列
            std::vector<r_int32>     vDataTail;       // 尾数列 (成交额)
            bool                     bHasTail = false;
            std::vector<std::string> vStrings;        // 字符串列

            r_uint32 rowCount() const
            {
                if (nType == FIELD_TYPE_STRING || nType == FIELD_TYPE_VSTRING)
                    return static_cast<r_uint32>(vStrings.size());
                return static_cast<r_uint32>(vData.size());
            }

            bool isStringType() const
            {
                return nType == FIELD_TYPE_STRING || nType == FIELD_TYPE_VSTRING;
            }

            // DOUBLE: vData[i] * precision; DOUBLE+tail: (vData[i]<<20) + tail
            double getDouble(r_uint32 i) const
            {
                if (i >= vData.size())
                    return 0.0;
                if (bHasTail && i < vDataTail.size())
                {
                    r_int64 nCombined =
                        (static_cast<r_int64>(vData[i]) << AMOUNT_SHIFT_BITS)
                        + vDataTail[i];
                    return static_cast<double>(nCombined);
                }
                return vData[i] * dPrecision;
            }

            r_int32 getInt(r_uint32 i) const
            {
                return (i < vData.size()) ? vData[i] : 0;
            }

            const std::string& getString(r_uint32 i) const
            {
                static const std::string s_empty;
                return (i < vStrings.size()) ? vStrings[i] : s_empty;
            }
        };

        /// 快速路径: 只解压指定字段名的列数据, 跳过列转行
        /// @param resp 包含 "Z" 字段的响应 JSON
        /// @param fieldNames 需要的字段名集合
        /// @return 字段名 -> DecodedColumn; 失败返回空
        static std::unordered_map<std::string, DecodedColumn>
        decodeColumnsFiltered(const jsoncons::json& resp,
                              const std::unordered_set<std::string>& fieldNames);

        // ── K线解码 ──────────────────────────────────────────────────────
        /// K线解码后的单行数据 (metaId=3001)
        struct KLineRow
        {
            r_int64  time          = 0;     // "G" 时间 (ms timetag)
            double   open          = 0.0;   // "0"
            double   high          = 0.0;   // "1"
            double   low           = 0.0;   // "2"
            double   close         = 0.0;   // "3"
            double   preClose      = 0.0;   // "4"
            r_int64  volume        = 0;     // "5"
            double   amount        = 0.0;   // "6"
            r_int64  openInterest  = 0;     // "7"
            double   floatCap      = 0.0;   // "8"
            double   totalShare    = 0.0;   // "9"
        };

        /// 解码 K线响应 (metaId=3001)
        /// 复用 parseBsonFields + decompressAuto, 映射 "G"/"0"-"9" 字段到 KLineRow
        /// INT64 字段 (time/volume/openInterest) 使用 64 位解压, 其余使用 32 位
        /// @param resp 包含 "Z" 字段的响应 JSON
        /// @return 解码后的 K线行数组; 失败返回空
        static std::vector<KLineRow> decodeKLine(const jsoncons::json& resp);

    private:

        // ── BSON 流式解析 (零拷贝, 替换 jsoncons decode_bson) ──
        /// 从 BSON 字节流直接提取字段描述列表, 二进制字段只存指针不拷贝
        static std::vector<RawFieldDesc> parseBsonFields(
            const r_uint8* pBuf, r_uint32 nLen);

        // ── 步骤1: zlib 解压 ──
        /// 从 "Z" 字段提取二进制并用 zlib 解压
        static bool zlibDecompress(const r_uint8* pSrc, r_uint32 nSrcLen,
                                   std::vector<r_uint8>& outBuf);

        // ── 步骤2-3: p4delta 解压 + 列转行 ──
        static bool decodeFields(const std::vector<RawFieldDesc>& rawFields,
                                 jsoncons::json& outContent);

        // ── p4delta 解压自动分派 ──
        /// 按块头大小依次尝试 5 种格式, 返回成功解压的元素数
        template <typename T>
        static r_uint32 decompressAuto(const r_uint8* pData, r_uint32 nDataLen,
                                       T* pDst, r_uint32 nDstCap);

        // ── 数值列解压 (统一按 r_int32 解压) ──
        static bool decompressInt32Column(
            const r_uint8* pData, r_uint32 nDataLen,
            r_uint32 nExpectCount,
            std::vector<r_int32>& outVec);

        // ── INT64 列解压 (按 r_int64 解压, 用于 K线 time/volume/openInterest) ──
        static bool decompressInt64Column(
            const r_uint8* pData, r_uint32 nDataLen,
            r_uint32 nExpectCount,
            std::vector<r_int64>& outVec);
    };

} // namespace tksc

#endif // __TKSC_XTQUOTECLIENT_XTDATADECODER_H__
