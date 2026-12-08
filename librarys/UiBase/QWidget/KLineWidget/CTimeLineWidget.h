/****************************************************************************
 *  @brief  ：X轴  时间轴
 *  @author  hxp
 *  @date   : 2026.04.01
 *  @notices：
 *     - 1.0：负责时间轴的绘制
 ****************************************************************************/

#ifndef __TKB_LIBRARY_KLINEWIDGET_CTIMELINEWIDGET_H__
#define __TKB_LIBRARY_KLINEWIDGET_CTIMELINEWIDGET_H__

#include <QWidget/BaseWidget/CWidget.h>
#include <Quote/tks_QuoteStructs_Def.h>
#include "CKLineGraphWidget.h"
#include "CTradingSession.h"

namespace tkb
{
    const r_int32 C_KLINE_DEFAULT_WIDTH = 8;
    const r_int32 C_KLINE_DEFAULT_MARGIN = 2;
    const r_int32 X_AXIS_UNITS[] = { 60, 120, 300, 600, 900, 1800, 3600, 7200, 14400, 21600, 43200, 64800, 86400 }; // x轴自适应时间间隔(单位：秒)

    enum TimeLevel {
        LEVEL_MIN = 0,
        LEVEL_DAY = 1,
        LEVEL_MONTH = 2,
        LEVEL_YEAR = 3
    };

    enum FormulaPeriod
    {
        F_DAY = 86400,       //日线
        F_MONTH = 2592000,     //月线
        F_YEAR = 31536000,    //年线
    };

    struct TimeTick
    {
        r_int32 x;
        QString text;
        TimeLevel level;
        QDateTime dt;
    };

    TK_CLS_PTR_DECL(CTimeLineWidgetPrivate);

    // 前项声明

    class DLL_TRANS_KLINEWIDGET CTimeLineWidget : public tkb::CWidget
    {
        TK_CLS_IMPL_DECL(CTimeLineWidgetPrivate, tkb::CWidget);
    public:
        CTimeLineWidget(QWidget* parent = nullptr);
        virtual ~CTimeLineWidget();

        void setKLineMode(EKLineMode mode);
        void setStockKey(r_uint64 uKey);
        void setVisibleRange(r_int64 nMin, r_int64 nMax);
        void setTradingSession(const CTradingSessionPtr& ptrSession);

    protected:
        virtual void paintEvent(QPaintEvent* e) override;
        virtual void resizeEvent(QResizeEvent* e) override;

        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual bool handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam);

        void createUi();
        void drawTimeline();
        void recalcAxisUnit();
        void buildTimeTicks(QVector<TimeTick>& ticks, r_int32 start, r_int32 end, r_int32 unit);
        void resolveOverlap(QVector<TimeTick>& ticks, r_int32 minSpace);
        void drawTicks(QPainter* p, const QVector<TimeTick>& ticks);

        r_int32 calcUnit(r_int32 nTextWidth, r_int32 nPixelWidth, r_int32 nCount);
        r_int32 getXAxisByIndex(r_int32 idx, r_int32 nStart = -1, r_int32 nEnd = -1);
        TimeLevel calcLevel(const QDateTime& prev, const QDateTime& cur);
        QDateTime getDateTimeByIndex(r_int32 idx)const;
        void onRefreshTick();

    private:
        QTimer* m_pRefreshTimer;
        bool m_bDataDirty;
    }; // class CTimeLineWidget
} // namespace tkb
#endif // __TKB_LIBRARY_KLINEWIDGET_CTIMELINEWIDGET_H__
