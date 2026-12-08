#include "CKLineGraphWidget.h"
#include "CKLinePainter.h"
#include "CKLineDef.h"
#include "CKLineDataModel.h"
#include <UiResource/CThemeManager.h>
#include <DataCenter/CInstrumentCenter.h>
#include <quoter/QuoteMeta.h>
#include <quoter/QuoteFunc.h>
#include <QMouseEvent>
#include <QPointer>

namespace tkb
{
    /************************************************************************/
    /* class CKLineGraphWidget                                              */
    /************************************************************************/
    CKLineGraphWidget::CKLineGraphWidget(QWidget* parent /*= nullptr*/)
        : m_dPreClose(0)
        , m_dCachedHalfRange(0)
        , m_bStaticDirty(true)
    {
        m_qModel = QSharedPointer<CKLineDataModel>::create();
        m_uStockKey = 0;
        m_nKLineMode = KLINE_MODE_TIMESHARE;  // 默认分时
        m_nVisibleBars = c_nKLineDefaultVisibleBars;  // 日线默认显示最近N根
        m_nViewStart = 0;
        m_nViewEnd = 0;
        m_bCrossVisible = false;
        m_crossPos = QPoint(-1, -1);
        setMouseTracking(true);

        m_dailyConn = tkd::CInstrumentCenter::instance()->connectDailyKLineChanged(
            [this](r_uint64 uKey) {
                if (uKey != m_uStockKey) return;
                QPointer<CKLineGraphWidget> pThis(this);
                QMetaObject::invokeMethod(this, [pThis]() {
                    if (pThis && pThis->isVisible()) {
                        pThis->m_dailyCache = tkd::CInstrumentCenter::instance()->getKLine(pThis->m_uStockKey);
                        pThis->update();
                    }
                }, Qt::QueuedConnection);
            });

        m_timeShareConn = tkd::CInstrumentCenter::instance()->connectTimeShareKLine(
            [this](r_uint64 uKey, const string&, const string&) {
                if (uKey != m_uStockKey) return;
                QPointer<CKLineGraphWidget> pThis(this);
                QMetaObject::invokeMethod(this, [pThis]() {
                    if (pThis && pThis->isVisible()) {
                        pThis->m_timeShareCache = tkd::CInstrumentCenter::instance()->getTimeShareKLine(pThis->m_uStockKey);
                        pThis->update();
                    }
                }, Qt::QueuedConnection);
            });
    }

    CKLineGraphWidget::~CKLineGraphWidget()
    {

    }

    void CKLineGraphWidget::drawPixmap()
    {

    }

    void CKLineGraphWidget::setInstrument(const tks::CInstrumentDetailPtr& ptrIns)
    {
        if (!ptrIns)
            return;
        // 从合约详情提取全部信息 (市场/代码/名称/昨收价)
        const std::string& strMarket = ptrIns->m_stock.m_strExchangeID;
        const std::string& strCode   = ptrIns->m_stock.m_strInstrumentID;
        m_uStockKey = tkq::stockHash(strMarket, strCode);
        m_strExchange = QString::fromStdString(strMarket);
        m_strInstrumentName = QString::fromStdString(ptrIns->m_stock.m_strInstrumentName);
        // 加载数据
        m_dailyCache = tkd::CInstrumentCenter::instance()->getKLine(m_uStockKey);
        m_timeShareCache = tkd::CInstrumentCenter::instance()->getTimeShareKLine(m_uStockKey);
        // 昨收价/前结算价 (直接从合约详情取, 不再二次查 CInstrumentCenter)
        m_dPreClose = ptrIns->m_dPrevClosePrice > 0
            ? ptrIns->m_dPrevClosePrice
            : ptrIns->m_dPrevSettlementPrice;  // 期货: 前结算价
        m_dCachedHalfRange = 0;  // 切换合约时重置Y轴范围
        m_bStaticDirty = true;
        update();
    }


    void CKLineGraphWidget::setKLineMode(EKLineMode mode)
    {
        m_nKLineMode = mode;
        m_nVisibleBars = c_nKLineDefaultVisibleBars;  // 切换周期时重置为默认
        m_dCachedHalfRange = 0;
        m_bStaticDirty = true;
        update();
    }

    void CKLineGraphWidget::setVisibleBars(r_int32 n)
    {
        m_nVisibleBars = n;
        update();
    }

    void CKLineGraphWidget::setCrossHairState(bool bVisible, const QPoint& pos)
    {
        m_bCrossVisible = bVisible;
        m_crossPos = pos;
        update();
    }

    void CKLineGraphWidget::setTradingSession(const CTradingSessionPtr& ptrSession)
    {
        m_ptrSession = ptrSession;
        m_dCachedHalfRange = 0;
        m_bStaticDirty = true;
        update();
    }

    void CKLineGraphWidget::paintEvent(QPaintEvent* e)
    {
        tkb::CWidget::paintEvent(e);

        const r_int32 nYAxisWidth = 62;
        QRect graphRect(rect().left(), rect().top(),
                        rect().width() - nYAxisWidth, rect().height());

        // 分时模式: 检查 Y轴范围是否扩大 (只扩大不缩小)
        if (KLINE_MODE_TIMESHARE == m_nKLineMode && m_dPreClose > 0 && !m_timeShareCache.empty())
        {
            double dMaxDev = 0;
            for (const tks::CTimeShareKLinePtr& p : m_timeShareCache)
            {
                double dev = qAbs(p->m_dClose - m_dPreClose);
                if (dev > dMaxDev) dMaxDev = dev;
            }
            double dHalfRange = qMax(m_dPreClose * 0.02, dMaxDev * 1.1);
            if (dHalfRange > m_dCachedHalfRange)
            {
                m_dCachedHalfRange = dHalfRange;
                m_bStaticDirty = true;
            }
        }

        // 预计算可见范围 (drawYAxis 和 drawGraph 都需要)
        r_int32 nCount = (KLINE_MODE_TIMESHARE == m_nKLineMode)
            ? (r_int32)m_timeShareCache.size() : (r_int32)m_dailyCache.size();
        r_int32 nStart = 0;
        r_int32 nEnd = nCount;
        if (KLINE_MODE_TIMESHARE != m_nKLineMode && m_nVisibleBars > 0 && m_nVisibleBars < nCount)
        {
            nStart = nCount - m_nVisibleBars;
            nEnd = nCount;
        }
        m_nViewStart = nStart;
        m_nViewEnd = nEnd;

        // 重建静态层 (背景+网格+Y轴), 仅在脏时执行
        if (m_bStaticDirty || m_staticPixmap.size() != size())
        {
            m_staticPixmap = QPixmap(size());
            QPainter sp(&m_staticPixmap);
            sp.setRenderHint(QPainter::TextAntialiasing, true);
            sp.fillRect(rect(), TK_CLR(tkb::CLR_Quote_Canvas));
            drawGrid(&sp, graphRect);
            drawYAxis(&sp, rect());
            m_bStaticDirty = false;
        }

        // 贴静态层 + 画动态层
        QPainter painter(this);
        painter.setRenderHint(QPainter::TextAntialiasing, true);
        painter.drawPixmap(0, 0, m_staticPixmap);
        drawGraph(&painter, graphRect, 2);  // 价格线+基准线+均价+成交量
        drawCrossHair(&painter, graphRect);
        drawInfoBox(&painter, graphRect);
    }

    void CKLineGraphWidget::resizeEvent(QResizeEvent* e)
    {
        m_bStaticDirty = true;
        tkb::CWidget::resizeEvent(e);
    }

    void CKLineGraphWidget::showEvent(QShowEvent* e)
    {
        // 切换为可见时刷新缓存 (不可见期间回调被跳过)
        if (m_uStockKey != 0)
        {
            m_dailyCache = tkd::CInstrumentCenter::instance()->getKLine(m_uStockKey);
            m_timeShareCache = tkd::CInstrumentCenter::instance()->getTimeShareKLine(m_uStockKey);
            m_bStaticDirty = true;
        }
        tkb::CWidget::showEvent(e);
    }

    void CKLineGraphWidget::drawGrid(QPainter* painter, const QRect& rt)
    {
        // PyQt-Fluent-Widgets 风格 - 更柔和的网格线
        QPen gridPen(TK_CLR(tkb::CLR_Quote_Grid));
        gridPen.setStyle(Qt::DotLine);
        painter->setPen(gridPen);

        // 竖向网格: 10等分
        r_int32 gridCountX = 10;
        for (r_int32 i = 1; i < gridCountX; ++i)
        {
            r_int32 x = rt.left() + (rt.width() * i) / gridCountX;
            painter->drawLine(x, rt.top(), x, rt.bottom());
        }

        // 横向网格: 8等分（与Y轴9个刻度对齐）
        r_int32 gridCountY = 8;
        for (r_int32 i = 1; i < gridCountY; ++i)
        {
            r_int32 y = rt.top() + (rt.height() * i) / gridCountY;
            painter->drawLine(rt.left(), y, rt.right(), y);
        }
    }

    void CKLineGraphWidget::drawGraph(QPainter* painter, const QRect& rt, r_int32 nPriceTick /*= -1*/)
    {
        // m_nViewStart/m_nViewEnd 已在 paintEvent 中预计算
        drawGraphItem(painter, rt, m_nViewStart, m_nViewEnd, nPriceTick);
    }

    void CKLineGraphWidget::drawGraphItem(QPainter* painter, const QRect& rt, r_int32 nStart, r_int32 nEnd, r_int32 nPriceTick /*= -1*/)
    {
        if (KLINE_MODE_TIMESHARE == m_nKLineMode)
            CKLinePainter::drawTimeShare(painter, rt, m_timeShareCache, m_ptrSession, m_dPreClose, m_dCachedHalfRange);
        else
            CKLinePainter::drawKLine(painter, rt, nStart, nEnd, m_dailyCache, m_nKLineMode);
    }

    void CKLineGraphWidget::drawYAxis(QPainter* painter, const QRect& rt)
    {
        double dMin = 1e100;
        double dMax = -1e100;
        bool bHasData = false;

        if (KLINE_MODE_TIMESHARE == m_nKLineMode)
        {
            // 分时模式: 以昨收为中心对称, 用缓存范围 (paintEvent 中已计算)
            if (m_dPreClose > 0 && m_dCachedHalfRange > 0)
            {
                bHasData = true;
                dMin = m_dPreClose - m_dCachedHalfRange;
                dMax = m_dPreClose + m_dCachedHalfRange;
            }
        }
        else
        {
            // 日线模式: 只统计可见范围内的最高最低
            r_int32 idx = 0;
            for (const pair<const r_int32, tks::CDailyKLinePtr>& pair : m_dailyCache)
            {
                if (idx >= m_nViewStart && idx < m_nViewEnd)
                {
                    if (pair.second->m_dLowest < dMin) dMin = pair.second->m_dLowest;
                    if (pair.second->m_dHighest > dMax) dMax = pair.second->m_dHighest;
                }
                ++idx;
            }
            if (m_nViewEnd > m_nViewStart)
                bHasData = true;

            double dRange = dMax - dMin;
            if (tku::isLessEqual(dRange, 0.0))
                dRange = tku::isGreaterThanZero(dMax) ? dMax * 0.05 : 1.0;
            dMin -= dRange * 0.05;
            dMax += dRange * 0.05;
        }

        if (!bHasData)
        {
            dMin = 0;
            dMax = 1;
        }

        // 绘制区域与 drawKLine/drawTimeShare 一致
        r_int32 rectTop = (KLINE_MODE_TIMESHARE == m_nKLineMode) ? rt.top() + 4 : rt.top() + 10;
        r_int32 rectBottom = (KLINE_MODE_TIMESHARE == m_nKLineMode) ? rt.bottom() - 4 : rt.bottom();

        // 9 个价格刻度 (1/8 间隔, 与网格线对齐, 更密集)
        painter->setPen(TK_CLR(tkb::CLR_Quote_TabInactive));
        QFontMetrics fm = painter->fontMetrics();
        const r_int32 nPadding = 6;
        const r_int32 nMinSpacing = 14;

        r_int32 nLastLabelY = -1000;
        for (r_int32 i = 0; i < 9; ++i)
        {
            double t = (double)i / 8.0;  // 0, 1/8, ..., 1
            double price = dMax - t * (dMax - dMin);
            r_int32 y = rectTop + (r_int32)(t * (rectBottom - rectTop));
            y = qBound(rectTop + fm.ascent(), y, rectBottom);
            if (qAbs(y - nLastLabelY) < nMinSpacing)
                continue;
            nLastLabelY = y;
            QString text = QString::number(price, 'f', 2);
            r_int32 textWidth = fm.horizontalAdvance(text);
            r_int32 x = rt.right() - textWidth - nPadding;

            // 文字背景: 遮挡网格线，避免贯穿
            painter->setPen(Qt::NoPen);
            painter->setBrush(TK_CLR(tkb::CLR_Quote_Canvas));
            painter->drawRect(rt.right() - textWidth - nPadding - 2, y - fm.ascent(),
                              textWidth + nPadding + 4, fm.height());

            painter->setPen(TK_CLR(tkb::CLR_Quote_TabInactive));
            painter->drawText(x, y, text);
        }
    }

    void CKLineGraphWidget::drawCrossHair(QPainter* painter, const QRect& rt)
    {
        if (!m_bCrossVisible)
            return;
        if (m_crossPos.x() < 0)
            return;

        QPen crossPen(TK_CLR(tkb::CLR_Quote_CrossHair));
        crossPen.setStyle(Qt::DashLine);
        crossPen.setWidthF(1.0);
        painter->setPen(crossPen);

        // 横线只在鼠标Y位于图表区域内时绘制
        if (m_crossPos.y() >= rt.top() && m_crossPos.y() <= rt.bottom())
            painter->drawLine(rt.left(), m_crossPos.y(), rt.right(), m_crossPos.y());

        // 竖线始终绘制 (贯穿图表区域)
        painter->drawLine(m_crossPos.x(), rt.top(), m_crossPos.x(), rt.bottom());
    }

    void CKLineGraphWidget::drawInfoBox(QPainter* painter, const QRect& rt)
    {
        if (!m_bCrossVisible || m_crossPos.x() < 0)
            return;

        r_int32 nCount = 0;
        if (KLINE_MODE_TIMESHARE == m_nKLineMode)
            nCount = (r_int32)m_timeShareCache.size();
        else
            nCount = (r_int32)m_dailyCache.size();

        if (nCount <= 0)
            return;

        // 从十字光标 x 位置反推索引
        r_int32 idx = -1;
        if (KLINE_MODE_TIMESHARE == m_nKLineMode)
        {
            if (m_ptrSession)
            {
                // 像素X → slot → 最近的数据索引
                r_int32 nTotalSlots = m_ptrSession->totalSlots();
                double dSlotRatio = (double)(nTotalSlots - 1) / rt.width();
                r_int32 targetSlot = (r_int32)((m_crossPos.x() - rt.left()) * dSlotRatio + 0.5);
                targetSlot = qBound(0, targetSlot, nTotalSlots - 1);

                // 在分时缓存中找slot最接近的数据点
                r_int32 nBestIdx = 0;
                r_int32 nBestDelta = 0x7FFFFFFF;
                for (r_int32 i = 0; i < nCount; ++i)
                {
                    r_int32 slot = m_ptrSession->timeToSlot(m_timeShareCache[i]->m_nTime);
                    if (slot < 0) continue;
                    r_int32 delta = qAbs(slot - targetSlot);
                    if (delta < nBestDelta)
                    {
                        nBestDelta = delta;
                        nBestIdx = i;
                    }
                }
                idx = nBestIdx;
            }
            else
            {
                double dRatio = (double)(nCount - 1) / rt.width();
                idx = (r_int32)((m_crossPos.x() - rt.left()) * dRatio + 0.5);
                idx = qBound(0, idx, nCount - 1);  // 边界保护
            }
        }
        else
        {
            // 日线模式: 映射到可见范围
            r_int32 nVisible = m_nViewEnd - m_nViewStart;
            if (nVisible <= 0) return;
            double dRatioX = rt.width() * 1.0 / nVisible;
            idx = m_nViewStart + (r_int32)((m_crossPos.x() - rt.left()) / dRatioX + 0.5);
            idx = qBound(m_nViewStart, idx, m_nViewEnd - 1);
        }
        idx = qBound(0, idx, nCount - 1);

        // 信息行: (label, value, color) — color: 0=无色, 1=涨, 2=跌
        struct InfoRow { QString label; QString value; r_int32 color; };
        QVector<InfoRow> rows;
        QString qsTitle;

        QString qsCode = m_strInstrumentName.isEmpty()
            ? QString::number(m_uStockKey % 1000000).rightJustified(6, '0')
            : m_strInstrumentName;

        if (KLINE_MODE_TIMESHARE == m_nKLineMode)
        {
            // === 分时: 时间/昨收/价格/均价/涨跌/涨跌幅/现手 ===
            const tks::CTimeShareKLinePtr& p = m_timeShareCache[idx];
            double dPreClose = m_dPreClose;
            if (dPreClose <= 0) dPreClose = p->m_dPreClose;
            if (dPreClose <= 0) dPreClose = p->m_dClose;
            double dPrice = p->m_dClose;
            double dVol = p->m_dVolume;

            // 均价: 累计成交额/累计成交量(股), m_dAmount/m_dVolume是每分钟值需累计
            double dCumAmt = 0, dCumVol = 0;
            for (r_int32 j = 0; j <= idx && j < (r_int32)m_timeShareCache.size(); ++j)
            {
                dCumAmt += m_timeShareCache[j]->m_dAmount;
                dCumVol += m_timeShareCache[j]->m_dVolume;
            }
            double dAvgPrice = (dCumVol > 0) ? dCumAmt / (dCumVol * 100.0) : dPrice;

            double dChg = dPrice - dPreClose;
            double dChgPct = (dPreClose > 0) ? (dChg / dPreClose * 100.0) : 0.0;
            r_int32 nChgColor = (dChg >= 0) ? 1 : 2;

            // 小数位: ETF用3位, 股票用2位
            r_int32 nDec = (dPrice > 0 && std::abs(dPrice * 100.0 - std::round(dPrice * 100.0)) > 0.001) ? 3 : 2;

            // 时间标签 (m_nTime 是 ms timetag)
            QDateTime dt = QDateTime::fromMSecsSinceEpoch(p->m_nTime);
            QString qsTime = dt.toString("hh:mm");

            qsTitle = QString("%1   分时").arg(qsCode);

            rows.append({ "时间",   qsTime,                                  0 });
            rows.append({ "昨收",   QString::number(dPreClose, 'f', nDec),    0 });
            rows.append({ "价格",   QString::number(dPrice, 'f', nDec),       nChgColor });
            rows.append({ "均价",   QString::number(dAvgPrice, 'f', nDec),    0 });
            rows.append({ "涨跌",   QString::number(dChg, 'f', nDec),         nChgColor });
            rows.append({ "涨跌幅", QString::number(dChgPct, 'f', 2) + "%",    nChgColor });
            rows.append({ "现手",   QString::number((r_int32)dVol),               0 });
        }
        else
        {
            // === 日线: 开/高/低/收/涨跌/涨跌幅/量 ===
            map<r_int32, tks::CDailyKLinePtr>::const_iterator it = m_dailyCache.begin();
            std::advance(it, idx);
            const tks::CDailyKLinePtr& pK = it->second;

            double dOpen  = pK->m_dOpen;
            double dClose = pK->m_dColse;
            double dHigh  = pK->m_dHighest;
            double dLow   = pK->m_dLowest;
            double dVolV  = pK->m_dVolume;

            // 前一日收盘
            double dPrevClose = dOpen;
            if (it != m_dailyCache.begin())
            {
                map<r_int32, tks::CDailyKLinePtr>::const_iterator prevIt = it;
                --prevIt;
                dPrevClose = prevIt->second->m_dColse;
            }

            // 小数位: ETF用3位, 股票用2位
            r_int32 nDec = (dClose > 0 && std::abs(dClose * 100.0 - std::round(dClose * 100.0)) > 0.001) ? 3 : 2;

            // 日期 (key 为 YYYYMMDD 整数)
            r_int32 nDate = it->first;
            QString qsDate = QString("%1-%2-%3")
                .arg(nDate / 10000)
                .arg((nDate / 100) % 100, 2, 10, QChar('0'))
                .arg(nDate % 100, 2, 10, QChar('0'));

            double dChg = dClose - dPrevClose;
            double dChgPct = (dPrevClose > 0) ? (dChg / dPrevClose * 100.0) : 0.0;
            r_int32 nChgColor = (dChg >= 0) ? 1 : 2;
            r_int32 nCloseColor = (dClose >= dOpen) ? 1 : 2;

            qsTitle = QString("%1   %2").arg(qsCode).arg(qsDate);

            rows.append({ "开",     QString::number(dOpen, 'f', nDec),         0 });
            rows.append({ "高",     QString::number(dHigh, 'f', nDec),         1 });  // UP
            rows.append({ "低",     QString::number(dLow, 'f', nDec),          2 });  // DOWN
            rows.append({ "收",     QString::number(dClose, 'f', nDec),        nCloseColor });
            rows.append({ "涨跌",   QString::number(dChg, 'f', nDec),          nChgColor });
            rows.append({ "涨跌幅", QString::number(dChgPct, 'f', 2) + "%",    nChgColor });
            rows.append({ "量",     QString::number((r_int32)dVolV),               0 });
        }

        // === 绘制信息盒 (4列网格布局, 参考Python AtChartCrosshair) ===
        QFont boxFont = TK_FNT(tkb::FNT_KLineInfo);
        painter->setFont(boxFont);
        QFontMetrics fm(boxFont);

        const r_int32 nCols = 4;
        const r_int32 nCellW = 95;
        const r_int32 nHPad = 6;       // 水平内边距
        const r_int32 nVPad = 2;       // 垂直内边距 (上下各减5px: 原4→2, 行间距补偿)

        // 用 tightBoundingRect 计算 CJK 字体实际可见区域，消除 ascent/descent 中的内部 leading
        QRect tight = fm.tightBoundingRect(QStringLiteral("时间"));
        r_int32 nVisAscent  = qMax(1, -tight.top());     // 可见文字顶 → baseline
        r_int32 nVisDescent = qMax(0, tight.bottom());   // baseline → 可见文字底

        r_int32 nTitleH = nVisAscent + nVisDescent + 4;  // 标题行：可见高度 + 4px 到数据行的间距
        r_int32 nDataRows = (rows.size() + nCols - 1) / nCols;
        r_int32 nLineH = nVisAscent + nVisDescent + 6;   // 数据行：可见高度 + 6px 行间间距
        r_int32 nBoxW = nHPad * 2 + nCols * nCellW;
        r_int32 nBoxH = nVPad + nTitleH + nDataRows * nLineH + nVPad;

        r_int32 nBoxX = rt.left() + 4;
        // 分时：贴顶；日线：MA 图例下方（MA baseline=14, 8pt box bottom≈20, +4px gap）
        r_int32 nBoxY = (KLINE_MODE_TIMESHARE == m_nKLineMode) ? rt.top() + 2 : rt.top() + 24;

        // 背景 + 边框
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(0, 0, 0, 140));
        painter->drawRect(nBoxX, nBoxY, nBoxW, nBoxH);
        painter->setPen(QPen(TK_CLR(tkb::CLR_Quote_SepLight), 1));
        painter->setBrush(Qt::NoBrush);
        painter->drawRect(nBoxX, nBoxY, nBoxW, nBoxH);

        // 标题行 (粗体) — drawText(x, y) 指定 baseline，可见文字紧贴框顶 nVPad
        QFont boldFont = boxFont;
        boldFont.setBold(true);
        painter->setFont(boldFont);
        painter->setPen(TK_CLR(tkb::CLR_Quote_InfoText));
        r_int32 titleBaseline = nBoxY + nVPad + nVisAscent;
        painter->drawText(nBoxX + nHPad, titleBaseline, qsTitle);

        painter->setFont(boxFont);

        // 数据行 (4列网格) — baseline 定位
        // 信息框背景始终深色, 用 CLR_Quote_TabInactive 保证浅色文字可见
        std::function<const QColor*(r_int32)> colorForRow = [](r_int32 c) -> const QColor* {
            if (c == 1) return TK_COLOR(tkb::CLR_Price_Up);
            if (c == 2) return TK_COLOR(tkb::CLR_Price_Down);
            return TK_COLOR(tkb::CLR_Quote_InfoText);
        };

        r_int32 firstDataBaseline = nBoxY + nVPad + nTitleH + nVisAscent;
        for (r_int32 i = 0; i < rows.size(); ++i)
        {
            r_int32 nRow = i / nCols;
            r_int32 nCol = i % nCols;
            r_int32 px = nBoxX + nHPad + nCol * nCellW;
            r_int32 baselineY = firstDataBaseline + nRow * nLineH;

            // 标签
            QString qsLabel = rows[i].label + ":";
            painter->setPen(TK_CLR(tkb::CLR_Quote_InfoText));
            painter->drawText(px, baselineY, qsLabel);

            // 值 (涨跌着色) — 冒号后留 6px 间距
            r_int32 nValX = px + fm.horizontalAdvance(qsLabel) + 6;
            painter->setPen(*colorForRow(rows[i].color));
            painter->drawText(nValX, baselineY, rows[i].value);
        }
    }

}
