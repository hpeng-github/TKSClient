#include "CDockArea.h"

#include "CAutoHidePanel.h"
#include "CAutoHideTab.h"

#include "CElidingLabel.h"
#include "IDockPanel.h"
#include "IDockableWidget.h"
#include "CFloatingPanel.h"
#include "IDockManager.h"
#include "CDockOverlay.h"
#include "CDockTabBar.h"
#include "CDockSplitter.h"
#include "CDockTitleBar.h"
#include "CDockComponentsFactory.h"
#include "CDockTabPage.h"
#include "CDockingStateReader.h"


namespace tkb
{
    static const char* const INDEX_PROPERTY = "index";
    static const char* const ACTION_PROPERTY = "action";

    static bool isAutoHideFeatureEnabled() { return CDockConfig::testAutoHideFlag(AutoHide_Enabled); }


    /************************************************************************/
    /* class CDockAreaLayout                                           */
    /************************************************************************/
    class CDockAreaLayout
    {
    public:
        CDockAreaLayout(QBoxLayout* pParentLayout)
            : m_pParentLayout(pParentLayout)
            , m_nCurrentIndex(-1)
            , m_pCurrentWidget(nullptr)
        {

        }

        r_int32 count() const { return m_Widgets.count(); }
        r_int32 indexOf(QWidget* w) const { return m_Widgets.indexOf(w); }
        r_int32 currentIndex() const{ return m_nCurrentIndex; }
        bool isEmpty() const { return m_Widgets.empty(); }
        QRect geometry() const { return m_Widgets.empty() ? QRect() : currentWidget()->geometry(); }
        QWidget* widget(r_int32 nIndex) const { return (nIndex < m_Widgets.size()) ? m_Widgets.at(nIndex) : nullptr; }
        QWidget* currentWidget() const { return m_pCurrentWidget; }

        void insertWidget(r_int32 nIndex, QWidget* pWidget)
        {
            pWidget->setParent(nullptr);
            if (nIndex < 0)
            {
                nIndex = m_Widgets.count();
            }
            m_Widgets.insert(nIndex, pWidget);
            if (m_nCurrentIndex < 0)
            {
                slotSetCurrentIndex(nIndex);
            }
            else
            {
                if (nIndex <= m_nCurrentIndex)
                {
                    ++m_nCurrentIndex;
                }
            }
        }

        void removeWidget(QWidget* pWidget)
        {
            if (currentWidget() == pWidget)
            {
                QLayoutItem* pLayoutItem = m_pParentLayout->takeAt(1);
                if (pLayoutItem)
                {
                    pLayoutItem->widget()->setParent(nullptr);
                }
                delete pLayoutItem;
                m_pCurrentWidget = nullptr;
                m_nCurrentIndex = -1;
            }
            else if (indexOf(pWidget) < m_nCurrentIndex)
            {
                --m_nCurrentIndex;
            }
            m_Widgets.removeOne(pWidget);
        }

        void slotSetCurrentIndex(r_int32 nIndex)
        {
            QWidget* prev = currentWidget();
            QWidget* next = widget(nIndex);
            if (!next || (next == prev && !m_pCurrentWidget))
            {
                return;
            }

            bool bReenableUpdates = false;
            QWidget* parent = m_pParentLayout->parentWidget();

            if (parent && parent->updatesEnabled())
            {
                bReenableUpdates = true;
                parent->setUpdatesEnabled(false);
            }

            QLayoutItem* pLayoutItem = m_pParentLayout->takeAt(1);
            if (pLayoutItem)
            {
                pLayoutItem->widget()->setParent(nullptr);
            }
            delete pLayoutItem;

            m_pParentLayout->addWidget(next);
            if (prev)
            {
                prev->hide();
            }
            m_nCurrentIndex = nIndex;
            m_pCurrentWidget = next;


            if (bReenableUpdates)
            {
                parent->setUpdatesEnabled(true);
            }
        }

    private:
        r_int32                                     m_nCurrentIndex;
        QWidget*                                m_pCurrentWidget;
        QBoxLayout*                             m_pParentLayout;
        QList<QWidget*>                         m_Widgets;
    };

    static const EDockAreaStates DefaultAllowedAreas = Area_All;


    /************************************************************************/
    /* class CDockAreaPrivate                                          */
    /************************************************************************/
    class CDockAreaPrivate
    {
    public:
        CDockAreaPrivate(CDockArea* impl)
            : impl(impl)
            , m_allowedAreas(DefaultAllowedAreas)
            , m_flags(CDockArea::Area_DefaultFlags)
            , m_pLayout(nullptr)
            , m_pTitleBar(nullptr)
            , m_pDockManager(nullptr)
            , m_pContentsLayout(nullptr)
        {
            tku::safeDeletePtr(m_pContentsLayout);
        }


        r_int32 dockWidgetIndex(IDockableWidget* pDockWidget) const { return pDockWidget->property(INDEX_PROPERTY).toInt(); }
        QAction* dockWidgetTabAction(IDockableWidget* pDockWidget) const { return qvariant_cast<QAction*>(pDockWidget->property(ACTION_PROPERTY)); }
        IDockableWidget* dockWidgetAt(r_int32 nIndex) { return qobject_cast<IDockableWidget*>(m_pContentsLayout->widget(nIndex)); }
        CDockTabBar* tabBar() const { return m_pTitleBar->tabBar(); }
        CDockTabPage* tabWidgetAt(r_int32 nIndex) { return dockWidgetAt(nIndex)->tabWidget(); }

        void createTitleBar()
        {
            m_pTitleBar = componentsFactory()->createDockAreaTitleBar(impl);
            m_pLayout->addWidget(m_pTitleBar);
            QObject::connect(tabBar(), &CDockTabBar::sigTabCloseRequested, impl, &CDockArea::slotTabCloseRequested);
            QObject::connect(m_pTitleBar, &CDockTitleBar::sigTabBarClicked, impl, &CDockArea::slotSetCurrentIndex);
            QObject::connect(tabBar(), &CDockTabBar::sigTabMoved, impl, &CDockArea::slotReorderDockWidget);
        }

        void updateTitleBarButtonStates()
        {
            if (impl->isHidden())
            {
                m_bUpdateTitleBarButtons = true;
                return;
            }

            m_pTitleBar->button(Btn_Close)->setEnabled(
                impl->features().testFlag(Feat_Closable));
            m_pTitleBar->button(Btn_Undock)->setEnabled(
                impl->features().testFlag(Feat_Floatable));
            m_pTitleBar->button(Btn_AutoHide)->setEnabled(
                impl->features().testFlag(Feat_Pinnable));
            m_pTitleBar->updateDockWidgetActionsButtons();
            m_bUpdateTitleBarButtons = false;
        }

        void updateTitleBarButtonVisibility(bool bTopLevel)
        {
            IDockPanel* const pPanel = impl->dockPanel();
            if (!pPanel)
            {
                return;
            }

            if (bTopLevel)
            {
                m_pTitleBar->button(Btn_Close)->setVisible(!pPanel->isFloating());
                m_pTitleBar->button(Btn_AutoHide)->setVisible(!pPanel->isFloating());
                // Undock and tabs should never show when auto hidden
                m_pTitleBar->button(Btn_Undock)->setVisible(!pPanel->isFloating() && !impl->isAutoHide());
                m_pTitleBar->button(Btn_TabsMenu)->setVisible(!impl->isAutoHide());
            }
            else
            {
                m_pTitleBar->button(Btn_Close)->setVisible(true);
                m_pTitleBar->button(Btn_AutoHide)->setVisible(true);
                m_pTitleBar->button(Btn_Undock)->setVisible(!impl->isAutoHide());
                m_pTitleBar->button(Btn_TabsMenu)->setVisible(!impl->isAutoHide());
            }
        }

        void updateMinimumSizeHint()
        {
            m_minSizeHint = QSize();
            for (r_int32 i = 0; i < m_pContentsLayout->count(); ++i)
            {
                QWidget* pWidget = m_pContentsLayout->widget(i);
                m_minSizeHint.setHeight(qMax(m_minSizeHint.height(), pWidget->minimumSizeHint().height()));
                m_minSizeHint.setWidth(qMax(m_minSizeHint.width(), pWidget->minimumSizeHint().width()));
            }
        }

        CDockArea*                              impl;
        bool                                         m_bUpdateTitleBarButtons;
        QSize                                        m_minSizeHint;
        EDockAreaStates                              m_allowedAreas;
        CDockArea::EDockAreaFlags          m_flags;
        QBoxLayout*                                  m_pLayout;
        IDockManager*                              m_pDockManager;
        CDockTitleBar*                           m_pTitleBar;
        CDockAreaLayout*                        m_pContentsLayout;
        CAutoHidePanel*                      m_pAutoHidePanel;
    };


    /************************************************************************/
    /* class CDockArea                                                 */
    /************************************************************************/
    CDockArea::CDockArea(IDockManager* pDockManager, IDockPanel* parent)
        : Super(parent)
    {
        impl = boost::make_shared<CDockAreaPrivate>(this);
        impl->m_pDockManager = pDockManager;
        impl->m_pLayout = new QBoxLayout(QBoxLayout::TopToBottom);
        impl->m_pLayout->setContentsMargins(0, 0, 0, 0);
        impl->m_pLayout->setSpacing(0);
        setLayout(impl->m_pLayout);

        impl->createTitleBar();
        impl->m_pContentsLayout = new CDockAreaLayout(impl->m_pLayout);
        if (impl->m_pDockManager)
        {
            Q_EMIT impl->m_pDockManager->sigDockAreaCreated(this);
        }
    }

    CDockArea::~CDockArea()
    {

    }

    IDockManager* CDockArea::dockManager() const
    {
        return impl->m_pDockManager;
    }

    IDockPanel* CDockArea::dockPanel() const
    {
        return findParent<IDockPanel*>(this);
    }

    CAutoHidePanel* CDockArea::autoHidePanel() const
    {
        return impl->m_pAutoHidePanel;
    }

    bool CDockArea::isAutoHide() const
    {
        return impl->m_pAutoHidePanel != nullptr;
    }

    void CDockArea::setAutoHidePanel(CAutoHidePanel* pAutoHidePanel)
    {
        impl->m_pAutoHidePanel = pAutoHidePanel;
        slotUpdateAutoHideButtonCheckState();
        slotUpdateTitleBarButtonsToolTips();
        impl->m_pTitleBar->button(Btn_AutoHide)->setShowInTitleBar(true);
    }

    void CDockArea::addDockWidget(IDockableWidget* pDockWidget)
    {
        insertDockWidget(impl->m_pContentsLayout->count(), pDockWidget);
    }

    void CDockArea::insertDockWidget(r_int32 nIndex, IDockableWidget* pDockWidget, bool bActivate)
    {
        if (nIndex < 0 || nIndex > impl->m_pContentsLayout->count())
        {
            nIndex = impl->m_pContentsLayout->count();
        }
        impl->m_pContentsLayout->insertWidget(nIndex, pDockWidget);
        pDockWidget->setDockArea(this);
        pDockWidget->tabWidget()->setDockAreaWidget(this);
        CDockTabPage* pTabWidget = pDockWidget->tabWidget();
        // Inserting the tab will change the current index which in turn will
        // make the tab widget bVisible in the slot
        impl->tabBar()->blockSignals(true);
        impl->tabBar()->insertTab(nIndex, pTabWidget);
        impl->tabBar()->blockSignals(false);
        pTabWidget->setVisible(!pDockWidget->isClosed());
        impl->m_pTitleBar->autoHideTitleLabel()->setText(pDockWidget->windowTitle());
        pDockWidget->setProperty(INDEX_PROPERTY, nIndex);
        impl->m_minSizeHint.setHeight(qMax(impl->m_minSizeHint.height(), pDockWidget->minimumSizeHint().height()));
        impl->m_minSizeHint.setWidth(qMax(impl->m_minSizeHint.width(), pDockWidget->minimumSizeHint().width()));
        if (bActivate)
        {
            slotSetCurrentIndex(nIndex);
            pDockWidget->setClosedState(false); // Set current index can show the widget without changing the close state, added to keep the close state consistent
        }

        if (!isVisible() && impl->m_pContentsLayout->count() > 1 && !dockManager()->isRestoringState())
        {
            pDockWidget->toggleViewInternal(true);
        }
        impl->updateTitleBarButtonStates();
        updateTitleBarVisibility();
    }

    void CDockArea::removeDockWidget(IDockableWidget* pDockWidget)
    {
        if (!pDockWidget)
        {
            return;
        }

        // If this dock area is in a auto hide container, then we can delete
        // the auto hide container now
        if (isAutoHide())
        {
            autoHidePanel()->cleanupAndDelete();
            return;
        }

        IDockableWidget* pCurrentDockWidget = currentDockWidget();
        IDockableWidget* pNextOpenDockWidget = (pDockWidget == pCurrentDockWidget) ? nextOpenDockWidget(pDockWidget) : nullptr;

        impl->m_pContentsLayout->removeWidget(pDockWidget);
        CDockTabPage* pTabWidget = pDockWidget->tabWidget();
        pTabWidget->hide();
        impl->tabBar()->removeTab(pTabWidget);
        pTabWidget->setParent(pDockWidget);
        pDockWidget->setDockArea(nullptr);
        IDockPanel* pPanel = dockPanel();
        if (pNextOpenDockWidget)
        {
            setCurrentDockWidget(pNextOpenDockWidget);
        }
        else if (impl->m_pContentsLayout->isEmpty() && pPanel->dockAreaCount() >= 1)
        {
            pPanel->removeDockArea(this);
            this->deleteLater();
            if (pPanel->dockAreaCount() == 0)
            {
                CFloatingPanel* pFloatingPanel = pPanel->floatingWidget();
                if (pFloatingPanel)
                {
                    pFloatingPanel->hide();
                    pFloatingPanel->deleteLater();
                }
            }
        }
        else if (pDockWidget == pCurrentDockWidget)
        {
            // if contents layout is not empty but there are no more open dock
            // widgets, then we need to hide the dock area because it does not
            // contain any bVisible content
            hideAreaWithNoVisibleContent();
        }

        impl->updateTitleBarButtonStates();
        updateTitleBarVisibility();
        impl->updateMinimumSizeHint();
        IDockableWidget* pTopLevelDockWidget = pPanel->topLevelDockWidget();
        if (pTopLevelDockWidget)
        {
            pTopLevelDockWidget->emitTopLevelChanged(true);
        }

#if (ADS_DEBUG_LEVEL > 0)
        DockContainer->dumpLayout();
#endif
    }


    //============================================================================
    void CDockArea::hideAreaWithNoVisibleContent()
    {
        slotToggleView(false);

        // Hide empty parent splitters
        CDockSplitter* pSplitter = findParent<CDockSplitter*>(this);
        hideEmptyParentSplitters(pSplitter);

        //Hide empty floating widget
        IDockPanel* pPanel = dockPanel();
        if (!pPanel->isFloating() && !CDockConfig::testAttribute(Attr_HideCentralTitle))
        {
            return;
        }

        updateTitleBarVisibility();
        IDockableWidget* pTopLevelWidget = pPanel->topLevelDockWidget();
        CFloatingPanel* pFloatingWidget = pPanel->floatingWidget();
        if (pTopLevelWidget)
        {
            if (pFloatingWidget)
            {
                pFloatingWidget->updateWindowTitle();
            }
            IDockableWidget::emitTopLevelEventForWidget(pTopLevelWidget, true);
        }
        else if (pPanel->openedDockAreas().isEmpty() && pFloatingWidget)
        {
            pFloatingWidget->hide();
        }
        if (isAutoHide())
        {
            autoHidePanel()->hide();
        }
    }

    void CDockArea::slotTabCloseRequested(r_int32 nIndex)
    {
        dockWidget(nIndex)->slotRequestCloseDockWidget();
    }

    IDockableWidget* CDockArea::currentDockWidget() const
    {
        r_int32 m_nCurrentIndex = currentIndex();
        if (m_nCurrentIndex < 0)
        {
            return nullptr;
        }

        return dockWidget(m_nCurrentIndex);
    }

    void CDockArea::setCurrentDockWidget(IDockableWidget* pDockWidget)
    {
        if (dockManager()->isRestoringState())
        {
            return;
        }

        internalSetCurrentDockWidget(pDockWidget);
    }

    void CDockArea::internalSetCurrentDockWidget(IDockableWidget* pDockWidget)
    {
        r_int32 nIndex = index(pDockWidget);
        if (nIndex < 0)
        {
            return;
        }

        slotSetCurrentIndex(nIndex);
        pDockWidget->setClosedState(false); // Set current index can show the widget without changing the close state, added to keep the close state consistent
    }

    void CDockArea::slotSetCurrentIndex(r_int32 nIndex)
    {
        CDockTabBar* pTabBar = impl->tabBar();
        if (nIndex < 0 || nIndex >(pTabBar->count() - 1))
        {
            return;
        }

        QWidget* cw = impl->m_pContentsLayout->currentWidget();
        QWidget* nw = impl->m_pContentsLayout->widget(nIndex);
        if (cw == nw && !nw->isHidden())
        {
            return;
        }

        Q_EMIT sigCurrentChanging(nIndex);
        pTabBar->slotSetCurrentIndex(nIndex);
        impl->m_pContentsLayout->slotSetCurrentIndex(nIndex);
        impl->m_pContentsLayout->currentWidget()->show();
        Q_EMIT sigCurrentChanged(nIndex);
    }


    r_int32 CDockArea::currentIndex() const
    {
        return impl->m_pContentsLayout->currentIndex();
    }

    QRect CDockArea::titleBarGeometry() const
    {
        return impl->m_pTitleBar->geometry();
    }

    QRect CDockArea::contentAreaGeometry() const
    {
        return impl->m_pContentsLayout->geometry();
    }

    r_int32 CDockArea::index(IDockableWidget* pDockWidget)
    {
        return impl->m_pContentsLayout->indexOf(pDockWidget);
    }

    QList<IDockableWidget*> CDockArea::dockWidgets() const
    {
        QList<IDockableWidget*> dockWidgetList;
        for (r_int32 i = 0; i < impl->m_pContentsLayout->count(); ++i)
        {
            dockWidgetList.append(dockWidget(i));
        }
        return dockWidgetList;
    }


    r_int32 CDockArea::openDockWidgetsCount() const
    {
        r_int32 nCount = 0;
        for (r_int32 i = 0; i < impl->m_pContentsLayout->count(); ++i)
        {
            if (!dockWidget(i)->isClosed())
            {
                ++nCount;
            }
        }
        return nCount;
    }


    QList<IDockableWidget*> CDockArea::openedDockWidgets() const
    {
        QList<IDockableWidget*> dockWidgetList;
        for (r_int32 i = 0; i < impl->m_pContentsLayout->count(); ++i)
        {
            IDockableWidget* pDockWidget = dockWidget(i);
            if (!pDockWidget->isClosed())
            {
                dockWidgetList.append(dockWidget(i));
            }
        }
        return dockWidgetList;
    }

    r_int32 CDockArea::indexOfFirstOpenDockWidget() const
    {
        for (r_int32 i = 0; i < impl->m_pContentsLayout->count(); ++i)
        {
            if (!dockWidget(i)->isClosed())
            {
                return i;
            }
        }
        return -1;
    }

    r_int32 CDockArea::dockWidgetsCount() const
    {
        return impl->m_pContentsLayout->count();
    }

    IDockableWidget* CDockArea::dockWidget(r_int32 nIndex) const
    {
        return qobject_cast<IDockableWidget*>(impl->m_pContentsLayout->widget(nIndex));
    }


    void CDockArea::slotReorderDockWidget(r_int32 nFromIndex, r_int32 nToIndex)
    {
        if (nFromIndex >= impl->m_pContentsLayout->count() || nFromIndex < 0
            || nToIndex >= impl->m_pContentsLayout->count() || nToIndex < 0 || nFromIndex == nToIndex)
        {
            return;
        }

        QWidget* pWidget = impl->m_pContentsLayout->widget(nFromIndex);
        impl->m_pContentsLayout->removeWidget(pWidget);
        impl->m_pContentsLayout->insertWidget(nToIndex, pWidget);
        slotSetCurrentIndex(nToIndex);
    }


    void CDockArea::toggleDockWidgetView(IDockableWidget* pDockWidget, bool bOpen)
    {
        Q_UNUSED(pDockWidget);
        Q_UNUSED(bOpen);
        updateTitleBarVisibility();
    }

    void CDockArea::updateTitleBarVisibility()
    {
        IDockPanel* pPanel = dockPanel();
        if (!pPanel)
        {
            return;
        }

        if (!impl->m_pTitleBar)
        {
            return;
        }

        bool bAutoHide = isAutoHide();
        if (!CDockConfig::testAttribute(Attr_AlwaysTabs))
        {
            bool bHidden = pPanel->hasTopLevelDockWidget() && (pPanel->isFloating()
                || CDockConfig::testAttribute(Attr_HideCentralTitle));
            bHidden |= (impl->m_flags.testFlag(Area_HideSingleTitleBar) && openDockWidgetsCount() == 1);
            bHidden &= !bAutoHide; // Titlebar must always be bVisible when auto hidden so it can be dragged
            impl->m_pTitleBar->setVisible(!bHidden);
        }

        if (isAutoHideFeatureEnabled())
        {
            CDockTabBar* tabBar = impl->m_pTitleBar->tabBar();
            tabBar->setVisible(!bAutoHide);  // Never show tab bar when auto hidden
            impl->m_pTitleBar->autoHideTitleLabel()->setVisible(bAutoHide);  // Always show when auto hidden, never otherwise
            updateTitleBarButtonVisibility(pPanel->topLevelDockArea() == this);
        }
    }

    void CDockArea::markTitleBarMenuOutdated()
    {
        if (impl->m_pTitleBar)
        {
            impl->m_pTitleBar->markTabsMenuOutdated();
        }
    }

    void CDockArea::slotUpdateAutoHideButtonCheckState()
    {
        QAbstractButton* pAutoHideButton = titleBarButton(Btn_AutoHide);
        pAutoHideButton->blockSignals(true);
        pAutoHideButton->setChecked(isAutoHide());
        pAutoHideButton->blockSignals(false);
    }

    void CDockArea::updateTitleBarButtonVisibility(bool bIsTopLevel) const
    {
        impl->updateTitleBarButtonVisibility(bIsTopLevel);
    }


    void CDockArea::slotUpdateTitleBarButtonsToolTips()
    {
        tkb::setToolTip(titleBarButton(Btn_Close),
            titleBar()->titleBarButtonToolTip(Btn_Close));
        tkb::setToolTip(titleBarButton(Btn_AutoHide),
            titleBar()->titleBarButtonToolTip(Btn_AutoHide));
    }

    void CDockArea::saveState(QXmlStreamWriter& s) const
    {
        s.writeStartElement("Area");
        s.writeAttribute("Tabs", QString::number(impl->m_pContentsLayout->count()));
        IDockableWidget* pCurrentDockWidget = currentDockWidget();
        QString qsName = pCurrentDockWidget ? pCurrentDockWidget->objectName() : "";
        s.writeAttribute("Current", qsName);

        if (impl->m_allowedAreas != DefaultAllowedAreas)
        {
            s.writeAttribute("m_allowedAreas", QString::number(impl->m_allowedAreas, 16));
        }

        if (impl->m_flags != Area_DefaultFlags)
        {
            s.writeAttribute("m_flags", QString::number(impl->m_flags, 16));
        }

        TK_PRINT("CDockArea::saveState TabCount: " << impl->m_pContentsLayout->count()
            << " Current: " << qsName);
        for (r_int32 i = 0; i < impl->m_pContentsLayout->count(); ++i)
        {
            dockWidget(i)->saveState(s);
        }
        s.writeEndElement();
    }


    bool CDockArea::restoreState(CDockingStateReader& s, CDockArea*& pCreatedWidget, bool bTesting, IDockPanel* pParentContainer)
    {
        bool bOk;
#ifdef ADS_DEBUG_PRINT
        r_int32 nTabs = s.attributes().value("Tabs").toInt(&bOk);
        if (!bOk)
        {
            return false;
        }
#endif

        QString pCurrentDockWidget = s.attributes().value("Current").toString();
        TK_PRINT("Restore NodeDockArea Tabs: " << nTabs << " Current: "
            << pCurrentDockWidget);

        IDockManager* pDockManager = pParentContainer->dockManager();
        CDockArea* m_pDockArea = nullptr;
        if (!bTesting)
        {
            m_pDockArea = new CDockArea(pDockManager, pParentContainer);
            const QStringView allowedAreasAttribute = s.attributes().value("m_allowedAreas");
            if (!allowedAreasAttribute.isEmpty())
            {
                m_pDockArea->setAllowedAreas((EDockAreaState)allowedAreasAttribute.toInt(nullptr, 16));
            }

            const QStringView flagsAttribute = s.attributes().value("m_flags");
            if (!flagsAttribute.isEmpty())
            {
                m_pDockArea->setDockAreaFlags((CDockArea::EDockAreaFlags)flagsAttribute.toInt(nullptr, 16));
            }
        }

        while (s.readNextStartElement())
        {
            if (s.name() != QLatin1String("Widget"))
            {
                continue;
            }

            QStringView objectName = s.attributes().value("Name");
            if (objectName.isEmpty())
            {
                return false;
            }

            bool bClosed = s.attributes().value("bClosed").toInt(&bOk);
            if (!bOk)
            {
                return false;
            }

            s.skipCurrentElement();
            IDockableWidget* pDockWidget = pDockManager->findDockWidget(objectName.toString());
            if (!pDockWidget || bTesting)
            {
                continue;
            }

            TK_PRINT("Dock pWidget found - parent " << pDockWidget->parent());
            if (pDockWidget->autoHidePanel())
            {
                pDockWidget->autoHidePanel()->cleanupAndDelete();
            }

            // We hide the m_pDockArea here to prevent the r_int16 display (the flashing)
            // of the dock areas during application startup
            m_pDockArea->hide();
            m_pDockArea->addDockWidget(pDockWidget);
            pDockWidget->setToggleViewActionChecked(!bClosed);
            pDockWidget->setClosedState(bClosed);
            pDockWidget->setProperty(ClosedProperty, bClosed);
            pDockWidget->setProperty(DirtyProperty, false);
        }

        if (bTesting)
        {
            return true;
        }

        if (!m_pDockArea->dockWidgetsCount())
        {
            tku::safeDeletePtr(pDockManager);
        }
        else
        {
            m_pDockArea->setProperty("currentDockWidget", pCurrentDockWidget);
        }

        pCreatedWidget = m_pDockArea;
        return true;
    }

    IDockableWidget* CDockArea::nextOpenDockWidget(IDockableWidget* pDockWidget) const
    {
        QList<IDockableWidget*> openDockWidgets = openedDockWidgets();
        if (openDockWidgets.count() > 1 || (openDockWidgets.count() == 1 && openDockWidgets[0] != pDockWidget))
        {
            if (openDockWidgets.last() == pDockWidget)
            {
                IDockableWidget* pNextDockWidget = openDockWidgets[openDockWidgets.count() - 2];
                // search backwards for widget with tab
                for (r_int32 i = openDockWidgets.count() - 2; i >= 0; --i)
                {
                    IDockableWidget* dw = openDockWidgets[i];
                    if (!dw->features().testFlag(Feat_NoTab))
                    {
                        return dw;
                    }
                }

                // return widget without tab
                return pNextDockWidget;
            }
            else
            {
                r_int32 nIndexOfDockWidget = openDockWidgets.indexOf(pDockWidget);
                IDockableWidget* pNextDockWidget = openDockWidgets[nIndexOfDockWidget + 1];
                // search forwards for widget with tab
                for (r_int32 i = nIndexOfDockWidget + 1; i < openDockWidgets.count(); ++i)
                {
                    IDockableWidget* dw = openDockWidgets[i];
                    if (!dw->features().testFlag(Feat_NoTab))
                    {
                        return dw;
                    }
                }

                // search backwards for widget with tab
                for (r_int32 i = nIndexOfDockWidget - 1; i >= 0; --i)
                {
                    IDockableWidget* dw = openDockWidgets[i];
                    if (!dw->features().testFlag(Feat_NoTab))
                    {
                        return dw;
                    }
                }

                // return widget without tab
                return pNextDockWidget;
            }
        }
        else
        {
            return nullptr;
        }
    }

    EDockFeatures CDockArea::features(EBitwiseOperator eMode) const
    {
        if (OP_And == eMode)
        {
            EDockFeatures features(Feat_All);
            for (IDockableWidget* const pDockWidget : dockWidgets())
            {
                features &= pDockWidget->features();
            }
            return features;
        }
        else
        {
            EDockFeatures features(Feat_None);
            for (IDockableWidget* const pDockWidget : dockWidgets())
            {
                features |= pDockWidget->features();
            }
            return features;
        }
    }

    void CDockArea::slotToggleView(bool bOpen)
    {
        setVisible(bOpen);

        Q_EMIT sigViewToggled(bOpen);
    }

    void CDockArea::setVisible(bool bVisible)
    {
        Super::setVisible(bVisible);
        if (impl->m_bUpdateTitleBarButtons)
        {
            impl->updateTitleBarButtonStates();
        }
    }

    void CDockArea::setAllowedAreas(EDockAreaStates areas)
    {
        impl->m_allowedAreas = areas;
    }

    EDockAreaStates CDockArea::allowedAreas() const
    {
        return impl->m_allowedAreas;
    }

    CDockArea::EDockAreaFlags CDockArea::dockAreaFlags() const
    {
        return impl->m_flags;
    }

    void CDockArea::setDockAreaFlags(EDockAreaFlags eFlags)
    {
        EDockAreaFlags changedFlags = impl->m_flags ^ eFlags;
        impl->m_flags = eFlags;
        if (changedFlags.testFlag(Area_HideSingleTitleBar))
        {
            updateTitleBarVisibility();
        }
    }

    void CDockArea::setDockAreaFlag(EDockAreaFlag eFlag, bool bOn)
    {
        EDockAreaFlags flags = dockAreaFlags();
        setFlag(flags, eFlag, bOn);
        setDockAreaFlags(flags);
    }

    QAbstractButton* CDockArea::titleBarButton(ETitleBarButtonID eButton) const
    {
        return impl->m_pTitleBar->button(eButton);
    }

    void CDockArea::slotCloseArea()
    {
        // If there is only one single dock widget and this widget has the
        // DeleteOnClose feature or CustomCloseHandling, then we delete the dock widget now;
        // in the case of CustomCloseHandling, the IDockableWidget class will emit its
        // sigCloseRequested signal and not actually delete unless the signal is handled in a way that deletes it
        QList<IDockableWidget*> openDockWidgets = openedDockWidgets();
        if (openDockWidgets.count() == 1 &&
            (openDockWidgets[0]->features().testFlag(Feat_DeleteOnClose)
                || openDockWidgets[0]->features().testFlag(Feat_CustomClose))
            && !isAutoHide())
        {
            openDockWidgets[0]->closeDockWidgetInternal();
        }
        else
        {
            for (IDockableWidget* pDockWidget : openedDockWidgets())
            {
                if ((pDockWidget->features().testFlag(Feat_DeleteOnClose)
                    && pDockWidget->features().testFlag(Feat_ForceCloseArea))
                    || pDockWidget->features().testFlag(Feat_CustomClose))
                {
                    pDockWidget->closeDockWidgetInternal();
                }
                else if (pDockWidget->features().testFlag(Feat_DeleteOnClose) && isAutoHide())
                {
                    pDockWidget->closeDockWidgetInternal();
                }
                else
                {
                    pDockWidget->slotToggleView(false);
                }
            }
        }
    }

    enum eBorderLocation
    {
        BorderNone = 0,
        BorderLeft = 0x01,
        BorderRight = 0x02,
        BorderTop = 0x04,
        BorderBottom = 0x08,
        BorderVertical = BorderLeft | BorderRight,
        BorderHorizontal = BorderTop | BorderBottom,
        BorderTopLeft = BorderTop | BorderLeft,
        BorderTopRight = BorderTop | BorderRight,
        BorderBottomLeft = BorderBottom | BorderLeft,
        BorderBottomRight = BorderBottom | BorderRight,
        BorderVerticalBottom = BorderVertical | BorderBottom,
        BorderVerticalTop = BorderVertical | BorderTop,
        BorderHorizontalLeft = BorderHorizontal | BorderLeft,
        BorderHorizontalRight = BorderHorizontal | BorderRight,
        BorderAll = BorderVertical | BorderHorizontal
    };

    ESideBarLocation CDockArea::slotCalculateSideTabBarArea() const
    {
        IDockPanel* pPanel = dockPanel();
        QRect rtContent = pPanel->contentRect();

        r_int32 nBorders = BorderNone; // contains all borders that are touched by the dock ware
        QPoint ptDockAreaTopLeft = mapTo(pPanel, rect().topLeft());
        QRect rtDockArea = rect();
        rtDockArea.moveTo(ptDockAreaTopLeft);
        const qreal aspectRatio = rtDockArea.width() / (qMax(1, rtDockArea.height()) * 1.0);
        const qreal sizeRatio = (qreal)rtContent.width() / rtDockArea.width();
        static const r_int32 nMinBorderDistance = 16;
        bool bHorizontalOrientation = (aspectRatio > 1.0) && (sizeRatio < 3.0);

        // measure border distances - a distance less than 16 px means we touch the
        // border
        r_int32 borderDistance[4];

        r_int32 nDistance = qAbs(rtContent.topLeft().y() - rtDockArea.topLeft().y());
        borderDistance[ESideBarLocation::SB_Top] = (nDistance < nMinBorderDistance) ? 0 : nDistance;
        if (!borderDistance[ESideBarLocation::SB_Top])
        {
            nBorders |= BorderTop;
        }

        nDistance = qAbs(rtContent.bottomRight().y() - rtDockArea.bottomRight().y());
        borderDistance[ESideBarLocation::SB_Bottom] = (nDistance < nMinBorderDistance) ? 0 : nDistance;
        if (!borderDistance[ESideBarLocation::SB_Bottom])
        {
            nBorders |= BorderBottom;
        }

        nDistance = qAbs(rtContent.topLeft().x() - rtDockArea.topLeft().x());
        borderDistance[ESideBarLocation::SB_Left] = (nDistance < nMinBorderDistance) ? 0 : nDistance;
        if (!borderDistance[ESideBarLocation::SB_Left])
        {
            nBorders |= BorderLeft;
        }

        nDistance = qAbs(rtContent.bottomRight().x() - rtDockArea.bottomRight().x());
        borderDistance[ESideBarLocation::SB_Right] = (nDistance < nMinBorderDistance) ? 0 : nDistance;
        if (!borderDistance[ESideBarLocation::SB_Right])
        {
            nBorders |= BorderRight;
        }

        ESideBarLocation pSideTab = ESideBarLocation::SB_Right;
        switch (nBorders)
        {
            // 1. It's touching all nBorders
        case BorderAll: pSideTab = bHorizontalOrientation ? ESideBarLocation::SB_Bottom : ESideBarLocation::SB_Right; break;

            // 2. It's touching 3 nBorders
        case BorderVerticalBottom: pSideTab = ESideBarLocation::SB_Bottom; break;
        case BorderVerticalTop: pSideTab = ESideBarLocation::SB_Top; break;
        case BorderHorizontalLeft: pSideTab = ESideBarLocation::SB_Left; break;
        case BorderHorizontalRight: pSideTab = ESideBarLocation::SB_Right; break;

            // 3. It's touching horizontal or vertical nBorders
        case BorderVertical: pSideTab = ESideBarLocation::SB_Bottom; break;
        case BorderHorizontal: pSideTab = ESideBarLocation::SB_Right; break;

            // 4. It's in a corner
        case BorderTopLeft: pSideTab = bHorizontalOrientation ? ESideBarLocation::SB_Top : ESideBarLocation::SB_Left; break;
        case BorderTopRight: pSideTab = bHorizontalOrientation ? ESideBarLocation::SB_Top : ESideBarLocation::SB_Right; break;
        case BorderBottomLeft: pSideTab = bHorizontalOrientation ? ESideBarLocation::SB_Bottom : ESideBarLocation::SB_Left; break;
        case BorderBottomRight: pSideTab = bHorizontalOrientation ? ESideBarLocation::SB_Bottom : ESideBarLocation::SB_Right; break;

            // 5. It's touching only one border
        case BorderLeft: pSideTab = ESideBarLocation::SB_Left; break;
        case BorderRight: pSideTab = ESideBarLocation::SB_Right; break;
        case BorderTop: pSideTab = ESideBarLocation::SB_Top; break;
        case BorderBottom: pSideTab = ESideBarLocation::SB_Bottom; break;
        }

        return pSideTab;
    }

    void CDockArea::slotSetAutoHide(bool bEnable, ESideBarLocation location, r_int32 nIndex)
    {
        if (!isAutoHideFeatureEnabled())
        {
            return;
        }

        if (!bEnable)
        {
            if (isAutoHide())
            {
                impl->m_pAutoHidePanel->moveContentsToParent();
            }
            return;
        }

        // If this is already an auto hide container, then move it to new location
        if (isAutoHide())
        {
            impl->m_pAutoHidePanel->moveToNewSideBarLocation(location, nIndex);
            return;
        }

        ESideBarLocation area = (SB_None == location) ? slotCalculateSideTabBarArea() : location;
        for (IDockableWidget* const pDockWidget : openedDockWidgets())
        {
            if (bEnable == isAutoHide())
            {
                continue;
            }

            if (!pDockWidget->features().testFlag(Feat_Pinnable))
            {
                continue;
            }

            dockPanel()->createAutoHidePanel(area, pDockWidget, nIndex++);
        }
    }

    void CDockArea::slotToggleAutoHide(ESideBarLocation location)
    {
        if (!isAutoHideFeatureEnabled())
        {
            return;
        }

        slotSetAutoHide(!isAutoHide(), location);
    }

    void CDockArea::slotCloseOtherAreas()
    {
        dockPanel()->closeOtherAreas(this);
    }

    CDockTitleBar* CDockArea::titleBar() const
    {
        return impl->m_pTitleBar;
    }

    bool CDockArea::isCentralWidgetArea() const
    {
        if (dockWidgetsCount() != 1)
        {
            return false;
        }

        return dockManager()->centralWidget() == dockWidgets().constFirst();
    }

    bool CDockArea::containsCentralWidget() const
    {
        IDockableWidget* centralWidget = dockManager()->centralWidget();
        for (IDockableWidget* const & dockWidget : dockWidgets())
        {
            if (dockWidget == centralWidget)
            {
                return true;
            }
        }

        return false;
    }

    QSize CDockArea::minimumSizeHint() const
    {
        if (!impl->m_minSizeHint.isValid())
        {
            return Super::minimumSizeHint();
        }

        if (impl->m_pTitleBar->isVisible())
        {
            return impl->m_minSizeHint + QSize(0, impl->m_pTitleBar->minimumSizeHint().height());
        }
        else
        {
            return impl->m_minSizeHint;
        }
    }

    void CDockArea::updateDockWidgetFeatures()
    {
        if (impl->m_pTitleBar)
        {
            impl->updateTitleBarButtonStates();
        }
    }

    bool CDockArea::isTopLevelArea() const
    {
        IDockPanel* pPanel = dockPanel();
        if (!pPanel)
        {
            return false;
        }

        return (pPanel->topLevelDockArea() == this);
    }

    void CDockArea::slotSetFloating()
    {
        impl->m_pTitleBar->setAreaFloating();
    }


#ifdef Q_OS_WIN
    bool CDockArea::event(QEvent* e)
    {
        switch (e->type())
        {
        case QEvent::PlatformSurface: return true;
        default:
            break;
        }

        return Super::event(e);
    }
#endif
} // namespace tkb
// EOF CDockArea.cpp