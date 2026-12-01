/**
 * AUTO-GENERATED FILE
 * --------------------
 * This file was generated automatically by a Python script.
 * DO NOT MODIFY THIS FILE MANUALLY.
 * Any changes will be overwritten the next time the script runs.
 */

#include "tks_QuoteStructs.h"


namespace tks
{
    /**********************************************************************/
    /* class CInstrument                                                   *
    /**********************************************************************/
    CInstrument::CInstrument()
        : m_uSecurityID(tku::defaultValue<r_uint64>())
    {

    }

    CInstrument::CInstrument(const CInstrument& right)
        : m_strExchangeID(right.m_strExchangeID)
        , m_strInstrumentID(right.m_strInstrumentID)
        , m_strInstrumentName(right.m_strInstrumentName)
        , m_uSecurityID(right.m_uSecurityID)
    {

    }

    CInstrument& CInstrument::operator=(const CInstrument& right)
    {
        return *this;
    }

    string CInstrument::genKey(const string& strExchangeID, const string& strInstrumentID)
    {
        fmt::memory_buffer buf;
        fmt::format_to(back_inserter(buf), "{}", strExchangeID);
        fmt::format_to(back_inserter(buf), "{}", TK_SPLITTER);
        fmt::format_to(back_inserter(buf), "{}", strInstrumentID);
        return fmt::to_string(buf);
    }

    r_uint64 CInstrument::genHashKey(const string& strExchangeID, const string& strInstrumentID, r_uint64 h /* = 0*/)
    {
        const string& k = CInstrument::genKey(strExchangeID, strInstrumentID);
        h = tku::genHash(h, k);
        return h;
    }

    r_uint64 CInstrument::getHashKey() const
    {
        return genHashKey(m_strExchangeID, m_strInstrumentID);
    }

    fmt::memory_buffer& CInstrument::keyBuffer(fmt::memory_buffer& buf) const
    {
        fmt::format_to(back_inserter(buf), "{}", m_strExchangeID);
        fmt::format_to(back_inserter(buf), "{}", TK_SPLITTER);
        fmt::format_to(back_inserter(buf), "{}", m_strInstrumentID);
        return buf;
    }

    CInstrument::~CInstrument()
    {

    }


    /**********************************************************************/
    /* class CInstrumentDetailBase                                         *
    /**********************************************************************/
    CInstrumentDetailBase::CInstrumentDetailBase()
        : m_dLimitDownPrice(tku::defaultValue<double>())
        , m_dLimitUpPrice(tku::defaultValue<double>())
        , m_dPrevClosePrice(tku::defaultValue<double>())
        , m_dPrevSettlementPrice(tku::defaultValue<double>())
        , m_nSuspend(tku::defaultValue<int>())
        , m_nPrecision(tku::defaultValue<r_int32>())
    {

    }

    CInstrumentDetailBase::CInstrumentDetailBase(const CInstrumentDetailBase& right)
        : m_stock(right.m_stock)
        , m_dLimitDownPrice(right.m_dLimitDownPrice)
        , m_dLimitUpPrice(right.m_dLimitUpPrice)
        , m_dPrevClosePrice(right.m_dPrevClosePrice)
        , m_dPrevSettlementPrice(right.m_dPrevSettlementPrice)
        , m_nSuspend(right.m_nSuspend)
        , m_nPrecision(right.m_nPrecision)
    {

    }

    CInstrumentDetailBase& CInstrumentDetailBase::operator=(const CInstrumentDetailBase& right)
    {
        return *this;
    }

    string CInstrumentDetailBase::genKey(const CInstrument& stock)
    {
        fmt::memory_buffer buf;
        stock.keyBuffer(buf);
        return fmt::to_string(buf);
    }

    r_uint64 CInstrumentDetailBase::genHashKey(const CInstrument& stock, r_uint64 h /* = 0*/)
    {
        const string& k = CInstrumentDetailBase::genKey(stock);
        h = tku::genHash(h, k);
        return h;
    }

    r_uint64 CInstrumentDetailBase::getHashKey() const
    {
        return genHashKey(m_stock);
    }

    fmt::memory_buffer& CInstrumentDetailBase::keyBuffer(fmt::memory_buffer& buf) const
    {
        m_stock.keyBuffer(buf);
        return buf;
    }

    CInstrumentDetailBase::~CInstrumentDetailBase()
    {

    }


    /**********************************************************************/
    /* class CStockInstrumentDetail                                        *
    /**********************************************************************/
    CStockInstrumentDetail::CStockInstrumentDetail()
        : CInstrumentDetailBase()
        , m_dTotalVolume(tku::defaultValue<double>())
        , m_dFloatVolume(tku::defaultValue<double>())
        , m_nIpoDate(tku::defaultValue<int>())
    {

    }

    CStockInstrumentDetail::CStockInstrumentDetail(const CStockInstrumentDetail& right)
        : CInstrumentDetailBase(right)
        , m_dTotalVolume(right.m_dTotalVolume)
        , m_dFloatVolume(right.m_dFloatVolume)
        , m_nIpoDate(right.m_nIpoDate)
    {

    }

    CStockInstrumentDetail& CStockInstrumentDetail::operator=(const CStockInstrumentDetail& right)
    {
        return *this;
    }

    string CStockInstrumentDetail::genKey(const CInstrument& stock)
    {
        return CInstrumentDetailBase::genKey(stock);
    }

    r_uint64 CStockInstrumentDetail::genHashKey(const CInstrument& stock, r_uint64 h /* = 0*/)
    {
        return CInstrumentDetailBase::genHashKey(stock, h);
    }

    r_uint64 CStockInstrumentDetail::getHashKey() const
    {
        return CInstrumentDetailBase::getHashKey();
    }

    fmt::memory_buffer& CStockInstrumentDetail::keyBuffer(fmt::memory_buffer& buf) const
    {
        CInstrumentDetailBase::keyBuffer(buf);
        return buf;
    }

    CStockInstrumentDetail::~CStockInstrumentDetail()
    {

    }


    /**********************************************************************/
    /* class CFutureInstrumentDetail                                       *
    /**********************************************************************/
    CFutureInstrumentDetail::CFutureInstrumentDetail()
        : CInstrumentDetailBase()
        , m_nVolumeMultiple(tku::defaultValue<int>())
        , m_nDeliveryYear(tku::defaultValue<int>())
        , m_nDeliveryMonth(tku::defaultValue<int>())
        , m_nMainContract(tku::defaultValue<int>())
        , m_nPositionMainContract(tku::defaultValue<int>())
        , m_bIsRecent(tku::defaultValue<bool>())
        , m_bNightFuture(tku::defaultValue<bool>())
        , m_dLongMarginRatio(tku::defaultValue<double>())
        , m_dShortMarginRatio(tku::defaultValue<double>())
        , m_dPreOpenInterest(tku::defaultValue<double>())
    {

    }

    CFutureInstrumentDetail::CFutureInstrumentDetail(const CFutureInstrumentDetail& right)
        : CInstrumentDetailBase(right)
        , m_nVolumeMultiple(right.m_nVolumeMultiple)
        , m_nDeliveryYear(right.m_nDeliveryYear)
        , m_nDeliveryMonth(right.m_nDeliveryMonth)
        , m_strExpireDate(right.m_strExpireDate)
        , m_nMainContract(right.m_nMainContract)
        , m_nPositionMainContract(right.m_nPositionMainContract)
        , m_bIsRecent(right.m_bIsRecent)
        , m_bNightFuture(right.m_bNightFuture)
        , m_dLongMarginRatio(right.m_dLongMarginRatio)
        , m_dShortMarginRatio(right.m_dShortMarginRatio)
        , m_dPreOpenInterest(right.m_dPreOpenInterest)
    {

    }

    CFutureInstrumentDetail& CFutureInstrumentDetail::operator=(const CFutureInstrumentDetail& right)
    {
        return *this;
    }

    string CFutureInstrumentDetail::genKey(const CInstrument& stock)
    {
        return CInstrumentDetailBase::genKey(stock);
    }

    r_uint64 CFutureInstrumentDetail::genHashKey(const CInstrument& stock, r_uint64 h /* = 0*/)
    {
        return CInstrumentDetailBase::genHashKey(stock, h);
    }

    r_uint64 CFutureInstrumentDetail::getHashKey() const
    {
        return CInstrumentDetailBase::getHashKey();
    }

    fmt::memory_buffer& CFutureInstrumentDetail::keyBuffer(fmt::memory_buffer& buf) const
    {
        CInstrumentDetailBase::keyBuffer(buf);
        return buf;
    }

    CFutureInstrumentDetail::~CFutureInstrumentDetail()
    {

    }


    /**********************************************************************/
    /* class COptionInstrumentDetail                                       *
    /**********************************************************************/
    COptionInstrumentDetail::COptionInstrumentDetail()
        : CFutureInstrumentDetail()
        , m_dOptUnit(tku::defaultValue<double>())
        , m_dMarginUnit(tku::defaultValue<double>())
        , m_nOptLotSize(tku::defaultValue<int>())
        , m_dOptExercisePrice(tku::defaultValue<double>())
        , m_nOptType(tku::defaultValue<int>())
        , m_dOptUndlRiskFreeRate(tku::defaultValue<double>())
        , m_dOptUndlHistoryRate(tku::defaultValue<double>())
    {

    }

    COptionInstrumentDetail::COptionInstrumentDetail(const COptionInstrumentDetail& right)
        : CFutureInstrumentDetail(right)
        , m_dOptUnit(right.m_dOptUnit)
        , m_dMarginUnit(right.m_dMarginUnit)
        , m_strOptUndlCode(right.m_strOptUndlCode)
        , m_strOptUndlMarket(right.m_strOptUndlMarket)
        , m_strOptUndlName(right.m_strOptUndlName)
        , m_nOptLotSize(right.m_nOptLotSize)
        , m_dOptExercisePrice(right.m_dOptExercisePrice)
        , m_nOptType(right.m_nOptType)
        , m_dOptUndlRiskFreeRate(right.m_dOptUndlRiskFreeRate)
        , m_dOptUndlHistoryRate(right.m_dOptUndlHistoryRate)
    {

    }

    COptionInstrumentDetail& COptionInstrumentDetail::operator=(const COptionInstrumentDetail& right)
    {
        return *this;
    }

    string COptionInstrumentDetail::genKey(const CInstrument& stock)
    {
        return CFutureInstrumentDetail::genKey(stock);
    }

    r_uint64 COptionInstrumentDetail::genHashKey(const CInstrument& stock, r_uint64 h /* = 0*/)
    {
        return CFutureInstrumentDetail::genHashKey(stock, h);
    }

    r_uint64 COptionInstrumentDetail::getHashKey() const
    {
        return CFutureInstrumentDetail::getHashKey();
    }

    fmt::memory_buffer& COptionInstrumentDetail::keyBuffer(fmt::memory_buffer& buf) const
    {
        CFutureInstrumentDetail::keyBuffer(buf);
        return buf;
    }

    COptionInstrumentDetail::~COptionInstrumentDetail()
    {

    }


    /**********************************************************************/
    /* class CInstrumentPriceBase                                          *
    /**********************************************************************/
    CInstrumentPriceBase::CInstrumentPriceBase()
        : m_dLastPrice(tku::defaultValue<double>())
        , m_dUpDownRate(tku::defaultValue<double>())
        , m_dUpDown(tku::defaultValue<double>())
        , m_dLowestPrice(tku::defaultValue<double>())
        , m_dHighestPrice(tku::defaultValue<double>())
        , m_dOpenPrice(tku::defaultValue<double>())
        , m_dVolume(tku::defaultValue<double>())
        , m_dAmount(tku::defaultValue<double>())
        , m_dBidPrice1(tku::defaultValue<double>())
        , m_dBidVolume1(tku::defaultValue<double>())
        , m_dBidPrice2(tku::defaultValue<double>())
        , m_dBidVolume2(tku::defaultValue<double>())
        , m_dBidPrice3(tku::defaultValue<double>())
        , m_dBidVolume3(tku::defaultValue<double>())
        , m_dBidPrice4(tku::defaultValue<double>())
        , m_dBidVolume4(tku::defaultValue<double>())
        , m_dBidPrice5(tku::defaultValue<double>())
        , m_dBidVolume5(tku::defaultValue<double>())
        , m_dAskPrice1(tku::defaultValue<double>())
        , m_dAskVolume1(tku::defaultValue<double>())
        , m_dAskPrice2(tku::defaultValue<double>())
        , m_dAskVolume2(tku::defaultValue<double>())
        , m_dAskPrice3(tku::defaultValue<double>())
        , m_dAskVolume3(tku::defaultValue<double>())
        , m_dAskPrice4(tku::defaultValue<double>())
        , m_dAskVolume4(tku::defaultValue<double>())
        , m_dAskPrice5(tku::defaultValue<double>())
        , m_dAskVolume5(tku::defaultValue<double>())
    {

    }

    CInstrumentPriceBase::CInstrumentPriceBase(const CInstrumentPriceBase& right)
        : m_stock(right.m_stock)
        , m_dLastPrice(right.m_dLastPrice)
        , m_dUpDownRate(right.m_dUpDownRate)
        , m_dUpDown(right.m_dUpDown)
        , m_dLowestPrice(right.m_dLowestPrice)
        , m_dHighestPrice(right.m_dHighestPrice)
        , m_dOpenPrice(right.m_dOpenPrice)
        , m_dVolume(right.m_dVolume)
        , m_dAmount(right.m_dAmount)
        , m_dBidPrice1(right.m_dBidPrice1)
        , m_dBidVolume1(right.m_dBidVolume1)
        , m_dBidPrice2(right.m_dBidPrice2)
        , m_dBidVolume2(right.m_dBidVolume2)
        , m_dBidPrice3(right.m_dBidPrice3)
        , m_dBidVolume3(right.m_dBidVolume3)
        , m_dBidPrice4(right.m_dBidPrice4)
        , m_dBidVolume4(right.m_dBidVolume4)
        , m_dBidPrice5(right.m_dBidPrice5)
        , m_dBidVolume5(right.m_dBidVolume5)
        , m_dAskPrice1(right.m_dAskPrice1)
        , m_dAskVolume1(right.m_dAskVolume1)
        , m_dAskPrice2(right.m_dAskPrice2)
        , m_dAskVolume2(right.m_dAskVolume2)
        , m_dAskPrice3(right.m_dAskPrice3)
        , m_dAskVolume3(right.m_dAskVolume3)
        , m_dAskPrice4(right.m_dAskPrice4)
        , m_dAskVolume4(right.m_dAskVolume4)
        , m_dAskPrice5(right.m_dAskPrice5)
        , m_dAskVolume5(right.m_dAskVolume5)
    {

    }

    CInstrumentPriceBase& CInstrumentPriceBase::operator=(const CInstrumentPriceBase& right)
    {
        return *this;
    }

    string CInstrumentPriceBase::genKey(const CInstrument& stock)
    {
        fmt::memory_buffer buf;
        stock.keyBuffer(buf);
        return fmt::to_string(buf);
    }

    r_uint64 CInstrumentPriceBase::genHashKey(const CInstrument& stock, r_uint64 h /* = 0*/)
    {
        const string& k = CInstrumentPriceBase::genKey(stock);
        h = tku::genHash(h, k);
        return h;
    }

    r_uint64 CInstrumentPriceBase::getHashKey() const
    {
        return genHashKey(m_stock);
    }

    fmt::memory_buffer& CInstrumentPriceBase::keyBuffer(fmt::memory_buffer& buf) const
    {
        m_stock.keyBuffer(buf);
        return buf;
    }

    CInstrumentPriceBase::~CInstrumentPriceBase()
    {

    }


    /**********************************************************************/
    /* class CStockInstrumentPrice                                         *
    /**********************************************************************/
    CStockInstrumentPrice::CStockInstrumentPrice()
        : CInstrumentPriceBase()
        , m_dTurnoverRate(tku::defaultValue<double>())
        , m_dCommRatio(tku::defaultValue<double>())
        , m_dCommDiff(tku::defaultValue<double>())
        , m_dPE2(tku::defaultValue<double>())
    {

    }

    CStockInstrumentPrice::CStockInstrumentPrice(const CStockInstrumentPrice& right)
        : CInstrumentPriceBase(right)
        , m_dTurnoverRate(right.m_dTurnoverRate)
        , m_dCommRatio(right.m_dCommRatio)
        , m_dCommDiff(right.m_dCommDiff)
        , m_dPE2(right.m_dPE2)
    {

    }

    CStockInstrumentPrice& CStockInstrumentPrice::operator=(const CStockInstrumentPrice& right)
    {
        return *this;
    }

    string CStockInstrumentPrice::genKey(const CInstrument& stock)
    {
        return CInstrumentPriceBase::genKey(stock);
    }

    r_uint64 CStockInstrumentPrice::genHashKey(const CInstrument& stock, r_uint64 h /* = 0*/)
    {
        return CInstrumentPriceBase::genHashKey(stock, h);
    }

    r_uint64 CStockInstrumentPrice::getHashKey() const
    {
        return CInstrumentPriceBase::getHashKey();
    }

    fmt::memory_buffer& CStockInstrumentPrice::keyBuffer(fmt::memory_buffer& buf) const
    {
        CInstrumentPriceBase::keyBuffer(buf);
        return buf;
    }

    CStockInstrumentPrice::~CStockInstrumentPrice()
    {

    }


    /**********************************************************************/
    /* class CFutureInstrumentPrice                                        *
    /**********************************************************************/
    CFutureInstrumentPrice::CFutureInstrumentPrice()
        : CInstrumentPriceBase()
        , m_dOpenInterest(tku::defaultValue<double>())
        , m_dPreSettlementPrice(tku::defaultValue<double>())
        , m_dSettlementPrice(tku::defaultValue<double>())
        , m_dPreOpenInterest(tku::defaultValue<double>())
        , m_dPreDelta(tku::defaultValue<double>())
        , m_dCurrDelta(tku::defaultValue<double>())
        , m_dEstimateSettlementPrice(tku::defaultValue<double>())
        , m_dUpperLimitPrice(tku::defaultValue<double>())
        , m_dLowerLimitPrice(tku::defaultValue<double>())
    {

    }

    CFutureInstrumentPrice::CFutureInstrumentPrice(const CFutureInstrumentPrice& right)
        : CInstrumentPriceBase(right)
        , m_dOpenInterest(right.m_dOpenInterest)
        , m_dPreSettlementPrice(right.m_dPreSettlementPrice)
        , m_dSettlementPrice(right.m_dSettlementPrice)
        , m_dPreOpenInterest(right.m_dPreOpenInterest)
        , m_dPreDelta(right.m_dPreDelta)
        , m_dCurrDelta(right.m_dCurrDelta)
        , m_dEstimateSettlementPrice(right.m_dEstimateSettlementPrice)
        , m_dUpperLimitPrice(right.m_dUpperLimitPrice)
        , m_dLowerLimitPrice(right.m_dLowerLimitPrice)
    {

    }

    CFutureInstrumentPrice& CFutureInstrumentPrice::operator=(const CFutureInstrumentPrice& right)
    {
        return *this;
    }

    string CFutureInstrumentPrice::genKey(const CInstrument& stock)
    {
        return CInstrumentPriceBase::genKey(stock);
    }

    r_uint64 CFutureInstrumentPrice::genHashKey(const CInstrument& stock, r_uint64 h /* = 0*/)
    {
        return CInstrumentPriceBase::genHashKey(stock, h);
    }

    r_uint64 CFutureInstrumentPrice::getHashKey() const
    {
        return CInstrumentPriceBase::getHashKey();
    }

    fmt::memory_buffer& CFutureInstrumentPrice::keyBuffer(fmt::memory_buffer& buf) const
    {
        CInstrumentPriceBase::keyBuffer(buf);
        return buf;
    }

    CFutureInstrumentPrice::~CFutureInstrumentPrice()
    {

    }


    /**********************************************************************/
    /* class CDailyKLine                                                   *
    /**********************************************************************/
    CDailyKLine::CDailyKLine()
        : m_dOpen(tku::defaultValue<double>())
        , m_dColse(tku::defaultValue<double>())
        , m_dLowest(tku::defaultValue<double>())
        , m_dHighest(tku::defaultValue<double>())
        , m_dVolume(tku::defaultValue<double>())
        , m_dAmount(tku::defaultValue<double>())
    {

    }

    CDailyKLine::CDailyKLine(const CDailyKLine& right)
        : m_dOpen(right.m_dOpen)
        , m_dColse(right.m_dColse)
        , m_dLowest(right.m_dLowest)
        , m_dHighest(right.m_dHighest)
        , m_dVolume(right.m_dVolume)
        , m_dAmount(right.m_dAmount)
    {

    }

    CDailyKLine& CDailyKLine::operator=(const CDailyKLine& right)
    {
        return *this;
    }

    string CDailyKLine::genKey()
    {
        fmt::memory_buffer buf;
        return fmt::to_string(buf);
    }

    r_uint64 CDailyKLine::genHashKey(r_uint64 h /* = 0*/)
    {
        const string& k = CDailyKLine::genKey();
        h = tku::genHash(h, k);
        return h;
    }

    r_uint64 CDailyKLine::getHashKey() const
    {
        return genHashKey();
    }

    fmt::memory_buffer& CDailyKLine::keyBuffer(fmt::memory_buffer& buf) const
    {
        return buf;
    }

    CDailyKLine::~CDailyKLine()
    {

    }


    /**********************************************************************/
    /* class CTimeShareKLine                                               *
    /**********************************************************************/
    CTimeShareKLine::CTimeShareKLine()
        : m_nTime(tku::defaultValue<r_int64>())
        , m_dOpen(tku::defaultValue<double>())
        , m_dHigh(tku::defaultValue<double>())
        , m_dLow(tku::defaultValue<double>())
        , m_dClose(tku::defaultValue<double>())
        , m_dPreClose(tku::defaultValue<double>())
        , m_dVolume(tku::defaultValue<double>())
        , m_dAmount(tku::defaultValue<double>())
    {

    }

    CTimeShareKLine::CTimeShareKLine(const CTimeShareKLine& right)
        : m_nTime(right.m_nTime)
        , m_dOpen(right.m_dOpen)
        , m_dHigh(right.m_dHigh)
        , m_dLow(right.m_dLow)
        , m_dClose(right.m_dClose)
        , m_dPreClose(right.m_dPreClose)
        , m_dVolume(right.m_dVolume)
        , m_dAmount(right.m_dAmount)
    {

    }

    CTimeShareKLine& CTimeShareKLine::operator=(const CTimeShareKLine& right)
    {
        return *this;
    }

    string CTimeShareKLine::genKey()
    {
        fmt::memory_buffer buf;
        return fmt::to_string(buf);
    }

    r_uint64 CTimeShareKLine::genHashKey(r_uint64 h /* = 0*/)
    {
        const string& k = CTimeShareKLine::genKey();
        h = tku::genHash(h, k);
        return h;
    }

    r_uint64 CTimeShareKLine::getHashKey() const
    {
        return genHashKey();
    }

    fmt::memory_buffer& CTimeShareKLine::keyBuffer(fmt::memory_buffer& buf) const
    {
        return buf;
    }

    CTimeShareKLine::~CTimeShareKLine()
    {

    }


    /**********************************************************************/
    /* class CETFDetail                                                    *
    /**********************************************************************/
    CETFDetail::CETFDetail()
        : m_cashBalance(tku::defaultValue<double>())
        , m_navPerCU(tku::defaultValue<double>())
        , m_nav(tku::defaultValue<double>())
        , m_ecc(tku::defaultValue<double>())
        , m_maxCashRatio(tku::defaultValue<double>())
        , m_needPublish(tku::defaultValue<int>())
        , m_reportUnit(tku::defaultValue<int>())
        , m_enableCreation(tku::defaultValue<int>())
        , m_enableRedemption(tku::defaultValue<int>())
        , m_creationLimit(tku::defaultValue<int>())
        , m_redemptionLimit(tku::defaultValue<int>())
    {

    }

    CETFDetail::CETFDetail(const CETFDetail& right)
        : m_etfExchID(right.m_etfExchID)
        , m_etfCode(right.m_etfCode)
        , m_etfName(right.m_etfName)
        , m_cashBalance(right.m_cashBalance)
        , m_navPerCU(right.m_navPerCU)
        , m_nav(right.m_nav)
        , m_ecc(right.m_ecc)
        , m_maxCashRatio(right.m_maxCashRatio)
        , m_needPublish(right.m_needPublish)
        , m_reportUnit(right.m_reportUnit)
        , m_enableCreation(right.m_enableCreation)
        , m_enableRedemption(right.m_enableRedemption)
        , m_creationLimit(right.m_creationLimit)
        , m_redemptionLimit(right.m_redemptionLimit)
    {

    }

    CETFDetail& CETFDetail::operator=(const CETFDetail& right)
    {
        return *this;
    }

    string CETFDetail::genKey(const string& etfExchID, const string& etfCode)
    {
        fmt::memory_buffer buf;
        fmt::format_to(back_inserter(buf), "{}", etfExchID);
        fmt::format_to(back_inserter(buf), "{}", TK_SPLITTER);
        fmt::format_to(back_inserter(buf), "{}", etfCode);
        return fmt::to_string(buf);
    }

    r_uint64 CETFDetail::genHashKey(const string& etfExchID, const string& etfCode, r_uint64 h /* = 0*/)
    {
        const string& k = CETFDetail::genKey(etfExchID, etfCode);
        h = tku::genHash(h, k);
        return h;
    }

    r_uint64 CETFDetail::getHashKey() const
    {
        return genHashKey(m_etfExchID, m_etfCode);
    }

    fmt::memory_buffer& CETFDetail::keyBuffer(fmt::memory_buffer& buf) const
    {
        fmt::format_to(back_inserter(buf), "{}", m_etfExchID);
        fmt::format_to(back_inserter(buf), "{}", TK_SPLITTER);
        fmt::format_to(back_inserter(buf), "{}", m_etfCode);
        return buf;
    }

    CETFDetail::~CETFDetail()
    {

    }

} // tks 
