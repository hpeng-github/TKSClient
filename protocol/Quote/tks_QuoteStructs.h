/**
 * AUTO-GENERATED FILE
 * --------------------
 * This file was generated automatically by a Python script.
 * DO NOT MODIFY THIS FILE MANUALLY.
 * Any changes will be overwritten the next time the script runs.
 */

#ifndef __TK_TKS_QUOTESTRUCTS_H__
#define __TK_TKS_QUOTESTRUCTS_H__

#include "tks_QuoteStructs_Def.h"
#include <fmt/format.h>
#include <IData/IData.h>
#include <utils/Serialize/ByteBuffer.h>
#include <utils/Serialize/SchemaContext.h>

namespace tks
{
    // class id
    enum
    {
        TKS_CInstrument = 10001,
        TKS_CInstrumentDetail = 10100,
        TKS_CStockInstrumentDetail = 10101,
        TKS_CFutureInstrumentDetail = 10102,
        TKS_COptionInstrumentDetail = 10103,
        TKS_CInstrumentPrice = 10200,
        TKS_CStockInstrumentPrice = 10201,
        TKS_CFutureInstrumentPrice = 10202,
        TKS_CDailyKLine = 10300,
        TKS_CTimeShareKLine = 10301,
        TKS_CETFDetail = 10400,
    };

    // class defines
    class DLL_TRANS_TKS_QUOTE CInstrument : public tks::IData
    {
    public:
        CInstrument();
        CInstrument(const CInstrument& right);
        CInstrument& operator=(const CInstrument& right);
        ~CInstrument();


        // ---- Schema ----
        static const std::vector<tku::ProtoFieldInfo> s_protoFields;
        static r_uint8 schemaLevelCount();
        static void writeSchemaLevels(tku::ByteBuffer& buf);
        static void writeSchemaLevel(tku::ByteBuffer& buf);
        static void writeSchemaHeader(tku::ByteBuffer& buf);
        static tku::SchemaContext readSchemaHeader(tku::ByteBuffer& buf);
        virtual std::vector<tku::ProtoLevel> getProtoLevels() const override;
        virtual IDataPtr createInstance() const override;

        // ---- 数据排重 ----
        static string genKey(const string& strExchangeID, const string& strInstrumentID);
        static r_uint64 genHashKey(const string& strExchangeID, const string& strInstrumentID, r_uint64 h = 0);
        virtual r_uint64 getHashKey() const;
        virtual fmt::memory_buffer& keyBuffer(fmt::memory_buffer& buf) const;

        string m_strExchangeID; // 市场
        string m_strInstrumentID; // 合约 or 代码
        string m_strInstrumentName; // 合约名称
        r_uint64 m_uSecurityID; // 64位分类ID

        // ---- 字段 ID ----
        static constexpr int TKSF_m_strExchangeID = TKS_CInstrument * 1000 + 0;  // string
        static constexpr int TKSF_m_strInstrumentID = TKS_CInstrument * 1000 + 1;  // string
        static constexpr int TKSF_m_strInstrumentName = TKS_CInstrument * 1000 + 2;  // string
        static constexpr int TKSF_m_uSecurityID = TKS_CInstrument * 1000 + 3;  // r_uint64
    };

    class DLL_TRANS_TKS_QUOTE CInstrumentDetail : public tks::IData
    {
    public:
        CInstrumentDetail();
        CInstrumentDetail(const CInstrumentDetail& right);
        CInstrumentDetail& operator=(const CInstrumentDetail& right);
        ~CInstrumentDetail();


        // ---- Schema ----
        static const std::vector<tku::ProtoFieldInfo> s_protoFields;
        static r_uint8 schemaLevelCount();
        static void writeSchemaLevels(tku::ByteBuffer& buf);
        static void writeSchemaLevel(tku::ByteBuffer& buf);
        static void writeSchemaHeader(tku::ByteBuffer& buf);
        static tku::SchemaContext readSchemaHeader(tku::ByteBuffer& buf);
        virtual std::vector<tku::ProtoLevel> getProtoLevels() const override;
        virtual IDataPtr createInstance() const override;

        // ---- 数据排重 ----
        static string genKey(const CInstrument& stock);
        static r_uint64 genHashKey(const CInstrument& stock, r_uint64 h = 0);
        virtual r_uint64 getHashKey() const;
        virtual fmt::memory_buffer& keyBuffer(fmt::memory_buffer& buf) const;

        CInstrument m_stock; // 合约
        double m_dLimitDownPrice; // 跌停价
        double m_dLimitUpPrice; // 涨停价
        double m_dPrevClosePrice; // 前收价
        double m_dPrevSettlementPrice; // 前结算价
        r_int32 m_nSuspend; // 停牌: -1复牌; 0正常; 1当日停牌; >1已停牌天数
        r_int32 m_nPrecision; // 价格精度: 100(股票0.01) / 1000(指数ETF债券0.001)

        // ---- 字段 ID ----
        static constexpr int TKSF_m_stock = TKS_CInstrumentDetail * 1000 + 0;  // CInstrument
        static constexpr int TKSF_m_dLimitDownPrice = TKS_CInstrumentDetail * 1000 + 1;  // double
        static constexpr int TKSF_m_dLimitUpPrice = TKS_CInstrumentDetail * 1000 + 2;  // double
        static constexpr int TKSF_m_dPrevClosePrice = TKS_CInstrumentDetail * 1000 + 3;  // double
        static constexpr int TKSF_m_dPrevSettlementPrice = TKS_CInstrumentDetail * 1000 + 4;  // double
        static constexpr int TKSF_m_nSuspend = TKS_CInstrumentDetail * 1000 + 5;  // r_int32
        static constexpr int TKSF_m_nPrecision = TKS_CInstrumentDetail * 1000 + 6;  // r_int32
    };

    class DLL_TRANS_TKS_QUOTE CStockInstrumentDetail : public CInstrumentDetail
    {
    public:
        CStockInstrumentDetail();
        CStockInstrumentDetail(const CStockInstrumentDetail& right);
        CStockInstrumentDetail& operator=(const CStockInstrumentDetail& right);
        ~CStockInstrumentDetail();


        // ---- Schema ----
        static const std::vector<tku::ProtoFieldInfo> s_protoFields;
        static r_uint8 schemaLevelCount();
        static void writeSchemaLevels(tku::ByteBuffer& buf);
        static void writeSchemaLevel(tku::ByteBuffer& buf);
        static void writeSchemaHeader(tku::ByteBuffer& buf);
        static tku::SchemaContext readSchemaHeader(tku::ByteBuffer& buf);
        virtual std::vector<tku::ProtoLevel> getProtoLevels() const override;
        virtual IDataPtr createInstance() const override;

        // ---- 数据排重 ----
        static string genKey(const CInstrument& stock);
        static r_uint64 genHashKey(const CInstrument& stock, r_uint64 h = 0);
        virtual r_uint64 getHashKey() const;
        virtual fmt::memory_buffer& keyBuffer(fmt::memory_buffer& buf) const;

        double m_dTotalVolume; // 总股本
        double m_dFloatVolume; // 流通盘
        r_int32 m_nIpoDate; // 上市日期

        // ---- 字段 ID ----
        static constexpr int TKSF_m_dTotalVolume = TKS_CStockInstrumentDetail * 1000 + 0;  // double
        static constexpr int TKSF_m_dFloatVolume = TKS_CStockInstrumentDetail * 1000 + 1;  // double
        static constexpr int TKSF_m_nIpoDate = TKS_CStockInstrumentDetail * 1000 + 2;  // r_int32
    };

    class DLL_TRANS_TKS_QUOTE CFutureInstrumentDetail : public CInstrumentDetail
    {
    public:
        CFutureInstrumentDetail();
        CFutureInstrumentDetail(const CFutureInstrumentDetail& right);
        CFutureInstrumentDetail& operator=(const CFutureInstrumentDetail& right);
        ~CFutureInstrumentDetail();


        // ---- Schema ----
        static const std::vector<tku::ProtoFieldInfo> s_protoFields;
        static r_uint8 schemaLevelCount();
        static void writeSchemaLevels(tku::ByteBuffer& buf);
        static void writeSchemaLevel(tku::ByteBuffer& buf);
        static void writeSchemaHeader(tku::ByteBuffer& buf);
        static tku::SchemaContext readSchemaHeader(tku::ByteBuffer& buf);
        virtual std::vector<tku::ProtoLevel> getProtoLevels() const override;
        virtual IDataPtr createInstance() const override;

        // ---- 数据排重 ----
        static string genKey(const CInstrument& stock);
        static r_uint64 genHashKey(const CInstrument& stock, r_uint64 h = 0);
        virtual r_uint64 getHashKey() const;
        virtual fmt::memory_buffer& keyBuffer(fmt::memory_buffer& buf) const;

        string m_strVarietyCode; // 品种代码 (如 IF/HO/cu/pb)
        string m_strVarietyName; // 品种名称 (如 300股指/沪铜)
        r_int32 m_nVolumeMultiple; // 合约乘数
        r_int32 m_nDeliveryYear; // 交割年
        r_int32 m_nDeliveryMonth; // 交割月
        r_int32 m_nDeliveryDay; // 交割日
        string m_strExpireDate; // 到期日
        double m_dTickSize; // 最小变动价位
        r_int32 m_nMainContract; // 主力合约: 0非主力; 1主力
        r_int32 m_nPositionMainContract; // 持仓主力: 0非; 1是
        bool m_bIsRecent; // 近月
        bool m_bNightFuture; // 夜盘
        double m_dLongMarginRatio; // 多头保证金率
        double m_dShortMarginRatio; // 空头保证金率
        double m_dPreOpenInterest; // 昨持仓

        // ---- 字段 ID ----
        static constexpr int TKSF_m_strVarietyCode = TKS_CFutureInstrumentDetail * 1000 + 0;  // string
        static constexpr int TKSF_m_strVarietyName = TKS_CFutureInstrumentDetail * 1000 + 1;  // string
        static constexpr int TKSF_m_nVolumeMultiple = TKS_CFutureInstrumentDetail * 1000 + 2;  // r_int32
        static constexpr int TKSF_m_nDeliveryYear = TKS_CFutureInstrumentDetail * 1000 + 3;  // r_int32
        static constexpr int TKSF_m_nDeliveryMonth = TKS_CFutureInstrumentDetail * 1000 + 4;  // r_int32
        static constexpr int TKSF_m_nDeliveryDay = TKS_CFutureInstrumentDetail * 1000 + 5;  // r_int32
        static constexpr int TKSF_m_strExpireDate = TKS_CFutureInstrumentDetail * 1000 + 6;  // string
        static constexpr int TKSF_m_dTickSize = TKS_CFutureInstrumentDetail * 1000 + 7;  // double
        static constexpr int TKSF_m_nMainContract = TKS_CFutureInstrumentDetail * 1000 + 8;  // r_int32
        static constexpr int TKSF_m_nPositionMainContract = TKS_CFutureInstrumentDetail * 1000 + 9;  // r_int32
        static constexpr int TKSF_m_bIsRecent = TKS_CFutureInstrumentDetail * 1000 + 10;  // bool
        static constexpr int TKSF_m_bNightFuture = TKS_CFutureInstrumentDetail * 1000 + 11;  // bool
        static constexpr int TKSF_m_dLongMarginRatio = TKS_CFutureInstrumentDetail * 1000 + 12;  // double
        static constexpr int TKSF_m_dShortMarginRatio = TKS_CFutureInstrumentDetail * 1000 + 13;  // double
        static constexpr int TKSF_m_dPreOpenInterest = TKS_CFutureInstrumentDetail * 1000 + 14;  // double
    };

    class DLL_TRANS_TKS_QUOTE COptionInstrumentDetail : public CFutureInstrumentDetail
    {
    public:
        COptionInstrumentDetail();
        COptionInstrumentDetail(const COptionInstrumentDetail& right);
        COptionInstrumentDetail& operator=(const COptionInstrumentDetail& right);
        ~COptionInstrumentDetail();


        // ---- Schema ----
        static const std::vector<tku::ProtoFieldInfo> s_protoFields;
        static r_uint8 schemaLevelCount();
        static void writeSchemaLevels(tku::ByteBuffer& buf);
        static void writeSchemaLevel(tku::ByteBuffer& buf);
        static void writeSchemaHeader(tku::ByteBuffer& buf);
        static tku::SchemaContext readSchemaHeader(tku::ByteBuffer& buf);
        virtual std::vector<tku::ProtoLevel> getProtoLevels() const override;
        virtual IDataPtr createInstance() const override;

        // ---- 数据排重 ----
        static string genKey(const CInstrument& stock);
        static r_uint64 genHashKey(const CInstrument& stock, r_uint64 h = 0);
        virtual r_uint64 getHashKey() const;
        virtual fmt::memory_buffer& keyBuffer(fmt::memory_buffer& buf) const;

        double m_dOptUnit; // 合约单位
        double m_dMarginUnit; // 单位保证金
        string m_strOptUndlCode; // 标的代码
        string m_strOptUndlMarket; // 标的市场
        string m_strOptUndlName; // 标的名称
        r_int32 m_nOptLotSize; // 整手数
        double m_dOptExercisePrice; // 行权价
        r_int32 m_nOptType; // 期权类型: -1非期权; 0认购; 1认沽
        double m_dOptUndlRiskFreeRate; // 无风险利率
        double m_dOptUndlHistoryRate; // 历史波动率

        // ---- 字段 ID ----
        static constexpr int TKSF_m_dOptUnit = TKS_COptionInstrumentDetail * 1000 + 0;  // double
        static constexpr int TKSF_m_dMarginUnit = TKS_COptionInstrumentDetail * 1000 + 1;  // double
        static constexpr int TKSF_m_strOptUndlCode = TKS_COptionInstrumentDetail * 1000 + 2;  // string
        static constexpr int TKSF_m_strOptUndlMarket = TKS_COptionInstrumentDetail * 1000 + 3;  // string
        static constexpr int TKSF_m_strOptUndlName = TKS_COptionInstrumentDetail * 1000 + 4;  // string
        static constexpr int TKSF_m_nOptLotSize = TKS_COptionInstrumentDetail * 1000 + 5;  // r_int32
        static constexpr int TKSF_m_dOptExercisePrice = TKS_COptionInstrumentDetail * 1000 + 6;  // double
        static constexpr int TKSF_m_nOptType = TKS_COptionInstrumentDetail * 1000 + 7;  // r_int32
        static constexpr int TKSF_m_dOptUndlRiskFreeRate = TKS_COptionInstrumentDetail * 1000 + 8;  // double
        static constexpr int TKSF_m_dOptUndlHistoryRate = TKS_COptionInstrumentDetail * 1000 + 9;  // double
    };

    class DLL_TRANS_TKS_QUOTE CInstrumentPrice : public tks::IData
    {
    public:
        CInstrumentPrice();
        CInstrumentPrice(const CInstrumentPrice& right);
        CInstrumentPrice& operator=(const CInstrumentPrice& right);
        ~CInstrumentPrice();


        // ---- Schema ----
        static const std::vector<tku::ProtoFieldInfo> s_protoFields;
        static r_uint8 schemaLevelCount();
        static void writeSchemaLevels(tku::ByteBuffer& buf);
        static void writeSchemaLevel(tku::ByteBuffer& buf);
        static void writeSchemaHeader(tku::ByteBuffer& buf);
        static tku::SchemaContext readSchemaHeader(tku::ByteBuffer& buf);
        virtual std::vector<tku::ProtoLevel> getProtoLevels() const override;
        virtual IDataPtr createInstance() const override;

        // ---- 数据排重 ----
        static string genKey(const CInstrument& stock);
        static r_uint64 genHashKey(const CInstrument& stock, r_uint64 h = 0);
        virtual r_uint64 getHashKey() const;
        virtual fmt::memory_buffer& keyBuffer(fmt::memory_buffer& buf) const;

        CInstrument m_stock; // 合约
        double m_dLastPrice; // 最新价
        double m_dUpDownRate; // 涨跌幅
        double m_dUpDown; // 涨跌
        double m_dLowestPrice; // 最低价
        double m_dHighestPrice; // 最高价
        double m_dOpenPrice; // 开盘价
        double m_dVolume; // 成交量(手)
        double m_dAmount; // 成交额(元)
        double m_dBidPrice1; // 申买价1
        double m_dBidVolume1; // 申买量1
        double m_dBidPrice2; // 申买价2
        double m_dBidVolume2; // 申买量2
        double m_dBidPrice3; // 申买价3
        double m_dBidVolume3; // 申买量3
        double m_dBidPrice4; // 申买价4
        double m_dBidVolume4; // 申买量4
        double m_dBidPrice5; // 申买价5
        double m_dBidVolume5; // 申买量5
        double m_dAskPrice1; // 申卖价1
        double m_dAskVolume1; // 申卖量1
        double m_dAskPrice2; // 申卖价2
        double m_dAskVolume2; // 申卖量2
        double m_dAskPrice3; // 申卖价3
        double m_dAskVolume3; // 申卖量3
        double m_dAskPrice4; // 申卖价4
        double m_dAskVolume4; // 申卖量4
        double m_dAskPrice5; // 申卖价5
        double m_dAskVolume5; // 申卖量5

        // ---- 字段 ID ----
        static constexpr int TKSF_m_stock = TKS_CInstrumentPrice * 1000 + 0;  // CInstrument
        static constexpr int TKSF_m_dLastPrice = TKS_CInstrumentPrice * 1000 + 1;  // double
        static constexpr int TKSF_m_dUpDownRate = TKS_CInstrumentPrice * 1000 + 2;  // double
        static constexpr int TKSF_m_dUpDown = TKS_CInstrumentPrice * 1000 + 3;  // double
        static constexpr int TKSF_m_dLowestPrice = TKS_CInstrumentPrice * 1000 + 4;  // double
        static constexpr int TKSF_m_dHighestPrice = TKS_CInstrumentPrice * 1000 + 5;  // double
        static constexpr int TKSF_m_dOpenPrice = TKS_CInstrumentPrice * 1000 + 6;  // double
        static constexpr int TKSF_m_dVolume = TKS_CInstrumentPrice * 1000 + 7;  // double
        static constexpr int TKSF_m_dAmount = TKS_CInstrumentPrice * 1000 + 8;  // double
        static constexpr int TKSF_m_dBidPrice1 = TKS_CInstrumentPrice * 1000 + 9;  // double
        static constexpr int TKSF_m_dBidVolume1 = TKS_CInstrumentPrice * 1000 + 10;  // double
        static constexpr int TKSF_m_dBidPrice2 = TKS_CInstrumentPrice * 1000 + 11;  // double
        static constexpr int TKSF_m_dBidVolume2 = TKS_CInstrumentPrice * 1000 + 12;  // double
        static constexpr int TKSF_m_dBidPrice3 = TKS_CInstrumentPrice * 1000 + 13;  // double
        static constexpr int TKSF_m_dBidVolume3 = TKS_CInstrumentPrice * 1000 + 14;  // double
        static constexpr int TKSF_m_dBidPrice4 = TKS_CInstrumentPrice * 1000 + 15;  // double
        static constexpr int TKSF_m_dBidVolume4 = TKS_CInstrumentPrice * 1000 + 16;  // double
        static constexpr int TKSF_m_dBidPrice5 = TKS_CInstrumentPrice * 1000 + 17;  // double
        static constexpr int TKSF_m_dBidVolume5 = TKS_CInstrumentPrice * 1000 + 18;  // double
        static constexpr int TKSF_m_dAskPrice1 = TKS_CInstrumentPrice * 1000 + 19;  // double
        static constexpr int TKSF_m_dAskVolume1 = TKS_CInstrumentPrice * 1000 + 20;  // double
        static constexpr int TKSF_m_dAskPrice2 = TKS_CInstrumentPrice * 1000 + 21;  // double
        static constexpr int TKSF_m_dAskVolume2 = TKS_CInstrumentPrice * 1000 + 22;  // double
        static constexpr int TKSF_m_dAskPrice3 = TKS_CInstrumentPrice * 1000 + 23;  // double
        static constexpr int TKSF_m_dAskVolume3 = TKS_CInstrumentPrice * 1000 + 24;  // double
        static constexpr int TKSF_m_dAskPrice4 = TKS_CInstrumentPrice * 1000 + 25;  // double
        static constexpr int TKSF_m_dAskVolume4 = TKS_CInstrumentPrice * 1000 + 26;  // double
        static constexpr int TKSF_m_dAskPrice5 = TKS_CInstrumentPrice * 1000 + 27;  // double
        static constexpr int TKSF_m_dAskVolume5 = TKS_CInstrumentPrice * 1000 + 28;  // double
    };

    class DLL_TRANS_TKS_QUOTE CStockInstrumentPrice : public CInstrumentPrice
    {
    public:
        CStockInstrumentPrice();
        CStockInstrumentPrice(const CStockInstrumentPrice& right);
        CStockInstrumentPrice& operator=(const CStockInstrumentPrice& right);
        ~CStockInstrumentPrice();


        // ---- Schema ----
        static const std::vector<tku::ProtoFieldInfo> s_protoFields;
        static r_uint8 schemaLevelCount();
        static void writeSchemaLevels(tku::ByteBuffer& buf);
        static void writeSchemaLevel(tku::ByteBuffer& buf);
        static void writeSchemaHeader(tku::ByteBuffer& buf);
        static tku::SchemaContext readSchemaHeader(tku::ByteBuffer& buf);
        virtual std::vector<tku::ProtoLevel> getProtoLevels() const override;
        virtual IDataPtr createInstance() const override;

        // ---- 数据排重 ----
        static string genKey(const CInstrument& stock);
        static r_uint64 genHashKey(const CInstrument& stock, r_uint64 h = 0);
        virtual r_uint64 getHashKey() const;
        virtual fmt::memory_buffer& keyBuffer(fmt::memory_buffer& buf) const;

        double m_dTurnoverRate; // 换手率
        double m_dCommRatio; // 委比
        double m_dCommDiff; // 委差
        double m_dPE2; // 动态市盈率

        // ---- 字段 ID ----
        static constexpr int TKSF_m_dTurnoverRate = TKS_CStockInstrumentPrice * 1000 + 0;  // double
        static constexpr int TKSF_m_dCommRatio = TKS_CStockInstrumentPrice * 1000 + 1;  // double
        static constexpr int TKSF_m_dCommDiff = TKS_CStockInstrumentPrice * 1000 + 2;  // double
        static constexpr int TKSF_m_dPE2 = TKS_CStockInstrumentPrice * 1000 + 3;  // double
    };

    class DLL_TRANS_TKS_QUOTE CFutureInstrumentPrice : public CInstrumentPrice
    {
    public:
        CFutureInstrumentPrice();
        CFutureInstrumentPrice(const CFutureInstrumentPrice& right);
        CFutureInstrumentPrice& operator=(const CFutureInstrumentPrice& right);
        ~CFutureInstrumentPrice();


        // ---- Schema ----
        static const std::vector<tku::ProtoFieldInfo> s_protoFields;
        static r_uint8 schemaLevelCount();
        static void writeSchemaLevels(tku::ByteBuffer& buf);
        static void writeSchemaLevel(tku::ByteBuffer& buf);
        static void writeSchemaHeader(tku::ByteBuffer& buf);
        static tku::SchemaContext readSchemaHeader(tku::ByteBuffer& buf);
        virtual std::vector<tku::ProtoLevel> getProtoLevels() const override;
        virtual IDataPtr createInstance() const override;

        // ---- 数据排重 ----
        static string genKey(const CInstrument& stock);
        static r_uint64 genHashKey(const CInstrument& stock, r_uint64 h = 0);
        virtual r_uint64 getHashKey() const;
        virtual fmt::memory_buffer& keyBuffer(fmt::memory_buffer& buf) const;

        double m_dOpenInterest; // 持仓量
        double m_dPreSettlementPrice; // 前结算价
        double m_dSettlementPrice; // 结算价
        double m_dPreOpenInterest; // 昨持仓
        double m_dPreDelta; // 昨虚实度
        double m_dCurrDelta; // 今虚实度
        double m_dEstimateSettlementPrice; // 预估结算价
        double m_dUpperLimitPrice; // 涨停板
        double m_dLowerLimitPrice; // 跌停板

        // ---- 字段 ID ----
        static constexpr int TKSF_m_dOpenInterest = TKS_CFutureInstrumentPrice * 1000 + 0;  // double
        static constexpr int TKSF_m_dPreSettlementPrice = TKS_CFutureInstrumentPrice * 1000 + 1;  // double
        static constexpr int TKSF_m_dSettlementPrice = TKS_CFutureInstrumentPrice * 1000 + 2;  // double
        static constexpr int TKSF_m_dPreOpenInterest = TKS_CFutureInstrumentPrice * 1000 + 3;  // double
        static constexpr int TKSF_m_dPreDelta = TKS_CFutureInstrumentPrice * 1000 + 4;  // double
        static constexpr int TKSF_m_dCurrDelta = TKS_CFutureInstrumentPrice * 1000 + 5;  // double
        static constexpr int TKSF_m_dEstimateSettlementPrice = TKS_CFutureInstrumentPrice * 1000 + 6;  // double
        static constexpr int TKSF_m_dUpperLimitPrice = TKS_CFutureInstrumentPrice * 1000 + 7;  // double
        static constexpr int TKSF_m_dLowerLimitPrice = TKS_CFutureInstrumentPrice * 1000 + 8;  // double
    };

    class DLL_TRANS_TKS_QUOTE CDailyKLine : public tks::IData
    {
    public:
        CDailyKLine();
        CDailyKLine(const CDailyKLine& right);
        CDailyKLine& operator=(const CDailyKLine& right);
        ~CDailyKLine();


        // ---- Schema ----
        static const std::vector<tku::ProtoFieldInfo> s_protoFields;
        static r_uint8 schemaLevelCount();
        static void writeSchemaLevels(tku::ByteBuffer& buf);
        static void writeSchemaLevel(tku::ByteBuffer& buf);
        static void writeSchemaHeader(tku::ByteBuffer& buf);
        static tku::SchemaContext readSchemaHeader(tku::ByteBuffer& buf);
        virtual std::vector<tku::ProtoLevel> getProtoLevels() const override;
        virtual IDataPtr createInstance() const override;

        // ---- 数据排重 ----
        static string genKey();
        static r_uint64 genHashKey(r_uint64 h = 0);
        virtual r_uint64 getHashKey() const;
        virtual fmt::memory_buffer& keyBuffer(fmt::memory_buffer& buf) const;

        double m_dOpen; // 开盘价
        double m_dColse; // 收盘价
        double m_dLowest; // 最低价
        double m_dHighest; // 最高价
        double m_dVolume; // 成交量(手)
        double m_dAmount; // 成交额(元)

        // ---- 字段 ID ----
        static constexpr int TKSF_m_dOpen = TKS_CDailyKLine * 1000 + 0;  // double
        static constexpr int TKSF_m_dColse = TKS_CDailyKLine * 1000 + 1;  // double
        static constexpr int TKSF_m_dLowest = TKS_CDailyKLine * 1000 + 2;  // double
        static constexpr int TKSF_m_dHighest = TKS_CDailyKLine * 1000 + 3;  // double
        static constexpr int TKSF_m_dVolume = TKS_CDailyKLine * 1000 + 4;  // double
        static constexpr int TKSF_m_dAmount = TKS_CDailyKLine * 1000 + 5;  // double
    };

    class DLL_TRANS_TKS_QUOTE CTimeShareKLine : public tks::IData
    {
    public:
        CTimeShareKLine();
        CTimeShareKLine(const CTimeShareKLine& right);
        CTimeShareKLine& operator=(const CTimeShareKLine& right);
        ~CTimeShareKLine();


        // ---- Schema ----
        static const std::vector<tku::ProtoFieldInfo> s_protoFields;
        static r_uint8 schemaLevelCount();
        static void writeSchemaLevels(tku::ByteBuffer& buf);
        static void writeSchemaLevel(tku::ByteBuffer& buf);
        static void writeSchemaHeader(tku::ByteBuffer& buf);
        static tku::SchemaContext readSchemaHeader(tku::ByteBuffer& buf);
        virtual std::vector<tku::ProtoLevel> getProtoLevels() const override;
        virtual IDataPtr createInstance() const override;

        // ---- 数据排重 ----
        static string genKey();
        static r_uint64 genHashKey(r_uint64 h = 0);
        virtual r_uint64 getHashKey() const;
        virtual fmt::memory_buffer& keyBuffer(fmt::memory_buffer& buf) const;

        r_int64 m_nTime; // 时间 (ms timetag)
        double m_dOpen; // 开盘价
        double m_dHigh; // 最高价
        double m_dLow; // 最低价
        double m_dClose; // 收盘价
        double m_dPreClose; // 昨收价
        double m_dVolume; // 成交量
        double m_dAmount; // 成交额

        // ---- 字段 ID ----
        static constexpr int TKSF_m_nTime = TKS_CTimeShareKLine * 1000 + 0;  // r_int64
        static constexpr int TKSF_m_dOpen = TKS_CTimeShareKLine * 1000 + 1;  // double
        static constexpr int TKSF_m_dHigh = TKS_CTimeShareKLine * 1000 + 2;  // double
        static constexpr int TKSF_m_dLow = TKS_CTimeShareKLine * 1000 + 3;  // double
        static constexpr int TKSF_m_dClose = TKS_CTimeShareKLine * 1000 + 4;  // double
        static constexpr int TKSF_m_dPreClose = TKS_CTimeShareKLine * 1000 + 5;  // double
        static constexpr int TKSF_m_dVolume = TKS_CTimeShareKLine * 1000 + 6;  // double
        static constexpr int TKSF_m_dAmount = TKS_CTimeShareKLine * 1000 + 7;  // double
    };

    class DLL_TRANS_TKS_QUOTE CETFDetail : public tks::IData
    {
    public:
        CETFDetail();
        CETFDetail(const CETFDetail& right);
        CETFDetail& operator=(const CETFDetail& right);
        ~CETFDetail();


        // ---- Schema ----
        static const std::vector<tku::ProtoFieldInfo> s_protoFields;
        static r_uint8 schemaLevelCount();
        static void writeSchemaLevels(tku::ByteBuffer& buf);
        static void writeSchemaLevel(tku::ByteBuffer& buf);
        static void writeSchemaHeader(tku::ByteBuffer& buf);
        static tku::SchemaContext readSchemaHeader(tku::ByteBuffer& buf);
        virtual std::vector<tku::ProtoLevel> getProtoLevels() const override;
        virtual IDataPtr createInstance() const override;

        // ---- 数据排重 ----
        static string genKey(const string& etfExchID, const string& etfCode);
        static r_uint64 genHashKey(const string& etfExchID, const string& etfCode, r_uint64 h = 0);
        virtual r_uint64 getHashKey() const;
        virtual fmt::memory_buffer& keyBuffer(fmt::memory_buffer& buf) const;

        string m_etfExchID; // 市场
        string m_etfCode; // 申赎代码
        string m_etfName; // 申赎名称
        double m_cashBalance; // 现金差额
        double m_navPerCU; // 单位净值
        double m_nav; // 净值
        double m_ecc; // 预估差额
        double m_maxCashRatio; // 现金替代比例上限
        r_int32 m_needPublish; // 是否公布
        r_int32 m_reportUnit; // 最小申赎单位 (CU)
        r_int32 m_enableCreation; // 是否可申购
        r_int32 m_enableRedemption; // 是否可赎回
        r_int32 m_creationLimit; // 申购上限
        r_int32 m_redemptionLimit; // 赎回上限

        // ---- 字段 ID ----
        static constexpr int TKSF_m_etfExchID = TKS_CETFDetail * 1000 + 0;  // string
        static constexpr int TKSF_m_etfCode = TKS_CETFDetail * 1000 + 1;  // string
        static constexpr int TKSF_m_etfName = TKS_CETFDetail * 1000 + 2;  // string
        static constexpr int TKSF_m_cashBalance = TKS_CETFDetail * 1000 + 3;  // double
        static constexpr int TKSF_m_navPerCU = TKS_CETFDetail * 1000 + 4;  // double
        static constexpr int TKSF_m_nav = TKS_CETFDetail * 1000 + 5;  // double
        static constexpr int TKSF_m_ecc = TKS_CETFDetail * 1000 + 6;  // double
        static constexpr int TKSF_m_maxCashRatio = TKS_CETFDetail * 1000 + 7;  // double
        static constexpr int TKSF_m_needPublish = TKS_CETFDetail * 1000 + 8;  // r_int32
        static constexpr int TKSF_m_reportUnit = TKS_CETFDetail * 1000 + 9;  // r_int32
        static constexpr int TKSF_m_enableCreation = TKS_CETFDetail * 1000 + 10;  // r_int32
        static constexpr int TKSF_m_enableRedemption = TKS_CETFDetail * 1000 + 11;  // r_int32
        static constexpr int TKSF_m_creationLimit = TKS_CETFDetail * 1000 + 12;  // r_int32
        static constexpr int TKSF_m_redemptionLimit = TKS_CETFDetail * 1000 + 13;  // r_int32
    };
} // tks 
#endif // __TK_TKS_QUOTESTRUCTS_H__