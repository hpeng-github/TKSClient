/**
 *  XtMetaDef.h — XtServer 行情协议前置定义
 *
 *  统一收录 XtServer 行情接入用到的协议层常量:
 *    1. 元类型 ID (metaId)
 *    2. 请求 / 响应 BSON 字段 key
 *    3. STOCK_LIST 业务字段 ID (与 MetaType.h 对齐)
 *    4. L1_QUOTE 订阅字段 ID
 *    5. 行情周期 / 时间戳边界
 *    6. 股票通配符
 *
 *  说明:
 *    - 字段 ID 以字符串形式定义 (BSON 协议要求 string key)
 *    - 命名风格对齐 libs/base/src/common/MetaType.h
 *    - 仅协议层契约; p4delta 解码内部常量见 XtDataDecoder.h
 *
 *  @author  hxp
 *  @since   2026-11-18
 */
#ifndef __TKSC_XTQUOTECLIENT_XMETADEF_H__
#define __TKSC_XTQUOTECLIENT_XMETADEF_H__

#include <utils/Func/CTypes.h>

namespace tksc
{
    /*==================================================================*
     *  1. 元类型 ID (metaId)                                            *
     *  分段含义 (摘自 MetaType.h):                                       *
     *        1 -  999   基础数据                                         *
     *     1002 - 1999   L2 行情及指标                                    *
     *     2000 - 7999   L1 行情及指标                                    *
     *==================================================================*/
    constexpr r_int32 META_ID_TRADE_DATE = 2;     // 交易日历
    constexpr r_int32 META_ID_STOCK_LIST = 2000;  // 股票列表
    constexpr r_int32 META_ID_ETF_LIST   = 2004;  // ETF 列表
    constexpr r_int32 META_ID_L1_QUOTE     = 3000;  // L1 实时快照
    constexpr r_int32 META_ID_L1_KLINE     = 3001;  // L1 K线数据 (日线)
    constexpr r_int32 META_ID_TIME_SHARE   = 3002;  // 分时行情
    constexpr r_int32 META_ID_FUTURE_QUOTE = 3024;  // 期货 L1 实时快照

    /*==================================================================*
     *  2. 请求 / 响应 BSON 字段 key                                     *
     *==================================================================*/
    // ── 请求字段 ──────────────────────────────────────────────────────
    #define XT_REQ_MARKET       "market"     // 市场代码
    #define XT_REQ_STOCK        "stock"      // 股票代码
    #define XT_REQ_META_ID      "metaId"     // 元类型 ID
    #define XT_REQ_PERIOD       "period"     // 周期 (ms)
    #define XT_REQ_START_TIME   "startTime"  // 起始时间
    #define XT_REQ_TIMETAG      "timeTag"    // 时间标签
    #define XT_REQ_COMPRESS     "compress"   // 是否压缩
    #define XT_REQ_COUNT        "count"      // 请求条数
    #define XT_REQ_FIELDS       "fields"     // 订阅字段列表
    #define XT_REQ_END_TIME     "endTime"    // 结束时间 (K线请求)
    #define XT_REQ_SEQ          "seq"        // 订阅序列号 (取消订阅时使用)

    // ── 响应字段 (与 MetaType.h META_DATA_KEY_* 一致) ────────────────
    #define XT_RSP_STATUS       "status"     // 状态
    #define XT_RSP_PARAMS       "params"     // 参数
    #define XT_RSP_MARKER       "marker"     // 分片标记
    #define XT_RSP_CONTENT      "C"          // 数据内容 (bson 行数组)
    #define XT_RSP_ZLIB         "Z"          // zlib 压缩的 p4delta 列式数据
    #define XT_RSP_HISTORY      "HIS"        // 历史数据标记: 0-推送,1-分段,2-完成

    // ── 交易日历内容元素字段 ──────────────────────────────────────────
    #define XT_FIELD_TRADE_DATE "G"          // 交易日期 timetag

    /*==================================================================*
     *  3. STOCK_LIST 业务字段 ID (metaId=2000)                          *
     *  与 MetaType.h META_FIELD_STOCK_LIST_* 一致                        *
     *==================================================================*/
    #define XT_FIELD_STOCK_CODE            "0"     // 股票代码
    #define XT_FIELD_STOCK_NAME            "1"     // 股票名称
    #define XT_FIELD_STOCK_LAST_CLOSE      "2"     // 昨日收盘价
    #define XT_FIELD_STOCK_LAST_SETTLE     "3"     // 昨日结算
    #define XT_FIELD_STOCK_LAST_OPEN_INT   "4"     // 昨日持仓
    #define XT_FIELD_STOCK_UP_STOP         "5"     // 涨停价
    #define XT_FIELD_STOCK_DN_STOP         "6"     // 跌停价
    #define XT_FIELD_STOCK_TOTAL_VOLUMN    "7"     // 总股本
    #define XT_FIELD_STOCK_FLOAT_VOLUMN    "8"     // 流通盘
    #define XT_FIELD_STOCK_OPEN_DATE       "20"    // 上市日 (特殊值见 MetaType.h)
    #define XT_FIELD_STOCK_SUSPEND         "37"    // 停牌: -1复牌; 0正常; 1当日停牌; >1已停牌天数

    /*==================================================================*
     *  3b. ETF_LIST 业务字段 ID (metaId=2004)                           *
     *  与 FieldType.h FIELD_ETF_CR_* 一致                                *
     *==================================================================*/
    #define XT_FIELD_ETF_CR_CODE              "0"     // 申赎代码
    #define XT_FIELD_ETF_CR_NAME              "1"     // 申赎名称
    #define XT_FIELD_ETF_CR_CASH_COMPONENT    "2"     // 现金差额
    #define XT_FIELD_ETF_CR_NAV_PER_CU        "3"     // 单位净值
    #define XT_FIELD_ETF_CR_NAV               "4"     // 净值
    #define XT_FIELD_ETF_CR_ECC               "5"     // 预估差额
    #define XT_FIELD_ETF_CR_MAX_CASH_RATIO    "6"     // 现金替代比例上限
    #define XT_FIELD_ETF_CR_PUBLISH           "7"     // 是否公布
    #define XT_FIELD_ETF_CR_CU                "8"     // 最小申赎单位
    #define XT_FIELD_ETF_CR_CAN_CREATION      "9"     // 是否可申购
    #define XT_FIELD_ETF_CR_CAN_REDEMPTION    "10"    // 是否可赎回
    #define XT_FIELD_ETF_CR_CREATION_LIMIT    "11"    // 申购上限
    #define XT_FIELD_ETF_CR_REDEMPTION_LIMIT  "12"    // 赎回上限

    // ── ETF_CR 字段 ID 枚举 (数值与协议字段 ID 一致, 供 switch 使用) ──
    enum XtEtfCrFieldID : r_int32
    {
        XT_ETF_CR_FIELD_CODE           = 0,   // 申赎代码
        XT_ETF_CR_FIELD_NAME           = 1,   // 申赎名称
        XT_ETF_CR_FIELD_CASH_BALANCE   = 2,   // 现金差额
        XT_ETF_CR_FIELD_NAV_PER_CU     = 3,   // 单位净值
        XT_ETF_CR_FIELD_NAV            = 4,   // 净值
        XT_ETF_CR_FIELD_ECC            = 5,   // 预估差额
        XT_ETF_CR_FIELD_MAX_CASH_RATIO = 6,   // 现金替代比例上限
        XT_ETF_CR_FIELD_PUBLISH        = 7,   // 是否公布
        XT_ETF_CR_FIELD_CU             = 8,   // 最小申赎单位
        XT_ETF_CR_FIELD_CAN_CREATION   = 9,   // 是否可申购
        XT_ETF_CR_FIELD_CAN_REDEMPTION = 10,  // 是否可赎回
        XT_ETF_CR_FIELD_CREATION_LIMIT = 11,  // 申购上限
        XT_ETF_CR_FIELD_REDEMPTION_LIMIT = 12, // 赎回上限
        XT_ETF_CR_FIELD_COMPONENTS     = 13,  // 成分股列表 (BSON_ARRAY)
    };

    // ── ETF 成分股字段 ID 枚举 ──
    enum XtEtfCompFieldID : r_int32
    {
        XT_ETF_COMP_FIELD_CODE        = 14,  // 成分股代码
        XT_ETF_COMP_FIELD_NAME        = 15,  // 成分股名称
        XT_ETF_COMP_FIELD_VOLUME      = 16,  // 成分股数量
        XT_ETF_COMP_FIELD_CASH_SUB    = 17,  // 现金替代标志
        XT_ETF_COMP_FIELD_MARKET      = 22,  // 成分股市场
    };

    // ── ETF 成分股市场 ID ──
    enum XtEtfCompMarketID : r_int32
    {
        XT_ETF_COMP_MARKET_SH = 1,  // 上交所
        XT_ETF_COMP_MARKET_SZ = 2,  // 深交所
        XT_ETF_COMP_MARKET_HK = 3,  // 港交所
        XT_ETF_COMP_MARKET_BJ = 4,  // 北交所
    };

    // ── 登录结果码 ──
    enum XtResultCode : r_int32
    {
        XT_RESULT_SUCCESS = 0,  // 成功
    };

    // ── K线推送历史标志 ──
    enum XtHisFlag : r_int32
    {
        XT_HIS_FLAG_PUSH      = 0,  // 实时推送
        XT_HIS_FLAG_SEGMENTED = 1,  // 分段历史
        XT_HIS_FLAG_COMPLETE  = 2,  // 完成标记 (通常无数据)
    };

    // ── STOCK_LIST 字段 ID 枚举 (数值与协议字段 ID 一致, 供 switch 使用) ──
    enum XtStockListFieldID : r_int32
    {
        XT_STOCK_FIELD_CODE        = 0,   // 股票代码
        XT_STOCK_FIELD_NAME        = 1,   // 股票名称
        XT_STOCK_FIELD_LAST_CLOSE  = 2,   // 昨日收盘价
        XT_STOCK_FIELD_LAST_SETTLE = 3,   // 昨日结算
        XT_STOCK_FIELD_LAST_OI     = 4,   // 昨日持仓
        XT_STOCK_FIELD_UP_STOP     = 5,   // 涨停价
        XT_STOCK_FIELD_DN_STOP     = 6,   // 跌停价
        XT_STOCK_FIELD_TOTAL_VOL   = 7,   // 总股本
        XT_STOCK_FIELD_FLOAT_VOL   = 8,   // 流通盘
        XT_STOCK_FIELD_OPEN_DATE   = 20,  // 上市日
        XT_STOCK_FIELD_SUSPEND     = 37,  // 停牌状态
    };

    /*==================================================================*
     *  3c. FUTURE_LIST 业务字段 ID (metaId=2000, 期货市场)              *
     *  期货合约列表在 STOCK_LIST 基础上增加的特有字段                    *
     *==================================================================*/
    #define XT_FIELD_FUTURE_VOL_MULT       "9"     // 合约乘数
    #define XT_FIELD_FUTURE_DELIV_YEAR     "12"    // 交割年
    #define XT_FIELD_FUTURE_DELIV_MONTH    "13"    // 交割月
    #define XT_FIELD_FUTURE_EXPIRE_DATE    "21"    // 到期日
    #define XT_FIELD_FUTURE_LONG_MARGIN    "28"    // 多头保证金率
    #define XT_FIELD_FUTURE_SHORT_MARGIN   "29"    // 空头保证金率
    #define XT_FIELD_FUTURE_MAIN           "30"    // 主力合约: 0非主力; 1主力
    #define XT_FIELD_FUTURE_RECENT         "31"    // 近月
    #define XT_FIELD_FUTURE_NIGHT          "34"    // 夜盘
    #define XT_FIELD_FUTURE_POS_MAIN       "58"    // 持仓主力: 0非; 1是
    #define XT_FIELD_FUTURE_VARIETY        "10"    // 品种代码 (如 IF/HO/cu/pb)
    #define XT_FIELD_FUTURE_VARIETY_NAME   "128"   // 品种名称 (如 300股指/沪铜)
    #define XT_FIELD_FUTURE_DELIV_DAY      "14"    // 交割日
    #define XT_FIELD_FUTURE_TICK_SIZE      "113"   // 最小变动价位

    // ── FUTURE_LIST 字段 ID 枚举 ──
    enum XtFutureListFieldID : r_int32
    {
        XT_FUTURE_FIELD_VARIETY      = 10,  // 品种代码
        XT_FUTURE_FIELD_VARIETY_NAME = 128, // 品种名称
        XT_FUTURE_FIELD_VOL_MULT     = 9,   // 合约乘数
        XT_FUTURE_FIELD_DELIV_YEAR   = 12,  // 交割年
        XT_FUTURE_FIELD_DELIV_MONTH  = 13,  // 交割月
        XT_FUTURE_FIELD_DELIV_DAY    = 14,  // 交割日
        XT_FUTURE_FIELD_EXPIRE_DATE  = 21,  // 到期日
        XT_FUTURE_FIELD_TICK_SIZE    = 113, // 最小变动价位
        XT_FUTURE_FIELD_LONG_MARGIN  = 28,  // 多头保证金率
        XT_FUTURE_FIELD_SHORT_MARGIN = 29,  // 空头保证金率
        XT_FUTURE_FIELD_MAIN         = 30,  // 主力合约
        XT_FUTURE_FIELD_RECENT       = 31,  // 近月
        XT_FUTURE_FIELD_NIGHT        = 34,  // 夜盘
        XT_FUTURE_FIELD_POS_MAIN     = 58,  // 持仓主力
    };

    /*==================================================================*
     *  3d. OPTION_LIST 业务字段 ID (metaId=2000, 期权市场)              *
     *  期权合约列表在 FUTURE_LIST 基础上增加的特有字段                   *
     *==================================================================*/
    #define XT_FIELD_OPT_MARGIN_UNIT       "39"    // 单位保证金
    #define XT_FIELD_OPT_EXERCISE_PRICE    "40"    // 行权价
    #define XT_FIELD_OPT_LOT_SIZE          "43"    // 整手数
    #define XT_FIELD_OPT_RISK_FREE_RATE    "47"    // 无风险利率
    #define XT_FIELD_OPT_HISTORY_RATE      "48"    // 历史波动率
    #define XT_FIELD_OPT_UNDL_CODE         "49"    // 标的合约
    #define XT_FIELD_OPT_TYPE              "159"   // 期权类型: -1非期权; 0认购; 1认沽

    // ── OPTION_LIST 字段 ID 枚举 ──
    enum XtOptionListFieldID : r_int32
    {
        XT_OPT_FIELD_MARGIN_UNIT      = 39,   // 单位保证金
        XT_OPT_FIELD_EXERCISE_PRICE   = 40,   // 行权价
        XT_OPT_FIELD_LOT_SIZE         = 43,   // 整手数
        XT_OPT_FIELD_RISK_FREE_RATE   = 47,   // 无风险利率
        XT_OPT_FIELD_HISTORY_RATE     = 48,   // 历史波动率
        XT_OPT_FIELD_UNDL_CODE        = 49,   // 标的合约
        XT_OPT_FIELD_TYPE             = 159,  // 期权类型
    };

    /*==================================================================*
     *  4. L1_QUOTE 订阅字段 ID (metaId=3000)                            *
     *  用于 subscribeL1Quote 时指定订阅字段集合                          *
     *==================================================================*/
    #define XT_FIELD_L1_LAST_PRICE         "48"    // 最新价
    #define XT_FIELD_L1_PRE_CLOSE          "49"    // 昨收价
    #define XT_FIELD_L1_OPEN               "51"    // 开盘价
    #define XT_FIELD_L1_HIGH               "52"    // 最高价
    #define XT_FIELD_L1_LOW                "53"    // 最低价
    #define XT_FIELD_L1_CLOSE              "54"    // 收盘价 / 当前价
    #define XT_FIELD_L1_VOLUME             "55"    // 成交量
    #define XT_FIELD_L1_AMOUNT             "56"    // 成交额
    #define XT_FIELD_L1_AVG_PRICE          "57"    // 均价
    #define XT_FIELD_L1_UP_COUNT           "97"    // 上涨家数
    #define XT_FIELD_L1_DOWN_COUNT         "98"    // 下跌家数
    #define XT_FIELD_L1_FLAT_COUNT         "99"    // 平盘家数
    #define XT_FIELD_L1_BID_VOL1           "100"   // 挂买量1
    #define XT_FIELD_L1_ASK_VOL1           "104"   // 挂卖量1
    #define XT_FIELD_L1_BID_PRICE1         "106"   // 申买价1
    #define XT_FIELD_L1_BID_VOLUME1        "107"   // 申买量1
    #define XT_FIELD_L1_ASK_PRICE1         "108"   // 申卖价1
    #define XT_FIELD_L1_TRADE_COUNT        "118"   // 总笔数 / 成交笔数
    #define XT_FIELD_L1_COMM_RATIO         "113"   // 委比
    #define XT_FIELD_L1_COMM_DIFF          "114"   // 委差
    #define XT_FIELD_L1_TURNOVER_RATE      "122"   // 换手率

    // ── L1_QUOTE 字段 ID 枚举 (数值与协议字段 ID 一致, 供 switch 使用) ──
    enum XtL1QuoteFieldID : r_int32
    {
        XT_L1_FIELD_CODE         = 0,    // 股票代码
        XT_L1_FIELD_LAST_PRICE   = 48,   // 最新价
        XT_L1_FIELD_PRE_CLOSE    = 49,   // 昨收价
        XT_L1_FIELD_OPEN         = 51,   // 开盘价
        XT_L1_FIELD_HIGH         = 52,   // 最高价
        XT_L1_FIELD_LOW          = 53,   // 最低价
        XT_L1_FIELD_CLOSE        = 54,   // 收盘价 / 当前价
        XT_L1_FIELD_VOLUME       = 55,   // 成交量
        XT_L1_FIELD_AMOUNT       = 56,   // 成交额
        XT_L1_FIELD_AVG_PRICE    = 57,   // 均价
        XT_L1_FIELD_UP_COUNT     = 97,   // 上涨家数
        XT_L1_FIELD_DOWN_COUNT   = 98,   // 下跌家数
        XT_L1_FIELD_FLAT_COUNT   = 99,   // 平盘家数
        XT_L1_FIELD_BID_VOL1     = 100,  // 挂买量1
        XT_L1_FIELD_ASK_VOL1     = 104,  // 挂卖量1
        XT_L1_FIELD_BID_PRICE1   = 106,  // 申买价1
        XT_L1_FIELD_BID_VOLUME1  = 107,  // 申买量1
        XT_L1_FIELD_ASK_PRICE1   = 108,  // 申卖价1
        XT_L1_FIELD_COMM_RATIO   = 113,  // 委比
        XT_L1_FIELD_COMM_DIFF    = 114,  // 委差
        XT_L1_FIELD_TRADE_COUNT  = 118,  // 成交笔数
        XT_L1_FIELD_TURNOVER     = 122,  // 换手率
    };

    /*==================================================================*
     *  4c. L1 Mirror Quoter 订阅字段 (PlainCompress 列名)               *
     *  用于 subscribeMirrorQuoter 时指定订阅字段集合                     *
     *  与 MetaType.h META_FIELD_L1_* 一致 (单字符列名)                   *
     *==================================================================*/
    #define XT_MQ_FIELD_LAST_PRICE       "0"   // 当前价 (lastPrice)
    #define XT_MQ_FIELD_VOLUME           "1"   // 成交总量
    #define XT_MQ_FIELD_AVG_PRICE        "2"   // 均价 (全量快照amount主要来源)
    #define XT_MQ_FIELD_OPEN_INT         "3"   // 持仓量
    #define XT_MQ_FIELD_PRE_SETTLE       "4"   // 昨结算
    #define XT_MQ_FIELD_TRADE_COUNT      "5"   // 成交笔数
    #define XT_MQ_FIELD_PE2              "7"   // 动态市盈率
    #define XT_MQ_FIELD_OPEN             "8"   // 开盘价
    #define XT_MQ_FIELD_HIGH             "9"   // 最高价
    #define XT_MQ_FIELD_LOW              "a"   // 最低价
    #define XT_MQ_FIELD_SETTLE           "b"   // 今结算
    #define XT_MQ_FIELD_PRE_CLOSE        "c"   // 前收盘 (preClose)
    // ── 盘口字段 (NewMirror 格式) ────────────────────────────────────
    // NewMirror 格式下 "d" 的 packSize=4, 服务器将 [bidP, askP, bidV, askV] × N档
    // 打包到 "d" 单个 p4delta 列中。只需订阅 "d" 即可获取完整五档买卖价量。
    // CMirrorDecoder::applyFields 对 "d" 做交错解包 (PACK=4, stride=N档×4)。
    // "e"/"f"/"g" 为旧 3000 格式分离字段, NewMirror 下不需单独订阅。
    // 参考: NewMirrorDataDef.cpp NewMirrorQuoterL1::getFieldPackSize
    #define XT_MQ_FIELD_BID_PRICE        "d"   // 盘口五档 (packSize=4: [bidP,askP,bidV,askV]×N档)
    #define XT_MQ_FIELD_BID_VOLUME       "e"   // 旧3000格式: 多档委买量 (NewMirror下不单独订阅)
    #define XT_MQ_FIELD_ASK_PRICE        "f"   // 旧3000格式: 多档委卖价 (NewMirror下不单独订阅)
    #define XT_MQ_FIELD_ASK_VOLUME       "g"   // 旧3000格式: 多档委卖量 (NewMirror下不单独订阅)
    #define XT_MQ_FIELD_STATUS           "h"   // 证券状态
    #define XT_MQ_FIELD_AMOUNT_DIFF      "i"   // 成交额(保留百位, 还原×100)
    #define XT_MQ_FIELD_PRICE_EX         "j"   // 综合成交最新价
    #define XT_MQ_FIELD_VOLUME_EX        "k"   // 综合成交成交量
    #define XT_MQ_FIELD_AMOUNT_EX        "l"   // 综合成交成交额
    #define XT_MQ_FIELD_RAW_VOLUME       "v"   // 原始成交总量
    #define XT_MQ_FIELD_EST_SETTLE       "q"   // 估结算
    #define XT_MQ_FIELD_EST_SETTLE1      "r"   // 估结算1
    #define XT_MQ_FIELD_EXCHANGE_TIME    "z"   // 交易所时间
    // ── 以下为 L1_QUOTE (metaId=3000) BSON 请求字段, 非 NewMirror 订阅字段 ──
    // NewMirror mapCodefield 只注册单字符 "0"~"z", 服务器不推送多数字段。
    // 委比/委差由 CMirrorDecoder::applyFields 用五档买卖量本地计算, 不需订阅。
    // 换手率由 UI 层用 成交量/流通股本 本地计算 (CInstantQuoteParts.cpp)。
    #define XT_MQ_FIELD_COMM_RATIO       "113" // 委比 (L1_QUOTE BSON 字段, 非 NewMirror, 不订阅)
    #define XT_MQ_FIELD_COMM_DIFF        "114" // 委差 (L1_QUOTE BSON 字段, 非 NewMirror, 不订阅)
    #define XT_MQ_FIELD_TURNOVER_RATE    "122" // 换手率 (L1_QUOTE BSON 字段, 非 NewMirror, 不订阅)

    /*==================================================================
     *  4b. L1_KLINE 字段 ID (metaId=3001)                              *
     *  与 MetaType.h META_FIELD_KLINE_* / KlineDataDef.h 对齐            *
     *  K线 "Z" 列式响应的列名即这些字段 ID                              *
     *==================================================================*/
    #define XT_FIELD_KLINE_TIME           "G"     // 时间 (timetag, ms)
    #define XT_FIELD_KLINE_OPEN           "0"     // 开盘价
    #define XT_FIELD_KLINE_HIGH           "1"     // 最高价
    #define XT_FIELD_KLINE_LOW            "2"     // 最低价
    #define XT_FIELD_KLINE_CLOSE          "3"     // 收盘价
    #define XT_FIELD_KLINE_PRE_CLOSE      "4"     // 昨收价 (lastClose)
    #define XT_FIELD_KLINE_VOLUME         "5"     // 成交量
    #define XT_FIELD_KLINE_AMOUNT         "6"     // 成交额
    #define XT_FIELD_KLINE_OPEN_INT       "7"     // 持仓量 (openInterest)
    #define XT_FIELD_KLINE_FLOAT_CAP      "8"     // 流通市值 (float_volume)
    #define XT_FIELD_KLINE_TOTAL_SHARE    "9"     // 总股本 (total_volume)
    #define XT_FIELD_KLINE_DR             "a"     // 除权除息
    #define XT_FIELD_KLINE_TOTAL_DR       "b"     // 累计除权除息
    #define XT_FIELD_KLINE_SUSPEND        "c"     // 停牌
    #define XT_FIELD_KLINE_SETTLEMENT     "d"     // 结算价
    #define XT_FIELD_KLINE_STATUS         "e"     // 状态 / suspendFlag
    #define XT_FIELD_KLINE_DOWN_STOP      "f"     // 跌停价

    // ── K线字段 ID (字符串 → 数值枚举, 供内部映射使用) ──
    enum XtKLineFieldID : r_int32
    {
        XT_KLINE_FIELD_TIME        = 0,   // "G" 时间
        XT_KLINE_FIELD_OPEN        = 1,   // "0"
        XT_KLINE_FIELD_HIGH        = 2,   // "1"
        XT_KLINE_FIELD_LOW         = 3,   // "2"
        XT_KLINE_FIELD_CLOSE       = 4,   // "3"
        XT_KLINE_FIELD_PRE_CLOSE   = 5,   // "4"
        XT_KLINE_FIELD_VOLUME      = 6,   // "5"
        XT_KLINE_FIELD_AMOUNT      = 7,   // "6"
        XT_KLINE_FIELD_OPEN_INT    = 8,   // "7"
        XT_KLINE_FIELD_FLOAT_CAP   = 9,   // "8"
        XT_KLINE_FIELD_TOTAL_SHARE = 10,  // "9"
        XT_KLINE_FIELD_DOWN_STOP   = 11,  // "f"
    };

    /*==================================================================*
     *  5. 行情周期 / 时间戳边界                                         *
     *==================================================================*/
    constexpr r_int64 XT_PERIOD_ONE_MINUTE = 60000;          // 一分钟 (ms)
    constexpr r_int64 XT_PERIOD_ONE_DAY    = 86400000;        // 一天 (ms)
    constexpr r_int64 XT_TIMETAG_START   = 0x92F1DFC800;    // 1990-01-01 00:00:00 (ms)
    constexpr r_int64 XT_TIMETAG_LATEST  = 0x1F3FFFFF830;   // 2038-01-19 03:14:07 (ms)

    /*==================================================================*
     *  6. 股票通配符                                                    *
     *  XtServer 协议: 空串或占位串表示全量 / 特殊集合                    *
     *==================================================================*/
    #define XT_STOCK_ALL       "XXXXXX"   // 全市场股票
    #define XT_STOCK_SPECIAL   "FFFFFF"   // 特殊股票集合

} // namespace tksc

#endif // __TKSC_XTQUOTECLIENT_XMETADEF_H__
