#include "CTimeLineWidget.h"
#include "CKLineDataModel.h"
#include <QWidget/BaseWidget/CWidgetList.h>
#include <UiResource/CThemeManager.h>
#include <DataCenter/CInstrumentCenter.h>
#include <QPointer>
#include <QTimer>
#include "CTradingSession.h"

namespace tkb
{
    /************************************************************************/
    /* class CTimeLineWidgetPrivate                                            */
    /************************************************************************/
    class CTimeLineWidgetPrivate
    {
    public:
        CTimeLineWidgetPrivate(CTimeLineWidget* _this)
            : impl(_this)
            , m_qModel(CKLineDataModelQtr())
            , m_nKLineWidth(C_KLINE_DEFAULT_WIDTH)
            , m_nKLineMargin(C_KLINE_DEFAULT_MARGIN)
            , m_nMinDspIndex(0)
            , m_nMaxDspIndex(0)  // 0=自动查询实际数据条数
            , m_nPeriod(F_DAY)
            , m_nGridCount(5)
            , m_nKLineMode(KLINE_MODE_TIMESHARE)  // 默认分时
        {

        }

        CTimeLineWidget*                               impl;
        CKLineDataModelQtr                          m_qModel;
        tkb::CPixmap                                m_axisPixmap;
        QSharedPointer<QFontMetrics>                m_axisMetrics;
        r_int8                                      m_nKLineWidth;
        r_int8                                      m_nKLineMargin;
        r_int64                                     m_nMinDspIndex;
        r_int64                                     m_nMaxDspIndex;
        r_int64                                     m_nPeriod;
        r_int32                                     m_nGridCount;
        EKLineMode                                  m_nKLineMode;
        r_uint64                                    m_uStockKey;
        CTradingSessionPtr                          m_ptrSession;
        boost::signals2::connection                 m_dailyConn;
    };


    /************************************************************************/
    /* class CTimeLineWidget                                                   */
    /************************************************************************/
    CTimeLineWidget::CTimeLineWidget(QWidget* parent /*= nullptr*/)
        : Super("kline_widget", parent)
        , m_pRefreshTimer(nullptr)
        , m_bDataDirty(false)
    {
        // 显式深色底: 布局拉伸时先按本控件底色填充, 避免默认浅色闪白
        setBackgroundColor(tkb::CLR_Quote_Canvas);
        impl = boost::make_shared<CTimeLineWidgetPrivate>(this);
        impl->m_axisMetrics = QSharedPointer<QFontMetrics>::create(TK_FNT(FNT_KLineAxis));

        createUi();

        m_pRefreshTimer = new QTimer(this);
        m_pRefreshTimer->setInterval(500);
        m_pRefreshTimer->setSingleShot(false);
        connect(m_pRefreshTimer, &QTimer::timeout, this, &CTimeLineWidget::onRefreshTick);

        // 日线数据到达时重绘时间轴 (切换到日线后数据异步到达, 需通知时间轴更新)
        impl->m_dailyConn = tkd::CInstrumentCenter::instance()->connectDailyKLineChanged(
            [this](r_uint64 uKey) {
                if (uKey != impl->m_uStockKey) return;
                if (KLINE_MODE_TIMESHARE == impl->m_nKLineMode) return;
                QPointer<CTimeLineWidget> pThis(this);
                QMetaObject::invokeMethod(this, [pThis]() {
                    if (!pThis) return;
                    r_int32 nActual = tkd::CInstrumentCenter::instance()->getKLineCount(pThis->impl->m_uStockKey);
                    if (nActual > 0)
                    {
                        pThis->impl->m_nMaxDspIndex = nActual;
                        pThis->impl->m_axisPixmap.makeRedraw();
                        pThis->update();
                    }
                }, Qt::QueuedConnection);
            });
    }

    CTimeLineWidget::~CTimeLineWidget()
    {

    }

    void CTimeLineWidget::onRefreshTick()
    {
        if (m_bDataDirty)
        {
            m_bDataDirty = false;
            update();
        }
        else
        {
            if (m_pRefreshTimer) m_pRefreshTimer->stop();
        }
    }

    void CTimeLineWidget::setKLineMode(EKLineMode mode)
    {
        impl->m_nKLineMode = mode;
        impl->m_nMinDspIndex = 0;
        impl->m_nMaxDspIndex = (mode == KLINE_MODE_TIMESHARE)
            ? (impl->m_ptrSession ? impl->m_ptrSession->maxDspIndex() : 240)
            : 0;  // 分时用session, 日线=自动查询
        impl->m_nPeriod = (mode == KLINE_MODE_TIMESHARE) ? 0 : F_DAY;
        if (!impl->m_axisPixmap.isNull())
        {
            impl->m_axisPixmap.makeRedraw();
        }
        update();
    }

    void CTimeLineWidget::setVisibleRange(r_int64 nMin, r_int64 nMax)
    {
        impl->m_nMinDspIndex = nMin;
        impl->m_nMaxDspIndex = nMax;
        if (!impl->m_axisPixmap.isNull())
        {
            impl->m_axisPixmap.makeRedraw();
        }
        update();
    }

    void CTimeLineWidget::setStockKey(r_uint64 uKey)
    {
        impl->m_uStockKey = uKey;
        impl->m_nMinDspIndex = 0;
        impl->m_nMaxDspIndex = (KLINE_MODE_TIMESHARE == impl->m_nKLineMode)
            ? (impl->m_ptrSession ? impl->m_ptrSession->maxDspIndex() : 240)
            : 0;  // 分时用session, 日线=自动
        if (!impl->m_axisPixmap.isNull())
        {
            impl->m_axisPixmap.makeRedraw();
        }
        update();
    }

    void CTimeLineWidget::setTradingSession(const CTradingSessionPtr& ptrSession)
    {
        impl->m_ptrSession = ptrSession;
        if (KLINE_MODE_TIMESHARE == impl->m_nKLineMode && ptrSession)
        {
            impl->m_nMaxDspIndex = ptrSession->maxDspIndex();
        }
        if (!impl->m_axisPixmap.isNull())
        {
            impl->m_axisPixmap.makeRedraw();
        }
        update();
    }

    void CTimeLineWidget::paintEvent(QPaintEvent* e)
    {
        Super::paintEvent(e);

        QPainter painter(this);
        painter.setRenderHint(QPainter::TextAntialiasing, true);

        if (!impl->m_axisPixmap.isNull())
        {
            if (impl->m_axisPixmap.redraw())
            {
                drawTimeline();
            }
            painter.drawPixmap(0, 0, impl->m_axisPixmap);
        }
    }

    void CTimeLineWidget::resizeEvent(QResizeEvent* e)
    {
        Super::resizeEvent(e);

        const qreal dpr = devicePixelRatioF();
        impl->m_axisPixmap = tkb::CPixmap(width() * dpr, height() * dpr);
        impl->m_axisPixmap.setDevicePixelRatio(dpr);
        impl->m_axisPixmap.makeRedraw();
    }

    bool CTimeLineWidget::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        return Super::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    bool CTimeLineWidget::handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam)
    {
        return true;
    }

    void CTimeLineWidget::createUi()
    {

    }

    void CTimeLineWidget::drawTimeline()
    {
        r_int64 nMinIdx = impl->m_nMinDspIndex;
        r_int64 nMaxIdx = impl->m_nMaxDspIndex;

        // 日线自动模式: 从 CInstrumentCenter 查询实际数据条数
        if (KLINE_MODE_TIMESHARE != impl->m_nKLineMode && nMaxIdx <= 0 && impl->m_uStockKey != 0)
        {
            r_int32 nActual = tkd::CInstrumentCenter::instance()->getKLineCount(impl->m_uStockKey);
            if (nActual > 0)
                nMaxIdx = nActual;
        }

        if (nMaxIdx <= nMinIdx)
        {
            return;
        }

        QPainter painter(&impl->m_axisPixmap);
        painter.fillRect(0, 0, width(), height(), TK_CLR(tkb::CLR_Quote_Canvas));

        const QFont* fnt = TK_FONT(FNT_KLineAxis);
        painter.setFont(*fnt);

        QFontMetrics metrics(*fnt);
        r_int32 nTextWidth = metrics.horizontalAdvance("0000-00-00");
        r_int32 nUnit = calcUnit(nTextWidth, width(), (r_int32)(nMaxIdx - nMinIdx));

        QVector<TimeTick> ticks;
        buildTimeTicks(ticks, (r_int32)nMinIdx, (r_int32)nMaxIdx, nUnit);
        if (KLINE_MODE_TIMESHARE != impl->m_nKLineMode)
            resolveOverlap(ticks, nTextWidth);

        drawTicks(&painter, ticks);

        impl->m_axisPixmap.resetRedraw();
    }

    void CTimeLineWidget::recalcAxisUnit()
    {
        r_int64 nDelta = impl->m_nMaxDspIndex - impl->m_nMinDspIndex;
        r_int32 nTextWidth = impl->m_axisMetrics->horizontalAdvance("00:00") + impl->m_axisMetrics->height() * 2;
        for (r_int32 nUnit : X_AXIS_UNITS)
        {
            r_int32 nCount = nDelta / nUnit;
            if (nTextWidth * nCount < width())
            {
                break;
            }
        }
    }

    void CTimeLineWidget::buildTimeTicks(QVector<TimeTick>& ticks, r_int32 start, r_int32 end, r_int32 unit)
    {
        // 分时模式: 使用交易会话的时间标签
        if (KLINE_MODE_TIMESHARE == impl->m_nKLineMode)
        {
            if (impl->m_ptrSession)
            {
                QVector<STimeTick> sessionTicks = impl->m_ptrSession->fixedTicks();
                for (const STimeTick& st : sessionTicks)
                {
                    if (st.nIdx < start || st.nIdx > end)
                        continue;
                    TimeTick t;
                    t.x = getXAxisByIndex(st.nIdx, start, end);
                    t.text = st.sText;
                    t.level = LEVEL_MIN;
                    t.dt = impl->m_ptrSession->dateTimeByIndex(st.nIdx);
                    ticks.push_back(t);
                }
                return;
            }
            // 回退: A股固定标签
            struct FixedTick { r_int32 idx; const char* text; };
            static const FixedTick fixedTicks[] = {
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
            for (const FixedTick& ft : fixedTicks)
            {
                if (ft.idx < start || ft.idx > end)
                    continue;
                TimeTick t;
                t.x = getXAxisByIndex(ft.idx, start, end);
                t.text = ft.text;
                t.level = LEVEL_MIN;
                t.dt = getDateTimeByIndex(ft.idx);
                ticks.push_back(t);
            }
            return;
        }

        // 日线模式: 默认按天显示 (MM-dd), 不在年/月边界切换为年/月格式
        QDateTime prev;

        for (r_int32 i = start; i <= end; i += unit)
        {
            QDateTime cur = getDateTimeByIndex(i);
            if (!cur.isValid())
                continue;

            // 日线坐标轴统一用 LEVEL_DAY 格式 (MM-dd)
            TimeLevel level = LEVEL_DAY;

            TimeTick t;
            t.x = getXAxisByIndex(i, start, end);
            t.dt = cur;
            t.level = level;

            switch (level)
            {
            case LEVEL_YEAR:
                t.text = cur.toString("yyyy");
                break;
            case LEVEL_MONTH:
                t.text = cur.toString("yyyy-MM");
                break;
            case LEVEL_DAY:
                t.text = cur.toString("MM-dd");
                break;
            case LEVEL_MIN:
                t.text = cur.toString("hh:mm");
                break;
            }

            ticks.push_back(t);
            prev = cur;
        }
    }

    void CTimeLineWidget::resolveOverlap(QVector<TimeTick>& ticks, r_int32 minSpace)
    {
        for (r_int32 i = 1; i < ticks.size();)
        {
            if (ticks[i].x - ticks[i - 1].x < minSpace)
            {
                if (ticks[i].level >= ticks[i - 1].level)
                    ticks.remove(i - 1);
                else
                    ticks.remove(i);
            }
            else
            {
                ++i;
            }
        }
    }

    void CTimeLineWidget::drawTicks(QPainter* p, const QVector<TimeTick>& ticks)
    {
        p->setPen(TK_CLR(tkb::CLR_Quote_SepLight));
        p->drawLine(0, 0, width(), 0);

        QFontMetrics fm = p->fontMetrics();

        for (r_int32 i = 0; i < ticks.size(); ++i)
        {
            const TimeTick& t = ticks[i];

            // 短刻度线（顶部8px），不贯穿整个时间轴区域
            p->setPen(TK_CLR(tkb::CLR_Quote_TabInactive));
            p->drawLine(t.x, 0, t.x, 8);

            p->setPen(TK_CLR(tkb::CLR_Quote_TsPre));
            r_int32 textWidth = fm.horizontalAdvance(t.text);
            r_int32 textX = t.x - textWidth / 2;
            textX = qMax(0, textX);
            textX = qMin(width() - textWidth, textX);
            p->drawText(textX, height() - 2, t.text);
        }
    }

    r_int32 CTimeLineWidget::calcUnit(r_int32 nTextWidth, r_int32 nPixelWidth, r_int32 nCount)
    {
        double dRatio = nPixelWidth * 1.0 / (nCount + 1);
        r_int32 nUnit = qCeil(nTextWidth * 1.0 / dRatio);
        return qMax(1, nUnit);
    }

    TimeLevel CTimeLineWidget::calcLevel(const QDateTime& prev, const QDateTime& cur)
    {
        if (prev.date().year() != cur.date().year())
            return LEVEL_YEAR;
        if (prev.date().month() != cur.date().month())
            return LEVEL_MONTH;
        if (prev.date().day() != cur.date().day())
            return LEVEL_DAY;
        return LEVEL_MIN;
    }

    r_int32 CTimeLineWidget::getXAxisByIndex(r_int32 idx, r_int32 nStart /*= -1*/, r_int32 nEnd /*= -1*/)
    {
        if (nEnd == -1)
        {
            nEnd = impl->m_nMaxDspIndex > 0 ? impl->m_nMaxDspIndex : idx;
        }

        if (nStart == -1)
        {
            nStart = impl->m_nMinDspIndex;
        }

        if (idx < 0)
        {
            return -1;
        }

        r_int32 nSub = nEnd - nStart;
        if (nSub <= 0)
        {
            return 0;
        }

        double dRatioX = width() * 1.0 / (nSub + 1);
        r_int32 nWidth = qMax<r_int32>((r_int32)(dRatioX * 0.35), 0);
        return (r_int32)(dRatioX * (idx - nStart)) + nWidth;
    }

    QDateTime CTimeLineWidget::getDateTimeByIndex(r_int32 idx) const
    {
        // 使用当前合约 key 查询 K 线数据 (修复原硬编码 "SZ","000056" 的 bug)
        const map<r_int32, tks::CDailyKLinePtr>& klines = tkd::CInstrumentCenter::instance()->getKLine(impl->m_uStockKey);
        vector<r_int32> dates = tku::keys(klines);
        if (dates.size() > idx)
        {
            r_int32 year = dates[idx] / 10000;
            r_int32 month = (dates[idx] / 100) % 100;
            r_int32 day = dates[idx] % 100;

            return QDateTime(QDate(year, month, day), QTime());
        }

        // Mock 数据
        if (KLINE_MODE_TIMESHARE == impl->m_nKLineMode)
        {
            // 分时: 使用交易会话的时间映射
            if (impl->m_ptrSession)
                return impl->m_ptrSession->dateTimeByIndex(idx);
            // 回退: A股时段 09:30 开始, 240 根
            QDate today = QDate::currentDate();
            if (idx < 120)
                return QDateTime(today, QTime(9, 30).addSecs(idx * 60));
            else
                return QDateTime(today, QTime(13, 0).addSecs((idx - 120) * 60));
        }
        else
        {
            // 日线: 从今天往前推
            QDateTime now = QDateTime::currentDateTime();
            r_int32 nMaxIdx = impl->m_nMaxDspIndex > 0 ? (r_int32)impl->m_nMaxDspIndex : 80;
            return now.addDays(-(nMaxIdx - idx));
        }
    }

}