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
    const CMarketDistTable::LabelDef CMarketDistTable::s_labelDefs[11] = {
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

    static const int segIconChars[] = {
        fa::fa_globe,       // 全市场
        fa::fa_chart_line,  // 沪A
        fa::fa_chart_bar,   // 深A
        fa::fa_rocket,      // 创业板
        fa::fa_flask,       // 科创板
        fa::fa_layer_group, // ETF
        fa::fa_random,      // 可转债
        fa::fa_star,        // 自选
    };
    static const QColor segIconColors[] = {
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
        for (int i = 0; i < 8; ++i)
        {
            QVariantMap iconOpts;
            iconOpts["color"] = QVariant::fromValue(segIconColors[i]);
            m_cachedIcons[i] = tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, segIconChars[i], iconOpts);
        }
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

    void CMarketDistTable::paintEvent(QPaintEvent* e)
    {
        Q_UNUSED(e);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::TextAntialiasing);

        int nW = width();
        int nH = height();

        QColor clrBase = TK_CLR(tkb::CLR_BasicBase);
        QColor clrBorder = TK_CLR(tkb::CLR_BasicBorder);
        QColor clrUp   = TK_CLR(tkb::CLR_Price_Up_Bright);
        QColor clrDown = TK_CLR(tkb::CLR_Price_Down_Bright);
        QColor clrText = TK_CLR(tkb::CLR_TXT_Normal);
        QColor clrDim  = TK_CLR(tkb::CLR_TXT_DetailsNormal);

        bool bDark = clrBase.red() < 80;
        QColor clrLine = bDark ? QColor(255, 255, 255, 20) : QColor(0, 0, 0, 15);

        const std::vector<tkd::SegmentDef>& segs = tkd::CMarketStatsCollector::segments();
        int nSegs = (int)segs.size();
        if (nSegs == 0) return;

        // 布局
        int nLabelColW = 96;
        int nLabelX    = 16;   // 标签区域起始 x
        int nTildePosX = nLabelX + 28;  // ~ 固定 x 坐标
        int nCardGap = 12;
        int nCardAreaW = nW - nLabelColW;
        int nCardW = (nCardAreaW - nCardGap * (nSegs - 1)) / nSegs;

        int nTitleH = 24;
        int nRowH = 24;
        int nRows = 11;
        int nCardPad = 8;

        QFontMetrics fmLabel(m_fontLabel);

        // 左侧标签列 — 右对齐 (靠近卡片)
        for (int r = 0; r < nRows; ++r)
        {
            int rowY = nTitleH + r * nRowH;
            QColor clrBar;
            if (r <= 4)      clrBar = clrUp;    // 涨
            else if (r == 5) clrBar = clrDim;   // 平盘
            else             clrBar = clrDown;  // 跌

            p.setFont(m_fontLabel);
            p.setPen(clrBar);

            const auto& def = s_labelDefs[r];
            int nLabelW = nLabelColW - 8 - nLabelX;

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
        for (int s = 0; s < nSegs; ++s)
        {
            int cardX = nLabelColW + s * (nCardW + nCardGap);

            // 卡片边框 (无背景色)
            p.setPen(QPen(clrBorder, 1));
            p.setBrush(clrBase);
            p.drawRoundedRect(cardX, 0, nCardW, nH, 8, 8);

            // 卡片图标 (Font Awesome)
            int iconSize = 12;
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
            int nCardMax = 1;
            int nCardMin = INT_MAX;
            if (s < (int)m_segStats.size())
            {
                for (int i = 0; i < nRows; ++i)
                {
                    int v = m_segStats[s].nDist[i];
                    if (v > nCardMax) nCardMax = v;
                    if (v > 0 && v < nCardMin) nCardMin = v;
                }
            }
            if (nCardMin == INT_MAX) nCardMin = 0;
            int nRange = nCardMax - nCardMin;
            if (nRange <= 0) nRange = 1;

            // 12行迷你条
            int barAreaX = cardX + nCardPad;
            int barAreaW = nCardW - nCardPad * 2;

            for (int r = 0; r < nRows; ++r)
            {
                int rowY = nTitleH + r * nRowH;
                int nCount = (s < (int)m_segStats.size()) ? m_segStats[s].nDist[r] : 0;

                bool bUp = (r <= 4);
                QColor clrBar = bUp ? clrUp : (r == 5 ? clrDim : clrDown);

                // 数字区域 — 宽度48px, 适配5位数字
                int nTextW = 48;
                int nBarX = barAreaX;
                int nBarW = barAreaW - nTextW - 6;
                int nBarH = nRowH - 8;
                int nBarY = rowY + 4;

                if (nBarW < 4) nBarW = 4;

                // min-max 缩放 (本卡片独立)
                if (nCount > 0)
                {
                    int nMinBarW = 6;
                    int nFillW = nMinBarW + (int)((double)(nCount - nCardMin) / nRange * (nBarW - nMinBarW));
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
        int nLabelColW = 96;
        int nCardGap   = 12;
        int nTitleH    = 24;
        int nRowH      = 24;

        int nX = e->pos().x();
        int nY = e->pos().y();

        // 标签列或标题行: 普通箭头
        if (nX < nLabelColW || nY < nTitleH)
        {
            setCursor(Qt::ArrowCursor);
            tkb::CWidget::mouseMoveEvent(e);
            return;
        }

        // 行范围检查 (bucket 0-10)
        int nRow = (nY - nTitleH) / nRowH;
        if (nRow < 0 || nRow >= 11)
        {
            setCursor(Qt::ArrowCursor);
            tkb::CWidget::mouseMoveEvent(e);
            return;
        }

        // 列范围检查 (卡片区域, 排除间隙)
        const std::vector<tkd::SegmentDef>& segs = tkd::CMarketStatsCollector::segments();
        int nSegs = (int)segs.size();
        if (nSegs == 0)
        {
            setCursor(Qt::ArrowCursor);
            tkb::CWidget::mouseMoveEvent(e);
            return;
        }

        int nCardAreaW = width() - nLabelColW;
        int nCardW = (nCardAreaW - nCardGap * (nSegs - 1)) / nSegs;
        if (nCardW <= 0)
        {
            setCursor(Qt::ArrowCursor);
            tkb::CWidget::mouseMoveEvent(e);
            return;
        }

        int nRelX = nX - nLabelColW;
        int nInCardX = nRelX % (nCardW + nCardGap);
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
        int nLabelColW = 96;
        int nCardGap   = 12;
        int nTitleH    = 24;
        int nRowH      = 24;

        int nX = e->pos().x();
        int nY = e->pos().y();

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

        const std::vector<tkd::SegmentDef>& segs = tkd::CMarketStatsCollector::segments();
        int nSegs = (int)segs.size();
        if (nSegs == 0)
        {
            tkb::CWidget::mousePressEvent(e);
            return;
        }

        // 确定行 (bucket 0-10)
        int nRow = (nY - nTitleH) / nRowH;
        if (nRow < 0 || nRow >= 11)
        {
            tkb::CWidget::mousePressEvent(e);
            return;
        }

        // 确定列 (卡片/板块索引)
        int nCardAreaW = width() - nLabelColW;
        int nCardW = (nCardAreaW - nCardGap * (nSegs - 1)) / nSegs;
        if (nCardW <= 0)
        {
            tkb::CWidget::mousePressEvent(e);
            return;
        }

        int nRelX = nX - nLabelColW;
        int nSeg  = nRelX / (nCardW + nCardGap);
        // 检查是否在卡片间隙
        int nInCardX = nRelX - nSeg * (nCardW + nCardGap);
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

        QPoint globalPos = e->globalPos();
        CStockFilterPopup* pPopup = new CStockFilterPopup(criteria, globalPos, nullptr);
        pPopup->show();
    }
}
