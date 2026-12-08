#include "CFutureTradingSession.h"
#include <quoter/QuoteMeta.h>
#include <QTime>

namespace tkb
{
    CFutureTradingSession::CFutureTradingSession(const string& strExchange, bool bNightFuture)
        : m_bNightFuture(bNightFuture)
    {
        if (strExchange == MARKET_CFFEX)
        {
            buildCFFEX();
        }
        else if (strExchange == MARKET_SHFE || strExchange == MARKET_INE)
        {
            buildSHFE_INE(bNightFuture);
        }
        else // DCE, CZCE, GFEX
        {
            buildDCE_CZCE_GFEX(bNightFuture);
        }
    }

    void CFutureTradingSession::buildCFFEX()
    {
        // 中金所: 09:30-11:30, 13:00-15:00 (无夜盘, 同A股)
        m_segments.append(SSessionSegment(570, 690, 0, false));     // 09:30-11:30, offset=0
        m_segments.append(SSessionSegment(780, 900, 120, false));   // 13:00-15:00, offset=120
        m_nTotalSlots = 240;
    }

    void CFutureTradingSession::buildSHFE_INE(bool bNight)
    {
        r_int32 offset = 0;
        if (bNight)
        {
            // 夜盘: 21:00-02:30 (跨午夜, 330分钟)
            m_segments.append(SSessionSegment(1260, 150, 0, true));
            offset = 330;
        }
        // 日盘: 09:00-10:15(75min), 10:30-11:30(60min), 13:30-15:00(90min)
        m_segments.append(SSessionSegment(540, 615, offset, false));        // 09:00-10:15
        m_segments.append(SSessionSegment(630, 690, offset + 75, false));   // 10:30-11:30
        m_segments.append(SSessionSegment(810, 900, offset + 135, false));  // 13:30-15:00
        m_nTotalSlots = offset + 225;
    }

    void CFutureTradingSession::buildDCE_CZCE_GFEX(bool bNight)
    {
        r_int32 offset = 0;
        if (bNight)
        {
            // 夜盘: 21:00-23:30 (不跨午夜, 150分钟)
            m_segments.append(SSessionSegment(1260, 1410, 0, false));
            offset = 150;
        }
        // 日盘: 09:00-10:15(75min), 10:30-11:30(60min), 13:30-15:00(90min)
        m_segments.append(SSessionSegment(540, 615, offset, false));        // 09:00-10:15
        m_segments.append(SSessionSegment(630, 690, offset + 75, false));   // 10:30-11:30
        m_segments.append(SSessionSegment(810, 900, offset + 135, false));  // 13:30-15:00
        m_nTotalSlots = offset + 225;
    }

    QVector<STimeTick> CFutureTradingSession::fixedTicks() const
    {
        QVector<STimeTick> ticks;

        // 遍历所有slot, 在 :00 和 :30 分钟边界生成标签
        for (r_int32 idx = 0; idx < m_nTotalSlots; ++idx)
        {
            QDateTime dt = dateTimeByIndex(idx);
            if (!dt.isValid())
                continue;

            r_int32 min = dt.time().minute();
            if (min == 0 || min == 30)
            {
                STimeTick t;
                t.nIdx = idx;
                t.sText = dt.toString("hh:mm");
                ticks.append(t);
            }
        }

        // 确保最后一个slot有标签
        if (ticks.isEmpty() || ticks.last().nIdx != m_nTotalSlots - 1)
        {
            QDateTime dt = dateTimeByIndex(m_nTotalSlots - 1);
            if (dt.isValid())
            {
                STimeTick t;
                t.nIdx = m_nTotalSlots - 1;
                t.sText = dt.toString("hh:mm");
                ticks.append(t);
            }
        }

        return ticks;
    }

    QDateTime CFutureTradingSession::dateTimeByIndex(r_int32 idx) const
    {
        if (idx < 0 || idx >= m_nTotalSlots)
            return QDateTime();

        for (const SSessionSegment& seg : m_segments)
        {
            if (idx >= seg.m_nSlotOffset && idx < seg.m_nSlotOffset + seg.m_nSlotCount)
            {
                r_int32 offsetInSeg = idx - seg.m_nSlotOffset;
                r_int32 totalMin = seg.m_nStartMin + offsetInSeg;
                QDate date = QDate::currentDate();

                if (seg.m_bCrossesMidnight)
                {
                    if (totalMin < 1440)
                    {
                        // 21:00-23:59 → 前一天
                        date = date.addDays(-1);
                    }
                    else
                    {
                        // 00:00-02:30 → 当天
                        totalMin -= 1440;
                    }
                }
                else if (seg.m_nStartMin >= 1260) // 夜盘 21:00+ 且不跨午夜
                {
                    date = date.addDays(-1);
                }

                return QDateTime(date, QTime(totalMin / 60, totalMin % 60));
            }
        }

        return QDateTime();
    }
}
