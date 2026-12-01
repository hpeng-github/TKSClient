#include "CDockTabPage.h"
#include "CDockDef.h"
#include "CDockTabControl.h"
#include "CDockContainer.h"
#include "CDockContainer.h"
#include "CDockManager.h"
#include "CDockPanel.h"
#include "CDockBerth.h"
#include "CDockPreview.h"
#include "CDockFocusController.h"
#include "IDockableWidget.h"
#include <utils_ui/IUiPrivate.h>
#include <UiResource/CThemeManager.h>
#include <QWidget/CustomWidget/CTextWidget.h>

namespace LKB
{
    enum
    {
        ID_TXT_WIDGET_TITLE = 0,
    };

    class CDockTabPagePrivate : public IUiPrivate
    {
    public:
        CDockTabPagePrivate(CDockTabPage* _public)
            : impl(_public)
            , m_tabAlign(ALN_NONE)
            , m_pDockContainer(NULL)
            , m_pTitleWidget(NULL)
            , m_pDockPreview(NULL)
            , m_pWidget(NULL)
            , m_nTabLeft(10)
            //, m_bTabControlActive(false)
            , m_bTabControlActive(true)
            , m_nIndex(-1)
        {

        }

        CDockTabPage*                        impl;

        int                                  m_nIndex;
        int                                  m_nTabLeft;
        bool                                 m_bTabControlActive;
        
        QPoint                               m_tabDragStartPosition;
        FAlign                               m_tabAlign;
        CDockContainer*                      m_pDockContainer;
        CTextWidget*                         m_pTitleWidget;
        IDockPreview*                        m_pDockPreview;
        IDockableWidget*                     m_pWidget;
    };


    /************************************************************************/
    /* class CDockTabPage                                                  */
    /************************************************************************/
    CDockTabPage::CDockTabPage(int nPanelGroupID, FAlign align, QWidget* parent/* = NULL*/)
        : IDockFrame("lk_docktabpage", false, parent)
    {
        impl = boost::make_shared<CDockTabPagePrivate>(this);
        impl->m_tabAlign = align;

        setAttribute(Qt::WA_NoMousePropagation, true);
        setFocusPolicy(Qt::NoFocus);
        setFixedWidth(140);

        impl->m_pTitleWidget = new CTextWidget(ID_TXT_WIDGET_TITLE, "", false, this);
        impl->m_pTitleWidget->setObjectName("dock_tab_title");
    }

    CDockTabPage::~CDockTabPage()
    {

    }

    void CDockTabPage::setDockableWidget(IDockableWidget* pWidget)
    {
        impl->m_pWidget = pWidget;
        //setParent(pWidget);
        if (NULL != impl->m_pWidget)
        {
            if (impl->m_pTitleWidget)
            {
                impl->m_pTitleWidget->setText(impl->m_pWidget->windowTitle());
            }

            setWindowTitle(impl->m_pWidget->windowTitle());
            resetLayout(size());
        }
    }

    IDockableWidget* CDockTabPage::dockableWidget() const
    {
        return impl->m_pWidget;
    }

    void CDockTabPage::setDockContainer(CDockContainer* pContainer)
    {
        impl->m_pDockContainer = pContainer;
    }

    CDockPanel* CDockTabPage::dockPanel() const
    {
        if (impl->m_pDockContainer)
        {
            return impl->m_pDockContainer->dockPanel();
        }
        return NULL;
    }

    CDockContainer* CDockTabPage::dockContainer() const
    {
        return impl->m_pDockContainer;
    }

    bool CDockTabPage::setActive(bool bActive, bool bForceOnActive /*= false*/)
    {
        IDockFrame::setActive(bActive, bForceOnActive);

        if (CDockManager::testAttribute(EAB_FocusHighlighting) /*&& DockWidget->dockManager()->isRestoringState()*/)
        {
            if (bActive && !hasFocus())
            {
                 // setFocus(Qt::OtherFocusReason);
                 if (CDockManager::instance()->focusController())
                 {
                     CDockManager::instance()->focusController()->setDockWidgetTabFocused(this);
                 }
            }
        }

        updateStyle();
        update();
        updateGeometry();
        return true;
    }

    void CDockTabPage::setIndex(int nIndex)
    {
        impl->m_nIndex = nIndex;
    }

    void CDockTabPage::setTabControlActive(bool bActive)
    {
        //m_bTabControlActive = bActive;
    }

    void CDockTabPage::moveDragging(int nLeft)
    {
        impl->m_nTabLeft = nLeft;
        resetLayout(size());
        update();
    }

    int CDockTabPage::getTabLeft() const
    {
        return impl->m_nTabLeft;
    }

    int CDockTabPage::getTabRight() const
    {
        return getTabLeft() + getTabWidth();
    }

    int CDockTabPage::getTabWidth() const
    {
        int nSpace = 3;
        int nLeft = 10;
        int nRight = 30;
        QString qsTitle = getHeaderTitle();

        int nWidth = nLeft + nRight + CSimpleText::getSize(qsTitle, LKB_FONT(getFontKey())).width();

        int nCustomWidth = 0;
        return nWidth + nCustomWidth;
    }

    bool CDockTabPage::event(QEvent* e)
    {
#ifndef QT_NO_TOOLTIP
        if (QEvent::ToolTipChange == e->type())
        {
            /*const auto text = toolTip();
            d->TitleLabel->setToolTip(text);
            if (d->IconLabel) {
                d->IconLabel->setToolTip(text);
            }*/
        }
#endif
        if (QEvent::StyleChange == e->type())
        {
            //updateIcon();
        }
        return IDockFrame::event(e);
    }

    void CDockTabPage::resizeEvent(QResizeEvent* e)
    {
        IDockFrame::resizeEvent(e);

        resetLayout(e->size());
    }

    void CDockTabPage::resetLayout(QSize size)
    {
        int nSpace = 5;

        if (ALN_TOP == impl->m_tabAlign)
        {
            if (NULL != impl->m_pTitleWidget)
            {
                impl->m_pTitleWidget->setGeometry(1, 1, size.width() - 2, size.height() - 2);
            }
        }
        else if (ALN_BOTTOM == impl->m_tabAlign)
        {
            if (NULL != impl->m_pTitleWidget)
            {
                impl->m_pTitleWidget->setGeometry(1, 1, size.width() - 2, size.height() - 2);
            }
        }

        //if (NULL != m_pImageWidget)
        //{
        //    m_pImageWidget->move(getTabRect().left() + nSpace, (nHeaderHeight - m_pImageWidget->height()) / 2);
        //}

        int nSpaceWidth = getTabRect().width() - CSimpleText::getSize(windowTitle(), getFontKey()).width() - 14;
        int nRight = getTabRect().right();
    }

    void CDockTabPage::paintEvent(QPaintEvent* e)
    {
        QPainter painter(this);

        QString qsTabColor = "clr_dock_tab_inactive";
        QRect rcTabHeader = QRect(0, 0, size().width(), size().height());
        if (impl->m_bTabControlActive)
        {
            if (m_bActiveed)
            {
                qsTabColor = "clr_dock_tab_active_highlight";
            }
        }
        else if (m_bActiveed)
        {
            qsTabColor = "clr_dock_tab_active";
        }
        else
        {
            qsTabColor = "clr_dock_tab_inactive";
        }
        painter.fillRect(rcTabHeader, *LKB_COLOR(qsTabColor));
    }

    void CDockTabPage::mouseMoveEvent(QMouseEvent* e)
    {
        std::cout << "mouse move" << std::endl;
        if (!(e->buttons() & Qt::LeftButton) || isDraggingState(EDGS_Inactive))
        {
            m_eDragState = EDGS_Inactive;
            return;
        }

        // move floating widget
        if (isDraggingState(EDGS_Widget_Dragging))
        {
            impl->m_pDockPreview->moveDragging();
            return;
        }

        // move tab
        if (isDraggingState(EDGS_Mouse_Tab))
        {
            // Moving the tab is always allowed because it does not mean moving the
            // dock widget around
            moveTab(e);
        }

        QPoint point = mapToParent(e->pos());
        bool bMouseOutsideBar = (point.x() < 0) || (point.x() > parentWidget()->rect().right());

        int nDragDistanceY = qAbs(m_dragStartGlobal.y() - globalPositionOf(e).y());
        if (nDragDistanceY >= CDockManager::startDragDistance() || bMouseOutsideBar)
        {
            // If this is the last dock area in a dock container with only
            // one single dock widget it does not make  sense to move it to a new
            // floating widget and leave this one empty
            if (NULL != dockContainer()
                && NULL != dockContainer()->dockPanel()
                && dockContainer()->dockPanel()->isFloating()
                && 1 == dockContainer()->visibleWidgetsCount()
                && 1 == dockContainer()->dockPanel()->visibleDockContainerCount())
            {
                return;
            }

            // Floating is only allowed for widgets that are floatable
            // If we do non opaque undocking, then can create the drag preview
            // if the widget is movable.
            EDockFeatures features = impl->m_pWidget->features();
            if (features.testFlag(EFeature_Floatable)
                || (features.testFlag(EFeature_Movable) && !CDockManager::testAttribute(EAB_OpaqueUndocking)))
            {
                // If we undock, we need to restore the initial position of this
                // tab because it looks strange if it remains on its dragged position
                if (isDraggingState(EDGS_Mouse_Tab) && !CDockManager::testAttribute(EAB_OpaqueUndocking))
                {
                    parentWidget()->layout()->update();
                }
                startDragging();
            }
            return;
        }
        else if (NULL != dockContainer()
            && dockContainer()->visibleWidgetsCount() > 1
            && (globalPositionOf(e) - m_dragStartGlobal).manhattanLength() >= QApplication::startDragDistance()) // Wait a few pixels before start moving
        {
            // If we start dragging the tab, we save its inital position to
            // restore it later
            if (!isDraggingState(EDGS_Mouse_Tab))
            {
                impl->m_tabDragStartPosition = pos();
            }
            std::cout << "mouse_tab" << std::endl;
            m_eDragState = EDGS_Mouse_Tab;
            return;
        }

        IDockFrame::mouseMoveEvent(e);
    }

    void CDockTabPage::mousePressEvent(QMouseEvent* e)
    {
        if (Qt::LeftButton == e->button())
        {
            e->accept();
            saveDragStartPosition(globalPositionOf(e));
            m_eDragState = EDGS_Mouse_Pressed;
            std::cout << "mouse press" << std::endl;
            if (CDockManager::testAttribute(EAB_FocusHighlighting)
                && CDockManager::instance()->focusController())
            {
                CDockManager::instance()->focusController()->setDockWidgetTabFocused(this);
            }

            deliverEvent(EVT_DOCK_TAB_CLICKED, impl->m_nIndex);
            return;
        }
        else
        {
            IDockFrame::mousePressEvent(e);
        }
    }

    void CDockTabPage::mouseReleaseEvent(QMouseEvent* e)
    {
        std::cout << "mouse release" << std::endl;
        IDockFrame::mouseReleaseEvent(e);
        if (Qt::LeftButton == e->button())
        {
            EDragState eCurrentState = m_eDragState;

            m_dragStartGlobal = QPoint();
            m_dragStartLocal = QPoint();
            m_eDragState = EDGS_Inactive;

            switch (eCurrentState)
            {
            case EDGS_Mouse_Tab:
                {
                    e->accept();
                    deliverEvent(EVT_DOCK_TAB_MOVE, impl->m_nIndex, e->x(), "", this);
                }
                break;

            case EDGS_Widget_Dragging:
                {
                    e->accept();
                    impl->m_pDockPreview->finishDragging();
                }
                break;

            default:
                break; // do nothing
            }
        }
        else if (Qt::MiddleButton == e->button())
        {
            if (CDockManager::testAttribute(EAB_MiddleMouseButtonClosesTab)
                && NULL != impl->m_pWidget
                && impl->m_pWidget->features().testFlag(EFeature_Closable))
            {
                // Only attempt to close if the mouse is still
                // on top of the widget, to allow the user to cancel.
                if (rect().contains(mapFromGlobal(QCursor::pos())))
                {
                    e->accept();
                }
            }
        }
    }

    void CDockTabPage::moveTab(QMouseEvent* e)
    {
        e->accept();
        QPoint pt = globalPositionOf(e) - m_dragStartGlobal;
        pt.setY(0);
        QPoint ptTarget = pt + impl->m_tabDragStartPosition;
        ptTarget.rx() = qMax(ptTarget.x(), 0);
        ptTarget.rx() = qMin(parentWidget()->rect().right() - width() + 1, ptTarget.rx());
        move(ptTarget);
        raise();
    }

    bool CDockTabPage::isDraggingState(EDragState eState) const
    {
        int nState = m_eDragState;
        std::cout << nState << std::endl;
        return eState == m_eDragState;
    }

    bool CDockTabPage::startDragging(EDragState eState /*= EDGS_Widget_Dragging*/)
    {
        if (!impl->m_pWidget || !impl->m_pWidget->dockPanel())
        {
            return false;
        }

        CDockPanel* pPanel = impl->m_pWidget->dockPanel();
        // if this is the last dock widget inside of this floating widget,
        // then it does not make any sense, to make it floating because
        // it is already floating
        if (pPanel->isFloating()
            && (pPanel->visibleDockContainerCount() == 1)
            && (impl->m_pWidget->dockContainer()->widgetsCount() == 1))
        {
            return false;
        }

        m_eDragState = eState;
        std::cout << "dragging" << eState << std::endl;
        IDockPreview* pDockPreview = NULL;
        bool bOpaque = CDockManager::testAttribute(EAB_OpaqueUndocking) || EDGS_Widget_Dragging != m_eDragState;

        // If section widget has multiple tabs, we take only one tab
        // If it has only one single tab, we can move the complete
        // dock area into floating widget
        QSize size;
        if (impl->m_pDockContainer->widgetsCount() > 1)
        {
            pDockPreview = createDockPreview(bOpaque);
            pDockPreview->setDockableWidget(impl->m_pWidget);
            size = impl->m_pWidget->size();
        }
        else
        {
            pDockPreview = createDockPreview(bOpaque);
            pDockPreview->setDockContainer(impl->m_pDockContainer);
            size = impl->m_pDockContainer->size();
        }

        if (EDGS_Widget_Dragging == m_eDragState)
        {
            pDockPreview->startDragging(m_dragStartLocal, size, EDGS_Widget_Dragging);
            CDockBerth* pBerth = CDockManager::instance()->borderBerth();
            pBerth->setAllowedAreaStates(EArea_OuterDock);
            impl->m_pDockPreview = pDockPreview;
        }
        else
        {
            pDockPreview->startDragging(m_dragStartLocal, size, EDGS_Inactive);
        }
        return true;
    }

    IDockPreview* CDockTabPage::createDockPreview(bool bOpaque)
    {
        if (bOpaque)
        {
            return new CDockPreview(m_nPanelGroupID, CDockManager::instance()->mainDockPanel());
        }
        else
        {
            return new CDockTranslucentPreview(m_nPanelGroupID, CDockManager::instance()->mainDockPanel());
        }
    }

    QRect CDockTabPage::getTabRect() const
    {
        if (ALN_TOP == impl->m_tabAlign)
        {
            return QRect(getTabLeft(), 0, getTabWidth(), 30);
        }
        else if (ALN_BOTTOM == impl->m_tabAlign)
        {
            return QRect(getTabLeft(), height(), getTabWidth(), 30);
        }
        return QRect(0, 0, 0, 0);
    }

    QString CDockTabPage::getFontKey() const
    {
        return "fnt_default_normal";
    }

    QString CDockTabPage::getHeaderTitle() const
    {
        QString qsTitle = windowTitle();
        if (NULL != impl->m_pWidget)
        {
            qsTitle = impl->m_pWidget->windowTitle();
        }
        return qsTitle;
    }

    void CDockTabPage::updateStyle()
    {
        repolishStyle(this, REPolish_Direct_Children);
    }

    void CDockTabPage::saveDragStartPosition(const QPoint& gblPoint)
    {
        m_dragStartGlobal = gblPoint;
        m_dragStartLocal = mapFromGlobal(gblPoint);
    }
}