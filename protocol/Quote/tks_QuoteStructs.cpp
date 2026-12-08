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
        if (this == &right) return *this;
        m_strExchangeID = right.m_strExchangeID;
        m_strInstrumentID = right.m_strInstrumentID;
        m_strInstrumentName = right.m_strInstrumentName;
        m_uSecurityID = right.m_uSecurityID;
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

    // ---- CInstrument 序列化 ----

    const std::vector<tku::ProtoFieldInfo> CInstrument::s_protoFields = {
        {10001000, offsetof(CInstrument, m_strExchangeID), tku::TYPE_ID_STRING, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_strExchangeID
        {10001001, offsetof(CInstrument, m_strInstrumentID), tku::TYPE_ID_STRING, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_strInstrumentID
        {10001002, offsetof(CInstrument, m_strInstrumentName), tku::TYPE_ID_STRING, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_strInstrumentName
        {10001003, offsetof(CInstrument, m_uSecurityID), tku::TYPE_ID_UINT64, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_uSecurityID
    };

    r_uint8 CInstrument::schemaLevelCount()
    {
        return 1;
    }

    void CInstrument::writeSchemaLevels(tku::ByteBuffer& buf)
    {
        writeSchemaLevel(buf);
    }

    void CInstrument::writeSchemaLevel(tku::ByteBuffer& buf)
    {
        buf.writeUInt32(10001);
        buf.writeUInt8(4);
        buf.writeUInt32(10001000);
        buf.writeUInt8(tku::TYPE_ID_STRING);
        buf.writeUInt32(10001001);
        buf.writeUInt8(tku::TYPE_ID_STRING);
        buf.writeUInt32(10001002);
        buf.writeUInt8(tku::TYPE_ID_STRING);
        buf.writeUInt32(10001003);
        buf.writeUInt8(tku::TYPE_ID_UINT64);
    }

    void CInstrument::writeSchemaHeader(tku::ByteBuffer& buf)
    {
        buf.writeUInt8(schemaLevelCount());
        writeSchemaLevels(buf);
    }

    tku::SchemaContext CInstrument::readSchemaHeader(tku::ByteBuffer& buf)
    {
        tku::SchemaContext ctx;
        tku::readRawSchema(buf, ctx);
        return ctx;
    }

    std::vector<tku::ProtoLevel> CInstrument::getProtoLevels() const
    {
        std::vector<tku::ProtoLevel> levels;
        levels.push_back({s_protoFields.data(), static_cast<r_uint16>(s_protoFields.size()), 10001});
        return levels;
    }

    IDataPtr CInstrument::createInstance() const
    {
        return boost::make_shared<CInstrument>();
    }


    /**********************************************************************/
    /* class CInstrumentDetail                                             *
    /**********************************************************************/
    CInstrumentDetail::CInstrumentDetail()
        : m_dLimitDownPrice(tku::defaultValue<double>())
        , m_dLimitUpPrice(tku::defaultValue<double>())
        , m_dPrevClosePrice(tku::defaultValue<double>())
        , m_dPrevSettlementPrice(tku::defaultValue<double>())
        , m_nSuspend(tku::defaultValue<r_int32>())
        , m_nPrecision(tku::defaultValue<r_int32>())
    {

    }

    CInstrumentDetail::CInstrumentDetail(const CInstrumentDetail& right)
        : m_stock(right.m_stock)
        , m_dLimitDownPrice(right.m_dLimitDownPrice)
        , m_dLimitUpPrice(right.m_dLimitUpPrice)
        , m_dPrevClosePrice(right.m_dPrevClosePrice)
        , m_dPrevSettlementPrice(right.m_dPrevSettlementPrice)
        , m_nSuspend(right.m_nSuspend)
        , m_nPrecision(right.m_nPrecision)
    {

    }

    CInstrumentDetail& CInstrumentDetail::operator=(const CInstrumentDetail& right)
    {
        if (this == &right) return *this;
        m_stock = right.m_stock;
        m_dLimitDownPrice = right.m_dLimitDownPrice;
        m_dLimitUpPrice = right.m_dLimitUpPrice;
        m_dPrevClosePrice = right.m_dPrevClosePrice;
        m_dPrevSettlementPrice = right.m_dPrevSettlementPrice;
        m_nSuspend = right.m_nSuspend;
        m_nPrecision = right.m_nPrecision;
        return *this;
    }

    string CInstrumentDetail::genKey(const CInstrument& stock)
    {
        fmt::memory_buffer buf;
        stock.keyBuffer(buf);
        return fmt::to_string(buf);
    }

    r_uint64 CInstrumentDetail::genHashKey(const CInstrument& stock, r_uint64 h /* = 0*/)
    {
        const string& k = CInstrumentDetail::genKey(stock);
        h = tku::genHash(h, k);
        return h;
    }

    r_uint64 CInstrumentDetail::getHashKey() const
    {
        return genHashKey(m_stock);
    }

    fmt::memory_buffer& CInstrumentDetail::keyBuffer(fmt::memory_buffer& buf) const
    {
        m_stock.keyBuffer(buf);
        return buf;
    }

    CInstrumentDetail::~CInstrumentDetail()
    {

    }

    // ---- CInstrumentDetail 序列化 ----

    const std::vector<tku::ProtoFieldInfo> CInstrumentDetail::s_protoFields = {
        {10100000, offsetof(CInstrumentDetail, m_stock), tku::TYPE_ID_OBJECT, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_stock
        {10100001, offsetof(CInstrumentDetail, m_dLimitDownPrice), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dLimitDownPrice
        {10100002, offsetof(CInstrumentDetail, m_dLimitUpPrice), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dLimitUpPrice
        {10100003, offsetof(CInstrumentDetail, m_dPrevClosePrice), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dPrevClosePrice
        {10100004, offsetof(CInstrumentDetail, m_dPrevSettlementPrice), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dPrevSettlementPrice
        {10100005, offsetof(CInstrumentDetail, m_nSuspend), tku::TYPE_ID_INT, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_nSuspend
        {10100006, offsetof(CInstrumentDetail, m_nPrecision), tku::TYPE_ID_INT32, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_nPrecision
    };

    r_uint8 CInstrumentDetail::schemaLevelCount()
    {
        return 1;
    }

    void CInstrumentDetail::writeSchemaLevels(tku::ByteBuffer& buf)
    {
        writeSchemaLevel(buf);
    }

    void CInstrumentDetail::writeSchemaLevel(tku::ByteBuffer& buf)
    {
        buf.writeUInt32(10100);
        buf.writeUInt8(7);
        buf.writeUInt32(10100000);
        buf.writeUInt8(tku::TYPE_ID_OBJECT);
        buf.writeUInt8(CInstrument::schemaLevelCount());
        CInstrument::writeSchemaLevels(buf);
        buf.writeUInt32(10100001);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10100002);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10100003);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10100004);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10100005);
        buf.writeUInt8(tku::TYPE_ID_INT);
        buf.writeUInt32(10100006);
        buf.writeUInt8(tku::TYPE_ID_INT32);
    }

    void CInstrumentDetail::writeSchemaHeader(tku::ByteBuffer& buf)
    {
        buf.writeUInt8(schemaLevelCount());
        writeSchemaLevels(buf);
    }

    tku::SchemaContext CInstrumentDetail::readSchemaHeader(tku::ByteBuffer& buf)
    {
        tku::SchemaContext ctx;
        tku::readRawSchema(buf, ctx);
        return ctx;
    }

    std::vector<tku::ProtoLevel> CInstrumentDetail::getProtoLevels() const
    {
        std::vector<tku::ProtoLevel> levels;
        levels.push_back({s_protoFields.data(), static_cast<r_uint16>(s_protoFields.size()), 10100});
        return levels;
    }

    IDataPtr CInstrumentDetail::createInstance() const
    {
        return boost::make_shared<CInstrumentDetail>();
    }


    /**********************************************************************/
    /* class CStockInstrumentDetail                                        *
    /**********************************************************************/
    CStockInstrumentDetail::CStockInstrumentDetail()
        : CInstrumentDetail()
        , m_dTotalVolume(tku::defaultValue<double>())
        , m_dFloatVolume(tku::defaultValue<double>())
        , m_nIpoDate(tku::defaultValue<r_int32>())
    {

    }

    CStockInstrumentDetail::CStockInstrumentDetail(const CStockInstrumentDetail& right)
        : CInstrumentDetail(right)
        , m_dTotalVolume(right.m_dTotalVolume)
        , m_dFloatVolume(right.m_dFloatVolume)
        , m_nIpoDate(right.m_nIpoDate)
    {

    }

    CStockInstrumentDetail& CStockInstrumentDetail::operator=(const CStockInstrumentDetail& right)
    {
        if (this == &right) return *this;
        CInstrumentDetail::operator=(right);
        m_dTotalVolume = right.m_dTotalVolume;
        m_dFloatVolume = right.m_dFloatVolume;
        m_nIpoDate = right.m_nIpoDate;
        return *this;
    }

    string CStockInstrumentDetail::genKey(const CInstrument& stock)
    {
        return CInstrumentDetail::genKey(stock);
    }

    r_uint64 CStockInstrumentDetail::genHashKey(const CInstrument& stock, r_uint64 h /* = 0*/)
    {
        return CInstrumentDetail::genHashKey(stock, h);
    }

    r_uint64 CStockInstrumentDetail::getHashKey() const
    {
        return CInstrumentDetail::getHashKey();
    }

    fmt::memory_buffer& CStockInstrumentDetail::keyBuffer(fmt::memory_buffer& buf) const
    {
        CInstrumentDetail::keyBuffer(buf);
        return buf;
    }

    CStockInstrumentDetail::~CStockInstrumentDetail()
    {

    }

    // ---- CStockInstrumentDetail 序列化 ----

    const std::vector<tku::ProtoFieldInfo> CStockInstrumentDetail::s_protoFields = {
        {10101000, offsetof(CStockInstrumentDetail, m_dTotalVolume), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dTotalVolume
        {10101001, offsetof(CStockInstrumentDetail, m_dFloatVolume), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dFloatVolume
        {10101002, offsetof(CStockInstrumentDetail, m_nIpoDate), tku::TYPE_ID_INT, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_nIpoDate
    };

    r_uint8 CStockInstrumentDetail::schemaLevelCount()
    {
        return 1 + CInstrumentDetail::schemaLevelCount();
    }

    void CStockInstrumentDetail::writeSchemaLevels(tku::ByteBuffer& buf)
    {
        CInstrumentDetail::writeSchemaLevels(buf);
        writeSchemaLevel(buf);
    }

    void CStockInstrumentDetail::writeSchemaLevel(tku::ByteBuffer& buf)
    {
        buf.writeUInt32(10101);
        buf.writeUInt8(3);
        buf.writeUInt32(10101000);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10101001);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10101002);
        buf.writeUInt8(tku::TYPE_ID_INT);
    }

    void CStockInstrumentDetail::writeSchemaHeader(tku::ByteBuffer& buf)
    {
        buf.writeUInt8(schemaLevelCount());
        writeSchemaLevels(buf);
    }

    tku::SchemaContext CStockInstrumentDetail::readSchemaHeader(tku::ByteBuffer& buf)
    {
        tku::SchemaContext ctx;
        tku::readRawSchema(buf, ctx);
        return ctx;
    }

    std::vector<tku::ProtoLevel> CStockInstrumentDetail::getProtoLevels() const
    {
        std::vector<tku::ProtoLevel> levels = CInstrumentDetail::getProtoLevels();
        levels.push_back({s_protoFields.data(), static_cast<r_uint16>(s_protoFields.size()), 10101});
        return levels;
    }

    IDataPtr CStockInstrumentDetail::createInstance() const
    {
        return boost::make_shared<CStockInstrumentDetail>();
    }


    /**********************************************************************/
    /* class CFutureInstrumentDetail                                       *
    /**********************************************************************/
    CFutureInstrumentDetail::CFutureInstrumentDetail()
        : CInstrumentDetail()
        , m_nVolumeMultiple(tku::defaultValue<r_int32>())
        , m_nDeliveryYear(tku::defaultValue<r_int32>())
        , m_nDeliveryMonth(tku::defaultValue<r_int32>())
        , m_nDeliveryDay(tku::defaultValue<r_int32>())
        , m_dTickSize(tku::defaultValue<double>())
        , m_nMainContract(tku::defaultValue<r_int32>())
        , m_nPositionMainContract(tku::defaultValue<r_int32>())
        , m_bIsRecent(tku::defaultValue<bool>())
        , m_bNightFuture(tku::defaultValue<bool>())
        , m_dLongMarginRatio(tku::defaultValue<double>())
        , m_dShortMarginRatio(tku::defaultValue<double>())
        , m_dPreOpenInterest(tku::defaultValue<double>())
    {

    }

    CFutureInstrumentDetail::CFutureInstrumentDetail(const CFutureInstrumentDetail& right)
        : CInstrumentDetail(right)
        , m_strVarietyCode(right.m_strVarietyCode)
        , m_strVarietyName(right.m_strVarietyName)
        , m_nVolumeMultiple(right.m_nVolumeMultiple)
        , m_nDeliveryYear(right.m_nDeliveryYear)
        , m_nDeliveryMonth(right.m_nDeliveryMonth)
        , m_nDeliveryDay(right.m_nDeliveryDay)
        , m_strExpireDate(right.m_strExpireDate)
        , m_dTickSize(right.m_dTickSize)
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
        if (this == &right) return *this;
        CInstrumentDetail::operator=(right);
        m_strVarietyCode = right.m_strVarietyCode;
        m_strVarietyName = right.m_strVarietyName;
        m_nVolumeMultiple = right.m_nVolumeMultiple;
        m_nDeliveryYear = right.m_nDeliveryYear;
        m_nDeliveryMonth = right.m_nDeliveryMonth;
        m_nDeliveryDay = right.m_nDeliveryDay;
        m_strExpireDate = right.m_strExpireDate;
        m_dTickSize = right.m_dTickSize;
        m_nMainContract = right.m_nMainContract;
        m_nPositionMainContract = right.m_nPositionMainContract;
        m_bIsRecent = right.m_bIsRecent;
        m_bNightFuture = right.m_bNightFuture;
        m_dLongMarginRatio = right.m_dLongMarginRatio;
        m_dShortMarginRatio = right.m_dShortMarginRatio;
        m_dPreOpenInterest = right.m_dPreOpenInterest;
        return *this;
    }

    string CFutureInstrumentDetail::genKey(const CInstrument& stock)
    {
        return CInstrumentDetail::genKey(stock);
    }

    r_uint64 CFutureInstrumentDetail::genHashKey(const CInstrument& stock, r_uint64 h /* = 0*/)
    {
        return CInstrumentDetail::genHashKey(stock, h);
    }

    r_uint64 CFutureInstrumentDetail::getHashKey() const
    {
        return CInstrumentDetail::getHashKey();
    }

    fmt::memory_buffer& CFutureInstrumentDetail::keyBuffer(fmt::memory_buffer& buf) const
    {
        CInstrumentDetail::keyBuffer(buf);
        return buf;
    }

    CFutureInstrumentDetail::~CFutureInstrumentDetail()
    {

    }

    // ---- CFutureInstrumentDetail 序列化 ----

    const std::vector<tku::ProtoFieldInfo> CFutureInstrumentDetail::s_protoFields = {
        {10102000, offsetof(CFutureInstrumentDetail, m_strVarietyCode), tku::TYPE_ID_STRING, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_strVarietyCode
        {10102001, offsetof(CFutureInstrumentDetail, m_strVarietyName), tku::TYPE_ID_STRING, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_strVarietyName
        {10102002, offsetof(CFutureInstrumentDetail, m_nVolumeMultiple), tku::TYPE_ID_INT, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_nVolumeMultiple
        {10102003, offsetof(CFutureInstrumentDetail, m_nDeliveryYear), tku::TYPE_ID_INT, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_nDeliveryYear
        {10102004, offsetof(CFutureInstrumentDetail, m_nDeliveryMonth), tku::TYPE_ID_INT, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_nDeliveryMonth
        {10102005, offsetof(CFutureInstrumentDetail, m_nDeliveryDay), tku::TYPE_ID_INT, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_nDeliveryDay
        {10102006, offsetof(CFutureInstrumentDetail, m_strExpireDate), tku::TYPE_ID_STRING, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_strExpireDate
        {10102007, offsetof(CFutureInstrumentDetail, m_dTickSize), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dTickSize
        {10102008, offsetof(CFutureInstrumentDetail, m_nMainContract), tku::TYPE_ID_INT, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_nMainContract
        {10102009, offsetof(CFutureInstrumentDetail, m_nPositionMainContract), tku::TYPE_ID_INT, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_nPositionMainContract
        {10102010, offsetof(CFutureInstrumentDetail, m_bIsRecent), tku::TYPE_ID_BOOL, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_bIsRecent
        {10102011, offsetof(CFutureInstrumentDetail, m_bNightFuture), tku::TYPE_ID_BOOL, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_bNightFuture
        {10102012, offsetof(CFutureInstrumentDetail, m_dLongMarginRatio), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dLongMarginRatio
        {10102013, offsetof(CFutureInstrumentDetail, m_dShortMarginRatio), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dShortMarginRatio
        {10102014, offsetof(CFutureInstrumentDetail, m_dPreOpenInterest), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dPreOpenInterest
    };

    r_uint8 CFutureInstrumentDetail::schemaLevelCount()
    {
        return 1 + CInstrumentDetail::schemaLevelCount();
    }

    void CFutureInstrumentDetail::writeSchemaLevels(tku::ByteBuffer& buf)
    {
        CInstrumentDetail::writeSchemaLevels(buf);
        writeSchemaLevel(buf);
    }

    void CFutureInstrumentDetail::writeSchemaLevel(tku::ByteBuffer& buf)
    {
        buf.writeUInt32(10102);
        buf.writeUInt8(15);
        buf.writeUInt32(10102000);
        buf.writeUInt8(tku::TYPE_ID_STRING);
        buf.writeUInt32(10102001);
        buf.writeUInt8(tku::TYPE_ID_STRING);
        buf.writeUInt32(10102002);
        buf.writeUInt8(tku::TYPE_ID_INT);
        buf.writeUInt32(10102003);
        buf.writeUInt8(tku::TYPE_ID_INT);
        buf.writeUInt32(10102004);
        buf.writeUInt8(tku::TYPE_ID_INT);
        buf.writeUInt32(10102005);
        buf.writeUInt8(tku::TYPE_ID_INT);
        buf.writeUInt32(10102006);
        buf.writeUInt8(tku::TYPE_ID_STRING);
        buf.writeUInt32(10102007);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10102008);
        buf.writeUInt8(tku::TYPE_ID_INT);
        buf.writeUInt32(10102009);
        buf.writeUInt8(tku::TYPE_ID_INT);
        buf.writeUInt32(10102010);
        buf.writeUInt8(tku::TYPE_ID_BOOL);
        buf.writeUInt32(10102011);
        buf.writeUInt8(tku::TYPE_ID_BOOL);
        buf.writeUInt32(10102012);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10102013);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10102014);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
    }

    void CFutureInstrumentDetail::writeSchemaHeader(tku::ByteBuffer& buf)
    {
        buf.writeUInt8(schemaLevelCount());
        writeSchemaLevels(buf);
    }

    tku::SchemaContext CFutureInstrumentDetail::readSchemaHeader(tku::ByteBuffer& buf)
    {
        tku::SchemaContext ctx;
        tku::readRawSchema(buf, ctx);
        return ctx;
    }

    std::vector<tku::ProtoLevel> CFutureInstrumentDetail::getProtoLevels() const
    {
        std::vector<tku::ProtoLevel> levels = CInstrumentDetail::getProtoLevels();
        levels.push_back({s_protoFields.data(), static_cast<r_uint16>(s_protoFields.size()), 10102});
        return levels;
    }

    IDataPtr CFutureInstrumentDetail::createInstance() const
    {
        return boost::make_shared<CFutureInstrumentDetail>();
    }


    /**********************************************************************/
    /* class COptionInstrumentDetail                                       *
    /**********************************************************************/
    COptionInstrumentDetail::COptionInstrumentDetail()
        : CFutureInstrumentDetail()
        , m_dOptUnit(tku::defaultValue<double>())
        , m_dMarginUnit(tku::defaultValue<double>())
        , m_nOptLotSize(tku::defaultValue<r_int32>())
        , m_dOptExercisePrice(tku::defaultValue<double>())
        , m_nOptType(tku::defaultValue<r_int32>())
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
        if (this == &right) return *this;
        CFutureInstrumentDetail::operator=(right);
        m_dOptUnit = right.m_dOptUnit;
        m_dMarginUnit = right.m_dMarginUnit;
        m_strOptUndlCode = right.m_strOptUndlCode;
        m_strOptUndlMarket = right.m_strOptUndlMarket;
        m_strOptUndlName = right.m_strOptUndlName;
        m_nOptLotSize = right.m_nOptLotSize;
        m_dOptExercisePrice = right.m_dOptExercisePrice;
        m_nOptType = right.m_nOptType;
        m_dOptUndlRiskFreeRate = right.m_dOptUndlRiskFreeRate;
        m_dOptUndlHistoryRate = right.m_dOptUndlHistoryRate;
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

    // ---- COptionInstrumentDetail 序列化 ----

    const std::vector<tku::ProtoFieldInfo> COptionInstrumentDetail::s_protoFields = {
        {10103000, offsetof(COptionInstrumentDetail, m_dOptUnit), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dOptUnit
        {10103001, offsetof(COptionInstrumentDetail, m_dMarginUnit), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dMarginUnit
        {10103002, offsetof(COptionInstrumentDetail, m_strOptUndlCode), tku::TYPE_ID_STRING, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_strOptUndlCode
        {10103003, offsetof(COptionInstrumentDetail, m_strOptUndlMarket), tku::TYPE_ID_STRING, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_strOptUndlMarket
        {10103004, offsetof(COptionInstrumentDetail, m_strOptUndlName), tku::TYPE_ID_STRING, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_strOptUndlName
        {10103005, offsetof(COptionInstrumentDetail, m_nOptLotSize), tku::TYPE_ID_INT, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_nOptLotSize
        {10103006, offsetof(COptionInstrumentDetail, m_dOptExercisePrice), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dOptExercisePrice
        {10103007, offsetof(COptionInstrumentDetail, m_nOptType), tku::TYPE_ID_INT, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_nOptType
        {10103008, offsetof(COptionInstrumentDetail, m_dOptUndlRiskFreeRate), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dOptUndlRiskFreeRate
        {10103009, offsetof(COptionInstrumentDetail, m_dOptUndlHistoryRate), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dOptUndlHistoryRate
    };

    r_uint8 COptionInstrumentDetail::schemaLevelCount()
    {
        return 1 + CFutureInstrumentDetail::schemaLevelCount();
    }

    void COptionInstrumentDetail::writeSchemaLevels(tku::ByteBuffer& buf)
    {
        CFutureInstrumentDetail::writeSchemaLevels(buf);
        writeSchemaLevel(buf);
    }

    void COptionInstrumentDetail::writeSchemaLevel(tku::ByteBuffer& buf)
    {
        buf.writeUInt32(10103);
        buf.writeUInt8(10);
        buf.writeUInt32(10103000);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10103001);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10103002);
        buf.writeUInt8(tku::TYPE_ID_STRING);
        buf.writeUInt32(10103003);
        buf.writeUInt8(tku::TYPE_ID_STRING);
        buf.writeUInt32(10103004);
        buf.writeUInt8(tku::TYPE_ID_STRING);
        buf.writeUInt32(10103005);
        buf.writeUInt8(tku::TYPE_ID_INT);
        buf.writeUInt32(10103006);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10103007);
        buf.writeUInt8(tku::TYPE_ID_INT);
        buf.writeUInt32(10103008);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10103009);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
    }

    void COptionInstrumentDetail::writeSchemaHeader(tku::ByteBuffer& buf)
    {
        buf.writeUInt8(schemaLevelCount());
        writeSchemaLevels(buf);
    }

    tku::SchemaContext COptionInstrumentDetail::readSchemaHeader(tku::ByteBuffer& buf)
    {
        tku::SchemaContext ctx;
        tku::readRawSchema(buf, ctx);
        return ctx;
    }

    std::vector<tku::ProtoLevel> COptionInstrumentDetail::getProtoLevels() const
    {
        std::vector<tku::ProtoLevel> levels = CFutureInstrumentDetail::getProtoLevels();
        levels.push_back({s_protoFields.data(), static_cast<r_uint16>(s_protoFields.size()), 10103});
        return levels;
    }

    IDataPtr COptionInstrumentDetail::createInstance() const
    {
        return boost::make_shared<COptionInstrumentDetail>();
    }


    /**********************************************************************/
    /* class CInstrumentPrice                                              *
    /**********************************************************************/
    CInstrumentPrice::CInstrumentPrice()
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

    CInstrumentPrice::CInstrumentPrice(const CInstrumentPrice& right)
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

    CInstrumentPrice& CInstrumentPrice::operator=(const CInstrumentPrice& right)
    {
        if (this == &right) return *this;
        m_stock = right.m_stock;
        m_dLastPrice = right.m_dLastPrice;
        m_dUpDownRate = right.m_dUpDownRate;
        m_dUpDown = right.m_dUpDown;
        m_dLowestPrice = right.m_dLowestPrice;
        m_dHighestPrice = right.m_dHighestPrice;
        m_dOpenPrice = right.m_dOpenPrice;
        m_dVolume = right.m_dVolume;
        m_dAmount = right.m_dAmount;
        m_dBidPrice1 = right.m_dBidPrice1;
        m_dBidVolume1 = right.m_dBidVolume1;
        m_dBidPrice2 = right.m_dBidPrice2;
        m_dBidVolume2 = right.m_dBidVolume2;
        m_dBidPrice3 = right.m_dBidPrice3;
        m_dBidVolume3 = right.m_dBidVolume3;
        m_dBidPrice4 = right.m_dBidPrice4;
        m_dBidVolume4 = right.m_dBidVolume4;
        m_dBidPrice5 = right.m_dBidPrice5;
        m_dBidVolume5 = right.m_dBidVolume5;
        m_dAskPrice1 = right.m_dAskPrice1;
        m_dAskVolume1 = right.m_dAskVolume1;
        m_dAskPrice2 = right.m_dAskPrice2;
        m_dAskVolume2 = right.m_dAskVolume2;
        m_dAskPrice3 = right.m_dAskPrice3;
        m_dAskVolume3 = right.m_dAskVolume3;
        m_dAskPrice4 = right.m_dAskPrice4;
        m_dAskVolume4 = right.m_dAskVolume4;
        m_dAskPrice5 = right.m_dAskPrice5;
        m_dAskVolume5 = right.m_dAskVolume5;
        return *this;
    }

    string CInstrumentPrice::genKey(const CInstrument& stock)
    {
        fmt::memory_buffer buf;
        stock.keyBuffer(buf);
        return fmt::to_string(buf);
    }

    r_uint64 CInstrumentPrice::genHashKey(const CInstrument& stock, r_uint64 h /* = 0*/)
    {
        const string& k = CInstrumentPrice::genKey(stock);
        h = tku::genHash(h, k);
        return h;
    }

    r_uint64 CInstrumentPrice::getHashKey() const
    {
        return genHashKey(m_stock);
    }

    fmt::memory_buffer& CInstrumentPrice::keyBuffer(fmt::memory_buffer& buf) const
    {
        m_stock.keyBuffer(buf);
        return buf;
    }

    CInstrumentPrice::~CInstrumentPrice()
    {

    }

    // ---- CInstrumentPrice 序列化 ----

    const std::vector<tku::ProtoFieldInfo> CInstrumentPrice::s_protoFields = {
        {10200000, offsetof(CInstrumentPrice, m_stock), tku::TYPE_ID_OBJECT, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_stock
        {10200001, offsetof(CInstrumentPrice, m_dLastPrice), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dLastPrice
        {10200002, offsetof(CInstrumentPrice, m_dUpDownRate), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dUpDownRate
        {10200003, offsetof(CInstrumentPrice, m_dUpDown), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dUpDown
        {10200004, offsetof(CInstrumentPrice, m_dLowestPrice), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dLowestPrice
        {10200005, offsetof(CInstrumentPrice, m_dHighestPrice), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dHighestPrice
        {10200006, offsetof(CInstrumentPrice, m_dOpenPrice), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dOpenPrice
        {10200007, offsetof(CInstrumentPrice, m_dVolume), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dVolume
        {10200008, offsetof(CInstrumentPrice, m_dAmount), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dAmount
        {10200009, offsetof(CInstrumentPrice, m_dBidPrice1), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dBidPrice1
        {10200010, offsetof(CInstrumentPrice, m_dBidVolume1), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dBidVolume1
        {10200011, offsetof(CInstrumentPrice, m_dBidPrice2), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dBidPrice2
        {10200012, offsetof(CInstrumentPrice, m_dBidVolume2), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dBidVolume2
        {10200013, offsetof(CInstrumentPrice, m_dBidPrice3), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dBidPrice3
        {10200014, offsetof(CInstrumentPrice, m_dBidVolume3), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dBidVolume3
        {10200015, offsetof(CInstrumentPrice, m_dBidPrice4), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dBidPrice4
        {10200016, offsetof(CInstrumentPrice, m_dBidVolume4), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dBidVolume4
        {10200017, offsetof(CInstrumentPrice, m_dBidPrice5), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dBidPrice5
        {10200018, offsetof(CInstrumentPrice, m_dBidVolume5), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dBidVolume5
        {10200019, offsetof(CInstrumentPrice, m_dAskPrice1), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dAskPrice1
        {10200020, offsetof(CInstrumentPrice, m_dAskVolume1), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dAskVolume1
        {10200021, offsetof(CInstrumentPrice, m_dAskPrice2), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dAskPrice2
        {10200022, offsetof(CInstrumentPrice, m_dAskVolume2), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dAskVolume2
        {10200023, offsetof(CInstrumentPrice, m_dAskPrice3), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dAskPrice3
        {10200024, offsetof(CInstrumentPrice, m_dAskVolume3), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dAskVolume3
        {10200025, offsetof(CInstrumentPrice, m_dAskPrice4), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dAskPrice4
        {10200026, offsetof(CInstrumentPrice, m_dAskVolume4), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dAskVolume4
        {10200027, offsetof(CInstrumentPrice, m_dAskPrice5), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dAskPrice5
        {10200028, offsetof(CInstrumentPrice, m_dAskVolume5), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dAskVolume5
    };

    r_uint8 CInstrumentPrice::schemaLevelCount()
    {
        return 1;
    }

    void CInstrumentPrice::writeSchemaLevels(tku::ByteBuffer& buf)
    {
        writeSchemaLevel(buf);
    }

    void CInstrumentPrice::writeSchemaLevel(tku::ByteBuffer& buf)
    {
        buf.writeUInt32(10200);
        buf.writeUInt8(29);
        buf.writeUInt32(10200000);
        buf.writeUInt8(tku::TYPE_ID_OBJECT);
        buf.writeUInt8(CInstrument::schemaLevelCount());
        CInstrument::writeSchemaLevels(buf);
        buf.writeUInt32(10200001);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200002);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200003);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200004);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200005);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200006);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200007);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200008);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200009);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200010);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200011);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200012);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200013);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200014);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200015);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200016);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200017);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200018);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200019);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200020);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200021);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200022);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200023);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200024);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200025);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200026);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200027);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10200028);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
    }

    void CInstrumentPrice::writeSchemaHeader(tku::ByteBuffer& buf)
    {
        buf.writeUInt8(schemaLevelCount());
        writeSchemaLevels(buf);
    }

    tku::SchemaContext CInstrumentPrice::readSchemaHeader(tku::ByteBuffer& buf)
    {
        tku::SchemaContext ctx;
        tku::readRawSchema(buf, ctx);
        return ctx;
    }

    std::vector<tku::ProtoLevel> CInstrumentPrice::getProtoLevels() const
    {
        std::vector<tku::ProtoLevel> levels;
        levels.push_back({s_protoFields.data(), static_cast<r_uint16>(s_protoFields.size()), 10200});
        return levels;
    }

    IDataPtr CInstrumentPrice::createInstance() const
    {
        return boost::make_shared<CInstrumentPrice>();
    }


    /**********************************************************************/
    /* class CStockInstrumentPrice                                         *
    /**********************************************************************/
    CStockInstrumentPrice::CStockInstrumentPrice()
        : CInstrumentPrice()
        , m_dTurnoverRate(tku::defaultValue<double>())
        , m_dCommRatio(tku::defaultValue<double>())
        , m_dCommDiff(tku::defaultValue<double>())
        , m_dPE2(tku::defaultValue<double>())
    {

    }

    CStockInstrumentPrice::CStockInstrumentPrice(const CStockInstrumentPrice& right)
        : CInstrumentPrice(right)
        , m_dTurnoverRate(right.m_dTurnoverRate)
        , m_dCommRatio(right.m_dCommRatio)
        , m_dCommDiff(right.m_dCommDiff)
        , m_dPE2(right.m_dPE2)
    {

    }

    CStockInstrumentPrice& CStockInstrumentPrice::operator=(const CStockInstrumentPrice& right)
    {
        if (this == &right) return *this;
        CInstrumentPrice::operator=(right);
        m_dTurnoverRate = right.m_dTurnoverRate;
        m_dCommRatio = right.m_dCommRatio;
        m_dCommDiff = right.m_dCommDiff;
        m_dPE2 = right.m_dPE2;
        return *this;
    }

    string CStockInstrumentPrice::genKey(const CInstrument& stock)
    {
        return CInstrumentPrice::genKey(stock);
    }

    r_uint64 CStockInstrumentPrice::genHashKey(const CInstrument& stock, r_uint64 h /* = 0*/)
    {
        return CInstrumentPrice::genHashKey(stock, h);
    }

    r_uint64 CStockInstrumentPrice::getHashKey() const
    {
        return CInstrumentPrice::getHashKey();
    }

    fmt::memory_buffer& CStockInstrumentPrice::keyBuffer(fmt::memory_buffer& buf) const
    {
        CInstrumentPrice::keyBuffer(buf);
        return buf;
    }

    CStockInstrumentPrice::~CStockInstrumentPrice()
    {

    }

    // ---- CStockInstrumentPrice 序列化 ----

    const std::vector<tku::ProtoFieldInfo> CStockInstrumentPrice::s_protoFields = {
        {10201000, offsetof(CStockInstrumentPrice, m_dTurnoverRate), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dTurnoverRate
        {10201001, offsetof(CStockInstrumentPrice, m_dCommRatio), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dCommRatio
        {10201002, offsetof(CStockInstrumentPrice, m_dCommDiff), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dCommDiff
        {10201003, offsetof(CStockInstrumentPrice, m_dPE2), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dPE2
    };

    r_uint8 CStockInstrumentPrice::schemaLevelCount()
    {
        return 1 + CInstrumentPrice::schemaLevelCount();
    }

    void CStockInstrumentPrice::writeSchemaLevels(tku::ByteBuffer& buf)
    {
        CInstrumentPrice::writeSchemaLevels(buf);
        writeSchemaLevel(buf);
    }

    void CStockInstrumentPrice::writeSchemaLevel(tku::ByteBuffer& buf)
    {
        buf.writeUInt32(10201);
        buf.writeUInt8(4);
        buf.writeUInt32(10201000);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10201001);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10201002);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10201003);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
    }

    void CStockInstrumentPrice::writeSchemaHeader(tku::ByteBuffer& buf)
    {
        buf.writeUInt8(schemaLevelCount());
        writeSchemaLevels(buf);
    }

    tku::SchemaContext CStockInstrumentPrice::readSchemaHeader(tku::ByteBuffer& buf)
    {
        tku::SchemaContext ctx;
        tku::readRawSchema(buf, ctx);
        return ctx;
    }

    std::vector<tku::ProtoLevel> CStockInstrumentPrice::getProtoLevels() const
    {
        std::vector<tku::ProtoLevel> levels = CInstrumentPrice::getProtoLevels();
        levels.push_back({s_protoFields.data(), static_cast<r_uint16>(s_protoFields.size()), 10201});
        return levels;
    }

    IDataPtr CStockInstrumentPrice::createInstance() const
    {
        return boost::make_shared<CStockInstrumentPrice>();
    }


    /**********************************************************************/
    /* class CFutureInstrumentPrice                                        *
    /**********************************************************************/
    CFutureInstrumentPrice::CFutureInstrumentPrice()
        : CInstrumentPrice()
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
        : CInstrumentPrice(right)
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
        if (this == &right) return *this;
        CInstrumentPrice::operator=(right);
        m_dOpenInterest = right.m_dOpenInterest;
        m_dPreSettlementPrice = right.m_dPreSettlementPrice;
        m_dSettlementPrice = right.m_dSettlementPrice;
        m_dPreOpenInterest = right.m_dPreOpenInterest;
        m_dPreDelta = right.m_dPreDelta;
        m_dCurrDelta = right.m_dCurrDelta;
        m_dEstimateSettlementPrice = right.m_dEstimateSettlementPrice;
        m_dUpperLimitPrice = right.m_dUpperLimitPrice;
        m_dLowerLimitPrice = right.m_dLowerLimitPrice;
        return *this;
    }

    string CFutureInstrumentPrice::genKey(const CInstrument& stock)
    {
        return CInstrumentPrice::genKey(stock);
    }

    r_uint64 CFutureInstrumentPrice::genHashKey(const CInstrument& stock, r_uint64 h /* = 0*/)
    {
        return CInstrumentPrice::genHashKey(stock, h);
    }

    r_uint64 CFutureInstrumentPrice::getHashKey() const
    {
        return CInstrumentPrice::getHashKey();
    }

    fmt::memory_buffer& CFutureInstrumentPrice::keyBuffer(fmt::memory_buffer& buf) const
    {
        CInstrumentPrice::keyBuffer(buf);
        return buf;
    }

    CFutureInstrumentPrice::~CFutureInstrumentPrice()
    {

    }

    // ---- CFutureInstrumentPrice 序列化 ----

    const std::vector<tku::ProtoFieldInfo> CFutureInstrumentPrice::s_protoFields = {
        {10202000, offsetof(CFutureInstrumentPrice, m_dOpenInterest), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dOpenInterest
        {10202001, offsetof(CFutureInstrumentPrice, m_dPreSettlementPrice), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dPreSettlementPrice
        {10202002, offsetof(CFutureInstrumentPrice, m_dSettlementPrice), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dSettlementPrice
        {10202003, offsetof(CFutureInstrumentPrice, m_dPreOpenInterest), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dPreOpenInterest
        {10202004, offsetof(CFutureInstrumentPrice, m_dPreDelta), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dPreDelta
        {10202005, offsetof(CFutureInstrumentPrice, m_dCurrDelta), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dCurrDelta
        {10202006, offsetof(CFutureInstrumentPrice, m_dEstimateSettlementPrice), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dEstimateSettlementPrice
        {10202007, offsetof(CFutureInstrumentPrice, m_dUpperLimitPrice), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dUpperLimitPrice
        {10202008, offsetof(CFutureInstrumentPrice, m_dLowerLimitPrice), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dLowerLimitPrice
    };

    r_uint8 CFutureInstrumentPrice::schemaLevelCount()
    {
        return 1 + CInstrumentPrice::schemaLevelCount();
    }

    void CFutureInstrumentPrice::writeSchemaLevels(tku::ByteBuffer& buf)
    {
        CInstrumentPrice::writeSchemaLevels(buf);
        writeSchemaLevel(buf);
    }

    void CFutureInstrumentPrice::writeSchemaLevel(tku::ByteBuffer& buf)
    {
        buf.writeUInt32(10202);
        buf.writeUInt8(9);
        buf.writeUInt32(10202000);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10202001);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10202002);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10202003);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10202004);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10202005);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10202006);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10202007);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10202008);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
    }

    void CFutureInstrumentPrice::writeSchemaHeader(tku::ByteBuffer& buf)
    {
        buf.writeUInt8(schemaLevelCount());
        writeSchemaLevels(buf);
    }

    tku::SchemaContext CFutureInstrumentPrice::readSchemaHeader(tku::ByteBuffer& buf)
    {
        tku::SchemaContext ctx;
        tku::readRawSchema(buf, ctx);
        return ctx;
    }

    std::vector<tku::ProtoLevel> CFutureInstrumentPrice::getProtoLevels() const
    {
        std::vector<tku::ProtoLevel> levels = CInstrumentPrice::getProtoLevels();
        levels.push_back({s_protoFields.data(), static_cast<r_uint16>(s_protoFields.size()), 10202});
        return levels;
    }

    IDataPtr CFutureInstrumentPrice::createInstance() const
    {
        return boost::make_shared<CFutureInstrumentPrice>();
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
        if (this == &right) return *this;
        m_dOpen = right.m_dOpen;
        m_dColse = right.m_dColse;
        m_dLowest = right.m_dLowest;
        m_dHighest = right.m_dHighest;
        m_dVolume = right.m_dVolume;
        m_dAmount = right.m_dAmount;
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

    // ---- CDailyKLine 序列化 ----

    const std::vector<tku::ProtoFieldInfo> CDailyKLine::s_protoFields = {
        {10300000, offsetof(CDailyKLine, m_dOpen), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dOpen
        {10300001, offsetof(CDailyKLine, m_dColse), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dColse
        {10300002, offsetof(CDailyKLine, m_dLowest), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dLowest
        {10300003, offsetof(CDailyKLine, m_dHighest), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dHighest
        {10300004, offsetof(CDailyKLine, m_dVolume), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dVolume
        {10300005, offsetof(CDailyKLine, m_dAmount), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dAmount
    };

    r_uint8 CDailyKLine::schemaLevelCount()
    {
        return 1;
    }

    void CDailyKLine::writeSchemaLevels(tku::ByteBuffer& buf)
    {
        writeSchemaLevel(buf);
    }

    void CDailyKLine::writeSchemaLevel(tku::ByteBuffer& buf)
    {
        buf.writeUInt32(10300);
        buf.writeUInt8(6);
        buf.writeUInt32(10300000);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10300001);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10300002);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10300003);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10300004);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10300005);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
    }

    void CDailyKLine::writeSchemaHeader(tku::ByteBuffer& buf)
    {
        buf.writeUInt8(schemaLevelCount());
        writeSchemaLevels(buf);
    }

    tku::SchemaContext CDailyKLine::readSchemaHeader(tku::ByteBuffer& buf)
    {
        tku::SchemaContext ctx;
        tku::readRawSchema(buf, ctx);
        return ctx;
    }

    std::vector<tku::ProtoLevel> CDailyKLine::getProtoLevels() const
    {
        std::vector<tku::ProtoLevel> levels;
        levels.push_back({s_protoFields.data(), static_cast<r_uint16>(s_protoFields.size()), 10300});
        return levels;
    }

    IDataPtr CDailyKLine::createInstance() const
    {
        return boost::make_shared<CDailyKLine>();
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
        if (this == &right) return *this;
        m_nTime = right.m_nTime;
        m_dOpen = right.m_dOpen;
        m_dHigh = right.m_dHigh;
        m_dLow = right.m_dLow;
        m_dClose = right.m_dClose;
        m_dPreClose = right.m_dPreClose;
        m_dVolume = right.m_dVolume;
        m_dAmount = right.m_dAmount;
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

    // ---- CTimeShareKLine 序列化 ----

    const std::vector<tku::ProtoFieldInfo> CTimeShareKLine::s_protoFields = {
        {10301000, offsetof(CTimeShareKLine, m_nTime), tku::TYPE_ID_INT64, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_nTime
        {10301001, offsetof(CTimeShareKLine, m_dOpen), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dOpen
        {10301002, offsetof(CTimeShareKLine, m_dHigh), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dHigh
        {10301003, offsetof(CTimeShareKLine, m_dLow), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dLow
        {10301004, offsetof(CTimeShareKLine, m_dClose), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dClose
        {10301005, offsetof(CTimeShareKLine, m_dPreClose), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dPreClose
        {10301006, offsetof(CTimeShareKLine, m_dVolume), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dVolume
        {10301007, offsetof(CTimeShareKLine, m_dAmount), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_dAmount
    };

    r_uint8 CTimeShareKLine::schemaLevelCount()
    {
        return 1;
    }

    void CTimeShareKLine::writeSchemaLevels(tku::ByteBuffer& buf)
    {
        writeSchemaLevel(buf);
    }

    void CTimeShareKLine::writeSchemaLevel(tku::ByteBuffer& buf)
    {
        buf.writeUInt32(10301);
        buf.writeUInt8(8);
        buf.writeUInt32(10301000);
        buf.writeUInt8(tku::TYPE_ID_INT64);
        buf.writeUInt32(10301001);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10301002);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10301003);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10301004);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10301005);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10301006);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10301007);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
    }

    void CTimeShareKLine::writeSchemaHeader(tku::ByteBuffer& buf)
    {
        buf.writeUInt8(schemaLevelCount());
        writeSchemaLevels(buf);
    }

    tku::SchemaContext CTimeShareKLine::readSchemaHeader(tku::ByteBuffer& buf)
    {
        tku::SchemaContext ctx;
        tku::readRawSchema(buf, ctx);
        return ctx;
    }

    std::vector<tku::ProtoLevel> CTimeShareKLine::getProtoLevels() const
    {
        std::vector<tku::ProtoLevel> levels;
        levels.push_back({s_protoFields.data(), static_cast<r_uint16>(s_protoFields.size()), 10301});
        return levels;
    }

    IDataPtr CTimeShareKLine::createInstance() const
    {
        return boost::make_shared<CTimeShareKLine>();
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
        , m_needPublish(tku::defaultValue<r_int32>())
        , m_reportUnit(tku::defaultValue<r_int32>())
        , m_enableCreation(tku::defaultValue<r_int32>())
        , m_enableRedemption(tku::defaultValue<r_int32>())
        , m_creationLimit(tku::defaultValue<r_int32>())
        , m_redemptionLimit(tku::defaultValue<r_int32>())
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
        if (this == &right) return *this;
        m_etfExchID = right.m_etfExchID;
        m_etfCode = right.m_etfCode;
        m_etfName = right.m_etfName;
        m_cashBalance = right.m_cashBalance;
        m_navPerCU = right.m_navPerCU;
        m_nav = right.m_nav;
        m_ecc = right.m_ecc;
        m_maxCashRatio = right.m_maxCashRatio;
        m_needPublish = right.m_needPublish;
        m_reportUnit = right.m_reportUnit;
        m_enableCreation = right.m_enableCreation;
        m_enableRedemption = right.m_enableRedemption;
        m_creationLimit = right.m_creationLimit;
        m_redemptionLimit = right.m_redemptionLimit;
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

    // ---- CETFDetail 序列化 ----

    const std::vector<tku::ProtoFieldInfo> CETFDetail::s_protoFields = {
        {10400000, offsetof(CETFDetail, m_etfExchID), tku::TYPE_ID_STRING, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_etfExchID
        {10400001, offsetof(CETFDetail, m_etfCode), tku::TYPE_ID_STRING, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_etfCode
        {10400002, offsetof(CETFDetail, m_etfName), tku::TYPE_ID_STRING, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_etfName
        {10400003, offsetof(CETFDetail, m_cashBalance), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_cashBalance
        {10400004, offsetof(CETFDetail, m_navPerCU), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_navPerCU
        {10400005, offsetof(CETFDetail, m_nav), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_nav
        {10400006, offsetof(CETFDetail, m_ecc), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_ecc
        {10400007, offsetof(CETFDetail, m_maxCashRatio), tku::TYPE_ID_DOUBLE, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_maxCashRatio
        {10400008, offsetof(CETFDetail, m_needPublish), tku::TYPE_ID_INT, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_needPublish
        {10400009, offsetof(CETFDetail, m_reportUnit), tku::TYPE_ID_INT, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_reportUnit
        {10400010, offsetof(CETFDetail, m_enableCreation), tku::TYPE_ID_INT, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_enableCreation
        {10400011, offsetof(CETFDetail, m_enableRedemption), tku::TYPE_ID_INT, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_enableRedemption
        {10400012, offsetof(CETFDetail, m_creationLimit), tku::TYPE_ID_INT, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_creationLimit
        {10400013, offsetof(CETFDetail, m_redemptionLimit), tku::TYPE_ID_INT, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID, tku::TYPE_ID_INVALID},  // m_redemptionLimit
    };

    r_uint8 CETFDetail::schemaLevelCount()
    {
        return 1;
    }

    void CETFDetail::writeSchemaLevels(tku::ByteBuffer& buf)
    {
        writeSchemaLevel(buf);
    }

    void CETFDetail::writeSchemaLevel(tku::ByteBuffer& buf)
    {
        buf.writeUInt32(10400);
        buf.writeUInt8(14);
        buf.writeUInt32(10400000);
        buf.writeUInt8(tku::TYPE_ID_STRING);
        buf.writeUInt32(10400001);
        buf.writeUInt8(tku::TYPE_ID_STRING);
        buf.writeUInt32(10400002);
        buf.writeUInt8(tku::TYPE_ID_STRING);
        buf.writeUInt32(10400003);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10400004);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10400005);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10400006);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10400007);
        buf.writeUInt8(tku::TYPE_ID_DOUBLE);
        buf.writeUInt32(10400008);
        buf.writeUInt8(tku::TYPE_ID_INT);
        buf.writeUInt32(10400009);
        buf.writeUInt8(tku::TYPE_ID_INT);
        buf.writeUInt32(10400010);
        buf.writeUInt8(tku::TYPE_ID_INT);
        buf.writeUInt32(10400011);
        buf.writeUInt8(tku::TYPE_ID_INT);
        buf.writeUInt32(10400012);
        buf.writeUInt8(tku::TYPE_ID_INT);
        buf.writeUInt32(10400013);
        buf.writeUInt8(tku::TYPE_ID_INT);
    }

    void CETFDetail::writeSchemaHeader(tku::ByteBuffer& buf)
    {
        buf.writeUInt8(schemaLevelCount());
        writeSchemaLevels(buf);
    }

    tku::SchemaContext CETFDetail::readSchemaHeader(tku::ByteBuffer& buf)
    {
        tku::SchemaContext ctx;
        tku::readRawSchema(buf, ctx);
        return ctx;
    }

    std::vector<tku::ProtoLevel> CETFDetail::getProtoLevels() const
    {
        std::vector<tku::ProtoLevel> levels;
        levels.push_back({s_protoFields.data(), static_cast<r_uint16>(s_protoFields.size()), 10400});
        return levels;
    }

    IDataPtr CETFDetail::createInstance() const
    {
        return boost::make_shared<CETFDetail>();
    }

} // tks 
