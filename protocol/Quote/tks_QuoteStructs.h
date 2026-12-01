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

namespace tks
{
    // class id
    enum
    {
        TK_CInstrument = 10001,
        TK_CInstrumentDetailBase = 10100,
        TK_CStockInstrumentDetail = 10101,
        TK_CFutureInstrumentDetail = 10102,
        TK_COptionInstrumentDetail = 10103,
        TK_CInstrumentPriceBase = 10200,
        TK_CStockInstrumentPrice = 10201,
        TK_CFutureInstrumentPrice = 10202,
        TK_CDailyKLine = 10300,
        TK_CTimeShareKLine = 10301,
        TK_CETFDetail = 10400,
    };

    // class defines
    class DLL_TRANS_TKS_QUOTE CInstrument : public tks::IData
    {
    public:
        CInstrument();
        CInstrument(const CInstrument& right);
        CInstrument& operator=(const CInstrument& right);
        ~CInstrument();

        // 用于数据排重
        static string genKey(const string& strExchangeID, const string& strInstrumentID);
        static r_uint64 genHashKey(const string& strExchangeID, const string& strInstrumentID, r_uint64 h = 0);
        virtual r_uint64 getHashKey() const;
        virtual fmt::memory_buffer& keyBuffer(fmt::memory_buffer& buf) const;

        string m_strExchangeID; // 市场
        string m_strInstrumentID; // 合约 or 代码
        string m_strInstrumentName; // 合约名称
        r_uint64 m_uSecurityID; // 64位分类ID
    };

    class DLL_TRANS_TKS_QUOTE CInstrumentDetailBase : public tks::IData
    {
    public:
        CInstrumentDetailBase();
        CInstrumentDetailBase(const CInstrumentDetailBase& right);
        CInstrumentDetailBase& operator=(const CInstrumentDetailBase& right);
        ~CInstrumentDetailBase();

        // 用于数据排重
        static string genKey(const CInstrument& stock);
        static r_uint64 genHashKey(const CInstrument& stock, r_uint64 h = 0);
        virtual r_uint64 getHashKey() const;
        virtual fmt::memory_buffer& keyBuffer(fmt::memory_buffer& buf) const;

        CInstrument m_stock; // 合约
        double m_dLimitDownPrice; // 跌停价
        double m_dLimitUpPrice; // 涨停价
        double m_dPrevClosePrice; // 前收价
        double m_dPrevSettlementPrice; // 前结算价
        int m_nSuspend; // 停牌: -1复牌; 0正常; 1当日停牌; >1已停牌天数
        r_int32 m_nPrecision; // 价格精度: 100(股票0.01) / 1000(指数ETF债券0.001)
    };

    class DLL_TRANS_TKS_QUOTE CStockInstrumentDetail : public CInstrumentDetailBase
    {
    public:
        CStockInstrumentDetail();
        CStockInstrumentDetail(const CStockInstrumentDetail& right);
        CStockInstrumentDetail& operator=(const CStockInstrumentDetail& right);
        ~CStockInstrumentDetail();

        // 用于数据排重
        static string genKey(const CInstrument& stock);
        static r_uint64 genHashKey(const CInstrument& stock, r_uint64 h = 0);
        virtual r_uint64 getHashKey() const;
        virtual fmt::memory_buffer& keyBuffer(fmt::memory_buffer& buf) const;

        double m_dTotalVolume; // 总股本
        double m_dFloatVolume; // 流通盘
        int m_nIpoDate; // 上市日期
    };

    class DLL_TRANS_TKS_QUOTE CFutureInstrumentDetail : public CInstrumentDetailBase
    {
    public:
        CFutureInstrumentDetail();
        CFutureInstrumentDetail(const CFutureInstrumentDetail& right);
        CFutureInstrumentDetail& operator=(const CFutureInstrumentDetail& right);
        ~CFutureInstrumentDetail();

        // 用于数据排重
        static string genKey(const CInstrument& stock);
        static r_uint64 genHashKey(const CInstrument& stock, r_uint64 h = 0);
        virtual r_uint64 getHashKey() const;
        virtual fmt::memory_buffer& keyBuffer(fmt::memory_buffer& buf) const;

        int m_nVolumeMultiple; // 合约乘数
        int m_nDeliveryYear; // 交割年
        int m_nDeliveryMonth; // 交割月
        string m_strExpireDate; // 到期日
        int m_nMainContract; // 主力合约: 0非主力; 1主力
        int m_nPositionMainContract; // 持仓主力: 0非; 1是
        bool m_bIsRecent; // 近月
        bool m_bNightFuture; // 夜盘
        double m_dLongMarginRatio; // 多头保证金率
        double m_dShortMarginRatio; // 空头保证金率
        double m_dPreOpenInterest; // 昨持仓
    };

    class DLL_TRANS_TKS_QUOTE COptionInstrumentDetail : public CFutureInstrumentDetail
    {
    public:
        COptionInstrumentDetail();
        COptionInstrumentDetail(const COptionInstrumentDetail& right);
        COptionInstrumentDetail& operator=(const COptionInstrumentDetail& right);
        ~COptionInstrumentDetail();

        // 用于数据排重
        static string genKey(const CInstrument& stock);
        static r_uint64 genHashKey(const CInstrument& stock, r_uint64 h = 0);
        virtual r_uint64 getHashKey() const;
        virtual fmt::memory_buffer& keyBuffer(fmt::memory_buffer& buf) const;

        double m_dOptUnit; // 合约单位
        double m_dMarginUnit; // 单位保证金
        string m_strOptUndlCode; // 标的代码
        string m_strOptUndlMarket; // 标的市场
        string m_strOptUndlName; // 标的名称
        int m_nOptLotSize; // 整手数
        double m_dOptExercisePrice; // 行权价
        int m_nOptType; // 期权类型: -1非期权; 0认购; 1认沽
        double m_dOptUndlRiskFreeRate; // 无风险利率
        double m_dOptUndlHistoryRate; // 历史波动率
    };

    class DLL_TRANS_TKS_QUOTE CInstrumentPriceBase : public tks::IData
    {
    public:
        CInstrumentPriceBase();
        CInstrumentPriceBase(const CInstrumentPriceBase& right);
        CInstrumentPriceBase& operator=(const CInstrumentPriceBase& right);
        ~CInstrumentPriceBase();

        // 用于数据排重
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
    };

    class DLL_TRANS_TKS_QUOTE CStockInstrumentPrice : public CInstrumentPriceBase
    {
    public:
        CStockInstrumentPrice();
        CStockInstrumentPrice(const CStockInstrumentPrice& right);
        CStockInstrumentPrice& operator=(const CStockInstrumentPrice& right);
        ~CStockInstrumentPrice();

        // 用于数据排重
        static string genKey(const CInstrument& stock);
        static r_uint64 genHashKey(const CInstrument& stock, r_uint64 h = 0);
        virtual r_uint64 getHashKey() const;
        virtual fmt::memory_buffer& keyBuffer(fmt::memory_buffer& buf) const;

        double m_dTurnoverRate; // 换手率
        double m_dCommRatio; // 委比
        double m_dCommDiff; // 委差
        double m_dPE2; // 动态市盈率
    };

    class DLL_TRANS_TKS_QUOTE CFutureInstrumentPrice : public CInstrumentPriceBase
    {
    public:
        CFutureInstrumentPrice();
        CFutureInstrumentPrice(const CFutureInstrumentPrice& right);
        CFutureInstrumentPrice& operator=(const CFutureInstrumentPrice& right);
        ~CFutureInstrumentPrice();

        // 用于数据排重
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
    };

    class DLL_TRANS_TKS_QUOTE CDailyKLine : public tks::IData
    {
    public:
        CDailyKLine();
        CDailyKLine(const CDailyKLine& right);
        CDailyKLine& operator=(const CDailyKLine& right);
        ~CDailyKLine();

        // 用于数据排重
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
    };

    class DLL_TRANS_TKS_QUOTE CTimeShareKLine : public tks::IData
    {
    public:
        CTimeShareKLine();
        CTimeShareKLine(const CTimeShareKLine& right);
        CTimeShareKLine& operator=(const CTimeShareKLine& right);
        ~CTimeShareKLine();

        // 用于数据排重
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
    };

    class DLL_TRANS_TKS_QUOTE CETFDetail : public tks::IData
    {
    public:
        CETFDetail();
        CETFDetail(const CETFDetail& right);
        CETFDetail& operator=(const CETFDetail& right);
        ~CETFDetail();

        // 用于数据排重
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
        int m_needPublish; // 是否公布
        int m_reportUnit; // 最小申赎单位 (CU)
        int m_enableCreation; // 是否可申购
        int m_enableRedemption; // 是否可赎回
        int m_creationLimit; // 申购上限
        int m_redemptionLimit; // 赎回上限
    };
} // tks 
#endif // __TK_TKS_QUOTESTRUCTS_H__