#include "CInstantQuoteParts.h"
#include <DataCenter/CInstrumentCenter.h>
#include <DataCenter/CQuotePriceCenter.h>
#include <quoter/QuoteFunc.h>
#include <quoter/QuoteMeta.h>
#include <quoter/SecurityCategory.h>
#include <UiResource/CThemeManager.h>
#include <utils/Func/CMathex.h>
#include <cstring>
#include <cmath>
#include <functional>

namespace tkc
{
    // Text white color not in the theme enum system
    static const QColor TEXT_WHITE(0xF8, 0xFA, 0xFC);

    /************************************************************************/
    /* class CContractBasicWidgetPrivate                                    */
    /************************************************************************/
    class CContractBasicWidgetPrivate
    {
    public:
        CContractBasicWidgetPrivate(CContractBasicWidget* _this)
            : impl(_this)
            , m_dLatestPrice(0.0)
            , m_dUpDownRate(0.0)
            , m_dUpDown(0.0)
            , m_dPrevClosePrice(0.0)
            , m_dLimitUpPrice(0.0)
            , m_dLimitDownPrice(0.0)
        {
        }

        CContractBasicWidget*                               impl;
        QString                                             m_qsMarket;
        QString                                             m_qsCode;
        QString                                             m_qsName;
        double                                              m_dLatestPrice;
        double                                              m_dUpDownRate;
        double                                              m_dUpDown;
        double                                              m_dPrevClosePrice;
        double                                              m_dLimitUpPrice;
        double                                              m_dLimitDownPrice;
        r_int32                                                 m_nPriceDecimals;
    };

    /************************************************************************/
    /* class CContractBasicWidget                                           */
    /************************************************************************/
    CContractBasicWidget::CContractBasicWidget(QWidget* parent /*= nullptr*/)
        : Super("instant_contract_basic_widget")
        , m_bDirty(false)
    {
        impl = boost::make_shared<CContractBasicWidgetPrivate>(this);
    }

    CContractBasicWidget::~CContractBasicWidget()
    {
    }

    void CContractBasicWidget::setInstrument(const tks::CStockInstrumentDetailPtr& ptrIns)
    {
        if (!ptrIns)
        {
            return;
        }

        impl->m_qsMarket = tkb::sToQs(ptrIns->m_stock.m_strExchangeID);
        impl->m_qsCode = tkb::sToQs(ptrIns->m_stock.m_strInstrumentID);
        impl->m_qsName = tkb::sToQs(ptrIns->m_stock.m_strInstrumentName);
        impl->m_dPrevClosePrice = ptrIns->m_dPrevClosePrice;
        impl->m_dLimitUpPrice = ptrIns->m_dLimitUpPrice;
        impl->m_dLimitDownPrice = ptrIns->m_dLimitDownPrice;
        impl->m_nPriceDecimals = tkq::isETF(ptrIns->m_stock.m_uSecurityID) ? 3 : 2;

        r_uint64 uKey = tkq::stockHash(ptrIns->m_stock.m_strExchangeID, ptrIns->m_stock.m_strInstrumentID);
        tks::CStockInstrumentPricePtr ptrPrice = tkd::CQuotePriceCenter::instance()->getPrice(uKey);
        if (ptrPrice)
        {
            impl->m_dLatestPrice = ptrPrice->m_dLastPrice;
            impl->m_dUpDown = ptrPrice->m_dUpDown;
            impl->m_dUpDownRate = ptrPrice->m_dUpDownRate;
        }
        else
        {
            impl->m_dLatestPrice = impl->m_dPrevClosePrice;
            impl->m_dUpDown = 0.0;
            impl->m_dUpDownRate = 0.0;
        }
    }

    void CContractBasicWidget::refreshPrice(const tks::CStockInstrumentPricePtr& ptrPrice)
    {
        if (!ptrPrice)
            return;
        impl->m_dLatestPrice = ptrPrice->m_dLastPrice;
        impl->m_dUpDown = ptrPrice->m_dUpDown;
        impl->m_dUpDownRate = ptrPrice->m_dUpDownRate;
        m_bDirty = true;
    }

    bool CContractBasicWidget::isDirty() const
    {
        return m_bDirty;
    }

    void CContractBasicWidget::clearDirty()
    {
        m_bDirty = false;
    }

    void CContractBasicWidget::paintEvent(QPaintEvent* e)
    {
        Super::paintEvent(e);
        Q_UNUSED(e);

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        // Background: CLR_Quote_Strip (#121829)
        painter.fillRect(rect(), TK_CLR(tkb::CLR_Quote_Strip));

        // --- Row 1: Name + Code (加粗，居中对齐) ---
        QColor nameClr(249, 213, 101);
        r_int32 codeX = 8;

        QFont nameFont = TK_FNT(tkb::FNT_QuoteBasic);
        nameFont.setBold(true);
        QFontMetrics nameFm(nameFont);
        // 居中对齐：同一 baseline
        r_int32 row1Baseline = 10 + nameFm.ascent();  // 顶部 10px + ascent

        painter.setFont(nameFont);
        painter.setPen(nameClr);
        painter.drawText(codeX, row1Baseline, impl->m_qsName);
        // 用 tightBoundingRect 算实际视觉宽度，避免 CJK 尾部空白导致间距偏大
        QRect nameTight = nameFm.tightBoundingRect(impl->m_qsName);
        r_int32 nameVisualW = nameTight.right() - nameTight.left();
        r_int32 codeGap = 6;

        // Code（同一 baseline，居中对齐）
        painter.drawText(codeX + nameTight.left() + nameVisualW + codeGap, row1Baseline, impl->m_qsCode);

        // Market: 右对齐，柔和的描边标签（半透明填充 + 描边 + 主题色文字）
        QFont marketFont = TK_FNT(tkb::FNT_QuoteTier);
        marketFont.setBold(true);
        painter.setFont(marketFont);
        QFontMetrics marketFm(marketFont);
        QString qsMarket = impl->m_qsMarket;
        if (qsMarket.isEmpty())
            qsMarket = QString::fromStdString(MARKET_SHANGHAI.str);

        const r_int32 nPadX = 8;
        const r_int32 nPadY = 3;
        r_int32 nTextW   = marketFm.horizontalAdvance(qsMarket);
        r_int32 nTextH   = marketFm.ascent() + marketFm.descent();
        r_int32 nMarketW = nTextW + nPadX * 2;
        r_int32 nMarketH = nTextH + nPadY * 2;
        r_int32 nMarketX = width() - nMarketW - 8;
        // 与名称行垂直居中对齐
        r_int32 nNameRowCenter = 10 + nameFm.height() / 2;
        r_int32 nMarketY = nNameRowCenter - nMarketH / 2;

        QColor accent = TK_CLR(tkb::CLR_Nav_Indicator);
        QColor fillClr = accent;   fillClr.setAlpha(110);
        painter.setBrush(fillClr);
        painter.setPen(QPen(accent, 1));
        painter.drawRoundedRect(QRectF(nMarketX, nMarketY, nMarketW, nMarketH), 4, 4);

        painter.setPen(TEXT_WHITE);
        painter.drawText(QRect(nMarketX, nMarketY, nMarketW, nMarketH),
                         Qt::AlignCenter, qsMarket);

        // --- Row 2: Latest price + change + pct (同一行从左到右) ---
        double dPrice = impl->m_dLatestPrice;
        double dChange = impl->m_dUpDown;
        double dRate = impl->m_dUpDownRate;

        QColor priceColor = TK_CLR(tkb::CLR_Price_Flat);
        if (tku::isGreaterThanZero(dChange)) priceColor = TK_CLR(tkb::CLR_Price_Up);
        else if (tku::isLessThanZero(dChange)) priceColor = TK_CLR(tkb::CLR_Price_Down);

        // Latest price: FNT_QuotePrice (16pt Bold)
        QFont priceFont = TK_FNT(tkb::FNT_QuotePrice);
        painter.setFont(priceFont);
        QFontMetrics priceFm(priceFont);
        QString qsPriceStr = (tku::isLessEqual(dPrice, 0.0))
            ? QStringLiteral("--")
            : QString::number(dPrice, 'f', impl->m_nPriceDecimals);
        painter.setPen(priceColor);
        // Row1 baseline + 10px gap + price ascent
        r_int32 priceBaseline = row1Baseline + 10 + priceFm.ascent();
        painter.drawText(8, priceBaseline, qsPriceStr);
        r_int32 priceWidth = priceFm.horizontalAdvance(qsPriceStr);

        // Change + Pct: FNT_QuoteTier
        QFont changeFont = TK_FNT(tkb::FNT_QuoteTier);
        painter.setFont(changeFont);
        QString qsUpDownStr = (tku::isLessEqual(dPrice, 0.0))
            ? QStringLiteral("--")
            : QString::number(dChange, 'f', impl->m_nPriceDecimals);
        if (tku::isGreaterThanZero(dChange)) qsUpDownStr = "+" + qsUpDownStr;
        QString qsRateStr = (tku::isLessEqual(dPrice, 0.0))
            ? QStringLiteral("--")
            : QString::number(dRate, 'f', 2) + "%";
        if (tku::isGreaterThanZero(dRate)) qsRateStr = "+" + qsRateStr;
        painter.setPen(priceColor);
        painter.drawText(8 + priceWidth + 12, priceBaseline, qsUpDownStr);
        QFontMetrics changeFm(changeFont);
        r_int32 changeWidth = changeFm.horizontalAdvance(qsUpDownStr);
        painter.drawText(8 + priceWidth + 12 + changeWidth + 12, priceBaseline, qsRateStr);

        // Bottom border: 1px CLR_Quote_Border
        painter.setPen(QPen(TK_CLR(tkb::CLR_Quote_Border), 1));
        painter.drawLine(0, height() - 1, width(), height() - 1);
    }

    bool CContractBasicWidget::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        return Super::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    bool CContractBasicWidget::handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam)
    {
        return true;
    }


    /************************************************************************/
    /* class CPriceTierWidgetPrivate                                        */
    /************************************************************************/
    class CPriceTierWidgetPrivate
    {
    public:
        CPriceTierWidgetPrivate(CPriceTierWidget* _this)
            : impl(_this)
            , m_dLatestPrice(0.0)
            , m_dUpDown(0.0)
            , m_dUpDownRate(0.0)
            , m_dPrevClosePrice(0.0)
            , m_dOpenPrice(0.0)
            , m_dHighestPrice(0.0)
            , m_dLowestPrice(0.0)
            , m_dVolume(0.0)
            , m_dAmount(0.0)
            , m_dTurnoverRate(0.0)
            , m_dVolumeRatio(0.0)
            , m_dLimitUpPrice(0.0)
            , m_dLimitDownPrice(0.0)
            , m_nPriceDecimals(2)
        {
            std::memset(m_dBidPrice, 0, sizeof(m_dBidPrice));
            std::memset(m_dBidVolume, 0, sizeof(m_dBidVolume));
            std::memset(m_dAskPrice, 0, sizeof(m_dAskPrice));
            std::memset(m_dAskVolume, 0, sizeof(m_dAskVolume));
        }

        CPriceTierWidget*                           impl;
        double                                      m_dLatestPrice;
        double                                      m_dUpDown;
        double                                      m_dUpDownRate;
        double                                      m_dPrevClosePrice;
        double                                      m_dOpenPrice;
        double                                      m_dHighestPrice;
        double                                      m_dLowestPrice;
        double                                      m_dVolume;
        double                                      m_dAmount;
        double                                      m_dTurnoverRate;
        double                                      m_dVolumeRatio;
        double                                      m_dLimitUpPrice;
        double                                      m_dLimitDownPrice;
        r_int32                                         m_nPriceDecimals;   // 价格小数位 (ETF=3, 股票=2)
        double                                      m_dBidPrice[5];   // 五档买价
        double                                      m_dBidVolume[5];  // 五档买量
        double                                      m_dAskPrice[5];   // 五档卖价
        double                                      m_dAskVolume[5];  // 五档卖量
    };

    /************************************************************************/
    /* class CPriceTierWidget                                               */
    /************************************************************************/
    CPriceTierWidget::CPriceTierWidget(QWidget* parent /*= nullptr*/)
        : Super("instant_price_tier_widget")
        , m_bDirty(false)
    {
        impl = boost::make_shared<CPriceTierWidgetPrivate>(this);
    }

    CPriceTierWidget::~CPriceTierWidget()
    {
    }

    void CPriceTierWidget::setInstrument(const tks::CStockInstrumentDetailPtr& ptrIns)
    {
        if (!ptrIns)
        {
            return;
        }
        impl->m_dPrevClosePrice = ptrIns->m_dPrevClosePrice;
        impl->m_dLimitUpPrice = ptrIns->m_dLimitUpPrice;
        impl->m_dLimitDownPrice = ptrIns->m_dLimitDownPrice;

        // 按品种类型确定价格精度 (ETF/基金=3位, 股票=2位)
        impl->m_nPriceDecimals = tkq::isETF(ptrIns->m_stock.m_uSecurityID) ? 3 : 2;

        r_uint64 uKey = tkq::stockHash(ptrIns->m_stock.m_strExchangeID, ptrIns->m_stock.m_strInstrumentID);
        tks::CStockInstrumentPricePtr ptrPrice = tkd::CQuotePriceCenter::instance()->getPrice(uKey);
        if (ptrPrice)
        {
            impl->m_dLatestPrice = ptrPrice->m_dLastPrice;
            impl->m_dUpDown = ptrPrice->m_dUpDown;
            impl->m_dUpDownRate = ptrPrice->m_dUpDownRate;
            impl->m_dHighestPrice = ptrPrice->m_dHighestPrice;
            impl->m_dLowestPrice = ptrPrice->m_dLowestPrice;
            impl->m_dOpenPrice = ptrPrice->m_dOpenPrice;
            impl->m_dVolume = ptrPrice->m_dVolume;
            impl->m_dAmount = ptrPrice->m_dAmount;
            // 换手率/量比暂无实时数据源
            impl->m_dTurnoverRate = 0.0;
            impl->m_dVolumeRatio = 0.0;
            // 五档买卖盘 (全部从实时数据取)
            impl->m_dBidPrice[0] = ptrPrice->m_dBidPrice1;
            impl->m_dBidPrice[1] = ptrPrice->m_dBidPrice2;
            impl->m_dBidPrice[2] = ptrPrice->m_dBidPrice3;
            impl->m_dBidPrice[3] = ptrPrice->m_dBidPrice4;
            impl->m_dBidPrice[4] = ptrPrice->m_dBidPrice5;
            impl->m_dBidVolume[0] = ptrPrice->m_dBidVolume1;
            impl->m_dBidVolume[1] = ptrPrice->m_dBidVolume2;
            impl->m_dBidVolume[2] = ptrPrice->m_dBidVolume3;
            impl->m_dBidVolume[3] = ptrPrice->m_dBidVolume4;
            impl->m_dBidVolume[4] = ptrPrice->m_dBidVolume5;
            impl->m_dAskPrice[0] = ptrPrice->m_dAskPrice1;
            impl->m_dAskPrice[1] = ptrPrice->m_dAskPrice2;
            impl->m_dAskPrice[2] = ptrPrice->m_dAskPrice3;
            impl->m_dAskPrice[3] = ptrPrice->m_dAskPrice4;
            impl->m_dAskPrice[4] = ptrPrice->m_dAskPrice5;
            impl->m_dAskVolume[0] = ptrPrice->m_dAskVolume1;
            impl->m_dAskVolume[1] = ptrPrice->m_dAskVolume2;
            impl->m_dAskVolume[2] = ptrPrice->m_dAskVolume3;
            impl->m_dAskVolume[3] = ptrPrice->m_dAskVolume4;
            impl->m_dAskVolume[4] = ptrPrice->m_dAskVolume5;
        }
        else
        {
            impl->m_dLatestPrice = impl->m_dPrevClosePrice;
            impl->m_dUpDown = 0.0;
            impl->m_dUpDownRate = 0.0;
            impl->m_dOpenPrice = impl->m_dPrevClosePrice;
            impl->m_dHighestPrice = impl->m_dPrevClosePrice;
            impl->m_dLowestPrice = impl->m_dPrevClosePrice;
            impl->m_dVolume = 0.0;
            impl->m_dAmount = 0.0;
            impl->m_dTurnoverRate = 0.0;
            impl->m_dVolumeRatio = 0.0;
            std::memset(impl->m_dBidPrice, 0, sizeof(impl->m_dBidPrice));
            std::memset(impl->m_dBidVolume, 0, sizeof(impl->m_dBidVolume));
            std::memset(impl->m_dAskPrice, 0, sizeof(impl->m_dAskPrice));
            std::memset(impl->m_dAskVolume, 0, sizeof(impl->m_dAskVolume));
        }
    }

    void CPriceTierWidget::refreshPrice(const tks::CStockInstrumentPricePtr& ptrPrice)
    {
        if (!ptrPrice)
            return;
        impl->m_dLatestPrice = ptrPrice->m_dLastPrice;
        impl->m_dUpDown = ptrPrice->m_dUpDown;
        impl->m_dUpDownRate = ptrPrice->m_dUpDownRate;
        impl->m_dHighestPrice = ptrPrice->m_dHighestPrice;
        impl->m_dLowestPrice = ptrPrice->m_dLowestPrice;
        impl->m_dOpenPrice = ptrPrice->m_dOpenPrice;
        impl->m_dVolume = ptrPrice->m_dVolume;
        impl->m_dAmount = ptrPrice->m_dAmount;
        impl->m_dBidPrice[0] = ptrPrice->m_dBidPrice1;
        impl->m_dBidPrice[1] = ptrPrice->m_dBidPrice2;
        impl->m_dBidPrice[2] = ptrPrice->m_dBidPrice3;
        impl->m_dBidPrice[3] = ptrPrice->m_dBidPrice4;
        impl->m_dBidPrice[4] = ptrPrice->m_dBidPrice5;
        impl->m_dBidVolume[0] = ptrPrice->m_dBidVolume1;
        impl->m_dBidVolume[1] = ptrPrice->m_dBidVolume2;
        impl->m_dBidVolume[2] = ptrPrice->m_dBidVolume3;
        impl->m_dBidVolume[3] = ptrPrice->m_dBidVolume4;
        impl->m_dBidVolume[4] = ptrPrice->m_dBidVolume5;
        impl->m_dAskPrice[0] = ptrPrice->m_dAskPrice1;
        impl->m_dAskPrice[1] = ptrPrice->m_dAskPrice2;
        impl->m_dAskPrice[2] = ptrPrice->m_dAskPrice3;
        impl->m_dAskPrice[3] = ptrPrice->m_dAskPrice4;
        impl->m_dAskPrice[4] = ptrPrice->m_dAskPrice5;
        impl->m_dAskVolume[0] = ptrPrice->m_dAskVolume1;
        impl->m_dAskVolume[1] = ptrPrice->m_dAskVolume2;
        impl->m_dAskVolume[2] = ptrPrice->m_dAskVolume3;
        impl->m_dAskVolume[3] = ptrPrice->m_dAskVolume4;
        impl->m_dAskVolume[4] = ptrPrice->m_dAskVolume5;
        m_bDirty = true;
    }

    bool CPriceTierWidget::isDirty() const
    {
        return m_bDirty;
    }

    void CPriceTierWidget::clearDirty()
    {
        m_bDirty = false;
    }

    void CPriceTierWidget::paintEvent(QPaintEvent* event)
    {
        Super::paintEvent(event);
        Q_UNUSED(event);

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        // Background: CLR_Quote_Canvas (#0B0F17)
        painter.fillRect(rect(), TK_CLR(tkb::CLR_Quote_Canvas));

        // --- Constants (自适应列宽) ---
        r_int32 w = width();
        const r_int32 rowHeight    = 22;
        const r_int32 headerHeight = 20;
        const r_int32 sepHeight    = 6;
        const r_int32 margin       = 10;
        // 列宽按 widget 宽度自适应, 最小 280px
        r_int32 nAvailW = qMax(280, w) - margin * 2;  // 可用宽度
        const r_int32 labelW       = qMax(40, nAvailW * 12 / 100);   // 档位列 ~12%
        const r_int32 priceColW    = qMax(70, nAvailW * 25 / 100);   // 价格列 ~25%
        const r_int32 volColW      = qMax(60, nAvailW * 20 / 100);   // 数量列 ~20%
        const r_int32 xLabel       = margin;
        const r_int32 xPriceRight  = margin + labelW + priceColW;
        const r_int32 xVolumeRight = xPriceRight + volColW;
        const r_int32 ratioRightPad = margin;
        const r_int32 ratioMaxW    = qMax(0, w - xVolumeRight - ratioRightPad - margin);  // 占比列剩余空间
        const r_int32 ratioH       = 14;

        r_int32 nY = 0;

        // Fonts — 统一用 FontCenter
        QFont labelFont = TK_FNT(tkb::FNT_QuoteTier);
        QFont headerFont = TK_FNT(tkb::FNT_QuoteTier);
        QFont priceFont = TK_FNT(tkb::FNT_Normal);
        QFont valueFont = TK_FNT(tkb::FNT_Normal);
        valueFont.setBold(true);

        double latestPrice = impl->m_dLatestPrice;
        double prevClose   = impl->m_dPrevClosePrice > 0 ? impl->m_dPrevClosePrice : latestPrice;

        // Helper: price color by direction vs prevClose
        std::function<QColor(double, double)> priceColorByDir = [](double price, double pc) -> QColor {
            if (tku::isGreater(price, pc))
                return TK_CLR(tkb::CLR_Price_Up);
            else if (tku::isLess(price, pc))
                return TK_CLR(tkb::CLR_Price_Down);
            else
                return TK_CLR(tkb::CLR_Price_Flat);
        };

        // --- 5档买卖盘: 全部从实时数据取 ---
        double tickSize = 0.01;
        if (latestPrice >= 100.0)
            tickSize = 0.1;
        else if (latestPrice >= 10.0)
            tickSize = 0.05;

        double askPrice[5];
        r_int32    askVolume[5];
        double bidPrice[5];
        r_int32    bidVolume[5];

        for (r_int32 i = 0; i < 5; ++i)
        {
            bidPrice[i]  = impl->m_dBidPrice[i];
            bidVolume[i] = (r_int32)impl->m_dBidVolume[i];
            askPrice[i]  = impl->m_dAskPrice[i];
            askVolume[i] = (r_int32)impl->m_dAskVolume[i];
        }

        // Max volume for ratio bars
        r_int32 maxVol = 1;
        for (r_int32 i = 0; i < 5; ++i)
        {
            if (askVolume[i] > maxVol) maxVol = askVolume[i];
            if (bidVolume[i] > maxVol) maxVol = bidVolume[i];
        }

        // Ratio bar colors: 买盘=红色, 卖盘=绿色 (中国市场惯例)
        QColor bidBarColor = TK_CLR(tkb::CLR_Price_Up);    // 买盘柱 = 涨色（红）
        bidBarColor.setAlpha(160);
        QColor askBarColor = TK_CLR(tkb::CLR_Price_Down);  // 卖盘柱 = 跌色（绿）
        askBarColor.setAlpha(160);

        // Helper: draw ratio bar (限制在占比列区域内)
        std::function<void(r_int32, r_int32, const QColor&)> drawRatioBar = [&](r_int32 y, r_int32 vol, const QColor& barColor) {
            if (ratioMaxW <= 0) return;
            double ratio = (double)vol / maxVol;
            if (ratio > 1.0) ratio = 1.0;
            r_int32 barW = (r_int32)(ratioMaxW * ratio);
            r_int32 barX = w - ratioRightPad - barW;
            r_int32 barY = y + (rowHeight - ratioH) / 2;
            // 设置 clip 区域防止越界
            painter.save();
            painter.setClipRect(QRect(xVolumeRight, y, ratioMaxW + margin, rowHeight));
            painter.setBrush(barColor);
            painter.setPen(Qt::NoPen);
            painter.drawRect(QRect(barX, barY, barW, ratioH));
            painter.restore();
        };

        // Helper: draw one order-book row
        std::function<void(r_int32, const QString&, double, r_int32, const QColor&, const QColor&)> drawOrderRow = [&](r_int32 y, const QString& label, double price, r_int32 vol,
                                 const QColor& priceClr, const QColor& barColor) {
            // Label (center-aligned in label column)
            painter.setFont(labelFont);
            painter.setPen(TK_CLR(tkb::CLR_Quote_TabInactive));
            painter.drawText(QRect(xLabel, y, labelW, rowHeight), Qt::AlignCenter | Qt::AlignVCenter, label);

            // Price (right-aligned in price column) — 用品种精度
            painter.setFont(priceFont);
            painter.setPen(priceClr);
            QString qsPriceText = tku::isLessEqual(price, 0.0)
                ? QStringLiteral("--")
                : QString::number(price, 'f', impl->m_nPriceDecimals);
            painter.drawText(QRect(xLabel + labelW, y, priceColW, rowHeight),
                             Qt::AlignRight | Qt::AlignVCenter, qsPriceText);

            // Volume (right-aligned in volume column)
            painter.setPen(TK_CLR(tkb::CLR_Price_Flat));
            painter.drawText(QRect(xPriceRight, y, volColW, rowHeight),
                             Qt::AlignRight | Qt::AlignVCenter,
                             vol > 0 ? QString::number(vol) : QStringLiteral("--"));

            // Ratio bar
            drawRatioBar(y, vol, barColor);
        };

        // ==================== Section 1: Order book ====================

        // ── 买卖总量对比 (两行: 第一行买卖+柱状图, 第二行百分比+量) ──
        r_int32 nTotalBid = 0, nTotalAsk = 0;
        for (r_int32 i = 0; i < 5; ++i) { nTotalBid += bidVolume[i]; nTotalAsk += askVolume[i]; }
        r_int32 nTotalVol = nTotalBid + nTotalAsk;
        {
            nY += 4; // 顶部留白
            const r_int32 barH  = 14;
            const r_int32 row2H = 16;  // 第二行高度
            r_int32 barW = w - margin * 2;
            r_int32 barX = margin;

            QFont labelSml = labelFont;
            labelSml.setBold(true);
            labelSml.setPointSize(qMax(11, labelSml.pointSize() + 2));
            QFontMetrics lfm(labelSml);
            QString qsBuyLbl  = QStringLiteral("买");
            QString qsSellLbl = QStringLiteral("卖");
            r_int32 nLblW = lfm.horizontalAdvance(qsBuyLbl) + 2;
            r_int32 nGap  = 4;
            r_int32 nBarGap = 13;  // 文字与柱状图之间的间距

            // 先计算百分比文字实际宽度, 标签和百分比共用此宽度
            QFont pctFontTmp = valueFont;
            QFontMetrics pfm(pctFontTmp);
            r_int32 nMaxPctW = pfm.horizontalAdvance(QStringLiteral("100.0%")) + 4;
            // 实际百分比文字 (下方 Row2 也要用, 提前算)
            QString qsBidPct, qsAskPct;
            r_int32 nBidPctW = nMaxPctW, nAskPctW = nMaxPctW;
            if (nTotalVol > 0)
            {
                double dBidRatioTmp = (double)nTotalBid / nTotalVol;
                qsBidPct = QString::number(dBidRatioTmp * 100, 'f', 1) + "%";
                qsAskPct = QString::number((1.0 - dBidRatioTmp) * 100, 'f', 1) + "%";
                nBidPctW = pfm.horizontalAdvance(qsBidPct) + 2;
                nAskPctW = pfm.horizontalAdvance(qsAskPct) + 2;
            }
            // 侧区宽度 = 实际百分比宽度 (标签和百分比在同一 rect, 右/左对齐)
            r_int32 nLeftSideW  = nBidPctW;
            r_int32 nRightSideW = nAskPctW;
            r_int32 nSideW = qMax(nLeftSideW, nRightSideW);

            // ── Row 1: 买 [bar] 卖 ──
            r_int32 barY       = nY;
            r_int32 nBarLeft   = barX + nSideW + nBarGap;
            r_int32 nBarRight  = barX + barW - nSideW - nBarGap;
            r_int32 nBarW      = nBarRight - nBarLeft;

            painter.setPen(Qt::NoPen);

            double dBidRatio = 0.0;
            r_int32 nBidW = 0;
            r_int32 nDivX = nBarLeft;

            if (nTotalVol > 0)
            {
                dBidRatio = (double)nTotalBid / nTotalVol;
                nBidW = (r_int32)(nBarW * dBidRatio);
                nDivX = nBarLeft + nBidW;

                // 背景 (圆角凹槽)
                painter.setBrush(QColor(0x16, 0x1C, 0x2E));
                painter.drawRoundedRect(QRectF(nBarLeft, barY, nBarW, barH), 2, 2);

                // 买盘 (红色渐变, 左侧)
                QLinearGradient bidGrad(nBarLeft, barY, nBarLeft + nBidW, barY + barH);
                bidGrad.setColorAt(0.0, QColor(239, 68, 68));
                bidGrad.setColorAt(0.5, QColor(220, 38, 38));
                bidGrad.setColorAt(1.0, QColor(185, 28, 28));
                painter.setBrush(bidGrad);
                if (nBidW > 2)
                    painter.drawRoundedRect(QRectF(nBarLeft, barY, nBidW, barH), 2, 2);

                // 卖盘 (绿色渐变, 右侧)
                QLinearGradient askGrad(nBarLeft + nBidW, barY, nBarRight, barY + barH);
                askGrad.setColorAt(0.0, QColor(30, 120, 80));
                askGrad.setColorAt(0.5, QColor(34, 160, 108));
                askGrad.setColorAt(1.0, QColor(52, 211, 153));
                painter.setBrush(askGrad);
                if (nBarW - nBidW > 2)
                    painter.drawRoundedRect(QRectF(nBarLeft + nBidW, barY, nBarW - nBidW, barH), 2, 2);

                // 中间分界线
                painter.setPen(QPen(QColor(255, 255, 255, 160), 1));
                painter.drawLine(nDivX, barY - 1, nDivX, barY + barH + 1);
            }
            else
            {
                painter.setBrush(QColor(0x16, 0x1C, 0x2E));
                painter.drawRoundedRect(QRectF(nBarLeft, barY, nBarW, barH), 2, 2);
            }

            // Row 1 标签 + Row 2 百分比: 同一 rect, 买右对齐/pct左对齐, 卖左对齐/pct右对齐
            r_int32 nLeftRectX  = barX;                          // 左侧 rect 起点
            r_int32 nRightRectX = nBarRight + nBarGap;           // 右侧 rect 起点

            // Row 1: 买(右对齐) / 卖(左对齐) — 与百分比共用 rect
            painter.setFont(labelSml);
            painter.setPen(TK_CLR(tkb::CLR_Price_Up));
            painter.drawText(QRect(nLeftRectX, barY, nLeftSideW, barH),
                             Qt::AlignRight | Qt::AlignVCenter, qsBuyLbl);
            painter.setPen(TK_CLR(tkb::CLR_Price_Down));
            painter.drawText(QRect(nRightRectX, barY, nRightSideW, barH),
                             Qt::AlignLeft | Qt::AlignVCenter, qsSellLbl);

            // ── Row 2: 百分比(同一 rect) + 量(对齐柱状图左右) ──
            r_int32 row2Y = nY + barH + 2;
            QFont pctFont = valueFont;
            pctFont.setBold(false);

            if (nTotalVol > 0)
            {
                QString qsBidVol = QString::number(nTotalBid);
                QString qsAskVol = QString::number(nTotalAsk);

                painter.setFont(pctFont);

                // 百分比与标签同一 rect: 买右对齐 / 卖左对齐 (与标签同侧对齐)
                painter.setPen(TK_CLR(tkb::CLR_Price_Up));
                painter.drawText(QRect(nLeftRectX, row2Y, nLeftSideW, row2H),
                                 Qt::AlignRight | Qt::AlignVCenter, qsBidPct);
                painter.setPen(TK_CLR(tkb::CLR_Price_Down));
                painter.drawText(QRect(nRightRectX, row2Y, nRightSideW, row2H),
                                 Qt::AlignLeft | Qt::AlignVCenter, qsAskPct);

                // 量: 左对齐(买)在柱左边缘, 右对齐(卖)在柱右边缘
                // 当柱宽不足时允许标签向下超出底部边界, 仅限制左右不超出柱状图总宽度范围
                painter.setPen(QColor(255, 255, 255, 220));
                // 买量: 左对齐柱左边缘, 允许使用整个柱状图宽度, 向下超出时不裁剪
                painter.drawText(QRect(nBarLeft, row2Y, nBarW, row2H * 2),
                                 Qt::AlignLeft | Qt::AlignTop, qsBidVol);
                // 卖量: 右对齐柱右边缘, 允许使用整个柱状图宽度, 向下超出时不裁剪
                painter.drawText(QRect(nBarLeft, row2Y, nBarW, row2H * 2),
                                 Qt::AlignRight | Qt::AlignTop, qsAskVol);
            }

            nY += barH + row2H + 2 + 6;
        }

        // Ask5 -> Ask1 (top to bottom)
        for (r_int32 i = 0; i < 5; ++i)
        {
            r_int32 idx = 4 - i;
            QString label = QString::fromUtf8("卖%1").arg(5 - i);
            QColor clr = priceColorByDir(askPrice[idx], prevClose);
            drawOrderRow(nY, label, askPrice[idx], askVolume[idx], clr, askBarColor);
            nY += rowHeight;
        }

        // Separator (6px, CLR_Quote_Strip)
        painter.fillRect(QRect(0, nY, w, sepHeight), TK_CLR(tkb::CLR_Quote_Strip));
        nY += sepHeight;

        // Latest price row (22px, CLR_Quote_Strip bg)
        {
            QColor latestClr = priceColorByDir(latestPrice, prevClose);
            painter.fillRect(QRect(0, nY, w, rowHeight), TK_CLR(tkb::CLR_Quote_Strip));

            painter.setFont(labelFont);
            painter.setPen(TK_CLR(tkb::CLR_Quote_TabInactive));
            painter.drawText(QRect(xLabel, nY, labelW, rowHeight), Qt::AlignCenter | Qt::AlignVCenter, QStringLiteral("最新"));

            painter.setFont(priceFont);
            painter.setPen(latestClr);
            painter.drawText(QRect(xLabel + labelW, nY, priceColW, rowHeight),
                             Qt::AlignRight | Qt::AlignVCenter,
                             tku::isLessEqual(latestPrice, 0.0) ? QStringLiteral("--") : QString::number(latestPrice, 'f', impl->m_nPriceDecimals));

            nY += rowHeight;
        }

        // Separator (6px, CLR_Quote_Strip)
        painter.fillRect(QRect(0, nY, w, sepHeight), TK_CLR(tkb::CLR_Quote_Strip));
        nY += sepHeight;

        // Bid1 -> Bid5 (top to bottom)
        for (r_int32 i = 0; i < 5; ++i)
        {
            QString label = QString::fromUtf8("买%1").arg(i + 1);
            QColor clr = priceColorByDir(bidPrice[i], prevClose);
            drawOrderRow(nY, label, bidPrice[i], bidVolume[i], clr, bidBarColor);
            nY += rowHeight;
        }

        // ==================== Section 2: Stats grid ====================

        // Top border line
        painter.setPen(QPen(TK_CLR(tkb::CLR_Quote_Border), 1));
        painter.drawLine(0, nY, w, nY);
        nY += 1;

        const r_int32 statsRowHeight = 22;
        r_int32 halfW          = w / 2;
        r_int32 xLeftLabel     = margin;
        r_int32 xLeftValRight  = halfW - margin;
        r_int32 xRightLabel    = halfW + margin;
        r_int32 xRightValRight = w - margin;

        // Helper: draw a two-item stats row
        std::function<void(r_int32, const QString&, const QString&, const QColor&, const QString&, const QString&, const QColor&)> drawStatsRow2 = [&](r_int32 y,
                                 const QString& lbl1, const QString& val1, const QColor& clr1,
                                 const QString& lbl2, const QString& val2, const QColor& clr2) {
            // Left group
            painter.setFont(labelFont);
            painter.setPen(TK_CLR(tkb::CLR_Quote_TabInactive));
            painter.drawText(QRect(xLeftLabel, y, 50, statsRowHeight), Qt::AlignLeft | Qt::AlignVCenter, lbl1);

            painter.setFont(valueFont);
            painter.setPen(clr1);
            painter.drawText(QRect(xLeftLabel + 50, y, xLeftValRight - (xLeftLabel + 50), statsRowHeight),
                             Qt::AlignRight | Qt::AlignVCenter, val1);

            // Right group
            painter.setFont(labelFont);
            painter.setPen(TK_CLR(tkb::CLR_Quote_TabInactive));
            painter.drawText(QRect(xRightLabel, y, 50, statsRowHeight), Qt::AlignLeft | Qt::AlignVCenter, lbl2);

            painter.setFont(valueFont);
            painter.setPen(clr2);
            painter.drawText(QRect(xRightLabel + 50, y, xRightValRight - (xRightLabel + 50), statsRowHeight),
                             Qt::AlignRight | Qt::AlignVCenter, val2);
        };

        // Helper: draw a full-row stats item
        std::function<void(r_int32, const QString&, const QString&, const QColor&)> drawStatsRow1 = [&](r_int32 y, const QString& lbl, const QString& val, const QColor& clr) {
            painter.setFont(labelFont);
            painter.setPen(TK_CLR(tkb::CLR_Quote_TabInactive));
            painter.drawText(QRect(xLeftLabel, y, 50, statsRowHeight), Qt::AlignLeft | Qt::AlignVCenter, lbl);

            painter.setFont(valueFont);
            painter.setPen(clr);
            painter.drawText(QRect(xLeftLabel + 50, y, xRightValRight - (xLeftLabel + 50), statsRowHeight),
                             Qt::AlignRight | Qt::AlignVCenter, val);
        };

        // 1. 今开 (full row)
        drawStatsRow1(nY, QStringLiteral("今开"),
                      QString::number(impl->m_dOpenPrice, 'f', impl->m_nPriceDecimals),
                      priceColorByDir(impl->m_dOpenPrice, prevClose));
        nY += statsRowHeight;

        // 2. 最高 | 最低
        drawStatsRow2(nY,
            QStringLiteral("最高"), QString::number(impl->m_dHighestPrice, 'f', impl->m_nPriceDecimals), priceColorByDir(impl->m_dHighestPrice, prevClose),
            QStringLiteral("最低"), QString::number(impl->m_dLowestPrice, 'f', impl->m_nPriceDecimals),  priceColorByDir(impl->m_dLowestPrice, prevClose));
        nY += statsRowHeight;

        // 3. 成交量 (full row)
        drawStatsRow1(nY, QStringLiteral("成交量"),
                      QString::number(impl->m_dVolume / 10000.0, 'f', 2) + QStringLiteral("万"),
                      TK_CLR(tkb::CLR_Price_Flat));
        nY += statsRowHeight;

        // 4. 成交额 (full row)
        drawStatsRow1(nY, QStringLiteral("成交额"),
                      QString::number(impl->m_dAmount / 100000000.0, 'f', 2) + QStringLiteral("亿"),
                      TK_CLR(tkb::CLR_Price_Flat));
        nY += statsRowHeight;

        // 5. 昨收 | 涨停
        drawStatsRow2(nY,
            QStringLiteral("昨收"), QString::number(prevClose, 'f', impl->m_nPriceDecimals),                TK_CLR(tkb::CLR_Price_Flat),
            QStringLiteral("涨停"), QString::number(impl->m_dLimitUpPrice, 'f', impl->m_nPriceDecimals),    TK_CLR(tkb::CLR_Price_Up));
        nY += statsRowHeight;

        // 6. 跌停 | 换手率
        drawStatsRow2(nY,
            QStringLiteral("跌停"),   QString::number(impl->m_dLimitDownPrice, 'f', impl->m_nPriceDecimals),             TK_CLR(tkb::CLR_Price_Down),
            QStringLiteral("换手率"), QString::number(impl->m_dTurnoverRate, 'f', 2) + "%",         TK_CLR(tkb::CLR_Price_Flat));
        nY += statsRowHeight;

        // 7. 量比 | 振幅
        double amplitude = 0.0;
        if (prevClose > 0)
            amplitude = (impl->m_dHighestPrice - impl->m_dLowestPrice) / prevClose * 100.0;
        drawStatsRow2(nY,
            QStringLiteral("量比"), QString::number(impl->m_dVolumeRatio, 'f', 2),     TK_CLR(tkb::CLR_Price_Flat),
            QStringLiteral("振幅"), QString::number(amplitude, 'f', 2) + "%",           TK_CLR(tkb::CLR_Price_Flat));
        nY += statsRowHeight;

        // 8. 市盈率 | 市净率 (暂无实时数据源)
        drawStatsRow2(nY,
            QStringLiteral("市盈率"), QStringLiteral("--"),     TK_CLR(tkb::CLR_Price_Flat),
            QStringLiteral("市净率"), QStringLiteral("--"),     TK_CLR(tkb::CLR_Price_Flat));
        nY += statsRowHeight;

        // 9. 委比 | 委差 (暂无实时数据源)
        drawStatsRow2(nY,
            QStringLiteral("委比"),   QStringLiteral("--"),     TK_CLR(tkb::CLR_Price_Flat),
            QStringLiteral("委差"),   QStringLiteral("--"),     TK_CLR(tkb::CLR_Price_Flat));
        nY += statsRowHeight;

        // 10. 内盘 | 外盘 (暂无实时数据源)
        drawStatsRow2(nY,
            QStringLiteral("外盘"),   QStringLiteral("--"),     TK_CLR(tkb::CLR_Price_Flat),
            QStringLiteral("内盘"),   QStringLiteral("--"),     TK_CLR(tkb::CLR_Price_Flat));
        nY += statsRowHeight;
    }

    bool CPriceTierWidget::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        return Super::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    bool CPriceTierWidget::handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam)
    {
        return true;
    }

}
