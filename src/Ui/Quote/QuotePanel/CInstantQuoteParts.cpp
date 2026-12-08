#include "CInstantQuoteParts.h"
#include "IPriceTierStrategy.h"
#include <DataCenter/CInstrumentCenter.h>
#include <DataCenter/CQuotePriceCenter.h>
#include <quoter/QuoteFunc.h>
#include <quoter/QuoteMeta.h>
#include <quoter/SecurityCategory.h>
#include <UiResource/CThemeManager.h>
#include <utils/Func/CMathex.h>
#include <utils_ui/commonFunc.h>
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
            , m_bIsFuture(false)
            , m_dLatestPrice(0.0)
            , m_dUpDownRate(0.0)
            , m_dUpDown(0.0)
            , m_dPrevClosePrice(0.0)
            , m_dPreSettlementPrice(0.0)
            , m_dLimitUpPrice(0.0)
            , m_dLimitDownPrice(0.0)
        {
        }

        CContractBasicWidget*                               impl;
        bool                                                m_bIsFuture;
        QString                                             m_qsMarket;
        QString                                             m_qsCode;
        QString                                             m_qsName;
        double                                              m_dLatestPrice;
        double                                              m_dUpDownRate;
        double                                              m_dUpDown;
        double                                              m_dPrevClosePrice;
        double                                              m_dPreSettlementPrice;
        double                                              m_dLimitUpPrice;
        double                                              m_dLimitDownPrice;
        r_int32                                             m_nPriceDecimals;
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

    void CContractBasicWidget::setInstrument(const tks::CInstrumentDetailPtr& ptrIns)
    {
        if (!ptrIns)
        {
            return;
        }

        impl->m_bIsFuture = tkq::isFuture(ptrIns->m_stock.m_uSecurityID);
        impl->m_qsMarket = tkb::sToQs(ptrIns->m_stock.m_strExchangeID);
        impl->m_qsCode = tkb::sToQs(ptrIns->m_stock.m_strInstrumentID);
        impl->m_qsName = tkb::sToQs(ptrIns->m_stock.m_strInstrumentName);
        // 套利合约和期权只显示代码, 不显示名称
        r_uint64 uSecID = ptrIns->m_stock.m_uSecurityID;
        if (tkq::isFutureSpread(uSecID) || tkq::isFutureOption(uSecID) || tkq::isOption(uSecID))
            impl->m_qsName.clear();
        impl->m_dPrevClosePrice = ptrIns->m_dPrevClosePrice;
        impl->m_dPreSettlementPrice = ptrIns->m_dPrevSettlementPrice;
        impl->m_dLimitUpPrice = ptrIns->m_dLimitUpPrice;
        impl->m_dLimitDownPrice = ptrIns->m_dLimitDownPrice;
        impl->m_nPriceDecimals = tkq::isETF(ptrIns->m_stock.m_uSecurityID) ? 3 : 2;

        r_uint64 uKey = tkq::stockHash(ptrIns->m_stock.m_strExchangeID, ptrIns->m_stock.m_strInstrumentID);
        if (impl->m_bIsFuture)
        {
            tks::CFutureInstrumentPricePtr ptrFutPrice = tkd::CQuotePriceCenter::instance()->getFuturePrice(uKey);
            if (ptrFutPrice)
            {
                impl->m_dLatestPrice = ptrFutPrice->m_dLastPrice;
                impl->m_dUpDown = ptrFutPrice->m_dUpDown;
                impl->m_dUpDownRate = ptrFutPrice->m_dUpDownRate;
            }
            else
            {
                impl->m_dLatestPrice = impl->m_dPreSettlementPrice;
                impl->m_dUpDown = 0.0;
                impl->m_dUpDownRate = 0.0;
            }
        }
        else
        {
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

    void CContractBasicWidget::refreshFuturePrice(const tks::CFutureInstrumentPricePtr& ptrPrice)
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
        r_int32 codeGap = 16;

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
            , m_pStrategy(nullptr)
        {}

        ~CPriceTierWidgetPrivate()
        {
            delete m_pStrategy;
        }

        CPriceTierWidget*                           impl;
        IPriceTierStrategy*                         m_pStrategy;  // 品种策略 (股票/期货/...)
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

    void CPriceTierWidget::setInstrument(const tks::CInstrumentDetailPtr& ptrIns, const std::string& strMarket)
    {
        if (!ptrIns)
            return;

        // 销毁旧策略, 创建新策略 (品种切换时替换, widget 不重建)
        delete impl->m_pStrategy;
        impl->m_pStrategy = createPriceTierStrategy(strMarket);

        r_uint64 uKey = tkq::stockHash(ptrIns->m_stock.m_strExchangeID,
                                       ptrIns->m_stock.m_strInstrumentID);
        impl->m_pStrategy->setInstrument(uKey, ptrIns);
        m_bDirty = true;
    }

    void CPriceTierWidget::refresh()
    {
        if (impl->m_pStrategy)
        {
            impl->m_pStrategy->fetchPrice();
            m_bDirty = true;
        }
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

        double latestPrice = impl->m_pStrategy->latestPrice();
        double prevClose   = impl->m_pStrategy ? impl->m_pStrategy->prevBenchmark() : latestPrice;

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

        if (impl->m_pStrategy)
        {
            double bidP[5], bidV[5], askP[5], askV[5];
            impl->m_pStrategy->bidPrice(bidP);
            impl->m_pStrategy->bidVolume(bidV);
            impl->m_pStrategy->askPrice(askP);
            impl->m_pStrategy->askVolume(askV);
            for (r_int32 i = 0; i < 5; ++i)
            {
                bidPrice[i]  = bidP[i];
                bidVolume[i] = (r_int32)bidV[i];
                askPrice[i]  = askP[i];
                askVolume[i] = (r_int32)askV[i];
            }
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
                : QString::number(price, 'f', impl->m_pStrategy->priceDecimals());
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
                             tku::isLessEqual(latestPrice, 0.0) ? QStringLiteral("--") : QString::number(latestPrice, 'f', impl->m_pStrategy->priceDecimals()));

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
                      tkb::formatDouble(impl->m_pStrategy->openPrice(), static_cast<tku::EFormatFlag>(tku::FNF_SHOW_INVALID | tkb::precisionToFlag(impl->m_pStrategy->priceDecimals())), "--"),
                      priceColorByDir(impl->m_pStrategy->openPrice(), prevClose));
        nY += statsRowHeight;

        // 2. 最高 | 最低
        drawStatsRow2(nY,
            QStringLiteral("最高"), tkb::formatDouble(impl->m_pStrategy->highestPrice(), static_cast<tku::EFormatFlag>(tku::FNF_SHOW_INVALID | tkb::precisionToFlag(impl->m_pStrategy->priceDecimals())), "--"), priceColorByDir(impl->m_pStrategy->highestPrice(), prevClose),
            QStringLiteral("最低"), tkb::formatDouble(impl->m_pStrategy->lowestPrice(), static_cast<tku::EFormatFlag>(tku::FNF_SHOW_INVALID | tkb::precisionToFlag(impl->m_pStrategy->priceDecimals())), "--"),  priceColorByDir(impl->m_pStrategy->lowestPrice(), prevClose));
        nY += statsRowHeight;

        // 3. 成交量 (full row)
        drawStatsRow1(nY, QStringLiteral("成交量"),
                      tkb::formatDouble(impl->m_pStrategy->volume(), static_cast<tku::EFormatFlag>(tku::FNF_SHOW_INVALID | tku::FNF_AUTO_TRIM | tkb::precisionToFlag(2)), "--"),
                      TK_CLR(tkb::CLR_Price_Flat));
        nY += statsRowHeight;

        // 4. 成交额 (full row)
        drawStatsRow1(nY, QStringLiteral("成交额"),
                      tkb::formatDouble(impl->m_pStrategy->amount(), static_cast<tku::EFormatFlag>(tku::FNF_SHOW_INVALID | tku::FNF_AUTO_TRIM | tkb::precisionToFlag(2)), "--"),
                      TK_CLR(tkb::CLR_Price_Flat));
        nY += statsRowHeight;

        // 5~N. 品种特有统计行 (委托给策略)
        if (impl->m_pStrategy)
            nY = impl->m_pStrategy->paintStatsRows(&painter, nY, statsRowHeight, latestPrice, prevClose);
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
