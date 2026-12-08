/**
 *  SecurityCategory.h — 证券分类 ID 定义 (64 位 bitfield)
 *
 *  64 位证券分类 ID 位段布局 (2026-12-06 重构, 3 层有效层级):
 *
 *    高 32 位 (SECU_CATEGORY_HIGH):
 *      bits 63-62 (2 bit):  unusedHigh  不使用 (p4delta 压缩约束: 值 < 2^30)
 *      bits 61-54 (8 bit):  Market      市场 (交易所: SH/SZ/BJ/HK/CFFEX/SHFE/DCE/CZCE/INE/GFEX/外盘)
 *      bits 53-46 (8 bit):  MajorKind   证券大类 (股票/债券/基金/ETF/期货/期货期权/套利/港股/外盘)
 *      bits 45-36 (10 bit): MinorKind   证券子类 (股票板块/债券类型/ETF子类型/期货品种索引)
 *      bits 35-32 (4 bit):  unusedMid   不使用 (原 DetailKind 砍掉, 位段分给 MajorKind+MinorKind)
 *
 *    低 32 位 (SECU_CATEGORY_LOW):
 *      bits 31-30 (2 bit):  unusedLow   不使用 (p4delta 压缩约束: 值 < 2^30)
 *      bits 29-0  (30 bit): Attribute   特殊属性位标志 (ST/融资融券/停牌/新股/退市等, 可组合)
 *
 *  层级关系 (从高位到低位 = 从宽到窄):
 *    Market → MajorKind → MinorKind → Attribute
 *
 *  说明:
 *    - DetailKind 已删除, 原内容并入 MinorKind:
 *        期货品种索引 → MinorKind (MajorKind == FUTURE/FUTURE_OPTION)
 *        ETF 子类型   → MinorKind (MajorKind == ETF)
 *    - ETF 从基金子类提升为独立 MajorKind
 *    - 期货/期货期权/套利合约拆为 3 个独立 MajorKind (原为 FUTURE 下的 MinorKind)
 *    - p4delta 压缩约束: 高/低各 32 位值 < 2^30, 顶部 2 位自然为 0
 *
 *  @author  hxp
 *  @since   2026-11-19
 *  @refact  2026-12-06
 */
#ifndef __TKQ_SECURITY_CATEGORY_H__
#define __TKQ_SECURITY_CATEGORY_H__

#include <utils/Func/CTypes.h>
#include <string>

namespace tkq
{
    /// 证券分类 ID 类型 (64 位)
    using TKSecuClass = r_uint64;

    /**************************************************************************/
    /*  证券分类: 64 位 bitfield, 含位段提取/设置方法                         */
    /**************************************************************************/
    class SecurityType
    {
    public:
        // ── 市场 (8 bit, bits 61-54, 最多 256 个) ──
        // 第 1 层: 交易所, 覆盖现货 + 期货 + 外盘
        enum Market : r_uint64
        {
            MARKET_NONE     = 0,
            // ── A 股现货 (1-4) ──
            MARKET_SH       = 1,   // 上海证券交易所
            MARKET_SZ       = 2,   // 深圳证券交易所
            MARKET_BJ       = 3,   // 北京证券交易所
            MARKET_HK       = 4,   // 港交所
            // ── 期货 (5-10) ──
            MARKET_CFFEX    = 5,   // 中国金融期货交易所
            MARKET_SHFE     = 6,   // 上海期货交易所
            MARKET_DCE      = 7,   // 大连商品交易所
            MARKET_CZCE     = 8,   // 郑州商品交易所
            MARKET_INE      = 9,   // 上海能源交易中心
            MARKET_GFEX     = 10,  // 广州期货交易所
            // ── 国内预留 (11-16) ──
            // 11-16 预留给国内市场扩展
            // ── 外盘 (17+) ──
            MARKET_CME      = 17,  // 芝加哥商品交易所
            MARKET_COMEX    = 18,  // 纽约商品交易所
            MARKET_CBOT     = 19,  // 芝加哥期货交易所
            MARKET_NYMEX    = 20,  // 纽约商业交易所
            MARKET_ICE      = 21,  // 洲际交易所
            MARKET_LME      = 22,  // 伦敦金属交易所
            MARKET_SGX      = 23,  // 新加坡交易所
            MARKET_EUREX    = 24,  // 欧洲期货交易所
            MARKET_ASX      = 25,  // 澳大利亚证券交易所
            MARKET_HKFE     = 26,  // 香港期货交易所
            MARKET_LIFFE    = 27,  // 伦敦国际金融期货交易所
            MARKET_MX       = 28,  // 蒙特利尔交易所
            MARKET_OSE      = 29,  // 大阪交易所
            // 30-255 预留
        };

        // ── 证券大类 (8 bit, bits 53-46, 最多 256 个) ──
        // 第 2 层: 按品种性质划分, 每个值是独立的证券类型
        enum MajorKind : r_uint64
        {
            MAJOR_KIND_UNDEFINED  = 0,
            // ── 现货证券 (1-20) ──
            MAJOR_KIND_INDEX        = 1,  // 指数
            MAJOR_KIND_STOCK        = 2,  // 股票
            MAJOR_KIND_BOND         = 3,  // 债券
            MAJOR_KIND_FUND         = 4,  // 基金 (LOF/封基/REITs, 不含ETF)
            MAJOR_KIND_ETF          = 5,  // ETF (从基金子类提升为大类)
            MAJOR_KIND_WARRANT      = 6,  // 权证
            MAJOR_KIND_REPO         = 7,  // 质押式回购
            MAJOR_KIND_STOCK_OPTION = 8,  // 股票期权 (ETF期权等)
            MAJOR_KIND_PREFERRED    = 9,  // 优先股
            MAJOR_KIND_ABS          = 10, // 资产支持证券
            MAJOR_KIND_FJY          = 11, // 非交易
            MAJOR_KIND_REIT         = 12, // REITs (房地产信托投资基金)
            // 13-20 预留
            // ── 期货相关 (30-39) ──
            MAJOR_KIND_FUTURE        = 30, // 期货
            MAJOR_KIND_FUTURE_OPTION = 31, // 期货期权
            MAJOR_KIND_FUTURE_SPREAD = 32, // 套利合约
            // 33-39 预留
            // ── 港股相关 (40-49) ──
            MAJOR_KIND_HK_STOCK   = 40, // 港股
            MAJOR_KIND_HK_FUND    = 41, // 港股基金
            MAJOR_KIND_HK_ETF     = 42, // 港股ETF
            MAJOR_KIND_HK_BOND    = 43, // 港股债券
            MAJOR_KIND_HK_INDEX   = 44, // 港股指数
            MAJOR_KIND_HK_WARRANT = 45, // 港股权证/牛熊证
            // 46-49 预留
            // ── 外盘 (50-59) ──
            MAJOR_KIND_FOREIGN    = 50, // 外盘
            // 51-255 预留
        };

        // ── 证券子类 (10 bit, bits 45-36, 最多 1024 个) ──
        // 第 3 层: 值的含义取决于 MajorKind, 同一值在不同大类下含义不同
        //   STOCK          → 1=主板A, 2=主板B, 3=中小板, 4=创业板, 5=科创板, 6=北交所
        //   BOND           → 1=国债, 2=可转债, 3=公司债, 4=企业债, 5=回购, 6=地方债
        //   FUND           → 1=LOF, 2=封基, 3=REITs
        //   ETF            → 1=单市场沪, 2=跨市场, 3=跨境, 4=黄金, 5=商品期货, 6=债券, 7=货币, 8=实时申赎, 9=科创板, 10=REITs, 11=多资产
        //   FUTURE/OPTION  → 品种索引 (1-N, 按交易所编号, 见 s_varietyTable)
        //   FOREIGN        → 1=CME, 2=COMEX, 3=CBOT, ... (交易所编号)
        //   HK_STOCK       → 1=港股, 2=沪港通, 3=深港通
        enum MinorKind : r_uint64
        {
            MINOR_UNDEFINED        = 0,

            // ── 股票板块 (MajorKind == STOCK) ──
            STOCK_MAIN_A           = 1,  // 主板A (人民币)
            STOCK_MAIN_B           = 2,  // 主板B (美元/港币)
            STOCK_SME              = 3,  // 中小板
            STOCK_CHINEXT          = 4,  // 创业板
            STOCK_STAR             = 5,  // 科创板
            STOCK_BSE              = 6,  // 北交所
            STOCK_OTHER            = 7,  // 其它股票

            // ── 债券类型 (MajorKind == BOND) ──
            BOND_GOV               = 1,  // 国债/政府债
            BOND_CONV              = 2,  // 可转债
            BOND_CORP              = 3,  // 公司债/可交换债
            BOND_ENT               = 4,  // 企业债
            BOND_REPO              = 5,  // 质押式回购
            BOND_MUNI              = 6,  // 地方政府债
            BOND_OTHER             = 7,  // 其它债券

            // ── 基金类型 (MajorKind == FUND, 不含ETF) ──
            FUND_LOF               = 1,  // LOF 基金
            FUND_CEF               = 2,  // 封闭式基金
            FUND_REIT              = 3,  // REITs
            FUND_OTHER             = 4,  // 其它基金

            // ── ETF 子类型 (MajorKind == ETF) ──
            ETF_SINGLE_SH          = 1,   // 单市场股票(沪)ETF
            ETF_CROSS_MARKET       = 2,   // 跨市场股票(沪深京)ETF
            ETF_CROSS_BORDER       = 3,   // 跨境ETF
            ETF_GOLD               = 4,   // 黄金ETF
            ETF_FUTURE             = 5,   // 商品期货ETF
            ETF_BOND               = 6,   // 债券ETF
            ETF_MONEY              = 7,   // 货币ETF (交易型)
            ETF_RTMF               = 8,   // 实时申赎货币基金
            ETF_TECH               = 9,   // 科创板ETF
            ETF_REIT               = 10,  // 公募REITs
            ETF_MULTI_ASSET        = 11,  // 多资产ETF

            // ── 外盘子类 (MajorKind == FOREIGN) ──
            FOREIGN_CME            = 1,   // 芝加哥商品交易所
            FOREIGN_COMEX          = 2,   // 纽约商品交易所
            FOREIGN_CBOT           = 3,   // 芝加哥期货交易所
            FOREIGN_NYMEX          = 4,   // 纽约商业交易所
            FOREIGN_ICE            = 5,   // 洲际交易所
            FOREIGN_LME            = 6,   // 伦敦金属交易所
            FOREIGN_SGX            = 7,   // 新加坡交易所
            FOREIGN_EUREX          = 8,   // 欧洲期货交易所
            FOREIGN_ASX            = 9,   // 澳大利亚证券交易所
            FOREIGN_HKFE           = 10,  // 香港期货交易所
            FOREIGN_LIFFE          = 11,  // 伦敦国际金融期货交易所
            FOREIGN_MX             = 12,  // 蒙特利尔交易所
            FOREIGN_OSE            = 13,  // 大阪交易所
            FOREIGN_LPPM           = 14,  // 伦敦铂钯市场
            FOREIGN_LBMA           = 15,  // 伦敦金银市场协会
            FOREIGN_NYB            = 16,  // 纽约
            FOREIGN_CBF            = 17,  // CBF

            // ── 港股子类 (MajorKind == HK_STOCK 等) ──
            HK_STOCK_              = 1,   // 港股
            HK_HGT                 = 2,   // 沪港通
            HK_SGT                 = 3,   // 深港通
        };

        // ── 属性标志 (30 bit, bits 29-0, 可按位组合) ──
        enum Attribute : r_uint64
        {
            ATTR_UNDEFINED            = 0x00000000,
            ATTR_CDR                  = 0x00000001,  // CDR (中国存托凭证)
            ATTR_PROFIT               = 0x00000002,  // 已盈利
            ATTR_MARGIN_TRADING       = 0x00000004,  // 融资标的
            ATTR_SHORT_SELLING        = 0x00000008,  // 融券标的
            ATTR_DIFF_VOTING_RIGHT    = 0x00000010,  // 表决权差异
            ATTR_INNOVATIVE_ENTERPRISE= 0x00000020,  // 创新企业
            ATTR_OPENING_DAY          = 0x00000080,  // 上市首日 (新股/重新上市)
            ATTR_DAY_TRADING          = 0x00000100,  // 当日回转交易
            ATTR_SPECIAL_BOND         = 0x00000200,  // 特定债券转让
            ATTR_TENDER_OFFER         = 0x00000400,  // 要约收购
            ATTR_DELISTING_FINISHING  = 0x00000800,  // 退市整理期
            ATTR_PRICE_UNLIMITED      = 0x00001000,  // 无涨跌幅限制
            ATTR_EX_RIGHT             = 0x00002000,  // 除权
            ATTR_EX_DIVIDEND          = 0x00004000,  // 除息
            ATTR_SUSPENSION           = 0x00008000,  // 全天停牌
            ATTR_ST                   = 0x00010000,  // ST
            ATTR_STAR_ST              = 0x00020000,  // *ST
            ATTR_DELISTING_WARNING    = 0x00040000,  // 退市风险警示
            ATTR_VIE                  = 0x00080000,  // VIE 架构
            ATTR_WKB                  = 0x00100000,  // 未盈利科创板
            ATTR_UKB                  = 0x00200000,  // 科创板表决权差异
            ATTR_JWB                  = 0x00400000,  // 科创板具有协议控制架构
            ATTR_BC                   = 0x00800000,  // 北交所
            ATTR_ORDER_BY_LIMIT_PRICE = 0x04000000,  // 支持限价下单
            ATTR_ORDER_BY_MARKET_PRICE= 0x08000000,  // 支持市价下单
            ATTR_IS_ETF_FUND          = 0x10000000,  // 证券类型为ETF
        };

    public:
        SecurityType() : data(0) {}
        SecurityType(r_uint64 val) : data(val) {}
        SecurityType(r_uint32 high, r_uint32 low) { conv.high = high; conv.low = low; }
        SecurityType& operator=(r_uint64 val) { data = val; return *this; }

        void set(r_uint32 high, r_uint32 low) { conv.high = high; conv.low = low; }

        r_uint64 value()      const { return data; }
        r_uint32 high()       const { return conv.high; }
        r_uint32 low()        const { return conv.low; }
        r_uint64 majorKind()  const { return impl.majorKind; }
        r_uint64 minorKind()  const { return impl.minorKind; }
        r_uint64 attribute()  const { return impl.attribute; }

        // 市场 (bits 61-54, 8 bit)
        r_uint64 market() const { return impl.market; }
        void setMarket(r_uint64 v) { impl.market = v; }

        void setMajorKind(r_uint64 v) { impl.majorKind = v; }
        void setMinorKind(r_uint64 v) { impl.minorKind = v; }
        void setAttribute(r_uint64 v) { impl.attribute |= v; }

        // ── 分类查询 ──

        // 白名单: 全市场可交易证券 (股票不含B股 + 基金 + ETF + 可转债 + REITs)
        bool isTradeable() const
        {
            r_uint64 mk = majorKind();
            if (mk == MAJOR_KIND_STOCK)
                return minorKind() != STOCK_MAIN_B;  // 排除B股
            if (mk == MAJOR_KIND_FUND)   return true;
            if (mk == MAJOR_KIND_ETF)    return true;
            if (mk == MAJOR_KIND_REIT)   return true;
            if (mk == MAJOR_KIND_BOND)
                return minorKind() == BOND_CONV;  // 仅可转债
            return false;
        }

        // ETF 匹配
        bool isETF() const
        {
            return majorKind() == MAJOR_KIND_ETF;
        }

        // 可转债匹配
        bool isConvBond() const
        {
            return (majorKind() == MAJOR_KIND_BOND &&
                    minorKind() == BOND_CONV);
        }

        // 交易规则: T+0 (当日可买卖) vs T+1 (次日可卖)
        bool isT0() const
        {
            r_uint64 mk = majorKind();
            if (mk == MAJOR_KIND_BOND) return true;       // 债券 T+0
            if (mk == MAJOR_KIND_ETF)
            {
                r_uint64 mn = minorKind();
                return (mn == ETF_CROSS_BORDER ||  // 跨境ETF T+0
                        mn == ETF_MONEY);          // 货币ETF T+0
            }
            return false;  // 股票/其余 T+1
        }

    private:
        // 位段布局 (2026-12-06 重构, 3 层有效层级):
        //   bits 63-62: unusedHigh (2 bit)  不使用
        //   bits 61-54: market     (8 bit)  市场 (第 1 层)
        //   bits 53-46: majorKind  (8 bit)  证券大类 (第 2 层)
        //   bits 45-36: minorKind  (10 bit) 证券子类 (第 3 层)
        //   bits 35-32: unusedMid  (4 bit)  不使用 (原 DetailKind)
        //   bits 31-30: unusedLow  (2 bit)  不使用
        //   bits 29-0:  attribute  (30 bit) 特殊属性
        struct Fields
        {
            r_uint64 attribute  : 30;
            r_uint64 unusedLow  : 2;
            r_uint64 unusedMid  : 4;
            r_uint64 minorKind  : 10;
            r_uint64 majorKind  : 8;
            r_uint64 market     : 8;
            r_uint64 unusedHigh : 2;
        };

        struct Converter
        {
            r_uint32 low;
            r_uint32 high;
        };

        union
        {
            r_uint64  data;
            Fields    impl;
            Converter conv;
        };
    };

    /**************************************************************************/
    /*  分类判断内联函数                                                      */
    /**************************************************************************/

    /// 证券大类判断 (只看 MajorKind)
    inline bool isIndex(TKSecuClass id)   { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_INDEX; }
    inline bool isStock(TKSecuClass id)   { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_STOCK; }
    inline bool isBond(TKSecuClass id)    { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_BOND; }
    inline bool isFund(TKSecuClass id)    { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_FUND; }
    inline bool isETF(TKSecuClass id)     { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_ETF; }
    inline bool isWarrant(TKSecuClass id) { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_WARRANT; }
    inline bool isRepo(TKSecuClass id)    { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_REPO; }
    inline bool isOption(TKSecuClass id)  { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_STOCK_OPTION; }
    inline bool isPreferred(TKSecuClass id){return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_PREFERRED; }
    inline bool isREITs(TKSecuClass id)   { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_REIT; }
    inline bool isForeign(TKSecuClass id) { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_FOREIGN; }

    /// 港股判断 (MajorKind 在 HK_STOCK ~ HK_WARRANT 范围内)
    inline bool isHKStock(TKSecuClass id)
    {
        r_uint64 mk = SecurityType(id).majorKind();
        return mk >= SecurityType::MAJOR_KIND_HK_STOCK && mk <= SecurityType::MAJOR_KIND_HK_WARRANT;
    }
    inline bool isHKFund(TKSecuClass id)  { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_HK_FUND; }
    inline bool isHK(TKSecuClass id)      { return isHKStock(id); }

    /// 期货相关判断 (MajorKind 为 FUTURE / FUTURE_OPTION / FUTURE_SPREAD)
    inline bool isFuture(TKSecuClass id)
    {
        r_uint64 mk = SecurityType(id).majorKind();
        return mk == SecurityType::MAJOR_KIND_FUTURE ||
               mk == SecurityType::MAJOR_KIND_FUTURE_OPTION ||
               mk == SecurityType::MAJOR_KIND_FUTURE_SPREAD;
    }
    inline bool isFutureNormal(TKSecuClass id)
    {
        return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_FUTURE;
    }
    inline bool isFutureOption(TKSecuClass id)
    {
        return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_FUTURE_OPTION;
    }
    inline bool isFutureSpread(TKSecuClass id)
    {
        return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_FUTURE_SPREAD;
    }

    /// 按品种代码判定 MajorKind (期权/套利/普通期货)
    /// 这是期货子类型的唯一判定来源, classifyFuture 只设默认值 FUTURE
    inline TKSecuClass reclassifySpreadByVariety(TKSecuClass id, const std::string& strVarietyCode)
    {
        if (strVarietyCode.empty())
            return id;
        SecurityType t(id);
        // 仅对期货相关大类进行重分类
        r_uint64 mk = t.majorKind();
        if (mk != SecurityType::MAJOR_KIND_FUTURE &&
            mk != SecurityType::MAJOR_KIND_FUTURE_OPTION &&
            mk != SecurityType::MAJOR_KIND_FUTURE_SPREAD)
            return id;

        // ── 套利检测 (大小写不敏感) ──
        // IPS=郑商所跨品种, SPD=郑商所跨期, SPC=大商所/广期所跨品种
        bool bSpread = false;
        if (strVarietyCode.size() >= 3)
        {
            char c0 = strVarietyCode[0], c1 = strVarietyCode[1], c2 = strVarietyCode[2];
            // 转大写比较
            if (c0 >= 'a' && c0 <= 'z') c0 -= 32;
            if (c1 >= 'a' && c1 <= 'z') c1 -= 32;
            if (c2 >= 'a' && c2 <= 'z') c2 -= 32;
            if ((c0 == 'I' && c1 == 'P' && c2 == 'S') ||
                (c0 == 'S' && c1 == 'P' && (c2 == 'D' || c2 == 'C')))
                bSpread = true;
        }
        if (!bSpread)
        {
            for (size_t i = 0; i < strVarietyCode.size(); ++i)
            {
                if (strVarietyCode[i] == '&' || strVarietyCode[i] == ' ')
                {
                    bSpread = true;
                    break;
                }
            }
        }
        if (bSpread)
        {
            t.setMajorKind(SecurityType::MAJOR_KIND_FUTURE_SPREAD);
            return t.value();
        }

        // ── 期权检测 (按品种代码) ──
        // SHFE/DCE/INE/GFEX: _o 后缀 (如 cu_o, a_o, sc_o)
        // CFFEX: 期权品种码 IO/HO/MO (与期货 IF/IH/IC/IM 不同)
        // CZCE: 末尾 C/P (如 SRC=白糖认购, SRP=白糖认沽, CFC=棉花认购)
        // GFEX 部分期权: 品种字段返回中文 "期权"
        bool bOption = false;
        if (strVarietyCode.find("_o") != std::string::npos ||
            strVarietyCode.find("_O") != std::string::npos)
            bOption = true;
        if (!bOption && (strVarietyCode == "IO" || strVarietyCode == "HO" || strVarietyCode == "MO"))
            bOption = true;
        if (!bOption && strVarietyCode.find("\xe6\x9c\x9f\xe6\x9d\x83") != std::string::npos)
            bOption = true;  // "期权" UTF-8
        // CZCE: 品种码 >= 3 字符且末尾为 C/P (大小写不敏感)
        if (!bOption && strVarietyCode.size() >= 3)
        {
            char last = strVarietyCode.back();
            if (last == 'C' || last == 'P' || last == 'c' || last == 'p')
                bOption = true;
        }
        if (bOption)
        {
            t.setMajorKind(SecurityType::MAJOR_KIND_FUTURE_OPTION);
            return t.value();
        }

        // 普通期货
        t.setMajorKind(SecurityType::MAJOR_KIND_FUTURE);
        return t.value();
    }

    /// 股票板块判断 (MajorKind == STOCK + MinorKind)
    inline bool isZhuBanA(TKSecuClass id)
    {
        SecurityType t(id);
        return t.majorKind() == SecurityType::MAJOR_KIND_STOCK &&
               t.minorKind() == SecurityType::STOCK_MAIN_A;
    }
    inline bool isZhuBanB(TKSecuClass id)
    {
        SecurityType t(id);
        return t.majorKind() == SecurityType::MAJOR_KIND_STOCK &&
               t.minorKind() == SecurityType::STOCK_MAIN_B;
    }
    inline bool isZhongXiaoBan(TKSecuClass id)
    {
        SecurityType t(id);
        return t.majorKind() == SecurityType::MAJOR_KIND_STOCK &&
               t.minorKind() == SecurityType::STOCK_SME;
    }
    inline bool isChuangYeBan(TKSecuClass id)
    {
        SecurityType t(id);
        return t.majorKind() == SecurityType::MAJOR_KIND_STOCK &&
               t.minorKind() == SecurityType::STOCK_CHINEXT;
    }
    inline bool isKeChuangBan(TKSecuClass id)
    {
        SecurityType t(id);
        return t.majorKind() == SecurityType::MAJOR_KIND_STOCK &&
               t.minorKind() == SecurityType::STOCK_STAR;
    }
    inline bool isBeiJiao(TKSecuClass id)
    {
        SecurityType t(id);
        return t.majorKind() == SecurityType::MAJOR_KIND_STOCK &&
               t.minorKind() == SecurityType::STOCK_BSE;
    }

    /// 合约乘数: 1手 = N 股/张, 按证券大类返回
    inline r_int32 lotMultiplier(TKSecuClass id)
    {
        r_uint64 mk = SecurityType(id).majorKind();
        switch (mk)
        {
        case SecurityType::MAJOR_KIND_BOND:         return 10;   // 债券: 1手=10张
        case SecurityType::MAJOR_KIND_FUTURE:       return 1;    // 期货: 1手=1合约
        case SecurityType::MAJOR_KIND_FUTURE_OPTION:return 1;    // 期货期权: 1手=1合约
        case SecurityType::MAJOR_KIND_FUTURE_SPREAD:return 1;    // 套利: 1手=1合约
        default:                                    return 100;  // 股票/基金/ETF: 1手=100股
        }
    }

    /// 可转债判断 (债券大类 + 可转债子类)
    inline bool isConvBond(TKSecuClass id)
    {
        SecurityType t(id);
        return t.isConvBond();
    }

    /// 期货品种索引 (MinorKind 字段, 0 = 未设置)
    inline r_uint64 futureVarietyIndex(TKSecuClass id)
    {
        return SecurityType(id).minorKind();
    }

    /// 属性判断 (低 30 位位标志)
    inline bool isST(TKSecuClass id)          { return id & SecurityType::ATTR_ST; }
    inline bool isStarST(TKSecuClass id)      { return id & SecurityType::ATTR_STAR_ST; }
    inline bool isSuspended(TKSecuClass id)   { return id & SecurityType::ATTR_SUSPENSION; }
    inline bool isMarginTrading(TKSecuClass id){return id & SecurityType::ATTR_MARGIN_TRADING; }
    inline bool isShortSelling(TKSecuClass id){return id & SecurityType::ATTR_SHORT_SELLING; }
    inline bool isDayTrading(TKSecuClass id)  { return id & SecurityType::ATTR_DAY_TRADING; }
    inline bool isOpeningDay(TKSecuClass id)  { return id & SecurityType::ATTR_OPENING_DAY; }
    inline bool isDelistingFinishing(TKSecuClass id) { return id & SecurityType::ATTR_DELISTING_FINISHING; }

    /// 比较分类是否属于某大类 (parent 为 MajorKind 级别)
    inline bool isSubCategory(TKSecuClass id, r_uint64 parentMajorKind)
    {
        if (parentMajorKind == 0) return true;  // ALL
        return SecurityType(id).majorKind() == parentMajorKind;
    }

} // namespace tkq

#endif // __TKQ_SECURITY_CATEGORY_H__
