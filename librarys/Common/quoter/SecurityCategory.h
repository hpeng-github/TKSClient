/**
 *  SecurityCategory.h — 证券分类 ID 定义 (64 位 bitfield)
 *
 *  参考: 201601_84th_sp1_release2_base/libs/base/src/common/SecurityCategory.h
 *
 *  64 位证券分类 ID 位段布局:
 *
 *    高 32 位 (SECU_CATEGORY_HIGH):
 *      bits 63-62 (2 bit): 不使用 (p4delta 压缩约束: 值 < 2^30)
 *      bits 61-58 (4 bit): Board      市场板块 (主板A/B/中小板/创业板/科创板/北交所)
 *      bits 57-52 (6 bit): MajorKind  证券大分类 (股票/基金/债券/指数/期权/期货/港股/外盘...)
 *      bits 51-44 (8 bit): MinorKind  证券小分类 (沪市/深市/期货交易所/外盘交易所 各一套枚举)
 *      bits 43-40 (4 bit): DetailKind 证券细分类 (ETF细分等, 0-15)
 *      bits 39-32 (8 bit): Market     市场 (上海/深圳/北交所/港交所/期货/外盘, 256 个)
 *
 *    低 32 位 (SECU_CATEGORY_LOW):
 *      bits 31-30 (2 bit): 不使用 (p4delta 压缩约束: 值 < 2^30)
 *      bits 29-0 (30 bit): Attribute  特殊属性位标志 (ST/融资融券/停牌/新股/退市等, 可组合)
 *
 *  说明:
 *    - Market 独占高 32 位 bits 39-32, 不与 Attribute 标志位冲突
 *    - p4delta 压缩约束: 若服务端返回 SECU_CATEGORY_HIGH/LOW 字段,
 *      每个 uint32 值 < 2^30, 高 2 位自然为 0
 *    - 客户端自算分类 ID 时同样遵守此约束, 保持兼容
 *
 *  @author  hxp
 *  @since   2026-11-19
 */
#ifndef __TKQ_SECURITY_CATEGORY_H__
#define __TKQ_SECURITY_CATEGORY_H__

#include <utils/Func/CTypes.h>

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
        // ── 市场板块 (4 bit, bits 61-58, 最多 16 个) ──
        enum Board : r_uint64
        {
            BOARD_UNDEFINED      = 0,
            BOARD_ZHU_BAN_A      = 1,  // 主板A (人民币)
            BOARD_ZHU_BAN_B      = 2,  // 主板B (美元/港币)
            BOARD_ZHONG_XIAO_BAN = 3,  // 中小板
            BOARD_CHUANG_YE_BAN  = 4,  // 创业板
            BOARD_KE_CHUANG_BAN  = 5,  // 科创板
            BOARD_BEI_JIAO       = 6,  // 北交所
            // 7-15 预留
        };

        // ── 市场 (8 bit, bits 39-32, 最多 256 个) ──
        // 独占高 32 位 bits 39-32, 不与 Attribute 标志位冲突
        // 用于按市场过滤 (上海A股/深圳A股), 与 Board(板块) 正交
        // 覆盖现货 + 期货 + 外盘全球交易所
        enum Market : r_uint64
        {
            MARKET_NONE     = 0,
            // ── A 股现货 ──
            MARKET_SH       = 1,   // 上海证券交易所
            MARKET_SZ       = 2,   // 深圳证券交易所
            MARKET_BJ       = 3,   // 北京证券交易所
            MARKET_HK       = 4,   // 港交所
            // ── 期货 ──
            MARKET_CFFEX    = 5,   // 中国金融期货交易所
            MARKET_SHFE     = 6,   // 上海期货交易所
            MARKET_DCE      = 7,   // 大连商品交易所
            MARKET_CZCE     = 8,   // 郑州商品交易所
            MARKET_INE      = 9,   // 上海能源交易中心
            MARKET_GFEX     = 10,  // 广州期货交易所
            // ── 外盘 ──
            MARKET_CME      = 11,  // 芝加哥商品交易所
            MARKET_COMEX    = 12,  // 纽约商品交易所
            MARKET_CBOT     = 13,  // 芝加哥期货交易所
            MARKET_NYMEX    = 14,  // 纽约商业交易所
            MARKET_ICE      = 15,  // 洲际交易所
            MARKET_LME      = 16,  // 伦敦金属交易所
            MARKET_SGX      = 17,  // 新加坡交易所
            MARKET_EUREX    = 18,  // 欧洲期货交易所
            MARKET_ASX      = 19,  // 澳大利亚证券交易所
            MARKET_HKFE     = 20,  // 香港期货交易所
            MARKET_LIFFE    = 21,  // 伦敦国际金融期货交易所
            MARKET_MX       = 22,  // 蒙特利尔交易所
            MARKET_OSE      = 23,  // 大阪交易所
            // 24-255 预留
        };

        // ── 证券大分类 (6 bit, bits 57-52, 最多 64 个) ──
        enum MajorKind : r_uint64
        {
            MAJOR_KIND_UNDEFINED  = 0,
            MAJOR_KIND_INDEX      = 1,  // 指数
            MAJOR_KIND_STOCK      = 2,  // 股票
            MAJOR_KIND_FUND       = 3,  // 基金 (含 ETF/LOF/封基)
            MAJOR_KIND_BOND       = 4,  // 债券
            MAJOR_KIND_WARRANT    = 5,  // 权证
            MAJOR_KIND_REPO       = 6,  // 质押式回购
            MAJOR_KIND_OPTION     = 7,  // 期权
            MAJOR_KIND_PREFERRED  = 8,  // 优先股
            MAJOR_KIND_ABS        = 9,  // 资产支持证券
            MAJOR_KIND_FJY        = 10, // 非交易
            MAJOR_KIND_REIT       = 11, // REITs (房地产信托投资基金)
            // ── 扩展 (基线无, TKS 新增): 期货/港股/外盘 ──
            MAJOR_KIND_FUTURE     = 12, // 期货
            MAJOR_KIND_HK_STOCK   = 13, // 港股
            MAJOR_KIND_HK_FUND    = 14, // 港股基金/ETF
            MAJOR_KIND_FOREIGN    = 15, // 外盘 (CME/COMEX/CBOT/NYMEX/ICE/LME/SGX...)
            // 16-63 预留
        };

        // ── 沪市证券小分类 (8 bit, bits 51-44, 最多 256 个) ──
        // 参考 SecurityCategory.h SHMinorKind
        enum SHMinorKind : r_uint64
        {
            SH_MINOR_KIND_UNDEFINED = 0,
            SH_MINOR_KIND_STOCK_ASH = 1,   // 沪A主板 (人民币)
            SH_MINOR_KIND_STOCK_BSH = 2,   // 沪B (美元)
            SH_MINOR_KIND_STOCK_KSH = 3,   // 科创板
            SH_MINOR_KIND_STOCK_OEQ = 4,   // 其它股票
            SH_MINOR_KIND_FUND_CEF  = 5,   // 封闭式基金
            SH_MINOR_KIND_FUND_EBS  = 6,   // ETF 基金
            SH_MINOR_KIND_FUND_FBL  = 7,   // 跨市场/跨境资金
            SH_MINOR_KIND_FUND_OFN  = 8,   // 其它基金
            SH_MINOR_KIND_FUND_LOF  = 9,   // LOF 基金
            SH_MINOR_KIND_FUND_KES  = 10,  // 科创板ETF
            SH_MINOR_KIND_FUND_KOF  = 11,  // 科创板LOF
            SH_MINOR_KIND_BOND_GBF  = 12,  // 国债/地方债/政府支持债
            SH_MINOR_KIND_BOND_CBF  = 13,  // 企业债
            SH_MINOR_KIND_BOND_CCF  = 14,  // 可转债
            SH_MINOR_KIND_BOND_CPF  = 15,  // 公司债/可交换债
            SH_MINOR_KIND_BOND_TCB  = 16,  // 定向可转债
            SH_MINOR_KIND_BOND_CRP  = 17,  // 通用质押式回购
            SH_MINOR_KIND_BOND_OBD  = 18,  // 其它债券
            SH_MINOR_KIND_BOND_MUNI = 19,  // 地方政府债
            SH_MINOR_KIND_BOND_CMP  = 20,  // 公司债
            SH_MINOR_KIND_AMP       = 21,  // 集合资产管理计划
            SH_MINOR_KIND_OPS       = 22,  // 公开发行优先股
            SH_MINOR_KIND_REITS_RET = 23,  // REITs
            SH_MINOR_KIND_INDEX     = 24,  // 指数
            // 25-255 预留
        };

        // ── 深市证券小分类 (8 bit, bits 51-44, 最多 256 个) ──
        // 参考 SecurityCategory.h SZMinorKind
        enum SZMinorKind : r_uint64
        {
            SZ_MINOR_KIND_UNDEFINED = 0,
            SZ_MINOR_KIND_STOCK_ZA  = 1,   // 深A主板
            SZ_MINOR_KIND_STOCK_ZXB = 2,   // 中小板
            SZ_MINOR_KIND_STOCK_CYB = 3,   // 创业板
            SZ_MINOR_KIND_STOCK_B   = 4,   // 深B
            SZ_MINOR_KIND_BOND_GOV  = 5,   // 国债 (含地方债)
            SZ_MINOR_KIND_BOND_ENT  = 6,   // 企业债
            SZ_MINOR_KIND_BOND_CORP = 7,   // 公司债
            SZ_MINOR_KIND_BOND_CONV = 8,   // 可转债
            SZ_MINOR_KIND_BOND_PRIV = 9,   // 私募债
            SZ_MINOR_KIND_BOND_EXCH = 10,  // 可交换私募债
            SZ_MINOR_KIND_BOND_SUB  = 11,  // 证券公司次级债
            SZ_MINOR_KIND_FUND_ETF  = 12,  // ETF
            SZ_MINOR_KIND_FUND_LOF  = 13,  // LOF
            SZ_MINOR_KIND_FUND_CEF  = 14,  // 封闭式基金
            SZ_MINOR_KIND_INDEX     = 15,  // 指数
            // 16-255 预留
        };

        // ── 期货小分类 (8 bit, bits 51-44, 最多 256 个) ──
        // TKS 新增, 基线无
        enum FutureMinorKind : r_uint64
        {
            FUTURE_MINOR_UNDEFINED = 0,
            FUTURE_MINOR_CFFEX     = 1,   // 中金所 (IF/IH/IC/IM/T/TF/TS)
            FUTURE_MINOR_SHFE      = 2,   // 上期所 (CU/AL/ZN/PB/NI/SN/AU/AG/RB/HC/SS/BU/FU/RU/SP/BC/LU/NR)
            FUTURE_MINOR_DCE       = 3,   // 大商所 (A/B/M/P/C/CS/J/JM/I/EG/L/PP/V/Y)
            FUTURE_MINOR_CZCE      = 4,   // 郑商所 (SR/CF/TA/MA/OI/RM/SF/SM/AP/CJ/CY/UR/SA/PF/PX/SH)
            FUTURE_MINOR_INE       = 5,   // 能源中心 (SC/LU/BC/NR/EU)
            FUTURE_MINOR_GF        = 6,   // 广期所 (SI/LC)
            // 7-255 预留
        };

        // ── 外盘小分类 (8 bit, bits 51-44, 最多 256 个) ──
        // TKS 新增, 基线无. 每个交易所一个值
        enum ForeignMinorKind : r_uint64
        {
            FOREIGN_MINOR_UNDEFINED = 0,
            FOREIGN_MINOR_CME       = 1,   // 芝加哥商品交易所
            FOREIGN_MINOR_COMEX     = 2,   // 纽约商品交易所
            FOREIGN_MINOR_CBOT      = 3,   // 芝加哥期货交易所
            FOREIGN_MINOR_NYMEX     = 4,   // 纽约商业交易所
            FOREIGN_MINOR_ICE       = 5,   // 洲际交易所
            FOREIGN_MINOR_LME       = 6,   // 伦敦金属交易所
            FOREIGN_MINOR_SGX       = 7,   // 新加坡交易所
            FOREIGN_MINOR_EUREX     = 8,   // 欧洲期货交易所
            FOREIGN_MINOR_ASX       = 9,   // 澳大利亚证券交易所
            FOREIGN_MINOR_HKFE      = 10,  // 香港期货交易所
            FOREIGN_MINOR_LIFFE     = 11,  // 伦敦国际金融期货交易所
            FOREIGN_MINOR_MX        = 12,  // 蒙特利尔交易所
            FOREIGN_MINOR_OSE       = 13,  // 大阪交易所
            FOREIGN_MINOR_LPPM      = 14,  // 伦敦铂钯市场
            FOREIGN_MINOR_LBMA      = 15,  // 伦敦金银市场协会
            FOREIGN_MINOR_NYB       = 16,  // 纽约
            FOREIGN_MINOR_CBF       = 17,  // CBF
            // 18-255 预留扩展
        };

        // ── 港股小分类 (8 bit, bits 51-44, 最多 256 个) ──
        // TKS 新增, 基线无
        enum HKMinorKind : r_uint64
        {
            HK_MINOR_KIND_UNDEFINED = 0,
            HK_MINOR_KIND_STOCK     = 1,   // 港股
            HK_MINOR_KIND_ETF       = 2,   // 港股ETF
            HK_MINOR_KIND_INDEX     = 3,   // 港股指数
            HK_MINOR_KIND_BOND      = 4,   // 港股债券
            HK_MINOR_KIND_WARRANT   = 5,   // 港股权证/牛熊证
            HK_MINOR_KIND_HGT       = 6,   // 沪港通
            HK_MINOR_KIND_SGT       = 7,   // 深港通
            // 8-255 预留
        };

        // ── 证券细分类 (4 bit, bits 43-40, 最多 16 个, 0-15) ──
        // 参考 SecurityCategory.h SHDetailKind, 合并 SH/SZ 为一套通用
        // 注意: 仅 0-15, 期货品种细分如需 >15 请使用 MinorKind 扩展
        enum DetailKind : r_uint64
        {
            DETAIL_KIND_UNDEFINED          = 0,
            // ── ETF 细分 ──
            DETAIL_KIND_ETF_SINGLE_SH      = 1,   // 单市场股票(沪)ETF
            DETAIL_KIND_ETF_CROSS_MARKET   = 2,   // 跨市场股票(沪深京)ETF
            DETAIL_KIND_ETF_CROSS_BORDER   = 3,   // 跨境ETF
            DETAIL_KIND_ETF_GOLD           = 4,   // 黄金ETF
            DETAIL_KIND_ETF_FUTURE         = 5,   // 商品期货ETF
            DETAIL_KIND_ETF_BOND           = 6,   // 债券ETF
            DETAIL_KIND_ETF_MONEY          = 7,   // 货币ETF (交易型)
            DETAIL_KIND_ETF_RTMF           = 8,   // 实时申赎货币基金
            DETAIL_KIND_ETF_TECH           = 9,   // 科创板ETF
            DETAIL_KIND_ETF_REIT           = 10,  // 公募REITs
            DETAIL_KIND_ETF_MULTI_ASSET    = 11,  // 多资产ETF
            // ── 期货品种 (MajorKind=FUTURE 时, 用 MinorKind 区分交易所, 品种细分用 MinorKind 扩展) ──
            // 期货品种细分不再使用 DetailKind (4 bit 仅 0-15), 改用 MinorKind 的高位扩展
            // 12-15 预留
        };

        // ── 属性标志 (30 bit, bits 29-0, 可按位组合) ──
        // 参考 SecurityCategory.h Attribute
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
        r_uint64 board()      const { return impl.board; }
        r_uint64 majorKind()  const { return impl.majorKind; }
        r_uint64 minorKind()  const { return impl.minorKind; }
        r_uint64 detailKind() const { return impl.detailKind; }
        r_uint64 attribute()  const { return impl.attribute; }

        // 市场 (bits 39-32, 8 bit = 256 个市场, 独占高 32 位不与 Attribute 冲突)
        r_uint64 market() const { return impl.market; }
        void setMarket(r_uint64 v) { impl.market = v; }

        void setBoard(r_uint64 v)      { impl.board = v; }
        void setMajorKind(r_uint64 v)  { impl.majorKind = v; }
        void setMinorKind(r_uint64 v)  { impl.minorKind = v; }
        void setDetailKind(r_uint64 v) { impl.detailKind = v; }
        void setAttribute(r_uint64 v)  { impl.attribute |= v; }

        // ── 分类查询 ──

        // 白名单: 全市场可交易证券 (股票不含B股 + 基金 + 可转债 + REITs)
        bool isTradeable() const
        {
            r_uint64 mk = majorKind();
            if (mk == MAJOR_KIND_STOCK)
                return board() != BOARD_ZHU_BAN_B;  // 排除B股
            if (mk == MAJOR_KIND_FUND)   return true;
            if (mk == MAJOR_KIND_REIT)   return true;
            if (mk == MAJOR_KIND_BOND)
            {
                r_uint64 minor = minorKind();
                return (minor == SH_MINOR_KIND_BOND_CCF ||
                        minor == SZ_MINOR_KIND_BOND_CONV);
            }
            return false;
        }

        // ETF 匹配
        bool isETF() const
        {
            if (majorKind() != MAJOR_KIND_FUND) return false;
            r_uint64 minor = minorKind();
            return (minor == SH_MINOR_KIND_FUND_EBS ||
                    minor == SZ_MINOR_KIND_FUND_ETF);
        }

        // 可转债匹配
        bool isConvBond() const
        {
            if (majorKind() != MAJOR_KIND_BOND) return false;
            r_uint64 minor = minorKind();
            return (minor == SH_MINOR_KIND_BOND_CCF ||
                    minor == SZ_MINOR_KIND_BOND_CONV);
        }

        // 交易规则: T+0 (当日可买卖) vs T+1 (次日可卖)
        // A股 T+1, 债券/可转债 T+0, ETF 一般 T+1 (跨境/货币 ETF T+0)
        bool isT0() const
        {
            r_uint64 mk = majorKind();
            if (mk == MAJOR_KIND_BOND) return true;       // 债券 T+0
            if (mk == MAJOR_KIND_FUND)
            {
                r_uint64 dk = detailKind();
                return (dk == DETAIL_KIND_ETF_CROSS_BORDER ||  // 跨境ETF T+0
                        dk == DETAIL_KIND_ETF_MONEY);          // 货币ETF T+0
            }
            return false;  // 股票/其余 T+1
        }

    private:
        // 位段布局 (Market 独占高 32 位 bits 39-32, 不与 Attribute 冲突):
        //   bits 63-62: unusedHigh (2 bit) 不使用
        //   bits 61-58: board       (4 bit) 市场板块
        //   bits 57-52: majorKind   (6 bit) 证券大分类
        //   bits 51-44: minorKind   (8 bit) 证券小分类
        //   bits 43-40: detailKind  (4 bit) 证券细分类 (0-15)
        //   bits 39-32: market      (8 bit) 市场 (256 个, 独占)
        //   bits 31-30: unusedLow   (2 bit) 不使用
        //   bits 29-0:  attribute   (30 bit) 特殊属性
        struct Fields
        {
            r_uint64 attribute  : 30;
            r_uint64 unusedLow  : 2;
            r_uint64 market     : 8;
            r_uint64 detailKind : 4;
            r_uint64 minorKind  : 8;
            r_uint64 majorKind  : 6;
            r_uint64 board      : 4;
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

    /// 市场/板块判断
    inline bool isZhuBanA(TKSecuClass id)      { return SecurityType(id).board() == SecurityType::BOARD_ZHU_BAN_A; }
    inline bool isZhuBanB(TKSecuClass id)      { return SecurityType(id).board() == SecurityType::BOARD_ZHU_BAN_B; }
    inline bool isZhongXiaoBan(TKSecuClass id) { return SecurityType(id).board() == SecurityType::BOARD_ZHONG_XIAO_BAN; }
    inline bool isChuangYeBan(TKSecuClass id)  { return SecurityType(id).board() == SecurityType::BOARD_CHUANG_YE_BAN; }
    inline bool isKeChuangBan(TKSecuClass id)  { return SecurityType(id).board() == SecurityType::BOARD_KE_CHUANG_BAN; }
    inline bool isBeiJiao(TKSecuClass id)      { return SecurityType(id).board() == SecurityType::BOARD_BEI_JIAO; }

    /// 证券大分类判断 (只看 MajorKind)
    inline bool isIndex(TKSecuClass id)   { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_INDEX; }
    inline bool isStock(TKSecuClass id)   { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_STOCK; }
    inline bool isFund(TKSecuClass id)    { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_FUND; }
    inline bool isBond(TKSecuClass id)    { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_BOND; }
    inline bool isWarrant(TKSecuClass id) { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_WARRANT; }
    inline bool isRepo(TKSecuClass id)    { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_REPO; }
    inline bool isOption(TKSecuClass id)  { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_OPTION; }
    inline bool isPreferred(TKSecuClass id){return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_PREFERRED; }
    inline bool isREITs(TKSecuClass id)   { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_REIT; }
    inline bool isFuture(TKSecuClass id)  { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_FUTURE; }
    inline bool isForeign(TKSecuClass id) { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_FOREIGN; }
    inline bool isHKStock(TKSecuClass id) { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_HK_STOCK; }
    inline bool isHKFund(TKSecuClass id)  { return SecurityType(id).majorKind() == SecurityType::MAJOR_KIND_HK_FUND; }

    /// 合约乘数: 1手 = N 股/张, 按证券大分类返回
    inline r_int32 lotMultiplier(TKSecuClass id)
    {
        switch (SecurityType(id).majorKind())
        {
        case SecurityType::MAJOR_KIND_BOND:   return 10;   // 债券: 1手=10张
        case SecurityType::MAJOR_KIND_FUTURE: return 1;    // 期货: 1手=1合约
        default:                              return 100;  // 股票/基金: 1手=100股
        }
    }
    
    inline bool isHK(TKSecuClass id)      { return isHKStock(id) || isHKFund(id); }

    /// ETF 判断 (基金大类 + ETF 小分类)
    inline bool isETF(TKSecuClass id)
    {
        SecurityType t(id);
        if (t.majorKind() != SecurityType::MAJOR_KIND_FUND)
            return false;
        r_uint64 mk = t.minorKind();
        return mk == SecurityType::SH_MINOR_KIND_FUND_EBS ||
               mk == SecurityType::SH_MINOR_KIND_FUND_KES ||
               mk == SecurityType::SZ_MINOR_KIND_FUND_ETF;
    }

    /// 可转债判断 (债券大类 + 可转债小分类)
    inline bool isConvBond(TKSecuClass id)
    {
        SecurityType t(id);
        return t.isConvBond();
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
