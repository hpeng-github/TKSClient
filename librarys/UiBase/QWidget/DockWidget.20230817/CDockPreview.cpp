#include "CDockPreview.h"
#include "CDockBerth.h"
#include "CDockPanel.h"
#include "CDockContainer.h"
#include "CDockManager.h"
#include "IDockableWidget.h"

namespace LKB
{
    /************************************************************************/
    /* class IDockPreview                                                   */
    /************************************************************************/
    IDockPreview::IDockPreview(int nPanelGroupID, QWidget* parent /*= NULL*/)
        : CWidget("lk_idockpreview", parent)
        , m_nPanelGroupID(nPanelGroupID)
        , m_eDraggState(EDGS_Inactive)
    {
        
    }

    IDockPreview::~IDockPreview()
    {

    }

    void IDockPreview::updateWindowTitle()
    {

    }

    void IDockPreview::setState(EDragState eState)
    {
        m_eDraggState = eState;
    }

    bool IDockPreview::isState(EDragState eState) const
    {
        return eState == m_eDraggState;
    }

    void IDockPreview::setDockableWidget(IDockableWidget* pWidget)
    {

    }

    void IDockPreview::setDockContainer(CDockContainer* pContainer)
    {

    }

    CDockPanel* IDockPreview::dockPanel() const
    {
        return NULL;
    }

    IDockableWidget* IDockPreview::topLevelDockableWidget() const
    {
        return NULL;
    }

    void IDockPreview::hideAndDeleteLater()
    {
        hide();
        deleteLater();
    }


    /************************************************************************/
    /* class CDockPreview                                                   */
    /************************************************************************/
    CDockPreview::CDockPreview(int nPanelGroupID, QWidget* parent /*= NULL*/)
        : IDockPreview(nPanelGroupID, parent)
        , m_pDockPanel(NULL)
    {
        m_pDockPanel = new CDockPanel(nPanelGroupID, Qt::Horizontal, this);

        setWindowFlags(Qt::Window | Qt::WindowMaximizeButtonHint | Qt::WindowCloseButtonHint);
        QBoxLayout* layout = new QBoxLayout(QBoxLayout::TopToBottom);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);
        setLayout(layout);
        layout->addWidget(m_pDockPanel);

        CDockManager::instance()->registerDockPreview(this);
    }

    CDockPreview::~CDockPreview()
    {
        CDockManager::instance()->registerDockPreview(this);
    }

    void CDockPreview::titleMouseReleaseEvent()
    {
        setState(EDGS_Inactive);
        if (!m_pTopPanel)
        {
            return;
        }

        if (EArea_DefaultDock != CDockManager::instance()->centerState(false)
            || EArea_DefaultDock != CDockManager::instance()->borderState(false))
        {
            CDockBerth* pBerth = CDockManager::instance()->borderBerth();
            if (!pBerth->dropBerthRect().isValid())
            {
                pBerth = CDockManager::instance()->centerBerth();
            }

            // Resize the floating widget to the size of the highlighted drop area
            // rectangle
            QRect ret = pBerth->dropBerthRect();
            int nFrameWidth = (frameSize().width() - rect().width()) / 2;
            int nTitleBarHeight = frameSize().height() - rect().height() - nFrameWidth;
            if (ret.isValid())
            {
                QPoint ptTopLeft = pBerth->mapToGlobal(ret.topLeft());
                ptTopLeft.ry() += nTitleBarHeight;
                setGeometry(QRect(ptTopLeft, QSize(ret.width(), ret.height() - nTitleBarHeight)));
                QApplication::processEvents();
            }
            m_pTopPanel->dropPreviewWidget(this, QCursor::pos());
        }

        CDockManager::instance()->hideBerth();
    }

    void CDockPreview::updateBerth(const QPoint& glbPos)
    {
        if (isHidden())
        {
            return;
        }

        QList<CDockPanel*> panels = CDockManager::instance()->dockPanels();
        CDockPanel* pTopPanel = NULL;
        for (CDockPanel* pPanel : panels)
        {
            if (!pPanel || pPanel->isHidden())
            {
                continue;
            }

            if (pPanel == m_pDockPanel)
            {
                continue;
            }

            QPoint mappedPos = pPanel->mapFromGlobal(glbPos);
            if (pPanel->rect().contains(mappedPos))
            {
                if (!pTopPanel || pPanel->isInFrontOf(pTopPanel))
                {
                    pTopPanel = pPanel;
                }
            }
        }

        m_pTopPanel = pTopPanel;
        CDockBerth* pBorderBerth = CDockManager::instance()->borderBerth();
        CDockBerth* pCenterBerth = CDockManager::instance()->centerBerth();

        if (!pTopPanel)
        {
            pBorderBerth->hideBerth();
            pCenterBerth->hideBerth();
            return;
        }

        int nVisibleDockContainers = pTopPanel->visibleDockContainerCount();
        pBorderBerth->setAllowedAreaStates(nVisibleDockContainers > 1 ? EArea_OuterDock : EArea_AllDocks);
        EDockAreaState eBorderAreaState = pBorderBerth->showBerth(pTopPanel);
        pBorderBerth->setPreviewEnabled(EArea_DefaultDock != eBorderAreaState);
        CDockContainer* pContainer = pTopPanel->dockContainerAt(glbPos);
        if (pContainer && pContainer->isVisible() && nVisibleDockContainers > 0)
        {
            pCenterBerth->setPreviewEnabled(true);
            pCenterBerth->setAllowedAreaStates((1 == nVisibleDockContainers) ? EArea_DefaultDock : pContainer->allowedStates());
            EDockAreaState eCenterAreaState = pCenterBerth->showBerth(pContainer);

            // A CenterDockWidgetArea for the dockAreaOverlay() indicates that
            // the mouse is in the title bar. If the ContainerArea is valid
            // then we ignore the dock area of the dockAreaOverlay() and disable
            // the drop preview
            if (eBorderAreaState == eCenterAreaState
                && eBorderAreaState != EArea_DefaultDock)
            {
                pCenterBerth->setPreviewEnabled(false);
                pBorderBerth->setPreviewEnabled(true);
            }
            else
            {
                pBorderBerth->setPreviewEnabled(EArea_DefaultDock == eCenterAreaState);
            }
        }
        else
        {
            pBorderBerth->hideBerth();
        }
    }

    CDockPanel* CDockPreview::dockPanel() const
    {
        return m_pDockPanel;
    }

    void CDockPreview::startDragging(const QPoint& dragStartPos, const QSize& size, EDragState eState)
    {
        resize(size);
        m_dragStartMousePosition = dragStartPos;
        std::cout << m_dragStartMousePosition.x() << "," << m_dragStartMousePosition.y() << std::endl;
        setState(eState);
        moveDragging();
        show();
    }

    void CDockPreview::moveDragging()
    {
        int nBorderSize = (frameSize().width() - size().width()) / 2;
        const QPoint moveToPos = QCursor::pos() - m_dragStartMousePosition - QPoint(nBorderSize, 0);
        move(moveToPos);

        switch (m_eDraggState)
        {
        case EDGS_Mouse_Pressed:
            {
                setState(EDGS_Widget_Dragging);
                updateBerth(QCursor::pos());
            }
            break;

        case EDGS_Widget_Dragging:
            {
                updateBerth(QCursor::pos());
            }
            break;

        default:
            break;
        }
    }

    void CDockPreview::finishDragging()
    {
        titleMouseReleaseEvent();
    }

    void CDockPreview::updateWindowTitle()
    {
        if (!m_pDockPanel)
        {
            return;
        }

        CDockContainer* pTopLevelContainer = m_pDockPanel->topLevelDockContainer();
        if (pTopLevelContainer)
        {
            IDockableWidget* pCurrentWidget = pTopLevelContainer->currentDockableWidget();
            if (pCurrentWidget)
            {
                reflectCurrentWidget(pCurrentWidget);
            }
        }
        else
        {
            setWindowTitle(qApp->applicationDisplayName());
            setWindowIcon(QApplication::windowIcon());
        }
    }

    void CDockPreview::setDockableWidget(IDockableWidget* pWidget)
    {
        m_pDockPanel->addDockableWidget(pWidget, EArea_CenterDock);
        IDockableWidget* pTopLevelWidget = topLevelDockableWidget();
        if (pTopLevelWidget)
        {
            //pTopLevelWidget->emitTopLevelChanged(true);
        }

        //d->DockManager->notifyWidgetOrAreaRelocation(DockWidget);
    }

    void CDockPreview::setDockContainer(CDockContainer* pContainer)
    {
        m_pDockPanel->addDockContainer(pContainer);
        IDockableWidget* pTopLevelWidget = topLevelDockableWidget();
        if (pTopLevelWidget)
        {
            //pTopLevelWidget->emitTopLevelChanged(true);
        }

        //d->DockManager->notifyWidgetOrAreaRelocation(DockArea);
    }

    void CDockPreview::reflectCurrentWidget(IDockableWidget* pWidget)
    {
        if (!pWidget)
        {
            return;
        }

        // reflect CurrentWidget's title if configured to do so, otherwise display application name as window title
        if (CDockManager::testAttribute(EAB_FloatingContainerHasWidgetTitle))
        {
            setWindowTitle(pWidget->windowTitle());
        }
        else
        {
            setWindowTitle(qApp->applicationDisplayName());
        }

        // reflect CurrentWidget's icon if configured to do so, otherwise display application icon as window icon
        QIcon currentIcon = pWidget->icon();
        if (CDockManager::testAttribute(EAB_FloatingContainerHasWidgetIcon) && !currentIcon.isNull())
        {
            setWindowIcon(currentIcon);
        }
        else
        {
            setWindowIcon(QApplication::windowIcon());
        }
    }

#if (QT_VERSION < QT_VERSION_CHECK(6, 0, 0))
    bool CDockPreview::nativeEvent(const QByteArray& eventType, void* message, long* result)
#else
    bool CDockPreview::nativeEvent(const QByteArray& eventType, void* message, qintptr* result)
#endif
    {
        IDockPreview::nativeEvent(eventType, message, result);
        MSG* msg = static_cast<MSG*>(message);
        switch (msg->message)
        {
        case WM_MOVING:
            {
                if (isState(EDGS_Widget_Dragging))
                {
                    updateBerth(QCursor::pos());
                }
            }
            break;

        case WM_NCLBUTTONDOWN:
            if (msg->wParam == HTCAPTION && isState(EDGS_Inactive))
            {
                m_dragStartMousePosition = pos();
                setState(EDGS_Mouse_Pressed);
            }
            break;

        case WM_NCLBUTTONDBLCLK:
            setState(EDGS_Inactive);
            break;

        case WM_ENTERSIZEMOVE:
            if (isState(EDGS_Mouse_Pressed))
            {
                setState(EDGS_Widget_Dragging);
                updateBerth(QCursor::pos());
            }
            break;

        case WM_EXITSIZEMOVE:
            if (isState(EDGS_Widget_Dragging))
            {
                if (::GetAsyncKeyState(VK_ESCAPE) & 0x8000)
                {
                    handleEscapeKey();
                }
                else
                {
                    titleMouseReleaseEvent();
                }
            }
            break;
        }
        return false;
    }

    void CDockPreview::handleEscapeKey()
    {
        setState(EDGS_Inactive);
        CDockManager::instance()->hideBerth();
    }

    IDockableWidget* CDockPreview::topLevelDockableWidget() const
    {
        if (m_pDockPanel)
        {
            return m_pDockPanel->topLevelDockableWidget();
        }
        return NULL;
    }

    /************************************************************************/
    /* class CDockTranslucentPreview                                        */
    /************************************************************************/
    CDockTranslucentPreview::CDockTranslucentPreview(int nPanelGroupID, QWidget* parent /*= NULL*/)
        : IDockPreview(nPanelGroupID, parent)
        , m_pCurrentContainer(NULL)
        , m_pContentWidget(NULL)
    {
        setAttribute(Qt::WA_DeleteOnClose);
        if (CDockManager::testAttribute(EAB_DragPreviewHasWindowFrame))
        {
            setWindowFlags(Qt::Window | Qt::WindowMaximizeButtonHint | Qt::WindowCloseButtonHint);
        }
        else
        {
            setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
            setAttribute(Qt::WA_NoSystemBackground);
            setAttribute(Qt::WA_TranslucentBackground);
        }

#ifdef Q_OS_LINUX
        setWindowFlags(windowFlags() | Qt::WindowStaysOnTopHint | Qt::X11BypassWindowManagerHint);
#endif

        setWindowOpacity(0.6);

        // Create a static image of the widget that should get undocked
        // This is like some kind preview image like it is uses in drag and drop
        // operations
        connect(qApp, SIGNAL(applicationStateChanged(Qt::ApplicationState)),
            SLOT(onApplicationStateChanged(Qt::ApplicationState)));

        // The only safe way to receive escape key presses is to install an event
        // filter for the application object
        qApp->installEventFilter(this);
    }

    CDockTranslucentPreview::~CDockTranslucentPreview()
    {

    }

    void CDockTranslucentPreview::startDragging(const QPoint& dragStartPos, const QSize& size, EDragState eState)
    {
        resize(size);
        m_dragStartMousePosition = dragStartPos;
        std::cout << m_dragStartMousePosition.x() << "," << m_dragStartMousePosition.y() << std::endl;
        moveDragging();
        show();
    }

    void CDockTranslucentPreview::moveDragging()
    {
        int nBorderSize = (frameSize().width() - size().width()) / 2;
        const QPoint moveToPos = QCursor::pos() - m_dragStartMousePosition - QPoint(nBorderSize, 0);
        move(moveToPos);
        updateBerth(QCursor::pos());
    }

    void CDockTranslucentPreview::finishDragging()
    {
        EDockAreaState centerState = CDockManager::instance()->centerBerth()->visibleDropAreaStateUnderCursor();
        EDockAreaState borderState = CDockManager::instance()->borderBerth()->visibleDropAreaStateUnderCursor();
        if (!m_pTopPanel)
        {
            createDockPreview();
        }
        else if (EArea_DefaultDock != centerState)
        {
            m_pTopPanel->transferWidget(m_pContentWidget, centerState, m_pTopPanel->dockContainerAt(QCursor::pos()));
        }
        else if (EArea_DefaultDock != borderState)
        {
            // If there is only one single dock area, and we drop into the center
            // then we tabify the dropped widget into the only visible dock area
            if (m_pTopPanel->visibleDockContainerCount() <= 1 && EArea_CenterDock == borderState)
            {
                m_pTopPanel->transferWidget(m_pContentWidget, borderState, m_pTopPanel->dockContainerAt(QCursor::pos()));
            }
            else
            {
                m_pTopPanel->transferWidget(m_pContentWidget, borderState, NULL);
            }
        }
        else
        {
            createDockPreview();
        }

        close();
        CDockManager::instance()->hideBerth();
    }

    void CDockTranslucentPreview::setDockableWidget(IDockableWidget* pWidget)
    {
        setContentWidget(pWidget);
        if (pWidget->dockContainer()->visibleWidgetsCount() == 1)
        {
            m_pCurrentContainer = pWidget->dockContainer();
        }
        setWindowTitle(pWidget->windowTitle());
    }

    void CDockTranslucentPreview::setDockContainer(CDockContainer* pContainer)
    {
        m_pCurrentContainer = pContainer;
        setContentWidget(pContainer);
        if (pContainer->currentDockableWidget())
        {
            setWindowTitle(pContainer->currentDockableWidget()->windowTitle());
        }
    }

    void CDockTranslucentPreview::setContentWidget(QWidget* pWidget)
    {
        m_pContentWidget = pWidget;
        if (m_pContentWidget)
        {
            if (CDockManager::testAttribute(EAB_DragPreviewShowsContentPixmap))
            {
                m_contentPreviewPixmap = QPixmap(m_pContentWidget->size());
                m_pContentWidget->render(&m_contentPreviewPixmap);
            }
        }
    }

    void CDockTranslucentPreview::onApplicationStateChanged(Qt::ApplicationState state)
    {
        if (Qt::ApplicationActive != state)
        {
            disconnect(qApp, SIGNAL(applicationStateChanged(Qt::ApplicationState)),
                this, SLOT(onApplicationStateChanged(Qt::ApplicationState)));
            cancelDragging();
        }
    }

    void CDockTranslucentPreview::updateBerth(const QPoint& ptGlobal)
    {
        if (isHidden())
        {
            return;
        }

        CDockPanel* pTopPanel = NULL;
        const QList<CDockPanel*>& panels = CDockManager::instance()->dockPanels();
        for (CDockPanel* pPanel : panels)
        {
            if (!pPanel || !pPanel->isVisible())
            {
                continue;
            }

            QPoint ptMapped = pPanel->mapFromGlobal(ptGlobal);
            if (pPanel->rect().contains(ptMapped))
            {
                if (!pTopPanel || pPanel->isInFrontOf(pTopPanel))
                {
                    pTopPanel = pPanel;
                }
            }
        }

        m_pTopPanel = pTopPanel;
        CDockBerth* pBorderBerth = CDockManager::instance()->borderBerth();
        CDockBerth* pCenterBerth = CDockManager::instance()->centerBerth();

        EDockAreaState borderState = pBorderBerth->dockAreaStateUnderCursor();
        EDockAreaState centerState = pCenterBerth->dockAreaStateUnderCursor();

        if (!m_pTopPanel)
        {
            pBorderBerth->hideBerth();
            pCenterBerth->hideBerth();
            if (CDockManager::testAttribute(EAB_DragPreviewIsDynamic))
            {
                setHidden(false);
            }
            return;
        }

        int nVisibleContainer = m_pTopPanel->visibleDockContainerCount();
        pBorderBerth->setAllowedAreaStates(nVisibleContainer > 1 ? EArea_OuterDock : EArea_AllDocks);
        CDockContainer* pContainer = m_pTopPanel->dockContainerAt(ptGlobal);
        if (pContainer && pContainer->isVisible() && nVisibleContainer >= 0 && pContainer != m_pCurrentContainer)
        {
            pCenterBerth->setPreviewEnabled(true);
            pCenterBerth->setAllowedAreaStates((nVisibleContainer == 1) ? EArea_DefaultDock : pContainer->allowedStates());
            EDockAreaState state = pCenterBerth->showBerth(pContainer);

            // A CenterDockWidgetArea for the dockAreaOverlay() indicates that
            // the mouse is in the title bar. If the ContainerArea is valid
            // then we ignore the dock area of the dockAreaOverlay() and disable
            // the drop preview
            if (EArea_CenterDock == state && EArea_DefaultDock != borderState)
            {
                pCenterBerth->setPreviewEnabled(false);
                pBorderBerth->setPreviewEnabled(true);
            }
            else
            {
                pBorderBerth->setPreviewEnabled(EArea_DefaultDock == state);
            }
            pBorderBerth->showBerth(m_pTopPanel);
        }
        else
        {
            pCenterBerth->hideBerth();
            // If there is only one single visible dock area in a container, then
            // it does not make sense to show a dock overlay because the dock area
            // would be removed and inserted at the same position
            if (1 == nVisibleContainer)
            {
                pBorderBerth->hideBerth();
            }
            else
            {
                pBorderBerth->showBerth(m_pTopPanel);
            }

            if (pContainer == m_pCurrentContainer && EArea_DefaultDock == borderState)
            {
                m_pTopPanel = NULL;
            }
        }

        if (CDockManager::testAttribute(EAB_DragPreviewIsDynamic))
        {
            setHidden(EArea_DefaultDock != centerState || EArea_DefaultDock != borderState);
        }
    }

    void CDockTranslucentPreview::paintEvent(QPaintEvent* e)
    {
        if (isHidden())
        {
            return;
        }

        QPainter painter(this);
        if (CDockManager::testAttribute(EAB_DragPreviewShowsContentPixmap))
        {
            painter.drawPixmap(QPoint(0, 0), m_contentPreviewPixmap);
        }

        // If we do not have a window frame then we paint a QRubberBand like
        // frameless window
        if (!CDockManager::testAttribute(EAB_DragPreviewHasWindowFrame))
        {
            QColor clr = palette().color(QPalette::Active, QPalette::Highlight);
            QPen pen = painter.pen();
            pen.setColor(clr.darker(120));
            pen.setStyle(Qt::SolidLine);
            pen.setWidth(1);
            pen.setCosmetic(true);
            painter.setPen(pen);
            clr = clr.lighter(130);
            clr.setAlpha(64);
            painter.setBrush(clr);
            painter.drawRect(rect().adjusted(0, 0, -1, -1));
        }
    }

    void CDockTranslucentPreview::cancelDragging()
    {
        CDockManager::instance()->hideBerth();
        close();
    }

    void CDockTranslucentPreview::createDockPreview()
    {
        IDockableWidget* pDockableWidget = qobject_cast<IDockableWidget*>(m_pContentWidget);
        CDockContainer* pDockContainer = qobject_cast<CDockContainer*>(m_pContentWidget);

        CDockPreview* pDockPreview = NULL;
        if (pDockableWidget && pDockableWidget->features().testFlag(EFeature_Floatable))
        {
            pDockPreview = new CDockPreview(m_nPanelGroupID);
            pDockPreview->setDockableWidget(pDockableWidget);
        }
        else if (pDockContainer && pDockContainer->features().testFlag(EFeature_Floatable))
        {
            pDockPreview = new CDockPreview(m_nPanelGroupID);
            pDockPreview->setDockContainer(pDockContainer);
        }

        if (pDockPreview)
        {
            pDockPreview->setGeometry(this->geometry());
            pDockPreview->show();

            if (!CDockManager::testAttribute(EAB_DragPreviewHasWindowFrame))
            {
                QApplication::processEvents();
                int nFrameHeight = pDockPreview->frameGeometry().height() - pDockPreview->geometry().height();
                QRect rtFixedGeometry = this->geometry();
                rtFixedGeometry.adjust(0, QTextFormat::FrameHeight, 0, 0);
                pDockPreview->setGeometry(rtFixedGeometry);
            }
        }
    }

}