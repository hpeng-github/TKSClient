#include "CDockContainer.h"
#include "CDockTabControl.h"
#include "CDockContainer.h"
#include "CDockTabPage.h"
#include "CDockManager.h"
#include "CDockPanel.h"
#include "CDockPreview.h"
#include "CDockSplitter.h"
#include "IDockableWidget.h"
#include <QtWidgets/QCalendarWidget.h>
#include <QtWidgets/qstackedlayout.h>
#include <QWidget/BaseWidget/CWidgetList.h>

namespace LKB
{
    /************************************************************************/
    /* class CDockContainerPrivate                                          */
    /************************************************************************/
    class CDockContainerPrivate
    {
    public:
        CDockContainerPrivate(CDockContainer* _public)
            : impl(_public)
            , m_nCurrentIndex(-1)
            , m_pCenterLayout(NULL)
            , m_pTabControl(NULL)
            , m_allowedStates(EArea_AllDocks)
        {

        }

        CDockContainer*                                impl;
        int                                            m_nCurrentIndex;
        QSize                                          m_minSizeHint;
        EDockAreaStates                                m_allowedStates;
        QStackedLayout*                                m_pCenterLayout;
        CDockTabControl*                               m_pTabControl;

        int indexOf(QWidget* pWidget) const {return NULL != m_pCenterLayout ? m_pCenterLayout->indexOf(pWidget) : -1;}
        int widgetsCount() const { return NULL != m_pCenterLayout ? m_pCenterLayout->count() : 0; }
        QWidget* widget(int nIndex) const { return NULL != m_pCenterLayout ? m_pCenterLayout->widget(nIndex) : NULL; }
        QWidget* currentWidget() const { return NULL != m_pCenterLayout ? m_pCenterLayout->currentWidget() : NULL; }

        void setCurrentIndex(int nIndex)
        {
            if (!m_pCenterLayout || !m_pTabControl)
            {
                return;
            }

            QWidget* pPrevWidget = currentWidget();
            QWidget* pNextWidget = widget(nIndex);
            if (!pNextWidget
                || (pNextWidget == pPrevWidget && !pNextWidget->isHidden()))
            {
                m_nCurrentIndex = nIndex;
                m_pTabControl->setCurrentIndex(nIndex);
                return;
            }

            m_nCurrentIndex = nIndex;
            m_pTabControl->setCurrentIndex(nIndex);
            m_pCenterLayout->setCurrentIndex(nIndex);
            m_pCenterLayout->currentWidget()->show();
        }

        void insertWidget(int nIndex, QWidget* pWidget)
        {
            if (pWidget)
            {
                pWidget->setParent(NULL);
                if (m_pCenterLayout)
                {
                    if (nIndex < 0)
                    {
                        nIndex = m_pCenterLayout->count();
                    }
                    m_pCenterLayout->insertWidget(nIndex, pWidget);
                    if (m_nCurrentIndex < 0)
                    {
                        setCurrentIndex(nIndex);
                    }
                    else
                    {
                        if (nIndex <= m_nCurrentIndex)
                        {
                            ++m_nCurrentIndex;
                        }
                    }
                }
            }
        }

        void removeWidget(IDockableWidget* pWidget)
        {
            if (!m_pCenterLayout)
            {
                return;
            }

            int nIndex = indexOf(pWidget);
            QLayoutItem* pItem = m_pCenterLayout->takeAt(nIndex);
            if (pItem)
            {
                pItem->widget()->setParent(NULL);
            }
            LKP::safeDeletePtr(pItem);

            if (nIndex < m_nCurrentIndex)
            {
                --m_nCurrentIndex;
            }
            else
            {
                m_nCurrentIndex = -1;
            }

            if (m_pTabControl && pWidget->tabPage())
            {
                m_pTabControl->removeTabPage(pWidget->tabPage());
            }
        }
    };


    /************************************************************************/
    /* class CDockContainer                                                     */
    /************************************************************************/
    CDockContainer::CDockContainer(int nGroupID, QWidget* parent/* = NULL*/)
        : IDockFrame("lk_dockframe", false, parent)
    {
        impl = boost::make_shared<CDockContainerPrivate>(this);
        createUi();
    }

    CDockContainer::~CDockContainer()
    {

    }

    CDockPanel* CDockContainer::dockPanel() const
    {
        return findParent<CDockPanel*>(this);
    }

    void CDockContainer::addDockableWidget(IDockableWidget* pWidget, bool bActivate/* = true*/)
    {
        if (pWidget && impl->m_pCenterLayout)
        {
            insertDockableWidget(impl->m_pCenterLayout->count(), pWidget, bActivate);
        }
    }

    void CDockContainer::insertDockableWidget(int nIndex, IDockableWidget* pWidget, bool bActivate /*= true*/)
    {
        if (pWidget
            && impl->m_pTabControl
            && impl->m_pCenterLayout)
        {
            impl->insertWidget(nIndex, pWidget);
            pWidget->setDockContainer(this);
            CDockTabPage* pTabPage = pWidget->tabPage();
            impl->m_pTabControl->blockSignals(true);
            impl->m_pTabControl->insertTabPage(nIndex, pTabPage);
            impl->m_pTabControl->blockSignals(false);
            //impl->m_pCenterLayout->insertWidget(nIndex, pWidget);

            if (bActivate)
            {
                setCurrentIndex(nIndex);
            }
            updateTitleBarVisibility();
        }
    }

    void CDockContainer::removeDockableWidget(IDockableWidget* pWidget)
    {
        if (!impl->m_pCenterLayout || !impl->m_pTabControl)
        {
            return;
        }

        IDockableWidget* pCurrentDWidget = currentDockableWidget();
        IDockableWidget* pNextDockWidget = (pWidget == pCurrentDWidget) ? nextDockableWidget(pWidget) : NULL;
        impl->removeWidget(pWidget);

        CDockTabPage* pPage = pWidget->tabPage();
        pPage->hide();
        //pPage->setParent(pWidget);
        pWidget->setDockContainer(NULL);

        CDockPanel* pPanel = dockPanel();
        if (pNextDockWidget)
        {
            setCurrentDockableWidget(pNextDockWidget);
        }
        else if (impl->m_pCenterLayout->isEmpty()
            && pPanel->dockContainerCount() >= 1)
        {
            pPanel->removeDockContainer(this);
            deleteLater();

            if (pPanel->dockContainerCount() == 0)
            {
                IDockPreview* pPreview = pPanel->dockPreview();
                if (pPreview)
                {
                    pPreview->hide();
                    pPreview->deleteLater();
                }
            }
        }
        else if (pWidget == pCurrentDWidget)
        {
            // if contents layout is not empty but there are no more open dock
            // widgets, then we need to hide the dock area because it does not
            // contain any visible content
            hideWithNoVisibleContent();
        }

        // updateTitleBarButtonStates();
        // updateTitleBarVisibility();
        updateMinimumSizeHint();
        IDockableWidget* pTopLevelDockableWidget = pPanel->topLevelDockableWidget();
        if (pTopLevelDockableWidget)
        {
            //pTopLevelDockableWidget->emitTopLevelChanged(true);
        }
    }

    IDockableWidget* CDockContainer::currentDockableWidget() const
    {
        int nCurrentIndex = currentIndex();
        if (nCurrentIndex < 0)
        {
            return NULL;
        }
        return dockableWidget(nCurrentIndex);
    }

    void CDockContainer::setCurrentDockableWidget(IDockableWidget* pWidget)
    {
        int nIndex = indexOf(pWidget);
        if (nIndex < 0)
        {
            return;
        }

        setCurrentIndex(nIndex);
    }

    void CDockContainer::setCurrentIndex(int nIndex)
    {
        if (!impl->m_pTabControl || !impl->m_pCenterLayout)
        {
            return;
        }

        if (nIndex < 0 || nIndex > impl->m_pTabControl->count() - 1)
        {
            return;
        }

        impl->setCurrentIndex(nIndex);
    }

    int CDockContainer::currentIndex() const
    {
        return impl->m_nCurrentIndex;
    }

    int CDockContainer::indexOf(IDockableWidget* pWidget)
    {
        if (impl->m_pCenterLayout)
        {
            return impl->m_pCenterLayout->indexOf(pWidget);
        }
        return -1;
    }

    void CDockContainer::updateTitleBarVisibility()
    {

    }

    int CDockContainer::widgetsCount() const
    {
        return impl->widgetsCount();
    }

    int CDockContainer::visibleWidgetsCount() const
    {
        int nCount = 0;
        if (!impl->m_pCenterLayout)
        {
            return nCount;
        }

        for (int i = 0; i < impl->m_pCenterLayout->count(); ++i)
        {
            IDockableWidget* pWidget = dockableWidget(i);
            if (pWidget && !pWidget->isHidden())
            {
                ++nCount;
            }
        }
        return nCount;
    }

    bool CDockContainer::isCentralConatiner() const
    {
        if (widgetsCount() != 1)
        {
            return false;
        }

        /*const QList<CDockContainer*>& panels = dockPanels();
        if (!panels.isEmpty())
        {
            return CDockManager::instance()->centralPanel() == panels[0];
        }*/
        return false;
    }

    QList<IDockableWidget*> CDockContainer::dockableWidgets() const
    {
        QList<IDockableWidget*> widgets;
        for (int i = 0; i < impl->m_pCenterLayout->count(); ++i)
        {
            widgets.append(dockableWidget(i));
        }
        return widgets;
    }

    QList<IDockableWidget*> CDockContainer::visibleDockableWidgets() const
    {
        QList<IDockableWidget*> widgets;
        for (int i = 0; i < impl->m_pCenterLayout->count(); ++i)
        {
            IDockableWidget* pWidget = dockableWidget(i);
            if (!pWidget->isHidden())
            {
                widgets.append(pWidget);
            }
        }
        return widgets;
    }

    //QAbstractButton* CDockContainer::titleBarButton(TitleBarButton btn) const
    //{
    //    return NULL;
    //}

    //void CDockContainer::setTitleBarButtonVisiable(TitleBarButton btn, bool bVisiable)
    //{
    //    if (titleBarButton(btn))
    //    {
    //        titleBarButton(btn)->setVisible(bVisiable);
    //    }
    //}

    EDockAreaStates CDockContainer::allowedStates() const
    {
        return impl->m_allowedStates;
    }

    void CDockContainer::setAllowedStates(EDockAreaStates states)
    {
        impl->m_allowedStates = states;
    }

    QRect CDockContainer::tabControlGeometry()
    {
        if (impl->m_pTabControl)
        {
            return impl->m_pTabControl->geometry();
        }
        return QRect();
    }

    EDockFeatures CDockContainer::features(bool bBitwiseAnd /*= true*/) const
    {
        if (bBitwiseAnd)
        {
            EDockFeatures features(EFeature_All);
            for (const IDockableWidget* pWidget : dockableWidgets())
            {
                if (pWidget)
                {
                    features &= pWidget->features();
                }
            }
            return features;
        }
        else
        {
            EDockFeatures features(EFeature_None);
            for (const IDockableWidget* pWidget : dockableWidgets())
            {
                if (pWidget)
                {
                    features |= pWidget->features();
                }
            }
            return features;
        }
    }

    CDockTabControl* CDockContainer::tabControl()
    {
        return impl->m_pTabControl;
    }

    IDockableWidget* CDockContainer::dockableWidget(int nIndex) const
    {
        return qobject_cast<IDockableWidget*>(impl->m_pCenterLayout->widget(nIndex));
    }

    IDockableWidget* CDockContainer::nextDockableWidget(IDockableWidget* pWidget) const
    {
        QList<IDockableWidget*> widgets = dockableWidgets();
        if (widgets.count() > 1 || (widgets.count() == 1 && widgets[0] != pWidget))
        {
            if (widgets.last() == pWidget)
            {
                IDockableWidget* pNextWidget = widgets[widgets.count() - 2];
                // search backwards for widget with tab
                for (int i = widgets.count() - 2; i >= 0; --i)
                {
                    IDockableWidget* pTempWidget = widgets[i];
                    if (!pTempWidget->features().testFlag(EFeature_NoTab))
                    {
                        return pTempWidget;
                    }
                }

                // return widget without tab
                return pNextWidget;
            }
            else
            {
                int nIndexOfDockWidget = widgets.indexOf(pWidget);
                IDockableWidget* pNextWidget = widgets[nIndexOfDockWidget + 1];
                // search forwards for widget with tab
                for (int i = nIndexOfDockWidget + 1; i < widgets.count(); ++i)
                {
                    IDockableWidget* pTempWidget = widgets[i];
                    if (!pTempWidget->features().testFlag(EFeature_NoTab))
                    {
                        return pTempWidget;
                    }
                }

                // search backwards for widget with tab
                for (int i = nIndexOfDockWidget - 1; i >= 0; --i)
                {
                    IDockableWidget* pTempWidget = widgets[i];
                    if (!pTempWidget->features().testFlag(EFeature_NoTab))
                    {
                        return pTempWidget;
                    }
                }

                // return widget without tab
                return pNextWidget;
            }
        }
        else
        {
            return NULL;
        }
    }

    bool CDockContainer::handleEvent(int nEventID, int nSenderID, int nIntParam, QString qsParam, void* pParam)
    {
        switch (nEventID)
        {
        case EVT_DOCK_TAB_CLICKED:
            {
                setCurrentIndex(nSenderID);
            }
            return true;

        default:
            break;
        }
        return IDockFrame::handleEvent(nEventID, nSenderID, nIntParam, qsParam, pParam);
    }

    void CDockContainer::createUi()
    {
        CWidgetList* pMainWidget = new CWidgetList(Qt::Vertical, this);
        pMainWidget->setSpacing(0);
        pMainWidget->setMargin(0, 0, 0, 0);

        impl->m_pTabControl = new CDockTabControl(pMainWidget);
        pMainWidget->addFixedWidget(impl->m_pTabControl, WAC_FILL);

        CWidget* pCenterWidget = new CWidget("dock_frame_center_widget", pMainWidget);
        impl->m_pCenterLayout = new QStackedLayout(pCenterWidget);
        pCenterWidget->setLayout(impl->m_pCenterLayout);
        pMainWidget->addStretchWidget(pCenterWidget, 1, WAC_FILL);

        setInnerStretchWidget(pMainWidget);
    }

    void CDockContainer::updateMinimumSizeHint()
    {
        if (impl->m_pCenterLayout)
        {
            impl->m_minSizeHint = QSize();
            for (int i = 0; i < impl->m_pCenterLayout->count(); ++i)
            {
                QWidget* pWidget = impl->m_pCenterLayout->widget(i);
                if (pWidget)
                {
                    impl->m_minSizeHint.setHeight(qMax(impl->m_minSizeHint.height(), pWidget->minimumSizeHint().height()));
                    impl->m_minSizeHint.setWidth(qMax(impl->m_minSizeHint.width(), pWidget->minimumSizeHint().width()));
                }
            }
        }
    }

    void CDockContainer::hideWithNoVisibleContent()
    {
        // Hide empty parent splitters
        CDockSplitter* pSplitter = findParent<CDockSplitter*>(this);
        hideEmptyParentSplitters(pSplitter);

        //Hide empty floating widget
        CDockPanel* pPanel = dockPanel();
        if (!pPanel
            && !pPanel->isFloating()
            && !CDockManager::testAttribute(EAB_HideSingleCentralWidgetTitleBar))
        {
            return;
        }

        updateTitleBarVisibility();
        CDockContainer* pTopLevelContainer = pPanel->topLevelDockContainer();
        IDockPreview* pPreview = pPanel->dockPreview();
        if (pTopLevelContainer)
        {
            if (pPreview)
            {
                pPreview->updateWindowTitle();
            }
            //CDockWidget::emitTopLevelEventForWidget(TopLevelWidget, true);
        }
        else if (pPreview
            && pPanel->visibleDockContainers().isEmpty())
        {
            pPreview->hide();
        }
    }
}