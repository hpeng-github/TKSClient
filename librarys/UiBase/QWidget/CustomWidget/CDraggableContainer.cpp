#include "CDraggableContainer.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    /************************************************************************/
    /* class CDraggableContainerPrivate                                     */
    /************************************************************************/
    class CDraggableContainerPrivate
    {
    public:
        CDraggableContainerPrivate(CDraggableContainer* _this)
            : impl(_this)
            , m_splitterWidth(1)
            , m_splitterColor(CLR_LINE_SPILTTER)
        {

        }

        CDraggableContainer*                                impl;
        int                                                 m_splitterWidth;
        tkb::EThemeColor                                    m_splitterColor;
    };

    /************************************************************************/
    /* class CDraggableContainer                                            */
    /************************************************************************/
    CDraggableContainer::CDraggableContainer(Qt::Orientation ott, QWidget* parent /*= nullptr*/)
        : Super(ott, parent)
    {
        impl = boost::make_shared<CDraggableContainerPrivate>(this);

        setMargin(0, 0, 0, 0);
        setSpacing(impl->m_splitterWidth);
        setMouseTracking(true);
    }

    CDraggableContainer::~CDraggableContainer()
    {

    }

    void CDraggableContainer::paintEvent(QPaintEvent* e)
    {
        QPainter painter(this);

        painter.save();
        QColor splitterColor = TK_CLR(impl->m_splitterColor);
        QPen pen(splitterColor);
        painter.setPen(pen);

        int nSplitterCount = getSplitterCount();
        for (int idx = 0; idx < nSplitterCount; ++idx)
        {
            QRect rt = getSplitterDragRect(idx, impl->m_splitterWidth);
            if (1 == impl->m_splitterWidth)
            {
                painter.drawLine(rt.topLeft(), rt.bottomRight());
            }
            else
            {
                painter.fillRect(rt, splitterColor);
            }
        }
        painter.restore();
    }

    bool CDraggableContainer::handleEvent(int nEventID, int nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        return Super::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    bool CDraggableContainer::handleButtonClicked(int nSenderID, int uIntParam, QString qsParam, void* pParam)
    {
        return true;
    }

    int CDraggableContainer::getSplitterCount() const
    {
        return max<int>(0, m_vItems.size() - 1);
    }

    QRect CDraggableContainer::getSplitterDragRect(int idx, int nSplitWidth) const
    {
        if (
            idx >= 0
            && idx < m_vItems.size() - 1
            && NULL != m_vItems[idx]
            && NULL != m_vItems[idx + 1]
            )
        {
            QWidget* pWidget = m_vItems[idx]->m_pWidget;
            if (NULL != pWidget)
            {
                if (Qt::Horizontal == m_orientation)
                {
                    return QRect(
                        pWidget->geometry().right() + 1 - nSplitWidth / 2,
                        pWidget->geometry().top(),
                        nSplitWidth,
                        pWidget->height()
                    );
                }
                else if (Qt::Vertical == m_orientation)
                {
                    return QRect(
                        pWidget->geometry().left(),
                        pWidget->geometry().bottom() + 1 - nSplitWidth / 2,
                        pWidget->width(),
                        nSplitWidth
                    );
                }
            }
        }
        return QRect(0, 0, 0, 0);
    }

}