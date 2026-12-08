/****************************************************************************
 *  @brief  ：交易会话抽象基类 — 隔离股票/期货/港股/期权等不同交易时段
 *  @author  hxp
 *  @date   : 2026.12.07
 *  @notices：
 *     - 1.0：CTradingSession 抽象基类 + 工厂函数
 ****************************************************************************/

#ifndef __TKB_LIBRARY_KLINEWIDGET_CTRADINGSESSION_H__
#define __TKB_LIBRARY_KLINEWIDGET_CTRADINGSESSION_H__

#include <utils/Func/CTypes.h>
#include <QDateTime>
#include <QVector>
#include <QString>
#include <boost/shared_ptr.hpp>

namespace tkb
{
    // 交易时段段定义
    struct SSessionSegment
    {
        r_int32 m_nStartMin;        // 开始时间(分钟, 0-1439)
        r_int32 m_nEndMin;          // 结束时间(分钟, 0-1439; 跨午夜时 endMin < startMin)
        r_int32 m_nSlotOffset;      // 该段在总slot中的起始偏移
        r_int32 m_nSlotCount;       // 该段的slot数量(分钟数)
        bool    m_bCrossesMidnight; // 是否跨午夜

        SSessionSegment()
            : m_nStartMin(0), m_nEndMin(0), m_nSlotOffset(0), m_nSlotCount(0), m_bCrossesMidnight(false) {}

        SSessionSegment(r_int32 nStart, r_int32 nEnd, r_int32 nOffset, bool bCross)
            : m_nStartMin(nStart), m_nEndMin(nEnd), m_nSlotOffset(nOffset), m_bCrossesMidnight(bCross)
        {
            m_nSlotCount = bCross ? (1440 - nStart + nEnd) : (nEnd - nStart);
        }
    };

    // 时间刻度标签 (分时模式X轴用)
    struct STimeTick
    {
        r_int32 nIdx;   // slot索引
        QString sText;  // 显示文本 (hh:mm)
    };

    // 交易会话抽象基类
    class CTradingSession
    {
    public:
        virtual ~CTradingSession() {}

        // 总slot数 (A股240, 期货视交易所而定)
        r_int32 totalSlots() const { return m_nTotalSlots; }

        // 最大显示索引 (用于时间轴 m_nMaxDspIndex)
        r_int32 maxDspIndex() const { return m_nTotalSlots; }

        // 时间(ms时间戳) → slot索引, 返回-1如果不在任何交易段内
        r_int32 timeToSlot(r_int64 nTimeMs) const;

        // 固定时间刻度标签 (分时模式用)
        virtual QVector<STimeTick> fixedTicks() const = 0;

        // slot索引 → QDateTime (用于时间轴和十字光标)
        virtual QDateTime dateTimeByIndex(r_int32 idx) const = 0;

    protected:
        QVector<SSessionSegment> m_segments;
        r_int32 m_nTotalSlots = 0;

        // 分钟数 → slot索引 (遍历所有段, 返回-1如果不在任何段内)
        r_int32 slotFromMinutes(r_int32 nMinutes) const;
    };

    using CTradingSessionPtr = boost::shared_ptr<CTradingSession>;

    // 工厂: 根据市场和合约代码创建对应的交易会话
    DLL_TRANS_KLINEWIDGET CTradingSessionPtr createTradingSession(const string& strMarket, r_uint64 uKey);
}

#endif // __TKB_LIBRARY_KLINEWIDGET_CTRADINGSESSION_H__
