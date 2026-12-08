#include "CStockTradingSession.h"
#include <QTime>

namespace tkb
{
    CStockTradingSession::CStockTradingSession()
    {
        // 上午: 9:30-11:30 (570-690, 120分钟)
        m_segments.append(SSessionSegment(570, 690, 0, false));
        // 下午: 13:00-15:00 (780-900, 120分钟, offset=120)
        m_segments.append(SSessionSegment(780, 900, 120, false));
        m_nTotalSlots = 240;
    }

    QVector<STimeTick> CStockTradingSession::fixedTicks() const
    {
        QVector<STimeTick> ticks;
        static const struct { r_int32 idx; const char* text; } fixed[] = {
            { 0,   "09:30" },
            { 30,  "10:00" },
            { 60,  "10:30" },
            { 90,  "11:00" },
            { 120, "13:00" },
            { 150, "13:30" },
            { 180, "14:00" },
            { 210, "14:30" },
            { 239, "15:00" },
        };
        for (const auto& ft : fixed)
        {
            STimeTick t;
            t.nIdx = ft.idx;
            t.sText = ft.text;
            ticks.append(t);
        }
        return ticks;
    }

    QDateTime CStockTradingSession::dateTimeByIndex(r_int32 idx) const
    {
        QDate today = QDate::currentDate();
        if (idx < 120)
            return QDateTime(today, QTime(9, 30).addSecs(idx * 60));
        else
            return QDateTime(today, QTime(13, 0).addSecs((idx - 120) * 60));
    }
}
