#include "CResizeHandle.h"
#include <QtWidgets/qrubberband.h>

namespace tkb
{
    class CResizeHandlePrivate
    {
    public:
        CResizeHandlePrivate(CResizeHandle* impl)
            : impl(impl)
            , m_handlePosition(Qt::LeftEdge)
            , m_pTarget(nullptr)
            , m_nMouseOffset(0)
            , m_nMinSize(0)
            , m_nMaxSize(1)
            , m_nHandleWidth(4)
            , m_bPressed(false)
        {

        }

        r_int32 pick(const QPoint& pt) const
        {
            return Qt::Horizontal == impl->orientation() ? pt.x() : pt.y();
        }

        bool isHorizontal() const
        {
            return Qt::Horizontal == impl->orientation();
        }

        void setRubberBand(r_int32 nPos)
        {
            if (!m_pRubberBand)
            {
                m_pRubberBand = new QRubberBand(QRubberBand::Line, m_pTarget->parentWidget());
            }

            QRect ptGeometry = impl->geometry();
            QPoint ptTopLeft = m_pTarget->mapTo(m_pTarget->parentWidget(), ptGeometry.topLeft());
            switch (m_handlePosition)
            {
            case Qt::LeftEdge:
            case Qt::RightEdge:
                ptTopLeft.rx() += nPos;
                break;
            case Qt::TopEdge:
            case Qt::BottomEdge:
                ptTopLeft.ry() += nPos;
                break;
            }

            ptGeometry.moveTopLeft(ptTopLeft);
            m_pRubberBand->setGeometry(ptGeometry);
            m_pRubberBand->show();
        }

        void doResizing(QMouseEvent* e, bool bForceResize = false)
        {
            r_int32 nPos = pick(e->pos()) - m_nMouseOffset;
            QRect ptOldGeometry = m_pTarget->geometry();
            QRect ptNewGeometry = ptOldGeometry;
            switch (m_handlePosition)
            {
            case Qt::LeftEdge:
                {
                    ptNewGeometry.adjust(nPos, 0, 0, 0);
                    r_int32 nSize = qBound(m_nMinSize, ptNewGeometry.width(), m_nMaxSize);
                    nPos += (ptNewGeometry.width() - nSize);
                    ptNewGeometry.setWidth(nSize);
                    ptNewGeometry.moveTopRight(ptOldGeometry.topRight());
                }
                break;

            case Qt::RightEdge:
                {
                    ptNewGeometry.adjust(0, 0, nPos, 0);
                    r_int32 nSize = qBound(m_nMinSize, ptNewGeometry.width(), m_nMaxSize);
                    nPos -= (ptNewGeometry.width() - nSize);
                    ptNewGeometry.setWidth(nSize);
                }
                break;

            case Qt::TopEdge:
                {
                    ptNewGeometry.adjust(0, nPos, 0, 0);
                    r_int32 nSize = qBound(m_nMinSize, ptNewGeometry.height(), m_nMaxSize);
                    nPos += (ptNewGeometry.height() - nSize);
                    ptNewGeometry.setHeight(nSize);
                    ptNewGeometry.moveBottomLeft(ptOldGeometry.bottomLeft());
                }
                break;

            case Qt::BottomEdge:
                {
                    ptNewGeometry.adjust(0, 0, 0, nPos);
                    r_int32 nSize = qBound(m_nMinSize, ptNewGeometry.height(), m_nMaxSize);
                    nPos -= (ptNewGeometry.height() - nSize);
                    ptNewGeometry.setHeight(nSize);
                }
                break;
            }

            if (impl->opaqueResize() || bForceResize)
            {
                m_pTarget->setGeometry(ptNewGeometry);
            }
            else
            {
                setRubberBand(nPos);
            }
        }

        CResizeHandle*                    impl;
        r_int32                               m_nMouseOffset;
        r_int32                               m_nMinSize;
        r_int32                               m_nMaxSize;
        r_int32                               m_nHandleWidth;
        bool                              m_bPressed;
        bool                              m_bOpaqueResize;
        Qt::Edge                          m_handlePosition;
        QWidget*                          m_pTarget;
        QPointer<QRubberBand>             m_pRubberBand;

    }; // class CResizeHandlePrivate


    /************************************************************************/
    /* class CResizeHandle                                                  */
    /************************************************************************/
    CResizeHandle::CResizeHandle(Qt::Edge eHandlePosition, QWidget* parent)
        : Super(parent)
    {
        impl = boost::make_shared<CResizeHandlePrivate>(this);
        impl->m_pTarget = parent;
        setMinResizeSize(48);
        setHandlePosition(eHandlePosition);
    }

    CResizeHandle::~CResizeHandle()
    {

    }

    void CResizeHandle::mouseMoveEvent(QMouseEvent* e)
    {
        if (!(e->buttons() & Qt::LeftButton))
        {
            return;
        }

        impl->doResizing(e);
    }

    void CResizeHandle::mousePressEvent(QMouseEvent* e)
    {
        if (Qt::LeftButton == e->button())
        {
            impl->m_nMouseOffset = impl->pick(e->pos());
            impl->m_bPressed = true;
            update();
        }
    }

    void CResizeHandle::mouseReleaseEvent(QMouseEvent* e)
    {
        if (!opaqueResize() && Qt::LeftButton == e->button())
        {
            if (impl->m_pRubberBand)
            {
                impl->m_pRubberBand->deleteLater();
            }
            impl->doResizing(e, true);
        }
        if (Qt::LeftButton == e->button())
        {
            impl->m_bPressed = false;
            update();
        }
    }

    void CResizeHandle::setHandlePosition(Qt::Edge eHandlePosition)
    {
        impl->m_handlePosition = eHandlePosition;
        switch (impl->m_handlePosition)
        {
        case Qt::LeftEdge: // fall through
        case Qt::RightEdge:
            setCursor(Qt::SizeHorCursor);
            break;

        case Qt::TopEdge: // fall through
        case Qt::BottomEdge:
            setCursor(Qt::SizeVerCursor);
            break;
        }

        setMaxResizeSize(impl->isHorizontal() ? parentWidget()->height() : parentWidget()->width());
        if (!impl->isHorizontal())
        {
            setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        }
        else
        {
            setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
        }
    }

    Qt::Edge CResizeHandle::handlePosition() const
    {
        return impl->m_handlePosition;
    }

    Qt::Orientation CResizeHandle::orientation() const
    {
        switch (impl->m_handlePosition)
        {
        case Qt::LeftEdge: // fall through
        case Qt::RightEdge:
            return Qt::Horizontal;

        case Qt::TopEdge: // fall through
        case Qt::BottomEdge:
            return Qt::Vertical;
        }
        return Qt::Horizontal;
    }

    QSize CResizeHandle::sizeHint() const
    {
        QSize Result;
        switch (impl->m_handlePosition)
        {
        case Qt::LeftEdge: // fall through
        case Qt::RightEdge:
            Result = QSize(impl->m_nHandleWidth, impl->m_pTarget->height());
            break;

        case Qt::TopEdge: // fall through
        case Qt::BottomEdge:
            Result = QSize(impl->m_pTarget->width(), impl->m_nHandleWidth);
            break;
        }

        return Result;
    }

    bool CResizeHandle::isResizing() const
    {
        return impl->m_bPressed;
    }

    void CResizeHandle::setMinResizeSize(r_int32 nMinSize)
    {
        impl->m_nMinSize = nMinSize;
    }

    void CResizeHandle::setMaxResizeSize(r_int32 nMaxSize)
    {
        impl->m_nMaxSize = nMaxSize;
    }

    void CResizeHandle::setOpaqueResize(bool opaque)
    {
        impl->m_bOpaqueResize = opaque;
    }

    bool CResizeHandle::opaqueResize() const
    {
        return impl->m_bOpaqueResize;
    }
} // namespace tkb

// EOF CResizeHandle.cpp