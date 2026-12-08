#include "CTradingSession.h"
#include "CStockTradingSession.h"
#include "CFutureTradingSession.h"
#include <quoter/QuoteMeta.h>
#include <DataCenter/CInstrumentCenter.h>
#include <QTime>

namespace tkb
{
    // 分钟数 → slot索引 (遍历所有段)
    r_int32 CTradingSession::slotFromMinutes(r_int32 nMinutes) const
    {
        for (const SSessionSegment& seg : m_segments)
        {
            if (seg.m_bCrossesMidnight)
            {
                // 跨午夜: 例如 21:00-02:30 → nMinutes >= 1260 OR nMinutes <= 150
                if (nMinutes >= seg.m_nStartMin || nMinutes <= seg.m_nEndMin)
                {
                    r_int32 offset = (nMinutes >= seg.m_nStartMin)
                        ? (nMinutes - seg.m_nStartMin)
                        : (1440 - seg.m_nStartMin + nMinutes);
                    // 末尾边界: 不超过段的最大 slot
                    r_int32 maxOffset = seg.m_nEndMin - seg.m_nStartMin + (1440 - seg.m_nStartMin) - 1;
                    // 简化: 用段总分钟数-1
                    r_int32 segMinutes = (1440 - seg.m_nStartMin) + seg.m_nEndMin;
                    return seg.m_nSlotOffset + qMin(offset, segMinutes - 1);
                }
            }
            else
            {
                // 正常段: startMin <= nMinutes <= endMin (含末尾边界)
                if (nMinutes >= seg.m_nStartMin && nMinutes <= seg.m_nEndMin)
                {
                    r_int32 offset = qMin(nMinutes - seg.m_nStartMin, seg.m_nEndMin - seg.m_nStartMin - 1);
                    return seg.m_nSlotOffset + offset;
                }
            }
        }
        return -1;
    }

    // 时间(ms时间戳) → slot索引
    r_int32 CTradingSession::timeToSlot(r_int64 nTimeMs) const
    {
        QDateTime dt = QDateTime::fromMSecsSinceEpoch(nTimeMs);
        QTime t = dt.time();
        r_int32 nMinutes = t.hour() * 60 + t.minute();
        r_int32 slot = slotFromMinutes(nMinutes);
        if (slot < 0)
            return 0;  // 不在任何交易段内, 回退到起始 (不返回-1, 避免负坐标)
        return qBound(0, slot, m_nTotalSlots - 1);
    }

    // 工厂: 根据市场和合约代码创建对应的交易会话
    CTradingSessionPtr createTradingSession(const string& strMarket, r_uint64 uKey)
    {
        if (isFutureMarket(strMarket))
        {
            tks::CFutureInstrumentDetailPtr ptrFut = tkd::CInstrumentCenter::instance()->getFutureInstrument(uKey);
            bool bNight = ptrFut ? ptrFut->m_bNightFuture : false;
            return boost::make_shared<CFutureTradingSession>(strMarket, bNight);
        }
        // 港股/期权在此扩展 else if 分支, 不修改现有类
        return boost::make_shared<CStockTradingSession>();
    }
}
