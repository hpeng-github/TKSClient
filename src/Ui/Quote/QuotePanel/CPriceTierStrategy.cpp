/****************************************************************************
 *  @brief  ：盘口行情策略实现 — 股票/期货隔离
 *  @author  hxp
 *  @date   : 2026.12.07
 ****************************************************************************/

#include "IPriceTierStrategy.h"
#include <DataCenter/CQuotePriceCenter.h>
#include <UiResource/CThemeManager.h>
#include <cstring>
#include <quoter/QuoteFunc.h>
#include <utils_ui/commonFunc.h>

namespace tkc
{
    // ========================================================================
    // CStockPriceTierStrategy — 股票盘口策略
    // ========================================================================
    class CStockPriceTierStrategy : public IPriceTierStrategy
    {
    public:
        CStockPriceTierStrategy()
            : m_uKey(0)
            , m_dLatestPrice(0.0), m_dUpDown(0.0), m_dUpDownRate(0.0)
            , m_dPrevClosePrice(0.0), m_dOpenPrice(0.0)
            , m_dHighestPrice(0.0), m_dLowestPrice(0.0)
            , m_dVolume(0.0), m_dAmount(0.0)
            , m_dTurnoverRate(0.0), m_dVolumeRatio(0.0)
            , m_dPE2(0.0), m_dCommRatio(0.0), m_dCommDiff(0.0)
            , m_dLimitUpPrice(0.0), m_dLimitDownPrice(0.0)
            , m_dFloatVolume(0.0), m_nPriceDecimals(2)
        {
            std::memset(m_dBidPrice, 0, sizeof(m_dBidPrice));
            std::memset(m_dBidVolume, 0, sizeof(m_dBidVolume));
            std::memset(m_dAskPrice, 0, sizeof(m_dAskPrice));
            std::memset(m_dAskVolume, 0, sizeof(m_dAskVolume));
        }

        void setInstrument(r_uint64 uKey, const tks::CInstrumentDetailPtr& ptrIns) override
        {
            m_uKey = uKey;
            m_dPrevClosePrice  = ptrIns->m_dPrevClosePrice;
            m_dLimitUpPrice    = ptrIns->m_dLimitUpPrice;
            m_dLimitDownPrice  = ptrIns->m_dLimitDownPrice;
            m_nPriceDecimals   = tkq::isETF(ptrIns->m_stock.m_uSecurityID) ? 3 : 2;

            // m_dFloatVolume 是 CStockInstrumentDetail 特有字段
            tks::CStockInstrumentDetailPtr ptrStock =
                boost::dynamic_pointer_cast<tks::CStockInstrumentDetail>(ptrIns);
            m_dFloatVolume = ptrStock ? ptrStock->m_dFloatVolume : 0.0;

            fetchPrice();
        }

        void fetchPrice() override
        {
            tks::CStockInstrumentPricePtr ptrPrice =
                tkd::CQuotePriceCenter::instance()->getPrice(m_uKey);
            if (ptrPrice)
            {
                m_dLatestPrice   = ptrPrice->m_dLastPrice;
                m_dUpDown        = ptrPrice->m_dUpDown;
                m_dUpDownRate    = ptrPrice->m_dUpDownRate;
                m_dHighestPrice  = ptrPrice->m_dHighestPrice;
                m_dLowestPrice   = ptrPrice->m_dLowestPrice;
                m_dOpenPrice     = ptrPrice->m_dOpenPrice;
                m_dVolume        = ptrPrice->m_dVolume;
                m_dAmount        = ptrPrice->m_dAmount;
                // 换手率 = 成交量 / 流通股本 × 100
                if (!tku::isZero(m_dFloatVolume))
                    m_dTurnoverRate = ptrPrice->m_dVolume / m_dFloatVolume * 100.0;
                else
                    m_dTurnoverRate = tku::invalidValue<double>();
                m_dPE2           = ptrPrice->m_dPE2;
                m_dCommRatio     = ptrPrice->m_dCommRatio;
                m_dCommDiff      = ptrPrice->m_dCommDiff;
                m_dVolumeRatio   = tku::invalidValue<double>(); // 暂无数据源
                m_dBidPrice[0]   = ptrPrice->m_dBidPrice1;
                m_dBidPrice[1]   = ptrPrice->m_dBidPrice2;
                m_dBidPrice[2]   = ptrPrice->m_dBidPrice3;
                m_dBidPrice[3]   = ptrPrice->m_dBidPrice4;
                m_dBidPrice[4]   = ptrPrice->m_dBidPrice5;
                m_dBidVolume[0]  = ptrPrice->m_dBidVolume1;
                m_dBidVolume[1]  = ptrPrice->m_dBidVolume2;
                m_dBidVolume[2]  = ptrPrice->m_dBidVolume3;
                m_dBidVolume[3]  = ptrPrice->m_dBidVolume4;
                m_dBidVolume[4]  = ptrPrice->m_dBidVolume5;
                m_dAskPrice[0]   = ptrPrice->m_dAskPrice1;
                m_dAskPrice[1]   = ptrPrice->m_dAskPrice2;
                m_dAskPrice[2]   = ptrPrice->m_dAskPrice3;
                m_dAskPrice[3]   = ptrPrice->m_dAskPrice4;
                m_dAskPrice[4]   = ptrPrice->m_dAskPrice5;
                m_dAskVolume[0]  = ptrPrice->m_dAskVolume1;
                m_dAskVolume[1]  = ptrPrice->m_dAskVolume2;
                m_dAskVolume[2]  = ptrPrice->m_dAskVolume3;
                m_dAskVolume[3]  = ptrPrice->m_dAskVolume4;
                m_dAskVolume[4]  = ptrPrice->m_dAskVolume5;
            }
            else
            {
                m_dLatestPrice   = m_dPrevClosePrice;
                m_dUpDown        = 0.0;
                m_dUpDownRate    = 0.0;
                m_dOpenPrice     = m_dPrevClosePrice;
                m_dHighestPrice  = m_dPrevClosePrice;
                m_dLowestPrice   = m_dPrevClosePrice;
                m_dVolume        = 0.0;
                m_dAmount        = 0.0;
                m_dTurnoverRate  = tku::invalidValue<double>();
                m_dVolumeRatio   = tku::invalidValue<double>();
                m_dPE2           = 0.0;
                m_dCommRatio     = 0.0;
                m_dCommDiff      = 0.0;
                std::memset(m_dBidPrice, 0, sizeof(m_dBidPrice));
                std::memset(m_dBidVolume, 0, sizeof(m_dBidVolume));
                std::memset(m_dAskPrice, 0, sizeof(m_dAskPrice));
                std::memset(m_dAskVolume, 0, sizeof(m_dAskVolume));
            }
        }

        double prevBenchmark() const override
        { return m_dPrevClosePrice > 0 ? m_dPrevClosePrice : m_dLatestPrice; }

        r_int32 priceDecimals() const override { return m_nPriceDecimals; }

        r_int32 paintStatsRows(QPainter* painter, r_int32 nY, r_int32 rowHeight,
                               double latestPrice, double prevClose) override;

        // 共通数据访问
        double latestPrice()  const override { return m_dLatestPrice; }
        double upDown()       const override { return m_dUpDown; }
        double upDownRate()   const override { return m_dUpDownRate; }
        double openPrice()    const override { return m_dOpenPrice; }
        double highestPrice() const override { return m_dHighestPrice; }
        double lowestPrice()  const override { return m_dLowestPrice; }
        double volume()       const override { return m_dVolume; }
        double amount()       const override { return m_dAmount; }
        double limitUpPrice() const override { return m_dLimitUpPrice; }
        double limitDownPrice() const override { return m_dLimitDownPrice; }

        void bidPrice(double out[5])  const override { std::memcpy(out, m_dBidPrice, sizeof(m_dBidPrice)); }
        void bidVolume(double out[5]) const override { std::memcpy(out, m_dBidVolume, sizeof(m_dBidVolume)); }
        void askPrice(double out[5])  const override { std::memcpy(out, m_dAskPrice, sizeof(m_dAskPrice)); }
        void askVolume(double out[5]) const override { std::memcpy(out, m_dAskVolume, sizeof(m_dAskVolume)); }

    private:
        r_uint64  m_uKey;
        double    m_dLatestPrice, m_dUpDown, m_dUpDownRate;
        double    m_dPrevClosePrice;
        double    m_dOpenPrice, m_dHighestPrice, m_dLowestPrice;
        double    m_dVolume, m_dAmount;
        double    m_dTurnoverRate, m_dVolumeRatio;
        double    m_dPE2, m_dCommRatio, m_dCommDiff;
        double    m_dLimitUpPrice, m_dLimitDownPrice;
        double    m_dFloatVolume;     // 流通股本 (用于算换手率)
        r_int32   m_nPriceDecimals;
        double    m_dBidPrice[5], m_dBidVolume[5];
        double    m_dAskPrice[5], m_dAskVolume[5];
    };

    // ========================================================================
    // CFuturePriceTierStrategy — 期货盘口策略
    // ========================================================================
    class CFuturePriceTierStrategy : public IPriceTierStrategy
    {
    public:
        CFuturePriceTierStrategy()
            : m_uKey(0)
            , m_dLatestPrice(0.0), m_dUpDown(0.0), m_dUpDownRate(0.0)
            , m_dPreSettlementPrice(0.0), m_dOpenPrice(0.0)
            , m_dHighestPrice(0.0), m_dLowestPrice(0.0)
            , m_dVolume(0.0), m_dAmount(0.0)
            , m_dOpenInterest(0.0), m_dSettlement(0.0), m_dPreOpenInterest(0.0)
            , m_dVolumeRatio(0.0)
            , m_dLimitUpPrice(0.0), m_dLimitDownPrice(0.0)
            , m_nPriceDecimals(2)
        {
            std::memset(m_dBidPrice, 0, sizeof(m_dBidPrice));
            std::memset(m_dBidVolume, 0, sizeof(m_dBidVolume));
            std::memset(m_dAskPrice, 0, sizeof(m_dAskPrice));
            std::memset(m_dAskVolume, 0, sizeof(m_dAskVolume));
        }

        void setInstrument(r_uint64 uKey, const tks::CInstrumentDetailPtr& ptrIns) override
        {
            m_uKey = uKey;
            m_dPreSettlementPrice = ptrIns->m_dPrevSettlementPrice;
            m_dLimitUpPrice       = ptrIns->m_dLimitUpPrice;
            m_dLimitDownPrice     = ptrIns->m_dLimitDownPrice;
            m_nPriceDecimals      = 2;  // 期货默认 2 位, 后续可从合约详情取 tickSize 推算

            fetchPrice();
        }

        void fetchPrice() override
        {
            tks::CFutureInstrumentPricePtr ptrFutPrice =
                tkd::CQuotePriceCenter::instance()->getFuturePrice(m_uKey);
            if (ptrFutPrice)
            {
                m_dLatestPrice    = ptrFutPrice->m_dLastPrice;
                m_dUpDown         = ptrFutPrice->m_dUpDown;
                m_dUpDownRate     = ptrFutPrice->m_dUpDownRate;
                m_dHighestPrice   = ptrFutPrice->m_dHighestPrice;
                m_dLowestPrice    = ptrFutPrice->m_dLowestPrice;
                m_dOpenPrice      = ptrFutPrice->m_dOpenPrice;
                m_dVolume         = ptrFutPrice->m_dVolume;
                m_dAmount         = ptrFutPrice->m_dAmount;
                m_dOpenInterest   = ptrFutPrice->m_dOpenInterest;
                m_dSettlement     = ptrFutPrice->m_dSettlementPrice;
                m_dPreOpenInterest= ptrFutPrice->m_dPreOpenInterest;
                m_dVolumeRatio    = tku::invalidValue<double>(); // 期货无量比
                m_dBidPrice[0]    = ptrFutPrice->m_dBidPrice1;
                m_dBidPrice[1]    = ptrFutPrice->m_dBidPrice2;
                m_dBidPrice[2]    = ptrFutPrice->m_dBidPrice3;
                m_dBidPrice[3]    = ptrFutPrice->m_dBidPrice4;
                m_dBidPrice[4]    = ptrFutPrice->m_dBidPrice5;
                m_dBidVolume[0]   = ptrFutPrice->m_dBidVolume1;
                m_dBidVolume[1]   = ptrFutPrice->m_dBidVolume2;
                m_dBidVolume[2]   = ptrFutPrice->m_dBidVolume3;
                m_dBidVolume[3]   = ptrFutPrice->m_dBidVolume4;
                m_dBidVolume[4]   = ptrFutPrice->m_dBidVolume5;
                m_dAskPrice[0]    = ptrFutPrice->m_dAskPrice1;
                m_dAskPrice[1]    = ptrFutPrice->m_dAskPrice2;
                m_dAskPrice[2]    = ptrFutPrice->m_dAskPrice3;
                m_dAskPrice[3]    = ptrFutPrice->m_dAskPrice4;
                m_dAskPrice[4]    = ptrFutPrice->m_dAskPrice5;
                m_dAskVolume[0]   = ptrFutPrice->m_dAskVolume1;
                m_dAskVolume[1]   = ptrFutPrice->m_dAskVolume2;
                m_dAskVolume[2]   = ptrFutPrice->m_dAskVolume3;
                m_dAskVolume[3]   = ptrFutPrice->m_dAskVolume4;
                m_dAskVolume[4]   = ptrFutPrice->m_dAskVolume5;
            }
            else
            {
                m_dLatestPrice    = m_dPreSettlementPrice;
                m_dUpDown         = 0.0;
                m_dUpDownRate     = 0.0;
                m_dOpenPrice      = m_dPreSettlementPrice;
                m_dHighestPrice   = m_dPreSettlementPrice;
                m_dLowestPrice    = m_dPreSettlementPrice;
                m_dVolume         = 0.0;
                m_dAmount         = 0.0;
                m_dOpenInterest   = 0.0;
                m_dSettlement     = 0.0;
                m_dPreOpenInterest= 0.0;
                m_dVolumeRatio    = tku::invalidValue<double>();
                std::memset(m_dBidPrice, 0, sizeof(m_dBidPrice));
                std::memset(m_dBidVolume, 0, sizeof(m_dBidVolume));
                std::memset(m_dAskPrice, 0, sizeof(m_dAskPrice));
                std::memset(m_dAskVolume, 0, sizeof(m_dAskVolume));
            }
        }

        double prevBenchmark() const override
        { return m_dPreSettlementPrice > 0 ? m_dPreSettlementPrice : m_dLatestPrice; }

        r_int32 priceDecimals() const override { return m_nPriceDecimals; }

        r_int32 paintStatsRows(QPainter* painter, r_int32 nY, r_int32 rowHeight,
                               double latestPrice, double prevClose) override;

        // 共通数据访问
        double latestPrice()  const override { return m_dLatestPrice; }
        double upDown()       const override { return m_dUpDown; }
        double upDownRate()   const override { return m_dUpDownRate; }
        double openPrice()    const override { return m_dOpenPrice; }
        double highestPrice() const override { return m_dHighestPrice; }
        double lowestPrice()  const override { return m_dLowestPrice; }
        double volume()       const override { return m_dVolume; }
        double amount()       const override { return m_dAmount; }
        double limitUpPrice() const override { return m_dLimitUpPrice; }
        double limitDownPrice() const override { return m_dLimitDownPrice; }

        void bidPrice(double out[5])  const override { std::memcpy(out, m_dBidPrice, sizeof(m_dBidPrice)); }
        void bidVolume(double out[5]) const override { std::memcpy(out, m_dBidVolume, sizeof(m_dBidVolume)); }
        void askPrice(double out[5])  const override { std::memcpy(out, m_dAskPrice, sizeof(m_dAskPrice)); }
        void askVolume(double out[5]) const override { std::memcpy(out, m_dAskVolume, sizeof(m_dAskVolume)); }

    private:
        r_uint64  m_uKey;
        double    m_dLatestPrice, m_dUpDown, m_dUpDownRate;
        double    m_dPreSettlementPrice;
        double    m_dOpenPrice, m_dHighestPrice, m_dLowestPrice;
        double    m_dVolume, m_dAmount;
        double    m_dOpenInterest, m_dSettlement, m_dPreOpenInterest; // 期货特有
        double    m_dVolumeRatio;
        double    m_dLimitUpPrice, m_dLimitDownPrice;
        r_int32   m_nPriceDecimals;
        double    m_dBidPrice[5], m_dBidVolume[5];
        double    m_dAskPrice[5], m_dAskVolume[5];
    };

    // ========================================================================
    // 工厂
    // ========================================================================
    IPriceTierStrategy* createPriceTierStrategy(const std::string& strMarket)
    {
        if (!strMarket.empty() && isFutureMarket(strMarket))
            return new CFuturePriceTierStrategy();
        // 港股/期权在此扩展 else if 分支
        return new CStockPriceTierStrategy();
    }

    // ========================================================================
    // paintStatsRows 实现 — 股票
    // 行 5~10: 昨收|涨停, 跌停|换手率, 量比|振幅, 市盈率|市净率, 委比|委差, 外盘|内盘
    // ========================================================================
    r_int32 CStockPriceTierStrategy::paintStatsRows(QPainter* painter, r_int32 nY, r_int32 rowHeight,
                                                     double latestPrice, double prevClose)
    {
        r_int32 w = painter->device()->width();
        r_int32 halfW = w / 2;
        r_int32 margin = 10;
        r_int32 xLeftLabel     = margin;
        r_int32 xLeftValRight  = halfW - margin;
        r_int32 xRightLabel    = halfW + margin;
        r_int32 xRightValRight = w - margin;

        QFont labelFont = TK_FNT(tkb::FNT_QuoteTier);
        QFont valueFont = TK_FNT(tkb::FNT_Normal);
        valueFont.setBold(true);

        std::function<QString(double, r_int32, const QString&)> fmtD = [](double v, r_int32 prec, const QString& placeholder) -> QString {
            return tkb::formatDouble(v, static_cast<tku::EFormatFlag>(tku::FNF_SHOW_INVALID | tkb::precisionToFlag(prec)), placeholder);
        };

        // 绘制双列统计行的 lambda
        std::function<void(r_int32, const QString&, const QString&, const QColor&, const QString&, const QString&, const QColor&)> drawRow2 = [&](r_int32 y, const QString& lbl1, const QString& val1, const QColor& clr1,
                            const QString& lbl2, const QString& val2, const QColor& clr2) {
            painter->setFont(labelFont);
            painter->setPen(TK_CLR(tkb::CLR_Quote_TabInactive));
            painter->drawText(QRect(xLeftLabel, y, 50, rowHeight), Qt::AlignLeft | Qt::AlignVCenter, lbl1);
            painter->setFont(valueFont);
            painter->setPen(clr1);
            painter->drawText(QRect(xLeftLabel + 50, y, xLeftValRight - (xLeftLabel + 50), rowHeight),
                              Qt::AlignRight | Qt::AlignVCenter, val1);
            painter->setFont(labelFont);
            painter->setPen(TK_CLR(tkb::CLR_Quote_TabInactive));
            painter->drawText(QRect(xRightLabel, y, 50, rowHeight), Qt::AlignLeft | Qt::AlignVCenter, lbl2);
            painter->setFont(valueFont);
            painter->setPen(clr2);
            painter->drawText(QRect(xRightLabel + 50, y, xRightValRight - (xRightLabel + 50), rowHeight),
                              Qt::AlignRight | Qt::AlignVCenter, val2);
        };

        // 5. 昨收 | 涨停
        drawRow2(nY,
            QStringLiteral("昨收"), fmtD(prevClose, m_nPriceDecimals, "--"), TK_CLR(tkb::CLR_Price_Flat),
            QStringLiteral("涨停"), fmtD(m_dLimitUpPrice, m_nPriceDecimals, "--"), TK_CLR(tkb::CLR_Price_Up));
        nY += rowHeight;

        // 6. 跌停 | 换手率
        drawRow2(nY,
            QStringLiteral("跌停"), fmtD(m_dLimitDownPrice, m_nPriceDecimals, "--"), TK_CLR(tkb::CLR_Price_Down),
            QStringLiteral("换手率"), fmtD(m_dTurnoverRate, 2, "--"), TK_CLR(tkb::CLR_Price_Flat));
        nY += rowHeight;

        // 7. 量比 | 振幅
        double amplitude = 0.0;
        if (prevClose > 0)
            amplitude = (m_dHighestPrice - m_dLowestPrice) / prevClose * 100.0;
        drawRow2(nY,
            QStringLiteral("量比"), fmtD(m_dVolumeRatio, 2, "--"), TK_CLR(tkb::CLR_Price_Flat),
            QStringLiteral("振幅"), fmtD(amplitude, 2, "--") + "%", TK_CLR(tkb::CLR_Price_Flat));
        nY += rowHeight;

        // 8. 市盈率 | 市净率
        drawRow2(nY,
            QStringLiteral("市盈率"), tku::isZero(m_dPE2) ? QStringLiteral("--") : tkb::formatDouble(m_dPE2, tkb::precisionToFlag(2)), TK_CLR(tkb::CLR_Price_Flat),
            QStringLiteral("市净率"), QStringLiteral("--"), TK_CLR(tkb::CLR_Price_Flat));
        nY += rowHeight;

        // 9. 委比 | 委差
        drawRow2(nY,
            QStringLiteral("委比"), tku::isZero(m_dCommRatio) ? QStringLiteral("--") : tkb::formatDouble(m_dCommRatio, tkb::precisionToFlag(2)) + "%", TK_CLR(tkb::CLR_Price_Flat),
            QStringLiteral("委差"), tku::isZero(m_dCommDiff) ? QStringLiteral("--") : tkb::formatDouble(m_dCommDiff, tku::FNF_PRECISION_0), TK_CLR(tkb::CLR_Price_Flat));
        nY += rowHeight;

        // 10. 外盘 | 内盘 (暂无数据源)
        drawRow2(nY,
            QStringLiteral("外盘"), QStringLiteral("--"), TK_CLR(tkb::CLR_Price_Flat),
            QStringLiteral("内盘"), QStringLiteral("--"), TK_CLR(tkb::CLR_Price_Flat));
        nY += rowHeight;

        return nY;
    }

    // ========================================================================
    // paintStatsRows 实现 — 期货
    // 行 5~8: 前结算|涨停板, 结算价|跌停板, 持仓量|昨持仓, 振幅
    // ========================================================================
    r_int32 CFuturePriceTierStrategy::paintStatsRows(QPainter* painter, r_int32 nY, r_int32 rowHeight,
                                                      double latestPrice, double prevClose)
    {
        r_int32 w = painter->device()->width();
        r_int32 halfW = w / 2;
        r_int32 margin = 10;
        r_int32 xLeftLabel     = margin;
        r_int32 xLeftValRight  = halfW - margin;
        r_int32 xRightLabel    = halfW + margin;
        r_int32 xRightValRight = w - margin;

        QFont labelFont = TK_FNT(tkb::FNT_QuoteTier);
        QFont valueFont = TK_FNT(tkb::FNT_Normal);
        valueFont.setBold(true);

        std::function<QString(double, r_int32, const QString&)> fmtD = [](double v, r_int32 prec, const QString& placeholder) -> QString {
            return tkb::formatDouble(v, static_cast<tku::EFormatFlag>(tku::FNF_SHOW_INVALID | tku::FNF_AUTO_TRIM | tkb::precisionToFlag(prec)), placeholder);
        };

        // 绘制双列统计行的 lambda
        std::function<void(r_int32, const QString&, const QString&, const QColor&, const QString&, const QString&, const QColor&)> drawRow2 = [&](r_int32 y, const QString& lbl1, const QString& val1, const QColor& clr1,
                            const QString& lbl2, const QString& val2, const QColor& clr2) {
            painter->setFont(labelFont);
            painter->setPen(TK_CLR(tkb::CLR_Quote_TabInactive));
            painter->drawText(QRect(xLeftLabel, y, 50, rowHeight), Qt::AlignLeft | Qt::AlignVCenter, lbl1);
            painter->setFont(valueFont);
            painter->setPen(clr1);
            painter->drawText(QRect(xLeftLabel + 50, y, xLeftValRight - (xLeftLabel + 50), rowHeight),
                              Qt::AlignRight | Qt::AlignVCenter, val1);
            painter->setFont(labelFont);
            painter->setPen(TK_CLR(tkb::CLR_Quote_TabInactive));
            painter->drawText(QRect(xRightLabel, y, 50, rowHeight), Qt::AlignLeft | Qt::AlignVCenter, lbl2);
            painter->setFont(valueFont);
            painter->setPen(clr2);
            painter->drawText(QRect(xRightLabel + 50, y, xRightValRight - (xRightLabel + 50), rowHeight),
                              Qt::AlignRight | Qt::AlignVCenter, val2);
        };

        // 绘制单列统计行的 lambda (full row)
        std::function<void(r_int32, const QString&, const QString&, const QColor&)> drawRow1 = [&](r_int32 y, const QString& lbl, const QString& val, const QColor& clr) {
            painter->setFont(labelFont);
            painter->setPen(TK_CLR(tkb::CLR_Quote_TabInactive));
            painter->drawText(QRect(xLeftLabel, y, 50, rowHeight), Qt::AlignLeft | Qt::AlignVCenter, lbl);
            painter->setFont(valueFont);
            painter->setPen(clr);
            painter->drawText(QRect(xLeftLabel + 50, y, xRightValRight - (xLeftLabel + 50), rowHeight),
                              Qt::AlignRight | Qt::AlignVCenter, val);
        };

        // 5. 前结算 | 涨停板
        drawRow2(nY,
            QStringLiteral("前结算"), fmtD(m_dPreSettlementPrice, m_nPriceDecimals, "--"), TK_CLR(tkb::CLR_Price_Flat),
            QStringLiteral("涨停板"), fmtD(m_dLimitUpPrice, m_nPriceDecimals, "--"), TK_CLR(tkb::CLR_Price_Up));
        nY += rowHeight;

        // 6. 结算价 | 跌停板
        drawRow2(nY,
            QStringLiteral("结算价"), fmtD(m_dSettlement, m_nPriceDecimals, "--"), TK_CLR(tkb::CLR_Price_Flat),
            QStringLiteral("跌停板"), fmtD(m_dLimitDownPrice, m_nPriceDecimals, "--"), TK_CLR(tkb::CLR_Price_Down));
        nY += rowHeight;

        // 7. 持仓量 | 昨持仓
        drawRow2(nY,
            QStringLiteral("持仓量"), fmtD(m_dOpenInterest, 0, "--"), TK_CLR(tkb::CLR_Price_Flat),
            QStringLiteral("昨持仓"), fmtD(m_dPreOpenInterest, 0, "--"), TK_CLR(tkb::CLR_Price_Flat));
        nY += rowHeight;

        // 8. 振幅 (full row)
        double amplitude = 0.0;
        if (prevClose > 0)
            amplitude = (m_dHighestPrice - m_dLowestPrice) / prevClose * 100.0;
        drawRow1(nY, QStringLiteral("振幅"),
                 tkb::formatDouble(amplitude, static_cast<tku::EFormatFlag>(tku::FNF_SHOW_INVALID | tkb::precisionToFlag(2)), "--") + "%",
                 TK_CLR(tkb::CLR_Price_Flat));
        nY += rowHeight;

        return nY;
    }

} // namespace tkc
