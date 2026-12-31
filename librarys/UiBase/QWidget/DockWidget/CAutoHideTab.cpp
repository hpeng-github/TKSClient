#include "CAutoHideTab.h"

#include "CAutoHidePanel.h"
#include "CAutoHideSideBar.h"
#include "CDockArea.h"
#include "IDockManager.h"
#include "IDockableWidget.h"
#include "CFloatingDragPreview.h"
#include "CDockOverlay.h"
#include <QtWidgets/qmenu.h>
#include <QtWidgets/qstyleoption.h>

namespace tkb
{
    static const char* const LocationProperty = "location";

    /************************************************************************/
    /* class CAutoHideTabPrivate                                            */
    /************************************************************************/
    class CAutoHideTabPrivate
    {
    public:
        CAutoHideTabPrivate(CAutoHideTab* impl)
            : impl(impl)
            , m_bMousePressed(false)
            , m_orientation(Qt::Vertical)
            , m_eDragState(Drag_Inactive)
            , m_htOrientation(Orient_Horizontal)
            , m_pSideBar(nullptr)
            , m_pDockWidget(nullptr)
            , m_pFloatingWidget(nullptr)
        {

        }

        void updateOrientation()
        {
            bool bIconOnly = CDockConfig::testAutoHideFlag(AutoHide_IconOnly);
            if (bIconOnly && !impl->icon().isNull())
            {
                impl->setText("");
                impl->setOrientation(Qt::Horizontal);
            }
            else
            {
                ESideBarLocation area = m_pSideBar->sideBarLocation();
                impl->setOrientation((area == SB_Bottom || area == SB_Top) ? Qt::Horizontal : Qt::Vertical);
            }
        }

        IDockPanel* dockPanel() const
        {
            return m_pDockWidget ? m_pDockWidget->dockPanel() : nullptr;
        }

        void forwardEventToDockContainer(QEvent* e)
        {
            IDockPanel* DockContainer = dockPanel();
            if (DockContainer)
            {
                DockContainer->handleAutoHideWidgetEvent(e, impl);
            }
        }

        QAction* createAutoHideToAction(const QString& qsTitle, ESideBarLocation location, QMenu* pMenu)
        {
            QAction* pAction = pMenu->addAction(qsTitle);
            pAction->setProperty("location", location);
            QObject::connect(pAction, &QAction::triggered, impl, &CAutoHideTab::slotAutoHideToActionClicked);
            pAction->setEnabled(location != impl->sideBarLocation());
            return pAction;
        }

        bool isDraggingState(EDragState dragState) const
        {
            return m_eDragState == dragState;
        }

        void saveDragStartMousePosition(const QPoint& ptGlobal)
        {
            m_ptGlobalDragStartMousePosition = ptGlobal;
            m_ptDragStartMousePosition = impl->mapFromGlobal(ptGlobal);
        }

        bool startFloating(EDragState eState = Drag_WidgetDragging)
        {
            m_eDragState = eState;

            IFloatingWidget* pFloatingWidget = nullptr;
            CDockArea* pDockArea = m_pDockWidget->dockArea();
            pFloatingWidget = createFloatingWidget(pDockArea);
            QSize size = pDockArea->size();
            QPoint ptStart = m_ptDragStartMousePosition;
            CAutoHidePanel* pAutoHidePanel = m_pDockWidget->autoHidePanel();
            m_dragStartOrientation = pAutoHidePanel->orientation();
            switch (m_pSideBar->sideBarLocation())
            {
            case SB_Left:
                ptStart.rx() = pAutoHidePanel->rect().left() + 10;
                break;

            case SB_Right:
                ptStart.rx() = pAutoHidePanel->rect().right() - 10;
                break;

            case SB_Top:
                ptStart.ry() = pAutoHidePanel->rect().top() + 10;
                break;

            case SB_Bottom:
                ptStart.ry() = pAutoHidePanel->rect().bottom() - 10;
                break;

            case SB_None:
                return false;
            }
            pFloatingWidget->startFloating(ptStart, size, Drag_WidgetDragging, impl);
            IDockManager* pDockManager = m_pDockWidget->dockManager();
            CDockOverlay* pOverlay = pDockManager->areaOverlay();
            pOverlay->setAllowedAreas(Area_Outer);
            m_pFloatingWidget = pFloatingWidget;
            qApp->postEvent(m_pDockWidget, new QEvent((QEvent::Type)DockedWidgetDragStartEvent));

            return true;
        }

        template <typename T>
        IFloatingWidget* createFloatingWidget(T* pWidget)
        {
            CFloatingDragPreview* w = new CFloatingDragPreview(pWidget);
            impl->connect(w, &CFloatingDragPreview::sigDraggingCanceled, [=]()
                {
                    m_eDragState = Drag_Inactive;
                });
            return w;
        }

        CAutoHideTab*                      impl;
        bool                               m_bMousePressed;
        QPoint                             m_ptDragStartMousePosition;
        QPoint                             m_ptGlobalDragStartMousePosition;
        EDragState                         m_eDragState;
        ETabOrientation                     m_htOrientation;
        Qt::Orientation                    m_dragStartOrientation;
        Qt::Orientation                    m_orientation;
        QElapsedTimer                      m_timeSinceHoverMousePress;
        IDockableWidget*                       m_pDockWidget;
        CAutoHideSideBar*                  m_pSideBar;
        IFloatingWidget*                   m_pFloatingWidget;
    }; // class CAutoHideTabPrivate

    void CAutoHideTab::paintEvent(QPaintEvent* event)
    {
        Q_UNUSED(event);

        QStylePainter painter(this);
        QStyleOptionButton option;
        initStyleOption(&option);

        if (Orient_VerticalTB == impl->m_htOrientation)
        {
            painter.rotate(90);
            painter.translate(0, -1 * width());
            option.rect = option.rect.transposed();
        }
        else if (Orient_VerticalBT == impl->m_htOrientation)
        {
            painter.rotate(-90);
            painter.translate(-1 * height(), 0);
            option.rect = option.rect.transposed();
        }

        painter.drawControl(QStyle::CE_PushButton, option);
    }

    void CAutoHideTab::setSideBar(CAutoHideSideBar* pSideBar)
    {
        impl->m_pSideBar = pSideBar;
        if (impl->m_pSideBar)
        {
            impl->updateOrientation();
        }
    }

    CAutoHideSideBar* CAutoHideTab::sideBar() const
    {
        return impl->m_pSideBar;
    }

    void CAutoHideTab::removeFromSideBar()
    {
        if (!impl->m_pSideBar)
        {
            return;
        }

        impl->m_pSideBar->removeTab(this);
        setSideBar(nullptr);
    }


    /************************************************************************/
    /* class CAutoHideTab                                                   */
    /************************************************************************/
    CAutoHideTab::CAutoHideTab(QWidget* parent)
        : CPushButton(-1, "", parent)
    {
        impl = boost::make_shared<CAutoHideTabPrivate>(this);
        setAttribute(Qt::WA_NoMousePropagation);
        setFocusPolicy(Qt::NoFocus);
    }

    CAutoHideTab::~CAutoHideTab()
    {

    }

    void CAutoHideTab::updateStyle()
    {
        repolishStyle(this, Repolish_Direct);
        update();
    }

    ESideBarLocation CAutoHideTab::sideBarLocation() const
    {
        if (impl->m_pSideBar)
        {
            return impl->m_pSideBar->sideBarLocation();
        }
        return SB_Left;
    }

    void CAutoHideTab::setOrientation(Qt::Orientation orientation)
    {
        impl->m_orientation = orientation;
        if (this->orientation() == Qt::Horizontal)
        {
            setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        }
        else
        {
            setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Minimum);
        }

        setButtonOrientation((Qt::Horizontal == orientation) ? Orient_Horizontal : Orient_VerticalTB);
        updateStyle();
    }

    Qt::Orientation CAutoHideTab::orientation() const
    {
        return impl->m_orientation;
    }

    bool CAutoHideTab::isActiveTab() const
    {
        if (impl->m_pDockWidget && impl->m_pDockWidget->autoHidePanel())
        {
            return impl->m_pDockWidget->autoHidePanel()->isVisible();
        }

        return false;
    }

    IDockableWidget* CAutoHideTab::dockWidget() const
    {
        return impl->m_pDockWidget;
    }

    void CAutoHideTab::setDockWidget(IDockableWidget* pDockWidget)
    {
        if (!pDockWidget)
        {
            return;
        }
        impl->m_pDockWidget = pDockWidget;
        setText(pDockWidget->windowTitle());
        setIcon(pDockWidget->icon());
        setToolTip(pDockWidget->windowTitle());
    }

    bool CAutoHideTab::event(QEvent* e)
    {
        if (!CDockConfig::testAutoHideFlag(AutoHide_MouseOver))
        {
            return Super::event(e);
        }

        switch (e->type())
        {
        case QEvent::Enter:
        case QEvent::Leave:
            impl->forwardEventToDockContainer(e);
            break;

        default:
            break;
        }
        return Super::event(e);
    }

    bool CAutoHideTab::isIconOnly() const
    {
        return CDockConfig::testAutoHideFlag(AutoHide_IconOnly) && !icon().isNull();
    }

    void CAutoHideTab::contextMenuEvent(QContextMenuEvent* e)
    {
        e->accept();
        impl->saveDragStartMousePosition(e->globalPos());

        const bool isFloatable = impl->m_pDockWidget->features().testFlag(Feat_Floatable);

        QMenu menu(this);
        QAction* pAction = menu.addAction(tr("Detach"), this, SLOT(slotDockWidgetFloating()));
        pAction->setEnabled(isFloatable);
        bool bPinnable = impl->m_pDockWidget->features().testFlag(Feat_Pinnable);
        pAction->setEnabled(bPinnable);

        QMenu* pMenu = menu.addMenu(tr("Pin To..."));
        pMenu->setEnabled(bPinnable);
        impl->createAutoHideToAction(tr("top"), SB_Top, pMenu);
        impl->createAutoHideToAction(tr("left"), SB_Left, pMenu);
        impl->createAutoHideToAction(tr("tight"), SB_Right, pMenu);
        impl->createAutoHideToAction(tr("bottom"), SB_Bottom, pMenu);

        pAction = menu.addAction(tr("unpin (dock)"), this, SLOT(slotUnpinDockWidget()));
        menu.addSeparator();
        pAction = menu.addAction(tr("close"), this, SLOT(slotRequestCloseDockWidget()));
        pAction->setEnabled(impl->m_pDockWidget->features().testFlag(Feat_Closable));

        menu.exec(e->globalPos());
    }

    void CAutoHideTab::slotDockWidgetFloating()
    {
        impl->m_pDockWidget->slotSetFloating();
    }

    void CAutoHideTab::slotUnpinDockWidget()
    {
        impl->m_pDockWidget->slotSetAutoHide(false);
    }

    void CAutoHideTab::slotAutoHideToActionClicked()
    {
        r_int32 nLocation = sender()->property(LocationProperty).toInt();
        impl->m_pDockWidget->slotSetAutoHide(true, (ESideBarLocation)nLocation);
    }

    void CAutoHideTab::mousePressEvent(QMouseEvent* e)
    {
        // If AutoHide_MouseOver is active, then the showing is triggered
        // by a MousePressEvent sent to this tab. To prevent accidental hiding
        // of the tab by a mouse click, we wait at least 500 ms before we accept
        // the mouse click
        if (!e->spontaneous())
        {
            impl->m_timeSinceHoverMousePress.restart();
            impl->forwardEventToDockContainer(e);
        }
        else if (impl->m_timeSinceHoverMousePress.hasExpired(500))
        {
            impl->forwardEventToDockContainer(e);
        }

        if (e->button() == Qt::LeftButton)
        {
            e->accept();
            impl->m_bMousePressed = true;
            impl->saveDragStartMousePosition(globalPositionOf(e));
            impl->m_eDragState = Drag_MousePressed;
        }
        Super::mousePressEvent(e);
    }

    void CAutoHideTab::mouseReleaseEvent(QMouseEvent* e)
    {
        if (e->button() == Qt::LeftButton)
        {
            impl->m_bMousePressed = false;
            EDragState currentDragState = impl->m_eDragState;
            impl->m_ptGlobalDragStartMousePosition = QPoint();
            impl->m_ptDragStartMousePosition = QPoint();
            impl->m_eDragState = Drag_Inactive;

            switch (currentDragState)
            {
            case Drag_MouseTab:
                // End of tab moving, emit signal
                /*if (impl->m_pDockArea)
                {
                    ev->accept();
                    Q_EMIT sigMoved(globalPositionOf(ev));
                }*/
                break;

            case Drag_WidgetDragging:
                e->accept();
                impl->m_pFloatingWidget->finishDragging();
                if (impl->m_pDockWidget->isAutoHide() && impl->m_dragStartOrientation != orientation())
                {
                    impl->m_pDockWidget->autoHidePanel()->resetToInitialDockWidgetSize();
                }
                break;

            default:
                break; // do nothing
            }
        }

        Super::mouseReleaseEvent(e);
    }


    //============================================================================
    void CAutoHideTab::mouseMoveEvent(QMouseEvent* e)
    {
        if (!(e->buttons() & Qt::LeftButton) || impl->isDraggingState(Drag_Inactive))
        {
            impl->m_eDragState = Drag_Inactive;
            Super::mouseMoveEvent(e);
            return;
        }

        // move floating window
        if (impl->isDraggingState(Drag_WidgetDragging))
        {
            impl->m_pFloatingWidget->moveFloating();
            Super::mouseMoveEvent(e);
            return;
        }

        // move tab
        if (impl->isDraggingState(Drag_MouseTab))
        {
            // Moving the tab is always allowed because it does not mean moving the
            // dock widget around
            //impl->moveTab(ev);
        }

        QPoint ptMapped = mapToParent(e->pos());
        bool bMouseOutsideBar = (ptMapped.x() < 0) || (ptMapped.x() > parentWidget()->rect().right());
        // Maybe a fixed drag distance is better here ?
        r_int32 nDragDistanceY = qAbs(impl->m_ptGlobalDragStartMousePosition.y() - globalPositionOf(e).y());
        if (nDragDistanceY >= IDockManager::startDragDistance() || bMouseOutsideBar)
        {
            // bFloating is only allowed for widgets that are floatable
            // We can create the drag preview if the widget is movable.
            EDockFeatures features = impl->m_pDockWidget->features();
            if (features.testFlag(Feat_Floatable) || (features.testFlag(Feat_Movable)))
            {
                impl->startFloating();
            }
            return;
        }

        Super::mouseMoveEvent(e);
    }

    void CAutoHideTab::slotRequestCloseDockWidget()
    {
        impl->m_pDockWidget->slotRequestCloseDockWidget();
    }

    r_int32 CAutoHideTab::tabIndex() const
    {
        if (!impl->m_pSideBar)
        {
            return -1;
        }

        return impl->m_pSideBar->indexOfTab(*this);
    }

    QSize CAutoHideTab::sizeHint() const
    {
        QSize sh = QPushButton::sizeHint();
        if (impl->m_htOrientation != Orient_Horizontal)
        {
            sh.transpose();
        }

        return sh;
    }

    ETabOrientation CAutoHideTab::buttonOrientation() const
    {
        return impl->m_htOrientation;
    }

    void CAutoHideTab::setButtonOrientation(ETabOrientation eOrientation)
    {
        impl->m_htOrientation = eOrientation;
        updateGeometry();
    }

}
