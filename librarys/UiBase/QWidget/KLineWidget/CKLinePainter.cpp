#include "CKLinePainter.h"
#include "CKLineStructs.h"
#include <UiResource/CThemeManager.h>
#include <QPainterPath>
#include <QLinearGradient>
#include <QDateTime>

namespace tkb
{
    r_int32 dataToYAxis(double dValue, r_int32 nTop, r_int32 nBottom, double dMin, double dMax)
    {
        if (tku::isEqual(dMin, dMax))
        {
            if (tku::isGreater(dValue, dMax))     // fuck 1
            {
                return nTop;
            }
            else if (tku::isLess(dValue, dMin))   // fuck 2
            {
                return nBottom;
            }
            return (nTop + nBottom + 1) / 2;
        }
        else
        {
            double dRealMin = min<double>(dMin, dMax);
            double dRealMax = max<double>(dMin, dMax);

            return nBottom - (r_int32)((dValue - dRealMin) * (double)(nBottom - nTop) / (dRealMax - dRealMin));
        }
    }

    /************************************************************************/
    /* class CKLinePainter                                                  */
    /************************************************************************/
    CKLinePainter::CKLinePainter()
    {

    }

    CKLinePainter::~CKLinePainter()
    {

    }

    void CKLinePainter::drawKLine(QPainter* painter, const QRect& rect, r_int32 nStart, r_int32 nEnd,
                                  const map<r_int32, tks::CDailyKLinePtr>& klines, EKLineMode nMode /*= KLINE_MODE_DAILY*/)
    {
        if (nEnd <= nStart)
            return;

        if (klines.empty())
        {
            painter->setPen(TK_CLR(tkb::CLR_Quote_TabInactive));
            painter->drawText(rect, Qt::AlignCenter, QStringLiteral("暂无数据"));
            return;
        }

        r_int32 nCount = nEnd - nStart;
        if (nCount <= 0)
            return;

        double dRatioX = rect.width() * 1.0 / nCount;
        r_int32 nKlineHalfWidth = qMax<r_int32>((r_int32)(dRatioX * 0.42), 1);

        // =========================
        // 1. 构建绘制数据（压缩到像素）
        // =========================
        vector<CKLinePaintData> datas;
        datas.reserve(nCount);

        double dMin = 1e100;
        double dMax = -1e100;

        CKLinePaintData tempData;
        r_int32 nLastX = -1;

        r_int32 idx = 0;
        map<r_int32, tks::CDailyKLinePtr>::const_iterator it = klines.begin();

        for (; it != klines.end(); ++it, ++idx)
        {
            if (idx < nStart)
                continue;
            if (idx >= nEnd)
                break;

            r_int32 x = rect.left() + (idx - nStart) * dRatioX;

            tks::CDailyKLinePtr p = it->second;

            if (p->m_dLowest < dMin)
                dMin = p->m_dLowest;
            if (p->m_dHighest > dMax)
                dMax = p->m_dHighest;

            if (x != nLastX)
            {
                if (nLastX != -1)
                {
                    datas.push_back(tempData);
                }

                tempData.reset();
                tempData.m_nXCenter = x;
                tempData.m_dOpen = p->m_dOpen;
                tempData.m_dClose = p->m_dColse;
                tempData.m_dHigh = p->m_dHighest;
                tempData.m_dLow = p->m_dLowest;

                nLastX = x;
            }
            else
            {
                if (p->m_dHighest > tempData.m_dHigh)
                    tempData.m_dHigh = p->m_dHighest;

                if (p->m_dLowest < tempData.m_dLow)
                    tempData.m_dLow = p->m_dLowest;

                tempData.m_dClose = p->m_dColse;
            }
        }

        if (nLastX != -1)
            datas.push_back(tempData);

        if (datas.empty())
            return;

        double dRange = dMax - dMin;
        if (tku::isEqual(dRange, 0.0))
            dRange = dMax > 0 ? dMax * 0.05 : 1.0;
        dMin -= dRange * 0.05;
        dMax += dRange * 0.05;

        // 收集收盘价用于均线计算 (从原始K线数据, 不经过像素压缩, 保证MA周期对应真实交易日)
        vector<double> closes;
        closes.reserve(nCount);
        {
            r_int32 idxOrig = 0;
            for (map<r_int32, tks::CDailyKLinePtr>::const_iterator itK = klines.begin();
                 itK != klines.end(); ++itK, ++idxOrig)
            {
                if (idxOrig < nStart) continue;
                if (idxOrig >= nEnd) break;
                closes.push_back(itK->second->m_dColse);
            }
        }

        // 均线范围扩展 (MA5/10/20/60)
        std::function<vector<double>(const vector<double>&, r_int32)> computeMA = [](const vector<double>& cls, r_int32 period) -> vector<double> {
            vector<double> ma(cls.size(), 0.0);
            double sum = 0.0;
            for (r_int32 i = 0; i < (r_int32)cls.size(); ++i)
            {
                sum += cls[i];
                if (i >= period) sum -= cls[i - period];
                ma[i] = (i + 1 < period) ? 0.0 : sum / period;
            }
            return ma;
        };

        vector<double> ma5  = computeMA(closes, 5);
        vector<double> ma10 = computeMA(closes, 10);
        vector<double> ma20 = computeMA(closes, 20);
        vector<double> ma60 = computeMA(closes, 60);

        for (double v : ma5)  { if (v > 0) { dMin = min(dMin, v); dMax = max(dMax, v); } }
        for (double v : ma10) { if (v > 0) { dMin = min(dMin, v); dMax = max(dMax, v); } }
        for (double v : ma20) { if (v > 0) { dMin = min(dMin, v); dMax = max(dMax, v); } }
        for (double v : ma60) { if (v > 0) { dMin = min(dMin, v); dMax = max(dMax, v); } }

        // =========================
        // 2. 绘制
        // =========================
        const QFontMetrics& fm = painter->fontMetrics();

        r_int32 rectTop = rect.top() + 10;   // 顶部留10px给MA图例
        r_int32 rectBottom = rect.bottom();

        double dHighValue = -1e100;
        double dLowValue = 1e100;

        r_int32 nXHighPos = 0;
        r_int32 nXLowPos = 0;

        r_int32 size = (r_int32)datas.size();

        for (r_int32 j = 0; j < size; ++j)
        {
            const CKLinePaintData& data = datas[j];

            double dOpen = data.m_dOpen;
            double dHigh = data.m_dHigh;
            double dLow = data.m_dLow;
            double dClose = data.m_dClose;

            // ===== 涨跌判断 =====
            bool bRaise = dClose > dOpen;

            if (dClose == dOpen)
            {
                if (j > 0)
                    bRaise = dClose >= datas[j - 1].m_dClose;
                else
                    bRaise = true;
            }

            EThemeColor eColor = bRaise ? CLR_Price_Up : CLR_Price_Down;

            painter->setPen(*(TK_COLOR(eColor)));
            QColor fillColor = TK_CLR(eColor);

            r_int32 nXCenter = data.m_nXCenter;

            r_int32 nYOpen = dataToYAxis(dOpen, rectTop, rectBottom, dMin, dMax);
            r_int32 nYHigh = dataToYAxis(dHigh, rectTop, rectBottom, dMin, dMax);
            r_int32 nYLow = dataToYAxis(dLow, rectTop, rectBottom, dMin, dMax);
            r_int32 nYClose = dataToYAxis(dClose, rectTop, rectBottom, dMin, dMax);

            r_int32 nYTop = qMin(nYOpen, nYClose);
            r_int32 nHeight = qMax(1, qAbs(nYOpen - nYClose));

            // ===== K线绘制 =====
            if (nYLow <= nYHigh)
            {
                painter->drawLine(nXCenter, nYHigh, nXCenter, nYHigh + 1);
            }
            else
            {
                painter->drawLine(nXCenter, nYHigh, nXCenter, nYLow);

                if (bRaise)
                {
                    // 阳线: 底部亮红→顶部深红 (光从底部升起)
                    QLinearGradient bodyGrad(0, nYTop, 0, nYTop + nHeight);
                    bodyGrad.setColorAt(0.0, TK_CLR(CLR_Quote_KUpDark));
                    bodyGrad.setColorAt(1.0, TK_CLR(CLR_Quote_KUpLight));
                    painter->setBrush(bodyGrad);
                    painter->setPen(QPen(TK_CLR(eColor), 1));
                    painter->drawRect(nXCenter - nKlineHalfWidth, nYTop,
                        2 * nKlineHalfWidth, nHeight);
                }
                else
                {
                    // 阴线: 底部亮绿→顶部深绿
                    QLinearGradient bodyGrad(0, nYTop, 0, nYTop + nHeight);
                    bodyGrad.setColorAt(0.0, TK_CLR(CLR_Quote_KDnDark));
                    bodyGrad.setColorAt(1.0, TK_CLR(CLR_Quote_KDnLight));
                    painter->setBrush(bodyGrad);
                    painter->setPen(QPen(TK_CLR(eColor), 1));
                    painter->drawRect(nXCenter - nKlineHalfWidth, nYTop,
                        2 * nKlineHalfWidth, nHeight);
                }
            }

            // ===== 最高最低记录 =====
            if (dHigh > dHighValue)
            {
                dHighValue = dHigh;
                nXHighPos = nXCenter;
            }

            if (dLow < dLowValue)
            {
                dLowValue = dLow;
                nXLowPos = nXCenter;
            }
        }

        // =========================
        // 2.5 均线绘制
        // =========================
        drawMALines(painter, rect, closes, dMin, dMax, dRatioX, nStart);

        // =========================
        // 3. 最高/最低标注
        // =========================
        if (size == 0)
            return;

        QPen drawLinePen(TK_CLR(CLR_Price_Up));
        painter->setPen(drawLinePen);

        r_int32 nHighPos = dataToYAxis(dHighValue, rectTop, rectBottom,
            dMin, dMax);

        r_int32 nLowPos = dataToYAxis(dLowValue, rectTop, rectBottom,
            dMin, dMax);

        QString qsHigh = QString::number(dHighValue, 'f', 2);
        QString qsLow = QString::number(dLowValue, 'f', 2);

        r_int32 textH = fm.height();

        // ===== High =====
        r_int32 highTextW = fm.horizontalAdvance(qsHigh);
        r_int32 xHighText = nXHighPos + 9;

        if (xHighText > rect.right() - highTextW)
        {
            xHighText = nXHighPos - 9 - highTextW;
            painter->drawLine(xHighText + highTextW, nHighPos, nXHighPos, nHighPos);
            painter->drawText(xHighText, nHighPos - 2, qsHigh);
        }
        else
        {
            painter->drawLine(nXHighPos, nHighPos, nXHighPos + 8, nHighPos);
            painter->drawText(nXHighPos + 9, nHighPos - 2, qsHigh);
        }

        // ===== Low =====
        r_int32 lowTextW = fm.horizontalAdvance(qsLow);
        r_int32 xLowText = nXLowPos - 9 - lowTextW;

        if (xLowText < 0)
        {
            xLowText = nXLowPos + 9;
            painter->drawLine(nXLowPos, nLowPos, xLowText, nLowPos);
            painter->drawText(xLowText, nLowPos + textH, qsLow);
        }
        else
        {
            painter->drawLine(nXLowPos - 8, nLowPos, nXLowPos, nLowPos);
            painter->drawText(xLowText, nLowPos + textH, qsLow);
        }
    }

    void CKLinePainter::drawMALines(QPainter* painter, const QRect& rect,
        const vector<double>& closes, double dMin, double dMax,
        double dRatioX, r_int32 nStart)
    {
        if (closes.empty())
            return;

        r_int32 nCount = (r_int32)closes.size();
        r_int32 rectTop = rect.top();
        r_int32 rectBottom = rect.bottom();

        std::function<vector<double>(const vector<double>&, r_int32)> computeMA = [](const vector<double>& cls, r_int32 period) -> vector<double> {
            vector<double> ma(cls.size(), 0.0);
            double sum = 0.0;
            for (r_int32 i = 0; i < (r_int32)cls.size(); ++i)
            {
                sum += cls[i];
                if (i >= period) sum -= cls[i - period];
                ma[i] = (i + 1 < period) ? 0.0 : sum / period;
            }
            return ma;
        };

        struct MAConfig { r_int32 period; EThemeColor color; const char* label; };
        MAConfig configs[] = {
            { 5,  CLR_Quote_MA5,        "MA5" },
            { 10, CLR_Quote_MA10,       "MA10" },
            { 20, CLR_Quote_MA20,       "MA20" },
            { 60, CLR_Quote_MA60,       "MA60" },
        };

        painter->setRenderHint(QPainter::Antialiasing, true);

        // 先计算所有图例文字的总宽度，绘制半透明背景
        QFont legendFont = TK_FNT(tkb::FNT_KLineInfo);
        painter->setFont(legendFont);
        QFontMetrics lfm(legendFont);

        r_int32 nLegendX = rect.left() + 8;
        r_int32 nLegendY = rect.top() + 14;
        r_int32 legendPadX = 6;
        r_int32 legendPadY = 3;

        // 计算所有图例文字总宽度
        r_int32 totalTextWidth = 0;
        for (const MAConfig& cfg : configs)
        {
            vector<double> ma = computeMA(closes, cfg.period);
            double lastMA = ma[nCount - 1];
            QString text = QString("%1:%2").arg(cfg.label).arg(lastMA > 0 ? QString::number(lastMA, 'f', 2) : "--");
            totalTextWidth += lfm.horizontalAdvance(text) + 12;
        }

        // 绘制半透明背景框
        r_int32 boxWidth = totalTextWidth + legendPadX * 2;
        r_int32 boxHeight = lfm.height() + legendPadY * 2;
        QColor boxColor(0, 0, 0, 120);
        painter->fillRect(nLegendX - legendPadX, nLegendY - lfm.ascent() - legendPadY,
                          boxWidth, boxHeight, boxColor);

        for (const MAConfig& cfg : configs)
        {
            vector<double> ma = computeMA(closes, cfg.period);
            const QColor* pColor = TK_COLOR(cfg.color);

            // 绘制折线
            QPen maPen(*pColor);
            maPen.setWidthF(1.2);
            painter->setPen(maPen);

            bool bFirst = true;
            QPointF prevPt;
            for (r_int32 i = 0; i < nCount; ++i)
            {
                if (ma[i] <= 0)
                {
                    bFirst = true;
                    continue;
                }
                r_int32 x = rect.left() + (r_int32)(i * dRatioX);
                r_int32 y = dataToYAxis(ma[i], rectTop, rectBottom, dMin, dMax);
                QPointF pt(x, y);
                if (!bFirst)
                    painter->drawLine(prevPt, pt);
                prevPt = pt;
                bFirst = false;
            }

            // 绘制图例文字
            double lastMA = ma[nCount - 1];
            QString text = QString("%1:%2").arg(cfg.label).arg(lastMA > 0 ? QString::number(lastMA, 'f', 2) : "--");
            painter->setPen(*pColor);
            painter->drawText(nLegendX, nLegendY, text);
            nLegendX += lfm.horizontalAdvance(text) + 12;
        }

        painter->setRenderHint(QPainter::Antialiasing, true);
    }

    // =========================================================
    // 分时图绘制: 价格线 + 均价线 + 昨收虚线 + 填充 + 网格
    // =========================================================
    void CKLinePainter::drawTimeShare(QPainter* painter, const QRect& rect,
                                      const vector<tks::CTimeShareKLinePtr>& klines,
                                      const CTradingSessionPtr& ptrSession,
                                      double dPreClose /*= 0.0*/, double dHalfRange /*= 0.0*/)
    {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);

        if (klines.empty())
        {
            painter->setPen(TK_CLR(tkb::CLR_Quote_TabInactive));
            painter->drawText(rect, Qt::AlignCenter, QStringLiteral("暂无数据"));
            painter->restore();
            return;
        }

        r_int32 nCount = (r_int32)klines.size();

        // 昨收价: 优先用传入的缓存值, 其次取分时数据, 最后取首条收盘
        if (dPreClose <= 0)
            dPreClose = klines[0]->m_dPreClose;
        if (dPreClose <= 0)
            dPreClose = klines[0]->m_dClose;

        vector<double> prices(nCount), avgs(nCount), vols(nCount);
        // m_dAmount/m_dVolume 是每分钟值, 需累计求和计算 VWAP (分时均价)
        double dCumAmount = 0;
        double dCumVol = 0;
        for (r_int32 i = 0; i < nCount; ++i)
        {
            const tks::CTimeShareKLinePtr& p = klines[i];
            prices[i] = p->m_dClose;
            vols[i]   = p->m_dVolume;
            dCumAmount += p->m_dAmount;
            dCumVol    += p->m_dVolume;
            // vol单位手需×100转股
            avgs[i] = (dCumVol > 0) ? dCumAmount / (dCumVol * 100.0) : p->m_dClose;
        }

        // 2. Y轴范围: 以昨收为中心, 对称 (优先用传入的缓存值)
        if (dHalfRange <= 0)
        {
            double dMaxDev = 0;
            for (r_int32 i = 0; i < nCount; ++i)
            {
                double dev = qAbs(prices[i] - dPreClose);
                if (dev > dMaxDev) dMaxDev = dev;
            }
            dHalfRange = qMax(dPreClose * 0.02, dMaxDev * 1.1);
        }
        double dLo = dPreClose - dHalfRange;
        double dHi = dPreClose + dHalfRange;
        double dSpan = dHi - dLo;
        if (dSpan <= 0) dSpan = 1.0;

        r_int32 rectTop = rect.top() + 4;
        r_int32 rectBottom = rect.bottom() - 4;
        r_int32 rectHeight = rectBottom - rectTop;
        std::function<double(double)> pToY = [&](double p) {
            return rectBottom - (p - dLo) / dSpan * rectHeight;
        };

        // 交易会话: 总slot数和时间→slot映射 (股票240, 期货含夜盘最多555)
        const r_int32 nTotalSlots = ptrSession ? ptrSession->totalSlots() : 240;
        std::function<r_int32(r_int64)> timeToSlot = [&](r_int64 nTimeMs) -> r_int32 {
            if (ptrSession)
                return ptrSession->timeToSlot(nTimeMs);
            // 回退: A股时段
            QDateTime dt = QDateTime::fromMSecsSinceEpoch(nTimeMs);
            QTime t = dt.time();
            r_int32 nHour = t.hour();
            r_int32 nMin = t.minute();
            if (nHour < 12) {
                r_int32 slot = (nHour - 9) * 60 + (nMin - 30);
                return qBound(0, slot, 119);
            } else {
                r_int32 slot = (nHour - 13) * 60 + nMin + 120;
                return qBound(120, slot, nTotalSlots - 1);
            }
        };
        std::function<double(r_int32)> iToX = [&](r_int32 i) {
            r_int32 slot = timeToSlot(klines[i]->m_nTime);
            return rect.left() + (double)slot / (nTotalSlots - 1) * rect.width();
        };

        // 3. 网格由 CKLineGraphWidget::drawGrid 统一绘制，此处不再重复

        // 4. 昨收虚线
        r_int32 yPre = (r_int32)(pToY(dPreClose) + 0.5);
        QPen penPre(TK_CLR(CLR_Quote_RefLine), 0.5, Qt::DashLine);
        painter->setPen(penPre);
        painter->drawLine(rect.left(), yPre, rect.right(), yPre);

        // 5. 填充区域 — 以昨收线为分隔: 上方涨色渐变, 下方跌色渐变, 越靠近昨收线越淡
        QPainterPath fillPath;
        fillPath.moveTo(iToX(0), yPre);
        for (r_int32 i = 0; i < nCount; ++i)
            fillPath.lineTo(iToX(i), pToY(prices[i]));
        fillPath.lineTo(iToX(nCount - 1), yPre);
        fillPath.closeSubpath();

        painter->setPen(Qt::NoPen);

        // 上半部分 (涨色): clip到昨收线以上
        QColor upColor = TK_CLR(CLR_Price_Up);
        painter->save();
        painter->setClipRect(rect.left(), rectTop, rect.width(), yPre - rectTop);
        QLinearGradient gradUp(0, rectTop, 0, yPre);
        gradUp.setColorAt(0.0, QColor(upColor.red(), upColor.green(), upColor.blue(), 130));
        gradUp.setColorAt(1.0, QColor(upColor.red(), upColor.green(), upColor.blue(), 30));
        painter->setBrush(gradUp);
        painter->drawPath(fillPath);
        painter->restore();

        // 下半部分 (跌色): clip到昨收线以下
        QColor dnColor = TK_CLR(CLR_Price_Down);
        painter->save();
        painter->setClipRect(rect.left(), yPre, rect.width(), rectBottom - yPre);
        QLinearGradient gradDn(0, yPre, 0, rectBottom);
        gradDn.setColorAt(0.0, QColor(dnColor.red(), dnColor.green(), dnColor.blue(), 30));
        gradDn.setColorAt(1.0, QColor(dnColor.red(), dnColor.green(), dnColor.blue(), 130));
        painter->setBrush(gradDn);
        painter->drawPath(fillPath);
        painter->restore();

        // 6. 均价线
        QPen penAvg(TK_CLR(CLR_Quote_TsAvg), 1);
        painter->setPen(penAvg);
        painter->setBrush(Qt::NoBrush);
        QPainterPath avgPath;
        avgPath.moveTo(iToX(0), pToY(avgs[0]));
        for (r_int32 i = 1; i < nCount; ++i)
            avgPath.lineTo(iToX(i), pToY(avgs[i]));
        painter->drawPath(avgPath);

        // 7. 价格线
        QPen penPrice(TK_CLR(CLR_Quote_TsPrice), 1);
        painter->setPen(penPrice);
        QPainterPath pricePath;
        pricePath.moveTo(iToX(0), pToY(prices[0]));
        for (r_int32 i = 1; i < nCount; ++i)
            pricePath.lineTo(iToX(i), pToY(prices[i]));
        painter->drawPath(pricePath);

        painter->restore();
    }

}