#include "CAutoHidePanel.h"
#include "CDockDef.h"

#include "IDockManager.h"
#include "CDockArea.h"
#include "CResizeHandle.h"
#include "CDockComponentsFactory.h"
#include "CAutoHideSideBar.h"
#include "CAutoHideTab.h"

#include <iostream>

#include <utils_ui/commonFunc.h>

namespace tkb
{
    static const r_int32 s_nResizeMargin = 30;

    static bool objectIsAncestorOf(const QObject* descendant, const QObject* ancestor)
    {
        if (!ancestor)
        {
            return false;
        }
        while (descendant)
        {
            if (descendant == ancestor)
            {
                return true;
            }
            descendant = descendant->parent();
        }
        return false;
    }

    static bool isObjectOrAncestor(const QObject* descendant, const QObject* ancestor)
    {
        if (ancestor && (descendant == ancestor))
        {
            return true;
        }
        else
        {
            return objectIsAncestorOf(descendant, ancestor);
        }
    }

    bool static isHorizontalArea(ESideBarLocation Area)
    {
        switch (Area)
        {
        case ESideBarLocation::SB_Top:
        case ESideBarLocation::SB_Bottom: return true;
        case ESideBarLocation::SB_Left:
        case ESideBarLocation::SB_Right: return false;
        default:
            return true;
        }

        return true;
    }

    Qt::Edge static edgeFromSideTabBarArea(ESideBarLocation Area)
    {
        switch (Area)
        {
        case ESideBarLocation::SB_Top: return Qt::BottomEdge;
        case ESideBarLocation::SB_Bottom: return Qt::TopEdge;
        case ESideBarLocation::SB_Left: return Qt::RightEdge;
        case ESideBarLocation::SB_Right: return Qt::LeftEdge;
        default:
            return Qt::LeftEdge;
        }

        return Qt::LeftEdge;
    }

    r_int32 resizeHandleLayoutPosition(ESideBarLocation Area)
    {
        switch (Area)
        {
        case ESideBarLocation::SB_Bottom:
        case ESideBarLocation::SB_Right: return 0;

        case ESideBarLocation::SB_Top:
        case ESideBarLocation::SB_Left: return 1;

        default:
            return 0;
        }

        return 0;
    }


    /************************************************************************/
    /* class CAutoHidePanelPrivate                                  */
    /************************************************************************/
    class CAutoHidePanelPrivate
    {
    public:
        CAutoHidePanelPrivate(CAutoHidePanel* _this)
            : impl(_this)
            , m_pLayout(nullptr)
            , m_pDockWidget(nullptr)
            , m_pResizeHandle(nullptr)
            , m_pDockArea(nullptr)
            , m_sideTabBarArea(SB_None)
        {

        }

        virtual ~CAutoHidePanelPrivate()
        {
            tkb::safeDeletePtr(m_pSideTab);
        }

        EDockAreaState getDockWidgetArea(ESideBarLocation area)
        {
            switch (area)
            {
            case ESideBarLocation::SB_Left: return Area_Left;
            case ESideBarLocation::SB_Right: return Area_Right;
            case ESideBarLocation::SB_Bottom: return Area_Bottom;
            case ESideBarLocation::SB_Top: return Area_Top;
            default:
                return Area_Left;
            }

            return Area_Left;
        }

        void updateResizeHandleSizeLimitMax()
        {
            QRect rt = impl->dockPanel()->contentRect();
            const r_int32 nMaxResizeHandleSize = m_pResizeHandle->orientation() == Qt::Horizontal ? rt.width() : rt.height();
            m_pResizeHandle->setMaxResizeSize(nMaxResizeHandleSize - s_nResizeMargin);
        }

        bool isHorizontal() const
        {
            return isHorizontalArea(m_sideTabBarArea);
        }

        void forwardEventToDockContainer(QEvent* e)
        {
            IDockPanel* pPanel = impl->dockPanel();
            if (pPanel)
            {
                pPanel->handleAutoHideWidgetEvent(e, impl);
            }
        }

        CAutoHidePanel*           impl;
        QSize                             m_size; // creates invalid size
        QSize                             m_sizeCache;
        QBoxLayout*                       m_pLayout;
        IDockableWidget*                      m_pDockWidget;
        CResizeHandle*                    m_pResizeHandle;
        CDockArea*                   m_pDockArea;
        ESideBarLocation                  m_sideTabBarArea;
        QPointer<CAutoHideTab>            m_pSideTab;

    }; // class CAutoHidePanelPrivate


    /************************************************************************/
    /* class CAutoHidePanel                                         */
    /************************************************************************/
    CAutoHidePanel::CAutoHidePanel(IDockableWidget* pDockWidget, ESideBarLocation area, IDockPanel* parent)
        : Super(parent)
    {
        impl = boost::make_shared<CAutoHidePanelPrivate>(this);
        hide(); // auto hide dock container is initially always hidden
        impl->m_sideTabBarArea = area;
        impl->m_pSideTab = componentsFactory()->createAutoHideTab(nullptr);
        connect(impl->m_pSideTab, &CAutoHideTab::pressed, this, &CAutoHidePanel::toggleCollapseState);
        impl->m_pDockArea = new CDockArea(pDockWidget->dockManager(), parent);
        impl->m_pDockArea->setObjectName("autoHideDockArea");
        impl->m_pDockArea->setAutoHidePanel(this);

        setObjectName("autoHidePanel");

        impl->m_pLayout = new QBoxLayout(isHorizontalArea(area) ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
        impl->m_pLayout->setContentsMargins(0, 0, 0, 0);
        impl->m_pLayout->setSpacing(0);
        setLayout(impl->m_pLayout);
        impl->m_pResizeHandle = new CResizeHandle(edgeFromSideTabBarArea(area), this);
        impl->m_pResizeHandle->setMinResizeSize(64);
        bool OpaqueResize = CDockConfig::testAttribute(Attr_OpaqueSplitter);
        impl->m_pResizeHandle->setOpaqueResize(OpaqueResize);
        impl->m_size = impl->m_pDockArea->size();
        impl->m_sizeCache = pDockWidget->size();

        addDockWidget(pDockWidget);
        parent->registerAutoHideWidget(this);
        // The dock area should not be added to the layout before it contains the
        // dock widget. If you add it to the layout before it contains the dock widget
        // then you will likely see this warning for OpenGL widgets or QAxWidgets:
        // setGeometry: Unable to set geometry XxY+Width+Height on QWidgetWindow/'WidgetClassWindow
        impl->m_pLayout->addWidget(impl->m_pDockArea);
        impl->m_pLayout->insertWidget(resizeHandleLayoutPosition(area), impl->m_pResizeHandle);
    }

    CAutoHidePanel::~CAutoHidePanel()
    {
        qApp->removeEventFilter(this);
        if (dockPanel())
        {
            dockPanel()->removeAutoHideWidget(this);
        }
    }

    IDockPanel* CAutoHidePanel::dockPanel() const
    {
        return findParent<IDockPanel*>(this);
    }

    void CAutoHidePanel::updateSize()
    {
        IDockPanel* pDockAreaParent = dockPanel();
        if (!pDockAreaParent)
        {
            return;
        }

        QRect rt = pDockAreaParent->contentRect();
        switch (sideBarLocation())
        {
        case ESideBarLocation::SB_Top:
            resize(rt.width(), qMin(rt.height() - s_nResizeMargin, impl->m_size.height()));
            move(rt.topLeft());
            break;

        case ESideBarLocation::SB_Left:
            resize(qMin(impl->m_size.width(), rt.width() - s_nResizeMargin), rt.height());
            move(rt.topLeft());
            break;

        case ESideBarLocation::SB_Right:
            {
                resize(qMin(impl->m_size.width(), rt.width() - s_nResizeMargin), rt.height());
                QPoint p = rt.topRight();
                p.rx() -= (width() - 1);
                move(p);
            }
            break;

        case ESideBarLocation::SB_Bottom:
            {
                resize(rt.width(), qMin(rt.height() - s_nResizeMargin, impl->m_size.height()));
                QPoint p = rt.bottomLeft();
                p.ry() -= (height() - 1);
                move(p);
            }
            break;

        default:
            break;
        }

        if (orientation() == Qt::Horizontal)
        {
            impl->m_sizeCache.setHeight(height());
        }
        else
        {
            impl->m_sizeCache.setWidth(width());
        }
    }

    CAutoHideSideBar* CAutoHidePanel::autoHideSideBar() const
    {
        if (impl->m_pSideTab)
        {
            return impl->m_pSideTab->sideBar();
        }
        else
        {
            IDockPanel* pPanel = dockPanel();
            return pPanel ? pPanel->autoHideSideBar(impl->m_sideTabBarArea) : nullptr;
        }
    }

    CAutoHideTab* CAutoHidePanel::autoHideTab() const
    {
        return impl->m_pSideTab;
    }

    IDockableWidget* CAutoHidePanel::dockWidget() const
    {
        return impl->m_pDockWidget;
    }

    void CAutoHidePanel::addDockWidget(IDockableWidget* pDockWidget)
    {
        if (impl->m_pDockWidget)
        {
            // Remove the old dock widget at this area
            impl->m_pDockArea->removeDockWidget(impl->m_pDockWidget);
        }

        impl->m_pDockWidget = pDockWidget;
        impl->m_pSideTab->setDockWidget(pDockWidget);
        CDockArea* pOldDockContainer = pDockWidget->dockArea();
        bool bRestoringState = pDockWidget->dockManager()->isRestoringState();
        if (pOldDockContainer && !bRestoringState)
        {
            // The initial size should be a little bit bigger than the original dock
            // area size to prevent that the resize handle of this auto hid dock area
            // is near of the splitter of the old dock area.
            impl->m_size = pOldDockContainer->size() + QSize(16, 16);
            pOldDockContainer->removeDockWidget(pDockWidget);
        }
        impl->m_pDockArea->addDockWidget(pDockWidget);
        updateSize();
        // The dock area is not bVisible and will not update the size when updateSize()
        // is called for this auto hide container. Therefore we explicitly resize
        // it here. As soon as it will become bVisible, it will get the right size
        impl->m_pDockArea->resize(size());
    }


    ESideBarLocation CAutoHidePanel::sideBarLocation() const
    {
        return impl->m_sideTabBarArea;
    }

    void CAutoHidePanel::setSideBarLocation(ESideBarLocation location)
    {
        if (impl->m_sideTabBarArea == location)
        {
            return;
        }

        impl->m_sideTabBarArea = location;
        impl->m_pLayout->removeWidget(impl->m_pResizeHandle);
        impl->m_pLayout->setDirection(isHorizontalArea(location) ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
        impl->m_pLayout->insertWidget(resizeHandleLayoutPosition(location), impl->m_pResizeHandle);
        impl->m_pResizeHandle->setHandlePosition(edgeFromSideTabBarArea(location));
        repolishStyle(this, Repolish_Direct);
    }

    CDockArea* CAutoHidePanel::dockArea() const
    {
        return impl->m_pDockArea;
    }

    void CAutoHidePanel::moveContentsToParent()
    {
        cleanupAndDelete();
        // If we unpin the auto hide dock widget, then we insert it into the same
        // location like it had as a auto hide widget.  This brings the least surprise
        // to the user and he does not have to search where the widget was inserted.
        impl->m_pDockWidget->setDockArea(nullptr);
        IDockPanel* pDockPanel = dockPanel();
        pDockPanel->addDockWidget(impl->getDockWidgetArea(impl->m_sideTabBarArea), impl->m_pDockWidget);
    }

    void CAutoHidePanel::cleanupAndDelete()
    {
        const IDockableWidget* pDockWidget = impl->m_pDockWidget;
        if (pDockWidget)
        {

            QPointer<CAutoHideTab> pSideTab = impl->m_pSideTab;
            pSideTab->removeFromSideBar();
            pSideTab->setParent(nullptr);
            pSideTab->hide();
        }

        hide();
        deleteLater();
    }

    void CAutoHidePanel::saveState(QXmlStreamWriter& s)
    {
        s.writeStartElement("pWidget");
        s.writeAttribute("Name", impl->m_pDockWidget->objectName());
        s.writeAttribute("bClosed", QString::number(impl->m_pDockWidget->isClosed() ? 1 : 0));
        s.writeAttribute("m_size", QString::number(impl->isHorizontal() ? impl->m_size.height() : impl->m_size.width()));
        s.writeEndElement();
    }

    void CAutoHidePanel::toggleView(bool bEnable)
    {
        if (bEnable)
        {
            if (impl->m_pSideTab)
            {
                impl->m_pSideTab->show();
            }
        }
        else
        {
            if (impl->m_pSideTab)
            {
                impl->m_pSideTab->hide();
            }
            hide();
            qApp->removeEventFilter(this);
        }
    }

    void CAutoHidePanel::collapseView(bool bEnable)
    {
        if (bEnable)
        {
            hide();
            qApp->removeEventFilter(this);
        }
        else
        {
            updateSize();
            impl->updateResizeHandleSizeLimitMax();
            raise();
            show();
            impl->m_pDockWidget->dockManager()->slotDockWidgetFocused(impl->m_pDockWidget);
            qApp->installEventFilter(this);
        }

        impl->m_pSideTab->updateStyle();
    }

    void CAutoHidePanel::toggleCollapseState()
    {
        collapseView(isVisible());
    }

    void CAutoHidePanel::setSize(r_int32 nSize)
    {
        if (impl->isHorizontal())
        {
            impl->m_size.setHeight(nSize);
        }
        else
        {
            impl->m_size.setWidth(nSize);
        }

        updateSize();
    }

    bool CAutoHidePanel::eventFilter(QObject* watched, QEvent* e)
    {
        // A switch case statement would be nicer here, but we cannot use
        // FloatingWidgetDragStartEvent in a switch case
        if (e->type() == QEvent::Resize)
        {
            if (!impl->m_pResizeHandle->isResizing())
            {
                updateSize();
            }
        }
        else if (e->type() == QEvent::MouseButtonPress)
        {
            QWidget* pWidget = qobject_cast<QWidget*>(watched);
            // Ignore non widget events
            if (!pWidget)
            {
                return Super::eventFilter(watched, e);
            }

            // Now check, if the user sigClicked into the side tab and ignore this event,
            // because the side tab click handler will call collapseView(). If we
            // do not ignore this here, then we will collapse the container and the side tab
            // click handler will uncollapse it
            if (pWidget == impl->m_pSideTab.data())
            {
                return Super::eventFilter(watched, e);
            }

            // Now we check, if the user sigClicked inside of this auto hide container.
            // If the click is inside of this auto hide container, then we can
            // ignore the event, because the auto hide pOverlay should not get collapsed if
            // user works in it
            if (isObjectOrAncestor(pWidget, this))
            {
                return Super::eventFilter(watched, e);
            }

            // Ignore the mouse click if it is not inside of this container
            if (!isObjectOrAncestor(pWidget, dockPanel()))
            {
                return Super::eventFilter(watched, e);
            }

            // user sigClicked into container - collapse the auto hide widget
            collapseView(true);
        }
        else if (e->type() == FloatingWidgetDragStartEvent)
        {
            // If we are dragging our own floating widget, the we do not need to
            // collapse the view
            CFloatingPanel* pFloatingWidget = dockPanel()->floatingWidget();
            if (pFloatingWidget != watched)
            {
                collapseView(true);
            }
        }
        else if (e->type() == DockedWidgetDragStartEvent)
        {
            collapseView(true);
        }

        return Super::eventFilter(watched, e);
    }

    void CAutoHidePanel::resizeEvent(QResizeEvent* e)
    {
        Super::resizeEvent(e);
        if (impl->m_pResizeHandle->isResizing())
        {
            impl->m_size = size();
            impl->updateResizeHandleSizeLimitMax();
        }
    }

    void CAutoHidePanel::leaveEvent(QEvent* e)
    {
        // Resizing of the dock container via the resize handle in non opaque mode
        // mays cause a leave event that is not really a leave event. Therefore
        // we check here, if we are really outside of our rect.
        QPoint pt = mapFromGlobal(QCursor::pos());
        if (!rect().contains(pt))
        {
            impl->forwardEventToDockContainer(e);
        }
        Super::leaveEvent(e);
    }

    bool CAutoHidePanel::event(QEvent* e)
    {
        switch (e->type())
        {
        case QEvent::Enter:
        case QEvent::Hide:
            impl->forwardEventToDockContainer(e);
            break;

        case QEvent::MouseButtonPress:
            return true;
            break;

        default:
            break;
        }

        return Super::event(e);
    }

    Qt::Orientation CAutoHidePanel::orientation() const
    {
        return tkb::isHorizontalSideBarLocation(impl->m_sideTabBarArea)
            ? Qt::Horizontal : Qt::Vertical;
    }

    void CAutoHidePanel::resetToInitialDockWidgetSize()
    {
        if (Qt::Horizontal == orientation())
        {
            setSize(impl->m_sizeCache.height());
        }
        else
        {
            setSize(impl->m_sizeCache.width());
        }
    }

    void CAutoHidePanel::moveToNewSideBarLocation(ESideBarLocation location, r_int32 nIndex)
    {
        if (location == sideBarLocation() && nIndex == this->tabIndex())
        {
            return;
        }

        Qt::Orientation oldOtt = orientation();
        CAutoHideSideBar* pSideBar = dockPanel()->autoHideSideBar(location);
        pSideBar->addAutoHideWidget(this, nIndex);
        // If we move a horizontal auto hide container to a vertical position
        // then we resize it to the original dock widget size, to avoid
        // an extremely stretched dock widget after insertion
        if (pSideBar->orientation() != oldOtt)
        {
            resetToInitialDockWidgetSize();
        }
    }

    r_int32 CAutoHidePanel::tabIndex() const
    {
        return impl->m_pSideTab->tabIndex();
    }
}

