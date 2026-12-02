#include "CWidget.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    /************************************************************************/
    /* class CWidgetPrivate                                                 */
    /************************************************************************/
    class CWidgetPrivate
    {
    public:
        CWidgetPrivate(CWidget* _this)
            : impl(_this)
            , m_bActiveed(false)
            , m_bgColor(tkb::CLR_WIDGET_Normal)
            , m_nRadius(0)
            , m_cursorShape(Qt::ArrowCursor)
            , m_eMouseEventRule(MER_TRANSPORT)
        {

        }

        CWidget*                                impl;

        bool                                    m_bActiveed;
        Qt::CursorShape                         m_cursorShape;
        tkb::EThemeColor                        m_bgColor;
        r_int32                                     m_nRadius;
        EMouseEventRule                         m_eMouseEventRule;  // 鼠标事件传递规则
    };


    /************************************************************************/
    /* class CWidget                                                        */
    /************************************************************************/
    CWidget::CWidget(
        const QString& qsObjectName /*= "tk_widget"*/,
        QWidget* parent /*= nullptr*/,
        bool bOpaquePaint /*= false*/
    )
        : CEventWidgetT<QWidget>(parent)
    {
        impl = boost::make_shared<CWidgetPrivate>(this);

        setMouseTracking(true);
        setObjectName(qsObjectName);
        setCursor(Qt::ArrowCursor);
        setFocusPolicy(Qt::NoFocus);
        setFont(TK_FNT(EThemeFont::FNT_Normal));
        setAttribute(Qt::WA_OpaquePaintEvent, bOpaquePaint);
    }

    CWidget::~CWidget()
    {

    }

    bool CWidget::setActive(bool bActive, bool bForceOnActive /*= false*/)
    {
        impl->m_bActiveed = bActive;
        return true;
    }

    EMouseEventRule CWidget::mouseEventRule() const
    {
        return impl->m_eMouseEventRule;
    }

    void CWidget::setMouseEventRule(EMouseEventRule eRule)
    {
        impl->m_eMouseEventRule = eRule;
    }

    void CWidget::setCursorShape(Qt::CursorShape shape)
    {
        impl->m_cursorShape = shape;
    }

    void CWidget::setBackgroundColor(tkb::EThemeColor color)
    {
        impl->m_bgColor = color;
    }

    tkb::EThemeColor CWidget::backgroundColor() const
    {
        return impl->m_bgColor;
    }

    void CWidget::setRadius(r_int32 nRadius)
    {
        impl->m_nRadius = nRadius;
    }

    r_int32 CWidget::radius() const
    {
        return impl->m_nRadius;
    }

    void CWidget::paintEvent(QPaintEvent* e)
    {
        QPainter painter(this);
        painter.save();
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
        painter.setPen(Qt::NoPen);
        if (impl->m_bgColor != CLR_NONE)
        {
            painter.setBrush(TK_CLR(impl->m_bgColor));
            if (impl->m_nRadius > 0)
            {
                painter.drawRoundedRect(QRectF(0.5, 0.5, width() - 1, height() - 1), impl->m_nRadius, impl->m_nRadius);
            }
            else
            {
                painter.drawRect(rect());
            }
        }
        painter.restore();

        CEventWidgetT<QWidget>::paintEvent(e);
    }

    void CWidget::moveEvent(QMoveEvent* e)
    {

    }

    void CWidget::resizeEvent(QResizeEvent* e)
    {
        CEventWidgetT<QWidget>::resizeEvent(e);

        resetLayout(e->size());
    }

    void CWidget::focusOutEvent(QFocusEvent* e)
    {

    }

    void CWidget::mouseMoveEvent(QMouseEvent* e)
    {
        QWidget* pWidget = qApp->focusWidget();

        switch (impl->m_eMouseEventRule)
        {
        case MER_IGNORE:
            {
                if (!isWindow())
                {
                    e->ignore();
                }
            }
            break;

        case MER_TRANSPORT:
            {
                if (!isWindow())
                {
                    CWidgetMouseEventParam param(this, e);
                    deliverEvent(EVT_MOUSE_TRANSPORT_MOVE, 0, 0, "", &param);
                    if (!param.m_bCursorChanged)
                    {
                        setCursor(impl->m_cursorShape);
                    }
                }
                e->accept();
            }
            break;

        case MER_BLOCK:
            e->accept();
            break;

        default:
            break;
        }
    }

    void CWidget::mousePressEvent(QMouseEvent* e)
    {
        // 忽略规则下不接收按下事件，交由父控件处理（例如窗口拖动）
        if (MER_IGNORE == impl->m_eMouseEventRule && !isWindow())
        {
            e->ignore();
            return;
        }

        e->accept();
    }

    void CWidget::mouseReleaseEvent(QMouseEvent* e)
    {

    }

    void CWidget::mouseDoubleClickEvent(QMouseEvent* e)
    {

    }

    bool CWidget::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        switch (nEventID)
        {
        default:
            return CEventWidgetT<QWidget>::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
        }
    }

    void CWidget::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {
        update();
    }

    void CWidget::resetLayout(QSize size)
    {

    }
}