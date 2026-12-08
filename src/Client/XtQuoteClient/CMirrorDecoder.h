/**
 *  CMirrorDecoder.h — XtServer 镜像全推数据解码器
 *
 *  解码 B/T 推送格式 (对齐 demo CNewMirrorDecompress):
 *    params["B"] (byte_string, zlib 压缩)
 *      → zlib uncompress → 内层 BSON
 *      → BSON 解析: "F" (字段元数据) + "C" (列式内容)
 *      → p4delta 逐列解压 (V32=decompressNewT, V64=decompressP4deltaLen)
 *      → 转换为 CStockInstrumentPrice
 *
 *  全量快照 (含 "F"): 解析字段元数据, 解压全量数据, 缓存快照
 *  增量推送 (无 "F"): 复制快照, 按字段 bInc 标志做 += 累加或直接赋值
 *
 *  对齐参考实现 CNewMirrorDecompress:
 *    - "f" 字段 = bInc (是否增量), 非 isFloat
 *    - "h" 字段 = b64 (是否64位解压)
 *    - "N" 字段 = 档位数 (gear)
 *    - 增量模式按字段级 bInc 决定累加/替换
 *
 *  @since  2026-11-20
 */
#ifndef __TKSC_XTQUOTECLIENT_CMIRRORDECODER_H__
#define __TKSC_XTQUOTECLIENT_CMIRRORDECODER_H__

#include <jsoncons/json.hpp>
#include <utils/Func/CTypes.h>
#include <Quote/tks_QuoteStructs_Def.h>
#include <string>
#include <unordered_map>
#include <vector>
#include <map>
#include <mutex>

namespace tksc
{
    class CMirrorDecoder
    {
    public:
        CMirrorDecoder();

        /// 解码 B/T 推送格式
        std::unordered_map<r_uint64, tks::CStockInstrumentPricePtr> decode(
            const std::string& strMarket, const jsoncons::json& params);

        bool isInitialized() const { return m_bHasFieldInfo; }

        /// 每只股票的快照缓存 (增量推送时复制并累加, 一次 find 取全部状态)
        struct StockSnap
        {
            tks::CStockInstrumentPricePtr m_pPrice;              // 快照 (增量复制用)
            double                   m_dPT;          // priceTick / PT (全量缓存, 增量复用)
            double                   m_dLastClose;      // 昨收 (upDown 计算用)
            r_int64                  m_nAmountPriceTick; // 成交额 raw tick (增量累积)

            // 原始字段值 (供 CFutureMirrorDecoder 提取期货特有字段: "3"持仓量 "4"昨结算 "b"今结算 "q"估结算)
            // 使用固定结构替代 std::map, 避免 per-tick 堆分配
            struct RawFields
            {
                r_int64 nOpenInterest = 0;    // "3" 持仓量
                r_int64 nLastSettlement = 0;  // "4" 昨结算
                r_int64 nSettlement = 0;      // "b" 今结算
                r_int64 nEstSettlement = 0;   // "q" 估结算
                bool    bHasOI = false;
                bool    bHasPreSettle = false;
                bool    bHasSettle = false;
                bool    bHasEstSettle = false;
            };
            RawFields rawFields;

            StockSnap()
                : m_dPT(0.01)
                , m_dLastClose(0)
                , m_nAmountPriceTick(0)
            {

            }
        };

        /// 供 CFutureMirrorDecoder 访问
        const std::unordered_map<r_int64, StockSnap>& getSnapMap() const { return m_snapMap; }
        const std::unordered_map<r_int64, r_uint64>& getIdToKey() const { return m_idToKey; }
        const std::unordered_map<r_uint64, r_int64>& getKeyToId() const { return m_keyToId; }

        /// per-decoder 互斥锁 (CXtQuoteClient 缩小 WriteLock 范围用)
        mutable std::mutex m_decodeMutex;

    private:
        // ── 字段元数据 (从 F["fields"] 解析, 对齐 TFieldInfo) ──
        struct FieldInfo
        {
            std::string name;       // "0", "a", "d" 等
            std::string refField;   // "i" 字段: 参考字段名 (delta-from-other 基准)
            bool        bInc = false;   // "f" 字段: 是否增量 (增量模式: true=累加, false=替换)
            bool        b64 = false;    // "h" 字段: 是否64位解压
        };

        // ── 预解析字段数据指针 (消除 applyFields 内字符串 map 查找) ──
        struct FieldData
        {
            const FieldInfo*              fi = nullptr;
            const std::vector<r_int64>*   data = nullptr;     // 指向 v64Map 中的向量
            const std::vector<r_int64>*   refData = nullptr;  // 参考字段数据指针
        };

        std::vector<FieldInfo> m_fields;          // 全部字段 (增量用)
        std::vector<FieldInfo> m_fieldsFirst;     // 无 "i" 的字段 (全量优先处理)
        std::vector<FieldInfo> m_fieldsSecond;    // 有 "i" 的字段 (delta-from-other)

        r_int32 m_size;                // 档位数 (从 F["N"] 解析, 默认5)
        r_int64 m_nPT;         // 价格乘数 PT (从 F 元数据获取)
        std::vector<r_int64> m_vPriceTicks;  // 全量的 P 列 (per-stock priceTick), 增量复用

        // ── ID 映射 ──
        std::unordered_map<r_int64, r_uint64> m_idToKey;  // push ID → stockHash
        std::unordered_map<r_uint64, r_int64> m_keyToId;  // stockHash → push ID (反向查找)
        bool m_bHasFieldInfo;

        std::unordered_map<r_int64, StockSnap> m_snapMap;

        // ── 无效值标记 (对齐 demo: invalid = -5000) ──
        static constexpr r_int32 INVALID_TICK = -5000;

        // ── 解码 ──
        bool decodeFull(const std::string& strMarket, const jsoncons::json& bsonObj,
                        std::unordered_map<r_uint64, tks::CStockInstrumentPricePtr>& outPrices);
        bool decodeInc(const std::string& strMarket, const jsoncons::json& bsonObj,
                       std::unordered_map<r_uint64, tks::CStockInstrumentPricePtr>& outPrices);

        // ── 字段应用 ──
        // bIncremental=false: 全量, 所有字段直接赋值
        // bIncremental=true:  增量, 按字段级 bInc 决定累加/替换
        void applyFields(bool bIncremental, r_int64 id, r_int32 index,
                         StockSnap& snap, tks::CStockInstrumentPricePtr& ptrPrice,
                         const std::vector<FieldData>& fieldDataList);

        // ── 预解析字段数据指针 (一次遍历 m_fields, 消除 applyFields 内字符串查找) ──
        std::vector<FieldData> buildFieldData(
            const std::unordered_map<std::string, std::vector<r_int64> >& v64Map);

        // ── 解压单个字段列 (按 b64 选择 V32 或 V64) ──
        bool decompressField(const FieldInfo& fi, const jsoncons::json& content,
                             std::vector<r_int64>& out64);

        // ── p4delta 列解压 ──
        static bool decompressV32(const jsoncons::json& content, const std::string& fieldName,
                                  std::vector<r_int32>& outVec);
        static bool decompressV64(const jsoncons::json& content, const std::string& fieldName,
                                  std::vector<r_int64>& outVec);
        // IDs 解压 (兼容 32/64 位)
        static bool decompressIDs(const jsoncons::json& content, std::vector<r_int64>& outIds,
                                  r_uint32 nExpectCount);

        // ── zlib 解压 ──
        static bool zlibDecompress(const r_uint8* pSrc, r_uint32 nSrcLen,
                                   std::vector<r_uint8>& outBuf);

        // ── 无效值检查 (对齐 demo restoreInvalidValue) ──
        static double restoreInvalid(r_int64 tickVal, double dPT);
    };
}

#endif // __TKSC_XTQUOTECLIENT_CMIRRORDECODER_H__
