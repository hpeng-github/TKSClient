#include "CDockFocusController.h"
#include "CDockManager.h"
#include "IDockableWidget.h"
#include "CDockDef.h"
#include "CDockPanel.h"
#include "CDockPreview.h"
#include "CDockTabPage.h"
#include "CDockContainer.h"
#include "CDockTabControl.h"

namespace LKB
{
    static const char* const s_strFocusedDockWidgetProperty = "focused_dock_widget";

    class CDockFocusControllerPrivate
    {
    public:
        CDockFocusControllerPrivate(CDockFocusController* _public)
            : impl(_public)
            , m_pDockContainer(NULL)
            , m_pFocusedWidget(NULL)
        {

        }

        CDockFocusController*                       impl;
        QPointer<CDockContainer>                    m_pDockContainer;
        QPointer<IDockableWidget>                   m_pFocusedWidget;
    }; 


    /************************************************************************/
    /* class CDockFocusController                                           */
    /************************************************************************/
    CDockFocusController::CDockFocusController(QObject* parent/* = NULL*/)
        : QObject(parent)
    {
        impl = boost::make_shared<CDockFocusControllerPrivate>(this);

        connect(QApplication::instance(), SIGNAL(focusChanged(QWidget*, QWidget*)),
            this, SLOT(slotApplicationFocusChanged(QWidget*, QWidget*)));
        connect(QApplication::instance(), SIGNAL(focusWindowChanged(QWindow*)),
            this, SLOT(slotFocusWindowChanged(QWindow*)));
    }


    CDockFocusController::~CDockFocusController()
    {
       
    }

    void CDockFocusController::slotFocusWindowChanged(QWindow* pFocusWindow)
    {
        if (!pFocusWindow)
        {
            return;
        }

        QVariant var = pFocusWindow->property(s_strFocusedDockWidgetProperty);
        if (!var.isValid())
        {
            return;
        }

        IDockableWidget* pWidget = var.value<QPointer<IDockableWidget>>();
        if (!pWidget)
        {
            return;
        }

        updateDockWidgetFocus(pWidget);
    }

    void CDockFocusController::slotApplicationFocusChanged(QWidget* pOldWidget, QWidget* pNewWidget)
    {
        if (!pNewWidget)
        {
            return;
        }

        IDockableWidget* pWidget = qobject_cast<IDockableWidget*>(pNewWidget);
        if (!pWidget)
        {
            pWidget = findParent<IDockableWidget*>(pNewWidget);
        }

#ifdef Q_OS_LINUX
        if (!pWidget)
        {
            return;
        }
#else
        if (!pWidget || pWidget->tabPage()->isHidden())
        {
            return;
        }
#endif
        updateDockWidgetFocus(pWidget);
    }

    void CDockFocusController::setDockWidgetTabFocused(CDockTabPage* pPage)
    {
        IDockableWidget* pWidget = pPage->dockableWidget();
        if (pWidget)
        {
            updateDockWidgetFocus(pWidget);
        }
    }

    void CDockFocusController::updateDockWidgetFocus(IDockableWidget* pWidget)
    {
        if (!pWidget)
        {
            return;
        }

        if (!pWidget->features().testFlag(EFeature_Focusable))
        {
            return;
        }

        QWindow* pWindow = NULL;
        CDockPanel* pPanel = pWidget->dockPanel();
        if (pPanel)
        {
            pWindow = pPanel->window()->windowHandle();
        }

        if (pWindow)
        {
            pWindow->setProperty(s_strFocusedDockWidgetProperty, QVariant::fromValue(QPointer<IDockableWidget>(pWidget)));
        }

        if (impl->m_pFocusedWidget)
        {
            updateDockWidgetFocusStyle(impl->m_pFocusedWidget, false);
        }

        IDockableWidget* pOldFocusedWidget = impl->m_pFocusedWidget;
        impl->m_pFocusedWidget = pWidget;
        updateDockWidgetFocusStyle(impl->m_pFocusedWidget, true);
        CDockContainer* pNewFocusedContainer = impl->m_pFocusedWidget->dockContainer();
        if (pNewFocusedContainer && (impl->m_pDockContainer != pNewFocusedContainer))
        {
            if (impl->m_pDockContainer)
            {
                //QObject::disconnect(impl->m_pDockContainer, SIGNAL(viewToggled(bool)), impl, SLOT(onFocusedDockAreaViewToggled(bool)));
                updateDockContainerFocusStyle(impl->m_pDockContainer, false);
            }

            impl->m_pDockContainer = pNewFocusedContainer;
            updateDockContainerFocusStyle(impl->m_pDockContainer, true);
            //QObject::connect(impl->m_pDockContainer, SIGNAL(viewToggled(bool)), impl, SLOT(slotFocusedDockAreaViewToggled(bool)));
        }

        IDockPreview* pPreview = nullptr;
        pPanel = impl->m_pFocusedWidget->dockPanel();
        if (pPanel)
        {
            pPreview = pPanel->dockPreview();
        }

        if (pPreview)
        {
            pPreview->setProperty(s_strFocusedDockWidgetProperty, QVariant::fromValue(QPointer<IDockableWidget>(pWidget)));
        }
    }

    void CDockFocusController::updateDockWidgetFocusStyle(IDockableWidget* pWidget, bool bFocused)
    {
        if (pWidget)
        {
            pWidget->setProperty("focused", bFocused);
            if (pWidget->tabPage())
            {
                pWidget->tabPage()->setProperty("focused", bFocused);
                pWidget->tabPage()->updateStyle();
            }
            repolishStyle(pWidget);
        }
    }

    void CDockFocusController::updateDockContainerFocusStyle(CDockContainer* pContainer, bool bFocused)
    {
        if (pContainer)
        {
            pContainer->setProperty("focused", bFocused);
            repolishStyle(pContainer);
            repolishStyle(pContainer->tabControl());
        }
    }

    void CDockFocusController::setDockWidgetFocused(IDockableWidget* pWidget)
    {
        updateDockWidgetFocus(pWidget);
    }

    void CDockFocusController::slotFocusedDockAreaViewToggled(bool bOpen)
    {
        CDockContainer* pContainer = qobject_cast<CDockContainer*>(sender());
        if (!pContainer || bOpen)
        {
            return;
        }

        CDockPanel* pPanel = pContainer->dockPanel();
        QList<CDockContainer*>  containers = pPanel->visibleDockContainers();
        if (!containers.isEmpty() && containers[0])
        {
            updateDockWidgetFocus(containers[0]->currentDockableWidget());
        }
    }


    void CDockFocusController::notifyWidgetOrAreaRelocation(QWidget* pWidget)
    {
        IDockableWidget* pDockWidget = qobject_cast<IDockableWidget*>(pWidget);
        if (!pDockWidget)
        {
            CDockContainer* pContainer = qobject_cast<CDockContainer*>(pWidget);
            if (pContainer)
            {
                pDockWidget = pContainer->currentDockableWidget();
            }
        }

        if (!pDockWidget)
        {
            return;
        }

        CDockManager::instance()->setWidgetFocus(pDockWidget);
    }

    void CDockFocusController::notifyFloatingWidgetDrop(IDockPreview* pPreview)
    {
        if (!pPreview)
        {
            return;
        }

        QVariant var = pPreview->property(s_strFocusedDockWidgetProperty);
        if (!var.isValid())
        {
            return;
        }

        IDockableWidget* pWidget = var.value<QPointer<IDockableWidget>>();
        if (pWidget && pWidget->dockContainer())
        {
            pWidget->dockContainer()->setCurrentDockableWidget(pWidget);
            CDockManager::instance()->setWidgetFocus(pWidget);
        }
    }

    IDockableWidget* CDockFocusController::focusedDockableWidget() const
    {
        return impl->m_pFocusedWidget.data();
    }
}
