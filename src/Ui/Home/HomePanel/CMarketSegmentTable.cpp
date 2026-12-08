#include "CMarketSegmentTable.h"
#include "CStockFilterPopup.h"

#include <UiResource/CThemeDef.h>
#include <UiResource/CThemeManager.h>
#include <UiResource/CQtAwesomeHelper.h>
#include <QtAwesome/QtAwesome.h>
#include <utils/Func/CMathex.h>

#include <QPainter>
#include <QString>
#include <QMouseEvent>

namespace tkc
{
    // 股票默认图标
    static const r_int32 s_stockIconChars[] = {
        fa::fa_globe,       // 全市场
        fa::fa_chart_line,  // 沪A
        fa::fa_chart_bar,   // 深A
        fa::fa_rocket,      // 创业板
        fa::fa_flask,       // 科创板
        fa::fa_layer_group, // ETF
        fa::fa_random,      // 可转债
        fa::fa_star,        // 自选
    };
    static const QColor s_stockIconColors[] = {
        QColor("#4A90D9"), QColor("#E74C3C"), QColor("#3498DB"),
        QColor("#9B59B6"), QColor("#1ABC9C"), QColor("#2ECC71"),
        QColor("#E67E22"), QColor("#F39C12"),
    };

    // 期货图标
    static const r_int32 s_futureIconChars[] = {
        fa::fa_globe,       // 全市场
        fa::fa_building,    // 中金所
        fa::fa_industry,    // 上期所
        fa::fa_warehouse,   // 大商所
        fa::fa_store,       // 郑商所
        fa::fa_oil_can,     // 能源中心
        fa::fa_city,        // 广期所
        fa::fa_star,        // 自选
    };
    static const QColor s_futureIconColors[] = {
        QColor("#4A90D9"), QColor("#E74C3C"), QColor("#3498DB"),
        QColor("#9B59B6"), QColor("#1ABC9C"), QColor("#2ECC71"),
        QColor("#E67E22"), QColor("#F39C12"),
    };

    CMarketSegmentTable::CMarketSegmentTable(QWidget* parent)
        : tkb::CWidget("market_segment_table", parent)
    {
        setFixedHeight(310);
        setMouseTracking(true);
        cacheFonts();
        cacheIcons();
    }

    void CMarketSegmentTable::cacheIcons()
    {
        m_cachedIcons.clear();
        m_cachedIcons.resize(8);
        for (r_int32 i = 0; i < 8; ++i)
        {
            QVariantMap iconOpts;
            iconOpts["color"] = QVariant::fromValue(s_stockIconColors[i]);
            m_cachedIcons[i] = tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, s_stockIconChars[i], iconOpts);
        }
    }

    void CMarketSegmentTable::recacheIcons()
    {
        const r_int32* pChars = s_stockIconChars;
        const QColor* pColors = s_stockIconColors;

        if (m_eDomain == tkq::TKSD_FUTURE || m_eDomain == tkq::TKSD_OPTION)
        {
            pChars = s_futureIconChars;
            pColors = s_futureIconColors;
        }

        r_int32 nCount = 8;
        m_cachedIcons.clear();
        m_cachedIcons.resize(nCount);
        for (r_int32 i = 0; i < nCount; ++i)
        {
            QVariantMap iconOpts;
            iconOpts["color"] = QVariant::fromValue(pColors[i]);
            m_cachedIcons[i] = tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, pChars[i], iconOpts);
        }
        update();
    }

    void CMarketSegmentTable::cacheFonts()
    {
        m_fontBase   = TK_FNT(tkb::FNT_StatusBar);
        m_fontHeader = m_fontBase; m_fontHeader.setBold(true); m_fontHeader.setPointSize(11);
        m_fontName   = m_fontBase; m_fontName.setPointSize(11);
        m_fontValue  = m_fontBase; m_fontValue.setPointSize(11);
    }

    void CMarketSegmentTable::setSegmentStats(const std::vector<tkd::MarketStats>& stats)
    {
        m_segStats = stats;
        update();
    }

    void CMarketSegmentTable::setCustomNames(const QStringList& names)
    {
        m_customNames = names;
        update();
    }

    void CMarketSegmentTable::setSegmentDefs(const std::vector<tkd::SegmentDef>& segs)
    {
        m_segmentDefs = segs;
        update();
    }

    void CMarketSegmentTable::setDomain(tkq::ESecurityDomain eDomain)
    {
        m_eDomain = eDomain;
        recacheIcons();
    }

    void CMarketSegmentTable::paintEvent(QPaintEvent* e)
    {
        Q_UNUSED(e);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::TextAntialiasing);

        r_int32 nW = width();
        r_int32 nH = height();

        QColor clrBase = TK_CLR(tkb::CLR_BasicBase);
        QColor clrBorder = TK_CLR(tkb::CLR_BasicBorder);
        QColor clrUp   = TK_CLR(tkb::CLR_Price_Up_Bright);
        QColor clrDown = TK_CLR(tkb::CLR_Price_Down_Bright);
        QColor clrFlat = TK_CLR(tkb::CLR_Price_Flat_Bright);
        QColor clrText = TK_CLR(tkb::CLR_TXT_Normal);
        QColor clrDim  = TK_CLR(tkb::CLR_TXT_DetailsNormal);

        bool bDark = clrBase.red() < 80;
        QColor clrLine = bDark ? QColor(255, 255, 255, 20) : QColor(0, 0, 0, 15);

        // 列宽按比例
        r_int32 nPad = 16;
        r_int32 nAvailW = nW - nPad * 2;

        struct ColDef { QString header; r_int32 ratio; };
        ColDef cols[] = {
            { QStringLiteral("板块"),   14 },
            { QStringLiteral("上涨"),   12 },
            { QStringLiteral("下跌"),   12 },
            { QStringLiteral("平盘"),   10 },
            { QStringLiteral("涨停"),   10 },
            { QStringLiteral("跌停"),   10 },
            { QStringLiteral("成交额"), 18 },
            { QStringLiteral("成交量"), 14 },
        };
        r_int32 nTotalRatio = 0;
        for (const ColDef& c : cols) nTotalRatio += c.ratio;

        r_int32 nHeaderH = 34;
        r_int32 nRowH = 34;

        r_int32 colWidths[8];
        for (r_int32 i = 0; i < 8; ++i)
            colWidths[i] = nAvailW * cols[i].ratio / nTotalRatio;

        // 表头文字 (粗体)
        p.setFont(m_fontHeader);
        p.setPen(clrDim);
        r_int32 x = nPad;
        for (r_int32 i = 0; i < 8; ++i)
        {
            r_int32 align = (i == 0) ? Qt::AlignLeft : Qt::AlignCenter;
            p.drawText(x, 0, colWidths[i], nHeaderH, Qt::AlignVCenter | align, cols[i].header);
            x += colWidths[i];
        }

        // 表头与数据之间的分隔线
        p.setPen(QPen(clrLine, 1));
        p.drawLine(nPad, nHeaderH, nW - nPad, nHeaderH);

        // 板块定义: 优先使用外部设置的, 否则回退到股票默认
        const std::vector<tkd::SegmentDef>& segs = m_segmentDefs.empty()
            ? tkd::CMarketStatsCollector::segments() : m_segmentDefs;
        r_int32 nRows = (r_int32)segs.size();

        for (r_int32 i = 0; i < nRows && i < (r_int32)m_segStats.size(); ++i)
        {
            r_int32 rowY = nHeaderH + i * nRowH;
            const tkd::MarketStats& stat = m_segStats[i];

            x = nPad;

            // 板块图标 (Font Awesome)
            r_int32 iconSize = 14;
            const QIcon& icon = m_cachedIcons[i % 8];
            icon.paint(&p, x, rowY + (nRowH - iconSize) / 2, iconSize, iconSize);

            // 板块名
            p.setFont(m_fontName);
            p.setPen(clrText);
            QString segName = (i < m_customNames.size())
                ? m_customNames[i]
                : QString::fromUtf8(segs[i].name);
            p.drawText(x + iconSize + 6, rowY, colWidths[0] - iconSize - 6, nRowH,
                       Qt::AlignVCenter | Qt::AlignLeft, segName);
            x += colWidths[0];

            // 上涨
            p.setFont(m_fontValue);
            p.setPen(clrUp);
            p.drawText(x, rowY, colWidths[1], nRowH, Qt::AlignVCenter | Qt::AlignCenter,
                       QString::number(stat.nUp));
            x += colWidths[1];

            // 下跌
            p.setPen(clrDown);
            p.drawText(x, rowY, colWidths[2], nRowH, Qt::AlignVCenter | Qt::AlignCenter,
                       QString::number(stat.nDown));
            x += colWidths[2];

            // 平盘
            p.setPen(clrFlat);
            p.drawText(x, rowY, colWidths[3], nRowH, Qt::AlignVCenter | Qt::AlignCenter,
                       QString::number(stat.nFlat));
            x += colWidths[3];

            // 涨停
            p.setPen(clrUp);
            p.drawText(x, rowY, colWidths[4], nRowH, Qt::AlignVCenter | Qt::AlignCenter,
                       QString::number(stat.nLimitUp));
            x += colWidths[4];

            // 跌停
            p.setPen(clrDown);
            p.drawText(x, rowY, colWidths[5], nRowH, Qt::AlignVCenter | Qt::AlignCenter,
                       QString::number(stat.nLimitDown));
            x += colWidths[5];

            // 成交额
            p.setPen(clrText);
            QString sAmount = stat.dTotalAmount > 0
                ? QStringLiteral("%1亿").arg(stat.dTotalAmount / 1e8, 0, 'f', 1)
                : QStringLiteral("--");
            p.drawText(x, rowY, colWidths[6], nRowH, Qt::AlignVCenter | Qt::AlignCenter, sAmount);
            x += colWidths[6];

            // 成交量
            QString sVolume = stat.dTotalVolume > 0
                ? QStringLiteral("%1万").arg(stat.dTotalVolume / 1e4, 0, 'f', 0)
                : QStringLiteral("--");
            p.drawText(x, rowY, colWidths[7], nRowH, Qt::AlignVCenter | Qt::AlignCenter, sVolume);

            // 行间分隔线 (细线)
            if (i < nRows - 1)
            {
                p.setPen(QPen(clrLine, 1));
                p.drawLine(nPad, rowY + nRowH, nW - nPad, rowY + nRowH);
            }
        }
    }

    void CMarketSegmentTable::mousePressEvent(QMouseEvent* e)
    {
        if (e->button() != Qt::LeftButton)
        {
            tkb::CWidget::mousePressEvent(e);
            return;
        }

        // 布局常量 (与 paintEvent 一致)
        r_int32 nPad     = 16;
        r_int32 nHeaderH = 34;
        r_int32 nRowH    = 34;

        r_int32 nX = e->pos().x();
        r_int32 nY = e->pos().y();

        // 表头区域不响应
        if (nY < nHeaderH)
        {
            tkb::CWidget::mousePressEvent(e);
            return;
        }

        // 确定行 (板块索引)
        r_int32 nRow = (nY - nHeaderH) / nRowH;
        const std::vector<tkd::SegmentDef>& segs = m_segmentDefs.empty()
            ? tkd::CMarketStatsCollector::segments() : m_segmentDefs;
        if (nRow < 0 || nRow >= (r_int32)segs.size())
        {
            tkb::CWidget::mousePressEvent(e);
            return;
        }

        // 确定列 (与 paintEvent 的列宽计算一致)
        struct ColDef { QString header; r_int32 ratio; };
        ColDef cols[] = {
            { QStringLiteral("板块"),   14 },
            { QStringLiteral("上涨"),   12 },
            { QStringLiteral("下跌"),   12 },
            { QStringLiteral("平盘"),   10 },
            { QStringLiteral("涨停"),   10 },
            { QStringLiteral("跌停"),   10 },
            { QStringLiteral("成交额"), 18 },
            { QStringLiteral("成交量"), 14 },
        };
        r_int32 nTotalRatio = 0;
        for (const ColDef& c : cols) nTotalRatio += c.ratio;

        r_int32 nAvailW = width() - nPad * 2;
        r_int32 colWidths[8];
        for (r_int32 i = 0; i < 8; ++i)
            colWidths[i] = nAvailW * cols[i].ratio / nTotalRatio;

        r_int32 nCol = -1;
        r_int32 x = nPad;
        for (r_int32 i = 0; i < 8; ++i)
        {
            if (nX >= x && nX < x + colWidths[i])
            {
                nCol = i;
                break;
            }
            x += colWidths[i];
        }

        // 列映射: 1=上涨(0), 2=下跌(1), 3=平盘(2), 4=涨停(3), 5=跌停(4)
        if (nCol < 1 || nCol > 5)
        {
            tkb::CWidget::mousePressEvent(e);
            return;
        }

        r_int32 nStatus = nCol - 1;

        StockFilterCriteria criteria;
        criteria.nSegmentIndex = nRow;
        criteria.nStatus = nStatus;
        criteria.nBucket = -1;
        criteria.eDomain = m_eDomain;

        QPoint globalPos = e->globalPos();
        CStockFilterPopup* pPopup = new CStockFilterPopup(criteria, globalPos, nullptr);
        pPopup->show();
    }

    void CMarketSegmentTable::mouseMoveEvent(QMouseEvent* e)
    {
        r_int32 nPad     = 16;
        r_int32 nHeaderH = 34;
        r_int32 nRowH    = 34;
        r_int32 nX = e->pos().x();
        r_int32 nY = e->pos().y();

        if (nY < nHeaderH)
        {
            setCursor(Qt::ArrowCursor);
            tkb::CWidget::mouseMoveEvent(e);
            return;
        }

        // 列宽计算 (与 paintEvent 一致)
        struct ColDef { QString header; r_int32 ratio; };
        ColDef cols[] = {
            { QStringLiteral("板块"),   14 },
            { QStringLiteral("上涨"),   12 },
            { QStringLiteral("下跌"),   12 },
            { QStringLiteral("平盘"),   10 },
            { QStringLiteral("涨停"),   10 },
            { QStringLiteral("跌停"),   10 },
            { QStringLiteral("成交额"), 18 },
            { QStringLiteral("成交量"), 14 },
        };
        r_int32 nTotalRatio = 0;
        for (const ColDef& c : cols) nTotalRatio += c.ratio;

        r_int32 nAvailW = width() - nPad * 2;
        r_int32 colWidths[8];
        for (r_int32 i = 0; i < 8; ++i)
            colWidths[i] = nAvailW * cols[i].ratio / nTotalRatio;

        r_int32 nCol = -1;
        r_int32 x = nPad;
        for (r_int32 i = 0; i < 8; ++i)
        {
            if (nX >= x && nX < x + colWidths[i])
            {
                nCol = i;
                break;
            }
            x += colWidths[i];
        }

        // 数据列 1-7 (上涨~成交量) 显示手指光标
        if (nCol >= 1 && nCol <= 7)
            setCursor(Qt::PointingHandCursor);
        else
            setCursor(Qt::ArrowCursor);

        tkb::CWidget::mouseMoveEvent(e);
    }
}
