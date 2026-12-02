#include "CFloatingDragPreview.h"
#include "CAutoHidePanel.h"
#include <iostream>

#include "IDockableWidget.h"
#include "CDockArea.h"
#include "IDockManager.h"
#include "IDockPanel.h"
#include "CDockOverlay.h"
#include "CAutoHidePanel.h"


namespace tkb
{
    /************************************************************************/
    /* class CFloatingDragPreviewPrivate                                    */
    /************************************************************************/
    class CFloatingDragPreviewPrivate
    {
    public:
        CFloatingDragPreviewPrivate(CFloatingDragPreview* _this)
            : impl(_this)
            , m_pContent(nullptr)
            , m_pDropPanel(nullptr)
            , m_pDockManager(nullptr)
            , m_pContentSourceContainer(nullptr)
            , m_bHidden(false)
            , m_bCanceled(false)
        {

        }

        void updateDropOverlays(const QPoint& ptGlobal)
        {
            if (!impl->isVisible() || !m_pDockManager)
            {
                return;
            }

            const QList<IDockPanel*> panels = m_pDockManager->dockContainers();
            IDockPanel* pTopPanel = nullptr;
            for (IDockPanel* pDockPanel : panels)
            {
                if (!pDockPanel->isVisible())
                {
                    continue;
                }

                QPoint ptMapped = pDockPanel->mapFromGlobal(ptGlobal);
                if (pDockPanel->rect().contains(ptMapped))
                {
                    if (!pTopPanel || pDockPanel->isInFrontOf(pTopPanel))
                    {
                        pTopPanel = pDockPanel;
                    }
                }
            }

            m_pDropPanel = pTopPanel;
            CDockOverlay* pContainerOverlay = m_pDockManager->areaOverlay();
            CDockOverlay* pDockAreaOverlay = m_pDockManager->dockAreaOverlay();

            if (!pTopPanel)
            {
                pContainerOverlay->hideOverlay();
                pDockAreaOverlay->hideOverlay();
                if (CDockConfig::testAttribute(Attr_DynamicDragPreview))
                {
                    setHidden(false);
                }
                return;
            }

            EDockAreaState dockDropArea = pDockAreaOverlay->dropAreaUnderCursor();
            EDockAreaState containerDropArea = pContainerOverlay->dropAreaUnderCursor();

            r_int32 nVisibleDockAreas = pTopPanel->visibleDockAreaCount();

            // Include the pOverlay widget we're dragging as a bVisible widget
            CDockArea* pTmpDockArea = qobject_cast<CDockArea*>(m_pContent);
            if (pTmpDockArea && pTmpDockArea->isAutoHide())
            {
                nVisibleDockAreas++;
            }

            EDockAreaStates allowedContainerAreas = (nVisibleDockAreas > 1) ? Area_Outer : Area_All;
            //pContainerOverlay->enableDropPreview(containerDropArea != Area_Default);
            CDockArea* pDockArea = pTopPanel->dockAreaAt(ptGlobal);
            // If the dock container contains only one single pDockArea, then we need
            // to respect the allowed areas - only the center area is relevant here because
            // all other allowed areas are from the container
            if (nVisibleDockAreas == 1 && pDockArea)
            {
                allowedContainerAreas.setFlag(Area_Center, pDockArea->allowedAreas().testFlag(Area_Center));
            }

            if (isContentPinnable())
            {
                allowedContainerAreas |= Area_AutoHide;
            }

            pContainerOverlay->setAllowedAreas(allowedContainerAreas);
            pContainerOverlay->enableDropPreview(containerDropArea != Area_Default);
            if (pDockArea && pDockArea->isVisible() && nVisibleDockAreas >= 0 && pDockArea != m_pContentSourceContainer)
            {
                pDockAreaOverlay->enableDropPreview(true);
                pDockAreaOverlay->setAllowedAreas((nVisibleDockAreas == 1) ? Area_NoDock : pDockArea->allowedAreas());
                EDockAreaState area = pDockAreaOverlay->showOverlay(pDockArea);

                // A Area_Center for the dockAreaOverlay() indicates that
                // the mouse is in the title bar. If the ContainerArea is valid
                // then we ignore the dock area of the dockAreaOverlay() and disable
                // the drop preview
                if ((area == Area_Center) && (containerDropArea != Area_Default))
                {
                    pDockAreaOverlay->enableDropPreview(false);
                    pContainerOverlay->enableDropPreview(true);
                }
                else
                {
                    pContainerOverlay->enableDropPreview(Area_Default == area);
                }
                pContainerOverlay->showOverlay(pTopPanel);
            }
            else
            {
                pDockAreaOverlay->hideOverlay();
                // If there is only one single bVisible dock area in a container, then
                // it does not make sense to show a dock pOverlay because the dock area
                // would be removed and inserted at the same position. Only auto hide
                // area is allowed
                if (nVisibleDockAreas == 1)
                {
                    pContainerOverlay->setAllowedAreas(Area_AutoHide);
                }
                pContainerOverlay->showOverlay(pTopPanel);

                if (pDockArea == m_pContentSourceContainer && Area_Default == containerDropArea)
                {
                    m_pDropPanel = nullptr;
                }
            }

            if (CDockConfig::testAttribute(Attr_DynamicDragPreview))
            {
                setHidden(dockDropArea != Area_Default || containerDropArea != Area_Default);
            }
        }

        void setHidden(bool Value)
        {
            m_bHidden = Value;
            impl->update();
        }

        void cancelDragging()
        {
            m_bCanceled = true;
            Q_EMIT impl->sigDraggingCanceled();
            m_pDockManager->areaOverlay()->hideOverlay();
            m_pDockManager->dockAreaOverlay()->hideOverlay();
            impl->close();
        }

        void createFloatingWidget()
        {
            IDockableWidget* pDockWidget = qobject_cast<IDockableWidget*>(m_pContent);
            CDockArea* pDockArea = qobject_cast<CDockArea*>(m_pContent);

            CFloatingPanel* pFloatingWidget = nullptr;
            if (pDockWidget && pDockWidget->features().testFlag(Feat_Floatable))
            {
                pFloatingWidget = new CFloatingPanel(pDockWidget);
            }
            else if (pDockArea && pDockArea->features().testFlag(Feat_Floatable))
            {
                pFloatingWidget = new CFloatingPanel(pDockArea);
            }

            if (pFloatingWidget)
            {
                pFloatingWidget->setGeometry(impl->geometry());
                pFloatingWidget->show();
                if (!CDockConfig::testAttribute(Attr_DragPreviewFrame))
                {
                    QApplication::processEvents();
                    r_int32 nFrameHeight = pFloatingWidget->frameGeometry().height() - pFloatingWidget->geometry().height();
                    QRect rtFixedGeometry = impl->geometry();
                    rtFixedGeometry.adjust(0, nFrameHeight, 0, 0);
                    pFloatingWidget->setGeometry(rtFixedGeometry);
                }
            }
        }

        bool isContentFloatable() const
        {
            return m_contentFeatures.testFlag(Feat_Floatable);
        }

        bool isContentPinnable() const
        {
            return m_contentFeatures.testFlag(Feat_Pinnable);
        }

        EDockFeatures contentFeatures() const
        {
            IDockableWidget* pDockWidget = qobject_cast<IDockableWidget*>(m_pContent);
            if (pDockWidget)
            {
                return pDockWidget->features();
            }

            CDockArea* pDockArea = qobject_cast<CDockArea*>(m_pContent);
            if (pDockArea)
            {
                return pDockArea->features();
            }

            return EDockFeatures();
        }

        CFloatingDragPreview*                              impl;
        bool                                               m_bHidden;
        bool                                               m_bCanceled;
        QPoint                                             m_ptDragStartMousePosition;
        QPixmap                                            m_pxmContentPreview;
        qreal                                              m_windowOpacity;
        EDockFeatures                    m_contentFeatures;
        QWidget*                                           m_pContent;
        IDockPanel*                                        m_pDropPanel;
        CDockArea*                                    m_pContentSourceContainer;
        IDockManager*                                    m_pDockManager;
    }; // class CFloatingDragPreviewPrivate


    /************************************************************************/
    /* class CFloatingDragPreview                                           */
    /************************************************************************/
    CFloatingDragPreview::CFloatingDragPreview(QWidget* pContent, QWidget* parent)
        : Super(parent)
    {
        impl = boost::make_shared<CFloatingDragPreviewPrivate>(this);
        impl->m_pContent = pContent;
        impl->m_contentFeatures = impl->contentFeatures();
        setAttribute(Qt::WA_DeleteOnClose);
        if (CDockConfig::testAttribute(Attr_DragPreviewFrame))
        {
            setWindowFlags(
                Qt::Window | Qt::WindowMaximizeButtonHint | Qt::WindowCloseButtonHint);
        }
        else
        {
            setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
            setAttribute(Qt::WA_NoSystemBackground);
            setAttribute(Qt::WA_TranslucentBackground);
        }

#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
        Qt::WindowFlags flags = windowFlags();
        flags |= Qt::WindowStaysOnTopHint | Qt::X11BypassWindowManagerHint;
        setWindowFlags(flags);
#endif

        // Create a static image of the widget that should get undocked
        // This is like some kind preview image like it is uses in drag and drop
        // operations
        if (CDockConfig::testAttribute(Attr_DragPreviewContent))
        {
            impl->m_pxmContentPreview = QPixmap(pContent->size());
            pContent->render(&impl->m_pxmContentPreview);
        }

        connect(qApp, SIGNAL(applicationStateChanged(Qt::ApplicationState)),
            SLOT(slotApplicationStateChanged(Qt::ApplicationState)));

        // The only safe way to receive escape key presses is to install an event
        // filter for the application object
        qApp->installEventFilter(this);
    }

    CFloatingDragPreview::CFloatingDragPreview(IDockableWidget* pContent)
        : CFloatingDragPreview((QWidget*)pContent, pContent->dockManager())
    {
        impl->m_pDockManager = pContent->dockManager();
        if (pContent->dockArea()->openDockWidgetsCount() == 1)
        {
            impl->m_pContentSourceContainer = pContent->dockArea();
        }
        setWindowTitle(pContent->windowTitle());
    }

    CFloatingDragPreview::CFloatingDragPreview(CDockArea* pContent)
        : CFloatingDragPreview((QWidget*)pContent, pContent->dockManager())
    {
        impl->m_pDockManager = pContent->dockManager();
        impl->m_pContentSourceContainer = pContent;
        setWindowTitle(pContent->currentDockWidget()->windowTitle());
    }

    CFloatingDragPreview::~CFloatingDragPreview()
    {
    
    }

    void CFloatingDragPreview::moveFloating()
    {
        r_int32 nBorderSize = (frameSize().width() - size().width()) / 2;
        const QPoint ptMoveToPos = QCursor::pos() - impl->m_ptDragStartMousePosition - QPoint(nBorderSize, 0);
        move(ptMoveToPos);
        impl->updateDropOverlays(QCursor::pos());
    }

    void CFloatingDragPreview::startFloating(const QPoint& ptDragStartMouse, const QSize& size, EDragState dragState, QWidget* pMouseEventHandler)
    {
        Q_UNUSED(pMouseEventHandler)
            Q_UNUSED(dragState)
            resize(size);
        impl->m_ptDragStartMousePosition = ptDragStartMouse;
        moveFloating();
        show();

    }

    void CFloatingDragPreview::finishDragging()
    {
        TK_PRINT("CFloatingDragPreview::finishDragging");

        EDockAreaState dockDropArea = impl->m_pDockManager->dockAreaOverlay()->visibleDropAreaUnderCursor();
        EDockAreaState containerDropArea = impl->m_pDockManager->areaOverlay()->visibleDropAreaUnderCursor();
        bool bValidDropArea = (dockDropArea != Area_Default) || (containerDropArea != Area_Default);

        // Non floatable auto hide widgets should stay in its current auto hide
        // state if they are dragged into a floating window
        if (bValidDropArea || impl->isContentFloatable())
        {
            cleanupAutoHidePanelWidget(containerDropArea);
        }

        if (!impl->m_pDropPanel)
        {
            impl->createFloatingWidget();
        }
        else if (dockDropArea != Area_Default)
        {
            impl->m_pDropPanel->dropWidget(impl->m_pContent, dockDropArea, impl->m_pDropPanel->dockAreaAt(QCursor::pos()),
                impl->m_pDockManager->dockAreaOverlay()->tabIndexUnderCursor());
        }
        else if (containerDropArea != Area_Default)
        {
            CDockArea* m_pDockArea = nullptr;
            // If there is only one single dock area, and we drop into the center
            // then we tabify the dropped widget into the only bVisible dock area
            if (impl->m_pDropPanel->visibleDockAreaCount() <= 1 && Area_Center == containerDropArea)
            {
                m_pDockArea = impl->m_pDropPanel->dockAreaAt(QCursor::pos());
            }

            impl->m_pDropPanel->dropWidget(impl->m_pContent, containerDropArea, m_pDockArea,
                impl->m_pDockManager->areaOverlay()->tabIndexUnderCursor());
        }
        else
        {
            impl->createFloatingWidget();
        }

        close();
        impl->m_pDockManager->areaOverlay()->hideOverlay();
        impl->m_pDockManager->dockAreaOverlay()->hideOverlay();
    }

    void CFloatingDragPreview::cleanupAutoHidePanelWidget(EDockAreaState containerDropArea)
    {
        IDockableWidget* pDroppedDockWidget = qobject_cast<IDockableWidget*>(impl->m_pContent);
        CDockArea* pDroppedContainer = qobject_cast<CDockArea*>(impl->m_pContent);
        CAutoHidePanel* pAutoHidePanel = pDroppedDockWidget
            ? pDroppedDockWidget->autoHidePanel()
            : pDroppedContainer->autoHidePanel();

        if (!pAutoHidePanel)
        {
            return;
        }

        // If the dropped widget is already an auto hide widget and if it is sigMoved
        // to a new side bar location in the same container, then we do not need
        // to cleanup
        if (isSideBarArea(containerDropArea)
            && (impl->m_pDropPanel == pAutoHidePanel->dockPanel()))
        {
            return;
        }

        pAutoHidePanel->cleanupAndDelete();
    }

    void CFloatingDragPreview::paintEvent(QPaintEvent* e)
    {
        Q_UNUSED(e);
        if (impl->m_bHidden)
        {
            return;
        }

        QPainter painter(this);
        painter.setOpacity(0.6);
        if (CDockConfig::testAttribute(Attr_DragPreviewContent))
        {
            painter.drawPixmap(QPoint(0, 0), impl->m_pxmContentPreview);
        }

        // If we do not have a window frame then we paint a QRubberBand like
        // frameless window
        if (!CDockConfig::testAttribute(Attr_DragPreviewFrame))
        {
            QColor color = palette().color(QPalette::Active, QPalette::Highlight);
            QPen pen = painter.pen();
            pen.setColor(color.darker(120));
            pen.setStyle(Qt::SolidLine);
            pen.setWidth(1);
            pen.setCosmetic(true);
            painter.setPen(pen);
            color = color.lighter(130);
            color.setAlpha(64);
            painter.setBrush(color);
            painter.drawRect(rect().adjusted(0, 0, -1, -1));
        }
    }

    void CFloatingDragPreview::slotApplicationStateChanged(Qt::ApplicationState state)
    {
        if (state != Qt::ApplicationActive)
        {
            disconnect(qApp, SIGNAL(applicationStateChanged(Qt::ApplicationState)),
                this, SLOT(slotApplicationStateChanged(Qt::ApplicationState)));
            impl->cancelDragging();
        }
    }

    bool CFloatingDragPreview::eventFilter(QObject* watched, QEvent* event)
    {
        Q_UNUSED(watched);
        if (!impl->m_bCanceled && event->type() == QEvent::KeyPress)
        {
            QKeyEvent* e = static_cast<QKeyEvent*>(event);
            if (e->key() == Qt::Key_Escape)
            {
                watched->removeEventFilter(this);
                impl->cancelDragging();
            }
        }

        return false;
    }
} // namespace tkb
// EOF CFloatingDragPreview.cpp
