/****************************************************************************
 *  @brief  ：行情基础类型定义
 *  @author  hxp
 *  @date   : 2025.07.10
 *  @notices：
 *     - 1.0：市场
 ****************************************************************************/

#ifndef __TKQ_UTILS_QUOTEMETA_H__
#define __TKQ_UTILS_QUOTEMETA_H__

#include <utils/Func/strings.h>
#include <quoter/SecurityCategory.h>

// ── 证券领域（按交易品种大类划分市场，位标志可组合）──
namespace tkq
{
    enum ESecurityDomain
    {
        TKSD_EQUITY = 1 << 0,  // 股票 (SH/SZ)
        TKSD_FUTURE = 1 << 1,  // 期货+期货期权 (IF/IFO/SF/SFO/DF/DFO/ZF/INE/GF)
        TKSD_OPTION = 1 << 2,  // 股票期权 (SHO/SZO)
    };
}

// ── 价格精度 ──
static const r_int32 PRICE_PRECISION_STOCK  = 100;   // 股票/优先股: 0.01
static const r_int32 PRICE_PRECISION_OTHER  = 1000;  // 指数/ETF/债券/REITs: 0.001

// 按证券分类决定显示小数位: 股票/优先股2位, 其他3位
inline r_int32 priceDecimals(r_uint64 uSecurityID)
{
    tkq::SecurityType st(static_cast<tkq::TKSecuClass>(uSecurityID));
    tkq::SecurityType::MajorKind mk = static_cast<tkq::SecurityType::MajorKind>(st.majorKind());
    return (mk == tkq::SecurityType::MAJOR_KIND_STOCK || mk == tkq::SecurityType::MAJOR_KIND_PREFERRED) ? 2 : 3;
}

// ── 股票市场 ──
inline const tku::HString MARKET_SHANGHAI("SH");           // 上交所
inline const tku::HString MARKET_SHENZHEN("SZ");           // 深交所

// ── 期货市场 ──
inline const tku::HString MARKET_CFFEX("IF");              // 中金所
inline const tku::HString MARKET_SHFE("SF");               // 上期所
inline const tku::HString MARKET_DCE("DF");                // 大商所
inline const tku::HString MARKET_CZCE("ZF");               // 郑商所
inline const tku::HString MARKET_INE("INE");               // 上海能源中心
inline const tku::HString MARKET_GFEX("GF");               // 广期所

// ── 期货期权市场 ──
inline const tku::HString MARKET_IFO("IFO");               // 中金所股指期权
inline const tku::HString MARKET_SFO("SFO");               // 上海商品期权
inline const tku::HString MARKET_DFO("DFO");               // 大连商品期权

// ── 股票期权市场 ──
inline const tku::HString MARKET_SHO("SHO");               // 上海股票期权
inline const tku::HString MARKET_SZO("SZO");               // 深圳股票期权

// ── 市场类型检测函数 ──
inline bool isStockMarket(const string& strMarket)
{
    return strMarket == MARKET_SHANGHAI || strMarket == MARKET_SHENZHEN;
}

inline bool isFutureMarket(const string& strMarket)
{
    return strMarket == MARKET_CFFEX
        || strMarket == MARKET_SHFE
        || strMarket == MARKET_DCE
        || strMarket == MARKET_CZCE
        || strMarket == MARKET_INE
        || strMarket == MARKET_GFEX;
}

inline bool isFutureOptionMarket(const string& strMarket)
{
    return strMarket == MARKET_IFO
        || strMarket == MARKET_SFO
        || strMarket == MARKET_DFO;
}

inline bool isStockOptionMarket(const string& strMarket)
{
    return strMarket == MARKET_SHO || strMarket == MARKET_SZO;
}

inline bool isOptionMarket(const string& strMarket)
{
    return isFutureOptionMarket(strMarket) || isStockOptionMarket(strMarket);
}

// 期货期权市场码 → 父级期货交易所码 (IFO→IF, SFO→SF, DFO→DF)
// 用于将期权合约归入父级交易所分桶, 使表格按交易所过滤时能同时显示期货和期权
inline const char* optionMarketToParent(const string& strMarket)
{
    if (strMarket == MARKET_IFO) return MARKET_CFFEX.str.c_str();
    if (strMarket == MARKET_SFO) return MARKET_SHFE.str.c_str();
    if (strMarket == MARKET_DFO) return MARKET_DCE.str.c_str();
    return nullptr;
}

#endif // __TKQ_UTILS_QUOTEMETA_H__

