#include "CDockFocusController.h"

#include "CAutoHideTab.h"
//#include <algorithm>
//#include <iostream>

#include "IDockableWidget.h"
#include "CDockArea.h"
#include "CDockTabPage.h"
#include "IDockPanel.h"
#include "CFloatingPanel.h"
#include "IDockManager.h"
#include "CDockTitleBar.h"

namespace tkb
{
    static const char* const FocusedDockWidgetProperty = "FocusedDockWidget";

    class CDockFocusControllerPrivate
    {
    public:
        CDockFocusControllerPrivate(CDockFocusController* impl)
            : impl(impl)
            , m_bTabPressed(false)
            , m_bForceFocusChangedSignal(false)
            , m_pFocusedArea(nullptr)
            , m_pFocusedDockWidget(nullptr)
            , m_pOldFocusedDockWidget(nullptr)
        {

        }

        void updateDockWidgetFocusStyle(IDockableWidget* pDockWidget, bool bFocused)
        {
            if (pDockWidget)
            {
                pDockWidget->setProperty("focused", bFocused);
                pDockWidget->tabWidget()->setProperty("focused", bFocused);
                pDockWidget->tabWidget()->updateStyle();
                repolishStyle(pDockWidget);
            }
        }

        void updateDockAreaFocusStyle(CDockArea* pDockArea, bool bFocused)
        {
            if (pDockArea)
            {
                pDockArea->setProperty("focused", bFocused);
                repolishStyle(pDockArea);
                repolishStyle(pDockArea->titleBar());
            }
        }

        void updateDockWidgetFocus(IDockableWidget* pDockWidget)
        {
            if (!pDockWidget || !pDockWidget->features().testFlag(Feat_Focusable))
            {
                return;
            }

            QWindow* pWindow = nullptr;
            IDockPanel* pPanel = pDockWidget->dockPanel();
            if (pPanel)
            {
                pWindow = pPanel->window()->windowHandle();
            }

            if (pWindow)
            {
                pWindow->setProperty(FocusedDockWidgetProperty, QVariant::fromValue(QPointer<IDockableWidget>(pDockWidget)));
            }
            CDockArea* pNewFocusedDockArea = nullptr;
            if (m_pFocusedDockWidget)
            {
                updateDockWidgetFocusStyle(m_pFocusedDockWidget, false);
            }

            IDockableWidget* pOldFocusedWidget = m_pFocusedDockWidget;
            m_pFocusedDockWidget = pDockWidget;
            updateDockWidgetFocusStyle(m_pFocusedDockWidget, true);
            pNewFocusedDockArea = m_pFocusedDockWidget->dockArea();
            if (pNewFocusedDockArea && (m_pFocusedArea != pNewFocusedDockArea))
            {
                if (m_pFocusedArea)
                {
                    QObject::disconnect(m_pFocusedArea, SIGNAL(sigViewToggled(bool)), impl, SLOT(slotFocusedDockAreaViewToggled(bool)));
                    updateDockAreaFocusStyle(m_pFocusedArea, false);
                }

                m_pFocusedArea = pNewFocusedDockArea;
                updateDockAreaFocusStyle(m_pFocusedArea, true);
                QObject::connect(m_pFocusedArea, SIGNAL(sigViewToggled(bool)), impl, SLOT(slotFocusedDockAreaViewToggled(bool)));
            }

            CFloatingPanel* pNewFloatingWidget = nullptr;
            pPanel = m_pFocusedDockWidget->dockPanel();
            if (pPanel)
            {
                pNewFloatingWidget = pPanel->floatingWidget();
            }

            if (pNewFloatingWidget)
            {
                pNewFloatingWidget->setProperty(FocusedDockWidgetProperty, QVariant::fromValue(QPointer<IDockableWidget>(pDockWidget)));
            }

            if (pOldFocusedWidget == pDockWidget && !m_bForceFocusChangedSignal)
            {
                return;
            }

            m_bForceFocusChangedSignal = false;
            if (pDockWidget->isVisible())
            {
                Q_EMIT m_pDockManager->sigFocusedDockWidgetChanged(pOldFocusedWidget, pDockWidget);
            }
            else
            {
                m_pOldFocusedDockWidget = pOldFocusedWidget;
                QObject::connect(pDockWidget, SIGNAL(sigVisibilityChanged(bool)), impl, SLOT(slotDockWidgetVisibilityChanged(bool)));
            }
        }

        CDockFocusController*                                 impl;
        bool                                                  m_bTabPressed;
        bool                                                  m_bForceFocusChangedSignal;
        IDockManager*                                       m_pDockManager;
        QPointer<CDockArea>                             m_pFocusedArea;
        QPointer<IDockableWidget>                                 m_pFocusedDockWidget;
        QPointer<IDockableWidget>                                 m_pOldFocusedDockWidget;

    }; // class CDockFocusControllerPrivate


    /************************************************************************/
    /* class CDockFocusController                                           */
    /************************************************************************/
    CDockFocusController::CDockFocusController(IDockManager* pDockManager)
        : Super(pDockManager)
    {
        impl = boost::make_shared<CDockFocusControllerPrivate>(this);
        impl->m_pDockManager = pDockManager;
        connect(QApplication::instance(), SIGNAL(focusChanged(QWidget*, QWidget*)),
            this, SLOT(slotApplicationFocusChanged(QWidget*, QWidget*)));
        connect(QApplication::instance(), SIGNAL(focusWindowChanged(QWindow*)),
            this, SLOT(slotFocusWindowChanged(QWindow*)));
        connect(impl->m_pDockManager, SIGNAL(sigStateRestored()), SLOT(slotStateRestored()));
    }

    CDockFocusController::~CDockFocusController()
    {
       
    }

    // QSLOTS
    void CDockFocusController::slotDockWidgetVisibilityChanged(bool bVisible)
    {
        QObject* pSender = sender();
        tkb::IDockableWidget* pDockWidget = qobject_cast<tkb::IDockableWidget*>(pSender);
        disconnect(pSender, SIGNAL(sigVisibilityChanged(bool)), this, SLOT(slotDockWidgetVisibilityChanged(bool)));
        if (pDockWidget && bVisible)
        {
            Q_EMIT impl->m_pDockManager->sigFocusedDockWidgetChanged(impl->m_pOldFocusedDockWidget, pDockWidget);
        }
    }

    void CDockFocusController::slotFocusWindowChanged(QWindow* focusWindow)
    {
        if (!focusWindow)
        {
            return;
        }

        QVariant vDockWidget = focusWindow->property(FocusedDockWidgetProperty);
        if (!vDockWidget.isValid())
        {
            return;
        }

        QPointer<IDockableWidget> pDockWidget = vDockWidget.value<QPointer<IDockableWidget> >();
        if (!pDockWidget)
        {
            return;
        }

        impl->updateDockWidgetFocus(pDockWidget);
    }

    void CDockFocusController::slotApplicationFocusChanged(QWidget* pFocusedOld, QWidget* pFocusedNow)
    {
        Q_UNUSED(pFocusedOld);

        // Ignore focus changes if we are restoring state, or if user sigClicked
        // a tab which in turn caused the focus change
        if (!impl->m_pDockManager
            || impl->m_pDockManager->isRestoringState()
            || impl->m_bTabPressed)
        {
            return;
        }

        if (!pFocusedNow)
        {
            return;
        }

        IDockableWidget* pDockWidget = qobject_cast<IDockableWidget*>(pFocusedNow);
        if (!pDockWidget)
        {
            pDockWidget = findParent<IDockableWidget*>(pFocusedNow);
        }

#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
        if (!pDockWidget)
        {
            return;
        }
#else
        if (!pDockWidget
            || pDockWidget->tabWidget()
            || pDockWidget->tabWidget()->isHidden())
        {
            return;
        }
#endif

        impl->updateDockWidgetFocus(pDockWidget);
    }

    void CDockFocusController::setDockWidgetTabFocused(CDockTabPage* pTab)
    {
        if (pTab && pTab->dockWidget())
        {
            impl->updateDockWidgetFocus(pTab->dockWidget());
        }
    }

    void CDockFocusController::clearDockWidgetFocus(IDockableWidget* pDockWidget)
    {
        if (pDockWidget)
        {
            pDockWidget->clearFocus();
            impl->updateDockWidgetFocusStyle(pDockWidget, false);
        }
    }

    void CDockFocusController::slotDockWidgetFocused(IDockableWidget* pFocusedNow)
    {
        impl->updateDockWidgetFocus(pFocusedNow);
    }

    void CDockFocusController::slotFocusedDockAreaViewToggled(bool bOpen)
    {
        if (impl->m_pDockManager->isRestoringState())
        {
            return;
        }

        CDockArea* pDockArea = qobject_cast<CDockArea*>(sender());
        if (!pDockArea || bOpen)
        {
            return;
        }
        IDockPanel* pPanel = pDockArea->dockPanel();
        QList<CDockArea*> openedDockAreas = pPanel->openedDockAreas();
        if (openedDockAreas.isEmpty())
        {
            return;
        }

        impl->updateDockWidgetFocus(openedDockAreas[0]->currentDockWidget());
    }

    void CDockFocusController::notifyWidgetOrAreaRelocation(QWidget* pDroppedWidget)
    {
        if (impl->m_pDockManager->isRestoringState())
        {
            return;
        }

        IDockableWidget* pDockWidget = qobject_cast<IDockableWidget*>(pDroppedWidget);
        if (!pDockWidget)
        {
            CDockArea* pDockArea = qobject_cast<CDockArea*>(pDroppedWidget);
            if (pDockArea)
            {
                pDockWidget = pDockArea->currentDockWidget();
            }
        }

        if (!pDockWidget)
        {
            return;
        }

        impl->m_bForceFocusChangedSignal = true;
        IDockManager::setWidgetFocus(pDockWidget);
    }

    void CDockFocusController::notifyFloatingWidgetDrop(CFloatingPanel* pFloatingWidget)
    {
        if (!pFloatingWidget || impl->m_pDockManager->isRestoringState())
        {
            return;
        }

        QVariant varDockWidget = pFloatingWidget->property(FocusedDockWidgetProperty);
        if (!varDockWidget.isValid())
        {
            return;
        }

        QPointer<IDockableWidget> pDockWidget = varDockWidget.value<QPointer<IDockableWidget> >();
        if (pDockWidget)
        {
            pDockWidget->dockArea()->setCurrentDockWidget(pDockWidget);
            IDockManager::setWidgetFocus(pDockWidget);
        }
    }

    void CDockFocusController::slotStateRestored()
    {
        if (impl->m_pFocusedDockWidget)
        {
            impl->updateDockWidgetFocusStyle(impl->m_pFocusedDockWidget, false);
        }
    }

    IDockableWidget* CDockFocusController::focusedDockWidget() const
    {
        return impl->m_pFocusedDockWidget.data();
    }


    void CDockFocusController::setDockWidgetTabPressed(bool Value)
    {
        impl->m_bTabPressed = Value;
    }
} // namespace tkb
// EOF CDockFocusController.cpp
