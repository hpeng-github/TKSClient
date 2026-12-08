#include "CMarketDistTable.h"
#include "CStockFilterPopup.h"

#include <UiResource/CThemeDef.h>
#include <UiResource/CThemeManager.h>
#include <UiResource/CQtAwesomeHelper.h>
#include <QtAwesome/QtAwesome.h>

#include <QPainter>
#include <QString>
#include <QMouseEvent>
#include <algorithm>
#include <climits>

namespace tkc
{
    // 股票涨跌幅分布标签 (区间: 3%/5%/9%)
    const CMarketDistTable::LabelDef CMarketDistTable::s_stockLabelDefs[11] = {
        {"",    "LU", true},   // 涨停
        {"9%",  "LU", false},  // 9%~LU
        {"5%",  "9%", false},  // 5~9%
        {"3%",  "5%", false},  // 3~5%
        {"0%",  "3%", false},  // 0~3%
        {"",    "FT", true},   // 平盘
        {"-3%", "0%", false},  // -3~0%
        {"-5%", "-3%", false}, // -5~-3%
        {"-9%", "-5%", false}, // -9~-5%
        {"-9%", "LD", false},  // -9%~LD
        {"",    "LD", true},   // 跌停
    };

    // 期货涨跌幅分布标签 (区间: 2%/4%/6%)
    const CMarketDistTable::LabelDef CMarketDistTable::s_futureLabelDefs[11] = {
        {"",    "LU", true},   // 涨停
        {"6%",  "LU", false},  // 6%~LU
        {"4%",  "6%", false},  // 4~6%
        {"2%",  "4%", false},  // 2~4%
        {"0%",  "2%", false},  // 0~2%
        {"",    "FT", true},   // 平盘
        {"-2%", "0%", false},  // -2~0%
        {"-4%", "-2%", false}, // -4~-2%
        {"-6%", "-4%", false}, // -6~-4%
        {"-6%", "LD", false},  // -6%~LD
        {"",    "LD", true},   // 跌停
    };

    // 行索引常量: 0-4=涨, 5=平盘, 6-10=跌
    static const r_int32 UP_ROW_MAX_INDEX = 4;
    static const r_int32 FLAT_ROW_INDEX   = 5;

    // 股票图标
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

    CMarketDistTable::CMarketDistTable(QWidget* parent)
        : tkb::CWidget("market_dist_table", parent)
    {
        setFixedHeight(310);
        setMouseTracking(true);
        cacheFonts();
        cacheIcons();
    }

    void CMarketDistTable::cacheIcons()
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

    void CMarketDistTable::recacheIcons()
    {
        const r_int32* pChars = s_stockIconChars;
        const QColor* pColors = s_stockIconColors;

        if (m_eDomain == tkq::TKSD_FUTURE || m_eDomain == tkq::TKSD_OPTION)
        {
            pChars = s_futureIconChars;
            pColors = s_futureIconColors;
        }

        m_cachedIcons.clear();
        m_cachedIcons.resize(8);
        for (r_int32 i = 0; i < 8; ++i)
        {
            QVariantMap iconOpts;
            iconOpts["color"] = QVariant::fromValue(pColors[i]);
            m_cachedIcons[i] = tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, pChars[i], iconOpts);
        }
        update();
    }

    void CMarketDistTable::cacheFonts()
    {
        m_fontBase  = TK_FNT(tkb::FNT_StatusBar);
        m_fontTitle = m_fontBase; m_fontTitle.setBold(true); m_fontTitle.setPointSize(10);
        m_fontLabel = m_fontBase; m_fontLabel.setBold(true); m_fontLabel.setPointSize(10);
        m_fontNum   = m_fontBase; m_fontNum.setPointSize(9);
    }

    void CMarketDistTable::setSegmentStats(const std::vector<tkd::MarketStats>& stats)
    {
        m_segStats = stats;
        update();
    }

    void CMarketDistTable::setCustomNames(const QStringList& names)
    {
        m_customNames = names;
        update();
    }

    void CMarketDistTable::setSegmentDefs(const std::vector<tkd::SegmentDef>& segs)
    {
        m_segmentDefs = segs;
        update();
    }

    void CMarketDistTable::setDomain(tkq::ESecurityDomain eDomain)
    {
        m_eDomain = eDomain;
        recacheIcons();
    }

    void CMarketDistTable::paintEvent(QPaintEvent* e)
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
        QColor clrText = TK_CLR(tkb::CLR_TXT_Normal);
        QColor clrDim  = TK_CLR(tkb::CLR_TXT_DetailsNormal);

        bool bDark = clrBase.red() < 80;
        QColor clrLine = bDark ? QColor(255, 255, 255, 20) : QColor(0, 0, 0, 15);

        // 板块定义: 优先使用外部设置的, 否则回退到股票默认
        const std::vector<tkd::SegmentDef>& segs = m_segmentDefs.empty()
            ? tkd::CMarketStatsCollector::segments() : m_segmentDefs;
        r_int32 nSegs = (r_int32)segs.size();
        if (nSegs == 0) return;

        // 选择标签定义 (股票/期货)
        const LabelDef* pLabelDefs = (m_eDomain == tkq::TKSD_FUTURE || m_eDomain == tkq::TKSD_OPTION)
            ? s_futureLabelDefs : s_stockLabelDefs;

        // 布局
        r_int32 nLabelColW = 96;
        r_int32 nLabelX    = 16;
        r_int32 nCardGap = 12;
        r_int32 nCardAreaW = nW - nLabelColW;
        r_int32 nCardW = (nCardAreaW - nCardGap * (nSegs - 1)) / nSegs;

        r_int32 nTitleH = 24;
        r_int32 nRowH = 24;
        r_int32 nRows = 11;
        r_int32 nCardPad = 8;

        QFontMetrics fmLabel(m_fontLabel);

        // 左侧标签列 — 右对齐 (靠近卡片)
        for (r_int32 r = 0; r < nRows; ++r)
        {
            r_int32 rowY = nTitleH + r * nRowH;
            QColor clrBar;
            if (r <= UP_ROW_MAX_INDEX)      clrBar = clrUp;
            else if (r == FLAT_ROW_INDEX)   clrBar = clrDim;
            else             clrBar = clrDown;

            p.setFont(m_fontLabel);
            p.setPen(clrBar);

            const LabelDef& def = pLabelDefs[r];
            r_int32 nLabelW = nLabelColW - 8 - nLabelX;

            // 组合标签文本
            QString label;
            if (def.center)
                label = QString::fromUtf8(def.right);
            else
                label = QString::fromUtf8(def.left) + "~" + QString::fromUtf8(def.right);

            p.drawText(nLabelX, rowY, nLabelW, nRowH,
                       Qt::AlignVCenter | Qt::AlignRight, label);
        }

        // 卡片
        for (r_int32 s = 0; s < nSegs; ++s)
        {
            r_int32 cardX = nLabelColW + s * (nCardW + nCardGap);

            // 卡片边框 (无背景色)
            p.setPen(QPen(clrBorder, 1));
            p.setBrush(clrBase);
            p.drawRoundedRect(cardX, 0, nCardW, nH, 8, 8);

            // 卡片图标 (Font Awesome)
            r_int32 iconSize = 12;
            const QIcon& icon = m_cachedIcons[s % 8];
            icon.paint(&p, cardX + nCardPad, (nTitleH - iconSize) / 2, iconSize, iconSize);

            // 卡片标题
            p.setFont(m_fontTitle);
            p.setPen(clrText);
            QString segName = (s < m_customNames.size())
                ? m_customNames[s]
                : QString::fromUtf8(segs[s].name);
            p.drawText(cardX + nCardPad + iconSize + 6, 0, nCardW - nCardPad * 2 - iconSize - 6, nTitleH,
                       Qt::AlignVCenter | Qt::AlignLeft, segName);

            // 标题下分隔线
            p.setPen(QPen(clrLine, 1));
            p.drawLine(cardX + nCardPad, nTitleH, cardX + nCardW - nCardPad, nTitleH);

            // 本卡片的 min/max (独立缩放)
            r_int32 nCardMax = 1;
            r_int32 nCardMin = INT_MAX;
            if (s < (r_int32)m_segStats.size())
            {
                for (r_int32 i = 0; i < nRows; ++i)
                {
                    r_int32 v = m_segStats[s].nDist[i];
                    if (v > nCardMax) nCardMax = v;
                    if (v > 0 && v < nCardMin) nCardMin = v;
                }
            }
            if (nCardMin == INT_MAX) nCardMin = 0;
            r_int32 nRange = nCardMax - nCardMin;
            if (nRange <= 0) nRange = 1;

            // 11行迷你条
            r_int32 barAreaX = cardX + nCardPad;
            r_int32 barAreaW = nCardW - nCardPad * 2;

            for (r_int32 r = 0; r < nRows; ++r)
            {
                r_int32 rowY = nTitleH + r * nRowH;
                r_int32 nCount = (s < (r_int32)m_segStats.size()) ? m_segStats[s].nDist[r] : 0;

                bool bUp = (r <= UP_ROW_MAX_INDEX);
                QColor clrBar = bUp ? clrUp : (r == FLAT_ROW_INDEX ? clrDim : clrDown);

                // 数字区域 — 宽度48px, 适配5位数字
                r_int32 nTextW = 48;
                r_int32 nBarX = barAreaX;
                r_int32 nBarW = barAreaW - nTextW - 6;
                r_int32 nBarH = nRowH - 8;
                r_int32 nBarY = rowY + 4;

                if (nBarW < 4) nBarW = 4;

                // min-max 缩放 (本卡片独立)
                if (nCount > 0)
                {
                    r_int32 nMinBarW = 6;
                    r_int32 nFillW = nMinBarW + (r_int32)((double)(nCount - nCardMin) / nRange * (nBarW - nMinBarW));
                    if (nFillW < nMinBarW) nFillW = nMinBarW;
                    if (nFillW > nBarW) nFillW = nBarW;

                    p.setPen(Qt::NoPen);
                    p.setBrush(clrBar);
                    p.drawRoundedRect(nBarX, nBarY, nFillW, nBarH, 3, 3);
                }

                // 数字 (显示真实数值)
                p.setFont(m_fontNum);
                p.setPen(clrText);
                QString sNum = QString::number(nCount);
                p.drawText(barAreaX + nBarW + 6, rowY, nTextW, nRowH,
                           Qt::AlignVCenter | Qt::AlignRight, sNum);
            }
        }
    }

    void CMarketDistTable::mouseMoveEvent(QMouseEvent* e)
    {
        // 布局常量 (与 paintEvent / mousePressEvent 一致)
        r_int32 nLabelColW = 96;
        r_int32 nCardGap   = 12;
        r_int32 nTitleH    = 24;
        r_int32 nRowH      = 24;

        r_int32 nX = e->pos().x();
        r_int32 nY = e->pos().y();

        // 标签列或标题行: 普通箭头
        if (nX < nLabelColW || nY < nTitleH)
        {
            setCursor(Qt::ArrowCursor);
            tkb::CWidget::mouseMoveEvent(e);
            return;
        }

        // 行范围检查 (bucket 0-10)
        r_int32 nRow = (nY - nTitleH) / nRowH;
        if (nRow < 0 || nRow >= 11)
        {
            setCursor(Qt::ArrowCursor);
            tkb::CWidget::mouseMoveEvent(e);
            return;
        }

        // 列范围检查 (卡片区域, 排除间隙)
        const std::vector<tkd::SegmentDef>& segs = m_segmentDefs.empty()
            ? tkd::CMarketStatsCollector::segments() : m_segmentDefs;
        r_int32 nSegs = (r_int32)segs.size();
        if (nSegs == 0)
        {
            setCursor(Qt::ArrowCursor);
            tkb::CWidget::mouseMoveEvent(e);
            return;
        }

        r_int32 nCardAreaW = width() - nLabelColW;
        r_int32 nCardW = (nCardAreaW - nCardGap * (nSegs - 1)) / nSegs;
        if (nCardW <= 0)
        {
            setCursor(Qt::ArrowCursor);
            tkb::CWidget::mouseMoveEvent(e);
            return;
        }

        r_int32 nRelX = nX - nLabelColW;
        r_int32 nInCardX = nRelX % (nCardW + nCardGap);
        if (nInCardX < nCardW)
            setCursor(Qt::PointingHandCursor);
        else
            setCursor(Qt::ArrowCursor);

        tkb::CWidget::mouseMoveEvent(e);
    }

    void CMarketDistTable::mousePressEvent(QMouseEvent* e)
    {
        if (e->button() != Qt::LeftButton)
        {
            tkb::CWidget::mousePressEvent(e);
            return;
        }

        // 布局常量 (与 paintEvent 一致)
        r_int32 nLabelColW = 96;
        r_int32 nCardGap   = 12;
        r_int32 nTitleH    = 24;
        r_int32 nRowH      = 24;

        r_int32 nX = e->pos().x();
        r_int32 nY = e->pos().y();

        // 标签列不响应
        if (nX < nLabelColW)
        {
            tkb::CWidget::mousePressEvent(e);
            return;
        }

        // 标题行不响应
        if (nY < nTitleH)
        {
            tkb::CWidget::mousePressEvent(e);
            return;
        }

        const std::vector<tkd::SegmentDef>& segs = m_segmentDefs.empty()
            ? tkd::CMarketStatsCollector::segments() : m_segmentDefs;
        r_int32 nSegs = (r_int32)segs.size();
        if (nSegs == 0)
        {
            tkb::CWidget::mousePressEvent(e);
            return;
        }

        // 确定行 (bucket 0-10)
        r_int32 nRow = (nY - nTitleH) / nRowH;
        if (nRow < 0 || nRow >= 11)
        {
            tkb::CWidget::mousePressEvent(e);
            return;
        }

        // 确定列 (卡片/板块索引)
        r_int32 nCardAreaW = width() - nLabelColW;
        r_int32 nCardW = (nCardAreaW - nCardGap * (nSegs - 1)) / nSegs;
        if (nCardW <= 0)
        {
            tkb::CWidget::mousePressEvent(e);
            return;
        }

        r_int32 nRelX = nX - nLabelColW;
        r_int32 nSeg  = nRelX / (nCardW + nCardGap);
        // 检查是否在卡片间隙
        r_int32 nInCardX = nRelX - nSeg * (nCardW + nCardGap);
        if (nInCardX >= nCardW)
        {
            tkb::CWidget::mousePressEvent(e);
            return;
        }

        if (nSeg < 0 || nSeg >= nSegs)
        {
            tkb::CWidget::mousePressEvent(e);
            return;
        }

        StockFilterCriteria criteria;
        criteria.nSegmentIndex = nSeg;
        criteria.nBucket = nRow;
        criteria.nStatus = -1;
        criteria.eDomain = m_eDomain;

        QPoint globalPos = e->globalPos();
        CStockFilterPopup* pPopup = new CStockFilterPopup(criteria, globalPos, nullptr);
        pPopup->show();
    }
}
