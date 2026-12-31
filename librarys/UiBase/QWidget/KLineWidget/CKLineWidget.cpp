#include "CKLineWidget.h"
#include "CKLineGraphWidget.h"
#include "CKLineDef.h"
#include "CKLineDataModel.h"
#include <QWidget/BaseWidget/CWidgetList.h>
#include <UiResource/CThemeManager.h>
#include <DataCenter/CInstrumentCenter.h>
#include <quoter/QuoteMeta.h>
#include <quoter/QuoteFunc.h>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QCursor>
#include <QPointer>
#include <QTimer>
#include <QDateTime>

namespace tkb
{
    /************************************************************************/
    /* class CVolumeWidget                                                  */
    /************************************************************************/
    class CVolumeWidget : public tkb::CWidget
    {
    public:
        CVolumeWidget(QWidget* parent = nullptr)
            : tkb::CWidget("volume_widget", parent)
            , m_uStockKey(0)
            , m_nKLineMode(KLINE_MODE_TIMESHARE)  // 默认分时
            , m_nVisibleBars(0)
            , m_bCrossVisible(false)
        {
            m_crossPos = QPoint(-1, -1);
            setMouseTracking(true);

            m_pRefreshTimer = new QTimer(this);
            m_pRefreshTimer->setInterval(500);
            m_pRefreshTimer->setSingleShot(false);
            connect(m_pRefreshTimer, &QTimer::timeout, this, &CVolumeWidget::onRefreshTick);

            m_dailyConn = tkd::CInstrumentCenter::instance()->connectDailyKLineChanged(
                [this](r_uint64 uKey) {
                    if (uKey != m_uStockKey) return;
                    QPointer<CVolumeWidget> pThis(this);
                    QMetaObject::invokeMethod(this, [pThis]() {
                        if (pThis) {
                            pThis->m_dailyCache = tkd::CInstrumentCenter::instance()->getKLine(pThis->m_uStockKey);
                            pThis->update();
                        }
                    }, Qt::QueuedConnection);
                });

            m_timeShareConn = tkd::CInstrumentCenter::instance()->connectTimeShareKLine(
                [this](r_uint64 uKey, const string&, const string&) {
                    if (uKey != m_uStockKey) return;
                    QPointer<CVolumeWidget> pThis(this);
                    QMetaObject::invokeMethod(this, [pThis]() {
                        if (pThis) {
                            pThis->m_timeShareCache = tkd::CInstrumentCenter::instance()->getTimeShareKLine(pThis->m_uStockKey);
                            pThis->update();
                        }
                    }, Qt::QueuedConnection);
                });
        }

        virtual ~CVolumeWidget() {}

        void setStockKey(r_uint64 uKey)
        {
            m_uStockKey = uKey;
            m_dailyCache = tkd::CInstrumentCenter::instance()->getKLine(uKey);
            m_timeShareCache = tkd::CInstrumentCenter::instance()->getTimeShareKLine(uKey);
            update();
        }

        void setKLineMode(EKLineMode mode)
        {
            m_nKLineMode = mode;
            m_nVisibleBars = (mode == KLINE_MODE_TIMESHARE) ? 0 : c_nKLineDefaultVisibleBars;  // 日线默认, 与价格图一致
            update();
        }

        void setVisibleBars(r_int32 n)
        {
            m_nVisibleBars = n;
            update();
        }

        void setCrossHairState(bool bVisible, const QPoint& pos)
        {
            m_bCrossVisible = bVisible;
            m_crossPos = pos;
            update();
        }

        void setTradingSession(const CTradingSessionPtr& ptrSession)
        {
            m_ptrSession = ptrSession;
            update();
        }

    protected:
        void paintEvent(QPaintEvent* e) override
        {
            tkb::CWidget::paintEvent(e);

            QPainter painter(this);
            painter.setRenderHint(QPainter::TextAntialiasing, true);
            painter.fillRect(rect(), TK_CLR(tkb::CLR_Quote_Canvas));

            // Y轴标签区域（右侧）
            const r_int32 nYAxisWidth = 52;
            QRect volRect(rect().left(), rect().top(),
                          rect().width() - nYAxisWidth, rect().height());

            QPen gridPen(TK_CLR(tkb::CLR_Quote_Grid));
            gridPen.setStyle(Qt::DotLine);
            painter.setPen(gridPen);
            r_int32 gridCount = 4;
            for (r_int32 i = 1; i < gridCount; ++i)
            {
                r_int32 y = volRect.top() + (volRect.height() * i) / gridCount;
                painter.drawLine(volRect.left(), y, volRect.right(), y);
            }

            std::function<void()> drawVolCross = [&]() {
                if (m_bCrossVisible && m_crossPos.x() >= 0 && m_crossPos.x() <= volRect.right())
                {
                    QPen crossPen(TK_CLR(tkb::CLR_Quote_CrossHair));
                    crossPen.setStyle(Qt::DashLine);
                    crossPen.setWidthF(1.0);
                    painter.setPen(crossPen);
                    painter.drawLine(m_crossPos.x(), 0, m_crossPos.x(), height());
                }
            };

            // 从缓存取数据 (构造时加载, 信号推送更新), 不在绘制时读数据中心
            r_int32 nCount = 0;
            double dMaxVolume = 0;

            if (KLINE_MODE_TIMESHARE == m_nKLineMode)
            {
                // 分时模式: 量来自 m_timeShareCache
                nCount = (r_int32)m_timeShareCache.size();
                for (const tks::CTimeShareKLinePtr& p : m_timeShareCache)
                {
                    if (p->m_dVolume > dMaxVolume)
                        dMaxVolume = p->m_dVolume;
                }
            }
            else
            {
                // 日线模式: 量来自 m_dailyCache (可见范围)
                r_int32 nTotal = (r_int32)m_dailyCache.size();
                r_int32 nStart = 0;
                nCount = nTotal;
                if (m_nVisibleBars > 0 && m_nVisibleBars < nTotal)
                {
                    nStart = nTotal - m_nVisibleBars;
                    nCount = m_nVisibleBars;
                }
                r_int32 idx = 0;
                for (const pair<const r_int32, tks::CDailyKLinePtr>& pair : m_dailyCache)
                {
                    if (idx >= nStart && idx < nStart + nCount)
                    {
                        if (pair.second->m_dVolume > dMaxVolume)
                            dMaxVolume = pair.second->m_dVolume;
                    }
                    ++idx;
                }
            }

            if (nCount <= 0 || dMaxVolume <= 0)
            {
                painter.setPen(TK_CLR(tkb::CLR_Quote_SepLight));
                painter.drawLine(0, 0, width(), 0);
                drawVolCross();
                return;
            }

            double dRatioX = volRect.width() * 1.0 / nCount;
            QColor volColor = TK_CLR(tkb::CLR_Quote_VolBar);

            if (KLINE_MODE_TIMESHARE == m_nKLineMode)
            {
                // 交易会话: 总slot数和时间→slot映射 (股票240, 期货含夜盘)
                r_int32 nTotalSlots = m_ptrSession ? m_ptrSession->totalSlots() : 240;
                double dSlotW = volRect.width() * 1.0 / (nTotalSlots - 1);
                for (r_int32 i = 0; i < nCount; ++i)
                {
                    r_int32 slot;
                    if (m_ptrSession)
                        slot = m_ptrSession->timeToSlot(m_timeShareCache[i]->m_nTime);
                    else
                    {
                        // 回退: A股时段
                        QDateTime dt = QDateTime::fromMSecsSinceEpoch(m_timeShareCache[i]->m_nTime);
                        QTime t = dt.time();
                        r_int32 nHour = t.hour();
                        r_int32 nMin = t.minute();
                        if (nHour < 12) {
                            slot = qBound(0, (nHour - 9) * 60 + (nMin - 30), 119);
                        } else {
                            slot = qBound(120, (nHour - 13) * 60 + nMin + 120, nTotalSlots - 1);
                        }
                    }
                    r_int32 x = volRect.left() + (r_int32)(slot * dSlotW);
                    r_int32 barHeight = (r_int32)((m_timeShareCache[i]->m_dVolume / dMaxVolume) * (volRect.height() - 4));
                    barHeight = qMax(1, barHeight);
                    r_int32 y = volRect.top() + volRect.height() - barHeight;
                    painter.fillRect(x, y, 1, barHeight, volColor);
                }
            }
            else
            {
                r_int32 nTotal = (r_int32)m_dailyCache.size();
                r_int32 nStart = 0;
                r_int32 nVisible = nTotal;
                if (m_nVisibleBars > 0 && m_nVisibleBars < nTotal)
                {
                    nStart = nTotal - m_nVisibleBars;
                    nVisible = m_nVisibleBars;
                }
                r_int32 idx = 0;
                r_int32 drawIdx = 0;
                for (const pair<const r_int32, tks::CDailyKLinePtr>& pair : m_dailyCache)
                {
                    if (idx >= nStart && idx < nStart + nVisible)
                    {
                        r_int32 x = volRect.left() + (r_int32)(drawIdx * dRatioX);
                        r_int32 barHeight = (r_int32)((pair.second->m_dVolume / dMaxVolume) * (volRect.height() - 4));
                        barHeight = qMax(1, barHeight);
                        r_int32 y = volRect.top() + volRect.height() - barHeight;
                        painter.fillRect(x, y, 1, barHeight, volColor);
                        ++drawIdx;
                    }
                    ++idx;
                }
            }

            // 成交量Y轴标签
            _drawVolYAxis(&painter, rect(), dMaxVolume);
            painter.setPen(TK_CLR(tkb::CLR_Quote_SepLight));
            painter.drawLine(0, 0, width(), 0);
            drawVolCross();
        }

        void _drawVolYAxis(QPainter* painter, const QRect& rt, double dMaxVol)
        {
            painter->setPen(TK_CLR(tkb::CLR_Quote_TabInactive));
            QFontMetrics fm = painter->fontMetrics();
            const r_int32 nPadding = 4;

            // 3个刻度: 最大值、中间值、0
            for (r_int32 i = 0; i <= 2; ++i)
            {
                double t = (double)i / 2.0;
                double vol = dMaxVol * (1.0 - t);
                r_int32 y = rt.top() + (r_int32)(t * (rt.height() - 4)) + 2;
                QString text;
                if (vol >= 10000)
                    text = QString::number(vol / 10000.0, 'f', 1) + "万";
                else
                    text = QString::number((r_int32)vol);
                r_int32 textWidth = fm.horizontalAdvance(text);
                painter->drawText(rt.right() - textWidth - nPadding, y + fm.ascent(), text);
            }
        }

        void onRefreshTick()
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

    private:
        r_uint64                                m_uStockKey;
        EKLineMode                              m_nKLineMode;
        r_int32                                     m_nVisibleBars;
        bool                                    m_bCrossVisible;
        QPoint                                  m_crossPos;
        CTradingSessionPtr                      m_ptrSession;
        map<r_int32, tks::CDailyKLinePtr>       m_dailyCache;
        vector<tks::CTimeShareKLinePtr>         m_timeShareCache;
        boost::signals2::connection             m_dailyConn;
        boost::signals2::connection             m_timeShareConn;
        QTimer*                                 m_pRefreshTimer = nullptr;
        bool                                    m_bDataDirty = false;
    };

    /************************************************************************/
    /* class CKLineWidgetPrivate                                            */
    /************************************************************************/
    class CKLineWidgetPrivate
    {
    public:
        CKLineWidgetPrivate(CKLineWidget* _this)
            : impl(_this)
            , m_qModel(CKLineDataModelQtr())
            , m_pGraphWidget(nullptr)
            , m_pVolumeWidget(nullptr)
            , m_nKLineMode(KLINE_MODE_TIMESHARE)  // 默认分时
            , m_nVisibleBars(0)
            , m_bCrossVisible(false)
        {
            m_mousePos = QPoint(-1, -1);
        }

        CKLineWidget*                               impl;
        CKLineDataModelQtr                          m_qModel;
        CKLineGraphWidget*                          m_pGraphWidget;
        CVolumeWidget*                              m_pVolumeWidget;
        EKLineMode                                  m_nKLineMode;
        r_int32                                         m_nVisibleBars;
        bool                                        m_bCrossVisible;
        QPoint                                      m_mousePos;
    };


    /************************************************************************/
    /* class CKLineWidget                                                   */
    /************************************************************************/
    CKLineWidget::CKLineWidget(QWidget* parent /*= nullptr*/)
        : Super("kline_widget", parent)
    {
        // 显式深色底: 布局拉伸时先按本控件底色填充, 避免默认浅色闪白
        setBackgroundColor(tkb::CLR_Quote_Canvas);
        impl = boost::make_shared<CKLineWidgetPrivate>(this);

        createUi();
    }

    CKLineWidget::~CKLineWidget()
    {

    }

    void CKLineWidget::setInstrument(const tks::CInstrumentDetailPtr& ptrIns)
    {
        impl->m_nVisibleBars = 0;  // 切换合约时重置缩放
        TK_CALLFUNC(impl->m_pGraphWidget, setInstrument, ptrIns);
        // CVolumeWidget 也需要 uKey, 从 ptrIns 提取
        if (ptrIns)
        {
            r_uint64 uKey = tkq::stockHash(ptrIns->m_stock.m_strExchangeID, ptrIns->m_stock.m_strInstrumentID);
            TK_CALLFUNC(impl->m_pVolumeWidget, setStockKey, uKey);
        }
    }


    void CKLineWidget::setKLineMode(EKLineMode mode)
    {
        impl->m_nKLineMode = mode;
        impl->m_nVisibleBars = (mode == KLINE_MODE_TIMESHARE) ? 0 : c_nKLineDefaultVisibleBars;  // 日线默认
        TK_CALLFUNC(impl->m_pGraphWidget, setKLineMode, mode);
        TK_CALLFUNC(impl->m_pVolumeWidget, setKLineMode, mode);
        update();
    }

    void CKLineWidget::setVisibleBars(r_int32 n)
    {
        impl->m_nVisibleBars = n;
        TK_CALLFUNC(impl->m_pGraphWidget, setVisibleBars, n);
        TK_CALLFUNC(impl->m_pVolumeWidget, setVisibleBars, n);
    }

    void CKLineWidget::setTradingSession(const CTradingSessionPtr& ptrSession)
    {
        TK_CALLFUNC(impl->m_pGraphWidget, setTradingSession, ptrSession);
        impl->m_pVolumeWidget->setTradingSession(ptrSession);
    }

    void CKLineWidget::paintEvent(QPaintEvent* e)
    {
        Super::paintEvent(e);

        QPainter painter(this);
    }

    void CKLineWidget::resizeEvent(QResizeEvent* e)
    {
        Super::resizeEvent(e);
    }

    bool CKLineWidget::eventFilter(QObject* obj, QEvent* event)
    {
        if (event->type() == QEvent::MouseMove)
        {
            QMouseEvent* me = static_cast<QMouseEvent*>(event);
            if (impl->m_bCrossVisible)
            {
                impl->m_mousePos = mapFromGlobal(me->globalPos());
                updateCrosshair();
            }
        }
        else if (event->type() == QEvent::MouseButtonDblClick)
        {
            impl->m_bCrossVisible = !impl->m_bCrossVisible;
            if (impl->m_bCrossVisible)
            {
                QMouseEvent* me = static_cast<QMouseEvent*>(event);
                impl->m_mousePos = mapFromGlobal(me->globalPos());
            }
            else
            {
                impl->m_mousePos = QPoint(-1, -1);
            }
            updateCrosshair();
            return true;
        }
        else if (event->type() == QEvent::Leave)
        {
            QPoint globalPos = QCursor::pos();
            QPoint localPos = mapFromGlobal(globalPos);
            if (!rect().contains(localPos))
            {
                impl->m_mousePos = QPoint(-1, -1);
                updateCrosshair();
            }
        }
        return Super::eventFilter(obj, event);
    }

    void CKLineWidget::mouseDoubleClickEvent(QMouseEvent* e)
    {
        impl->m_bCrossVisible = !impl->m_bCrossVisible;
        if (impl->m_bCrossVisible)
            impl->m_mousePos = e->pos();
        else
            impl->m_mousePos = QPoint(-1, -1);
        updateCrosshair();
        Super::mouseDoubleClickEvent(e);
    }

    void CKLineWidget::leaveEvent(QEvent* e)
    {
        impl->m_mousePos = QPoint(-1, -1);
        updateCrosshair();
        Super::leaveEvent(e);
    }

    void CKLineWidget::wheelEvent(QWheelEvent* e)
    {
        e->ignore();  // 传递给父控件 CKLineMainWidget 处理缩放
    }

    void CKLineWidget::updateCrosshair()
    {
        bool bVisible = impl->m_bCrossVisible && impl->m_mousePos.x() >= 0;

        QPoint globalPos = mapToGlobal(impl->m_mousePos);
        QPoint graphPos = impl->m_pGraphWidget->mapFromGlobal(globalPos);
        impl->m_pGraphWidget->setCrossHairState(bVisible, graphPos);

        QPoint volPos = impl->m_pVolumeWidget->mapFromGlobal(globalPos);
        impl->m_pVolumeWidget->setCrossHairState(bVisible, volPos);
    }

    bool CKLineWidget::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        return Super::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    bool CKLineWidget::handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam)
    {
        return true;
    }

    void CKLineWidget::createUi()
    {
        tkb::CWidgetList* pMainWidgetList = new tkb::CWidgetList(Qt::Vertical, this);
        pMainWidgetList->setSpacing(2);
        pMainWidgetList->setMargin(0, 0, 0, 0);
        pMainWidgetList->setBackgroundColor(tkb::CLR_Quote_SepLight);

        impl->m_pGraphWidget = new CKLineGraphWidget(pMainWidgetList);
        pMainWidgetList->addStretchWidget(impl->m_pGraphWidget, 4, tkb::WAC_FILL);

        impl->m_pVolumeWidget = new CVolumeWidget(pMainWidgetList);
        pMainWidgetList->addStretchWidget(impl->m_pVolumeWidget, 1, tkb::WAC_FILL);

        // 安装事件过滤器以拦截子控件的鼠标事件
        impl->m_pGraphWidget->installEventFilter(this);
        impl->m_pVolumeWidget->installEventFilter(this);
        setMouseTracking(true);

        setInnerStretchWidget(pMainWidgetList);
    }

}