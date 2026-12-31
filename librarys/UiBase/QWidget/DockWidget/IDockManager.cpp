#include "CAutoHidePanel.h"
#include "CDockTabPage.h"
#include "IDockManager.h"

#include <algorithm>
#include <iostream>

#include "CFloatingPanel.h"
#include "CDockOverlay.h"
#include "IDockableWidget.h"

#include "CDockArea.h"
#include "CDockingStateReader.h"
#include "CDockTitleBar.h"
#include "CDockFocusController.h"
#include "CDockSplitter.h"
#include <QtWidgets/qmenu.h>

#include <QtCore/qtresource.h>

#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
#include "linux/FloatingWidgetTitleBar.h"
#endif

static void initResource()
{
    Q_INIT_RESOURCE(ads);
}


namespace tkb
{
    enum EStateFileVersion
    {
        ESFV_InitialVersion = 0,      //!< ESFV_InitialVersion
        ESFV_Version1 = 1,            //!< ESFV_Version1
        ESFV_CurrentVersion = ESFV_Version1//!< ESFV_CurrentVersion
    };

    static QString s_qsFloatingContainersTitle;

    /************************************************************************/
    /* class IDockManagerPrivate                                          */
    /************************************************************************/
    class IDockManagerPrivate
    {
    public:
        IDockManagerPrivate(IDockManager* _this)
            : impl(_this)
            , m_pDockAreaOverlay(nullptr)
            , m_pContainerOverlay(nullptr)
            , m_pFocusController(nullptr)
            , m_pCentralWidget(nullptr)
            , m_bRestoringState(false)
            , m_bLeavingMinimized(false)
            , m_menuInsertionOrder(IDockManager::Menu_Alphabetical)
        {

        }

        bool checkFormat(const QByteArray& state, r_int32 nVersion)
        {
            return restoreStateFromXml(state, nVersion, RestoreTesting);
        }

        bool restoreStateFromXml(const QByteArray& state, r_int32 nVersion, bool bTesting = Restore)
        {
            Q_UNUSED(nVersion);

            if (state.isEmpty())
            {
                return false;
            }

            CDockingStateReader s(state);
            s.readNextStartElement();
            if (s.name() != QLatin1String("QtAdvancedDockingSystem"))
            {
                return false;
            }

            TK_PRINT(s.attributes().value("Version"));
            bool ok;
            r_int32 v = s.attributes().value("Version").toInt(&ok);
            if (!ok || v > ESFV_CurrentVersion)
            {
                return false;
            }
            s.setFileVersion(v);

            TK_PRINT(s.attributes().value("UserVersion"));
            // Older files do not support UserVersion but we still want to load them so
            // we first test if the attribute exists
            if (!s.attributes().value("UserVersion").isEmpty())
            {
                v = s.attributes().value("UserVersion").toInt(&ok);
                if (!ok || v != nVersion)
                {
                    return false;
                }
            }

            bool bResult = true;
#ifdef ADS_DEBUG_PRINT
            r_int32  nDockContainers = s.attributes().value("m_dockPanels").toInt();
#endif
            TK_PRINT(nDockContainers);

            if (m_pCentralWidget)
            {
                const QStringView qsvCentralWidgetAttribute = s.attributes().value("m_pCentralWidget");
                // If we have a central widget but a state without central widget, then
                // something is wrong.
                if (qsvCentralWidgetAttribute.isEmpty())
                {
                    qWarning() << "Dock manager has central widget but saved state does not have central widget.";
                    return false;
                }

                // If the object name of the central widget does not match the name of the
                // saved central widget, the something is wrong
                if (m_pCentralWidget->objectName() != qsvCentralWidgetAttribute.toString())
                {
                    qWarning() << "Object name of central widget does not match name of central widget in saved state.";
                    return false;
                }
            }

            r_int32 nDockContainerCount = 0;
            while (s.readNextStartElement())
            {
                if (s.name() == QLatin1String("pPanel"))
                {
                    bResult = restoreContainer(nDockContainerCount, s, bTesting);
                    if (!bResult)
                    {
                        break;
                    }
                    nDockContainerCount++;
                }
            }

            if (!bTesting)
            {
                // Delete remaining empty floating widgets
                r_int32 nFloatingWidgetIndex = nDockContainerCount - 1;
                for (r_int32 i = nFloatingWidgetIndex; i < m_floatingWidgets.count(); ++i)
                {
                    CFloatingPanel* pFloatingWidget = m_floatingWidgets[i];
                    impl->removeDockContainer(pFloatingWidget->dockPanel());
                    pFloatingWidget->deleteLater();
                }
            }

            return bResult;
        }

        bool restoreState(const QByteArray& state, r_int32 nVersion)
        {
            QByteArray byteArray = state.startsWith("<?xml") ? state : qUncompress(state);
            if (!checkFormat(byteArray, nVersion))
            {
                TK_PRINT("checkFormat: Error checking format!!!!!!!");
                return false;
            }

            // Hide updates of floating widgets from use
            hideFloatingWidgets();
            markDockWidgetsDirty();

            if (!restoreStateFromXml(byteArray, nVersion))
            {
                TK_PRINT("restoreState: Error restoring state!!!!!!!");
                return false;
            }

            restoreDockWidgetsOpenState();
            restoreDockAreasIndices();
            emitTopLevelEvents();
            impl->dumpLayout();

            return true;
        }

        bool restoreContainer(r_int32 nIndex, CDockingStateReader& stream, bool bTesting)
        {
            if (bTesting)
            {
                nIndex = 0;
            }

            bool bResult = false;
            if (nIndex >= m_dockPanels.count())
            {
                CFloatingPanel* pFloatingWidget = new CFloatingPanel(impl);
                bResult = pFloatingWidget->restoreState(stream, bTesting);
            }
            else
            {
                TK_PRINT("impl->m_dockPanels[i]->restoreState ");
                IDockPanel* pPanel = m_dockPanels[nIndex];
                if (pPanel->isFloating())
                {
                    bResult = pPanel->floatingWidget()->restoreState(stream, bTesting);
                }
                else
                {
                    bResult = pPanel->restoreState(stream, bTesting);
                }
            }

            return bResult;
        }

        void restoreDockWidgetsOpenState()
        {
            // All dock widgets, that have not been processed in the restore state
            // function are invisible to the user now and have no assigned dock area
            // They do not belong to any dock container, until the user toggles the
            // toggle view action the next time
            for (IDockableWidget* pDockWidget : m_dockWidgetsMap)
            {
                if (pDockWidget->property(DirtyProperty).toBool())
                {
                    // If the pDockWidget is an auto hide widget that is not assigned yet,
                    // then we need to delete the auto hide container now
                    if (pDockWidget->isAutoHide())
                    {
                        pDockWidget->autoHidePanel()->cleanupAndDelete();
                    }
                    pDockWidget->flagAsUnassigned();
                    Q_EMIT pDockWidget->sigViewToggled(false);
                }
                else
                {
                    pDockWidget->toggleViewInternal(!pDockWidget->property(ClosedProperty).toBool());
                }
            }
        }

        void restoreDockAreasIndices()
        {
            // Now all dock areas are properly restored and we setup the index of
            // The dock areas because the previous slotToggleView() action has changed
            // the dock area index
            r_int32 nCount = 0;
            for (IDockPanel* pDockPanel : m_dockPanels)
            {
                nCount++;
                for (r_int32 i = 0; i < pDockPanel->dockAreaCount(); ++i)
                {
                    CDockArea* pDockArea = pDockPanel->dockArea(i);
                    QString qsDockWidgetName = pDockArea->property("currentDockWidget").toString();
                    IDockableWidget* pDockWidget = nullptr;
                    if (!qsDockWidgetName.isEmpty())
                    {
                        pDockWidget = impl->findDockWidget(qsDockWidgetName);
                    }

                    if (!pDockWidget || pDockWidget->isClosed())
                    {
                        r_int32 nIndex = pDockArea->indexOfFirstOpenDockWidget();
                        if (nIndex < 0)
                        {
                            continue;
                        }
                        pDockArea->slotSetCurrentIndex(nIndex);
                    }
                    else
                    {
                        pDockArea->internalSetCurrentDockWidget(pDockWidget);
                    }
                }
            }
        }

        void emitTopLevelEvents()
        {
            // Finally we need to send the sigTopLevelChanged() signals for all dock
            // widgets if top level changed
            for (IDockPanel* pDockPanel : m_dockPanels)
            {
                IDockableWidget* pTopLevelDockWidget = pDockPanel->topLevelDockWidget();
                if (pTopLevelDockWidget)
                {
                    pTopLevelDockWidget->emitTopLevelChanged(true);
                }
                else
                {
                    for (r_int32 i = 0; i < pDockPanel->dockAreaCount(); ++i)
                    {
                        CDockArea* pDockArea = pDockPanel->dockArea(i);
                        for (IDockableWidget* pDockWidget : pDockArea->dockWidgets())
                        {
                            pDockWidget->emitTopLevelChanged(false);
                        }
                    }
                }
            }
        }

        void hideFloatingWidgets()
        {
            // Hide updates of floating widgets from user
            for (CFloatingPanel* pFloatingWidget : m_floatingWidgets)
            {
                pFloatingWidget->hide();
            }
        }

        void markDockWidgetsDirty()
        {
            for (IDockableWidget* pDockWidget : m_dockWidgetsMap)
            {
                pDockWidget->setProperty(DirtyProperty, true);
            }
        }

        void loadStylesheet()
        {
            initResource();
            QString bResult;
            QString qsFileName = ":ads/stylesheets/";
            qsFileName += CDockConfig::testAttribute(Attr_FocusHighlight)
                ? "focus_highlighting" : "default";
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
            qsFileName += "_linux";
#endif
            qsFileName += ".css";
            QFile styleSheetFile(qsFileName);
            styleSheetFile.open(QIODevice::ReadOnly);
            QTextStream styleSheetStream(&styleSheetFile);
            bResult = styleSheetStream.readAll();
            styleSheetFile.close();
            impl->setStyleSheet(bResult);
        }

        void addActionToMenu(QAction* pAction, QMenu* pMenu, bool bInsertSorted)
        {
            if (bInsertSorted)
            {
                QList<QAction*> actions = pMenu->actions();
                QList<QAction*>::iterator it = std::find_if(actions.begin(), actions.end(),
                    [&pAction](const QAction* a)
                    {
                        return a->text().compare(pAction->text(), Qt::CaseInsensitive) > 0;
                    });

                if (it == actions.end())
                {
                    pMenu->addAction(pAction);
                }
                else
                {
                    pMenu->insertAction(*it, pAction);
                }
            }
            else
            {
                pMenu->addAction(pAction);
            }
        }

        IDockManager*                                         impl;
        bool                                                    m_bRestoringState;
        bool                                                    m_bLeavingMinimized;
        QMenu*                                                  m_pViewMenu;
        IDockableWidget*                                            m_pCentralWidget;
        CDockOverlay*                                           m_pDockAreaOverlay;
        CDockOverlay*                                           m_pContainerOverlay;
        CDockFocusController*                                   m_pFocusController;
        QList<IDockPanel*>                                      m_dockPanels;
        QList<CFloatingPanel*>                          m_floatingWidgets;
        QList<CFloatingPanel*>                          m_hiddenFloatingWidgets;
        QVector<CFloatingPanel*>                        m_uninitializedFloatingWidgets;
        QMap<QString, IDockableWidget*>                             m_dockWidgetsMap;
        QMap<QString, QByteArray>                               m_perspectives;
        QMap<QString, QMenu*>                                   m_viewMenuGroups;
        IDockManager::EViewMenuInsertionOrder                 m_menuInsertionOrder;
    }; // class IDockManagerPrivate


    /************************************************************************/
    /* class IDockManager                                                 */
    /************************************************************************/
    IDockManager::IDockManager(QWidget* parent)
        : IDockPanel(this, parent)
    {
        impl = boost::make_shared<IDockManagerPrivate>(this);

        createRootSplitter();
        createSideTabBarWidgets();

        impl->m_pViewMenu = new QMenu(tr("Show View"), this);
        impl->m_pDockAreaOverlay = new CDockOverlay(this, CDockOverlay::Overlay_DockArea);
        impl->m_pContainerOverlay = new CDockOverlay(this, CDockOverlay::Overlay_Container);
        impl->m_dockPanels.append(this);
        //impl->loadStylesheet();

        if (CDockConfig::testAttribute(Attr_FocusHighlight))
        {
            impl->m_pFocusController = new CDockFocusController(this);
        }


        window()->installEventFilter(this);

#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
        connect(qApp, &QApplication::focusWindowChanged, [](QWindow* focusWindow)
            {
                // bring modal dialogs to foreground to ensure that they are in front of any
                // floating dock widget
                if (focusWindow && focusWindow->isModal())
                {
                    focusWindow->slotRaise();
                }
            });
#endif
    }

    IDockManager::~IDockManager()
    {
        // fix memory leaks, see https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System/issues/307
        vector<CDockArea*> containers;
        for (r_int32 i = 0; i != dockAreaCount(); ++i)
        {
            containers.push_back(dockArea(i));
        }
        for (CDockArea* pDockArea : containers)
        {
            for (IDockableWidget* pWidget : pDockArea->dockWidgets())
                delete pWidget;

            delete pDockArea;
        }

        QList<CFloatingPanel*> floatingWidgets = impl->m_floatingWidgets;
        for (CFloatingPanel* pFloatingWidget : floatingWidgets)
        {
            delete pFloatingWidget;
        }
    }

#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
    bool IDockManager::eventFilter(QObject* obj, QEvent* e)
    {
        // Emulate Qt:Tool behaviour.
        // Required because on some WMs Tool windows can't be maximized.

        // Window always on top of the pMainWindow.
        if (e->type() == QEvent::WindowActivate)
        {
            for (CFloatingPanel* pContainer : floatingWidgets())
            {
                if (!pContainer->isVisible() || window()->isMinimized())
                {
                    continue;
                }
                // setWindowFlags(Qt::WindowStaysOnTopHint) will hide the window and thus requires a show call.
                // This then leads to flickering and a nasty endless loop (also buggy behaviour on Ubuntu).
                // So we just do it ourself.
                if (QGuiApplication::platformName() == QLatin1String("xcb"))
                {
                    xcb_update_prop(true, pContainer->window()->winId(),
                        "_NET_WM_STATE", "_NET_WM_STATE_ABOVE", "_NET_WM_STATE_STAYS_ON_TOP");
                }
                else
                {
                    pContainer->setWindowFlag(Qt::WindowStaysOnTopHint, true);
                }
            }
        }
        else if (e->type() == QEvent::WindowDeactivate)
        {
            for (CFloatingPanel* pContainer : floatingWidgets())
            {
                if (!pContainer->isVisible() || window()->isMinimized())
                {
                    continue;
                }

                if (QGuiApplication::platformName() == QLatin1String("xcb"))
                {
                    xcb_update_prop(false, pContainer->window()->winId(),
                        "_NET_WM_STATE", "_NET_WM_STATE_ABOVE", "_NET_WM_STATE_STAYS_ON_TOP");
                }
                else
                {
                    pContainer->setWindowFlag(Qt::WindowStaysOnTopHint, false);
                }
                pContainer->slotRaise();
            }
        }

        // Sync minimize with pMainWindow
        if (e->type() == QEvent::WindowStateChange)
        {
            for (CFloatingPanel* pContainer : floatingWidgets())
            {
                if (!pContainer->isVisible())
                {
                    continue;
                }

                if (window()->isMinimized())
                {
                    pContainer->showMinimized();
                }
                else
                {
                    pContainer->setWindowState(pContainer->windowState() & (~Qt::WindowMinimized));
                }
            }
            if (!window()->isMinimized())
            {
                QApplication::setActiveWindow(window());
            }
        }
        return Super::eventFilter(obj, e);
    }
#else

    bool IDockManager::eventFilter(QObject* obj, QEvent* e)
    {
        if (e->type() == QEvent::WindowStateChange)
        {
            QWindowStateChangeEvent* ev = static_cast<QWindowStateChangeEvent*>(e);
            if (ev->oldState().testFlag(Qt::WindowMinimized))
            {
                impl->m_bLeavingMinimized = true;
                QMetaObject::invokeMethod(this, "slotEndLeavingMinimizedState", Qt::QueuedConnection);
            }
        }
        return Super::eventFilter(obj, e);
    }
#endif

    void IDockManager::slotEndLeavingMinimizedState()
    {
        impl->m_bLeavingMinimized = false;
        this->activateWindow();
    }

    bool IDockManager::isLeavingMinimizedState() const
    {
        return impl->m_bLeavingMinimized;
    }

    void IDockManager::registerFloatingWidget(CFloatingPanel* pFloatingWidget)
    {
        impl->m_floatingWidgets.append(pFloatingWidget);
        Q_EMIT sigFloatingWidgetCreated(pFloatingWidget);
        TK_PRINT("impl->m_floatingWidgets.count() " << impl->m_floatingWidgets.count());
    }

    void IDockManager::removeFloatingWidget(CFloatingPanel* pFloatingWidget)
    {
        impl->m_floatingWidgets.removeAll(pFloatingWidget);
    }

    void IDockManager::registerDockContainer(IDockPanel* pDockArea)
    {
        impl->m_dockPanels.append(pDockArea);
    }

    void IDockManager::removeDockContainer(IDockPanel* pDockArea)
    {
        if (this != pDockArea)
        {
            impl->m_dockPanels.removeAll(pDockArea);
        }
    }

    CDockOverlay* IDockManager::areaOverlay() const
    {
        return impl->m_pContainerOverlay;
    }

    CDockOverlay* IDockManager::dockAreaOverlay() const
    {
        return impl->m_pDockAreaOverlay;
    }

    const QList<IDockPanel*> IDockManager::dockContainers() const
    {
        return impl->m_dockPanels;
    }

    const QList<CFloatingPanel*> IDockManager::floatingWidgets() const
    {
        return impl->m_floatingWidgets;
    }

    r_uint32 IDockManager::zOrderIndex() const
    {
        return 0;
    }

    QByteArray IDockManager::saveState(r_int32 nVersion) const
    {
        QByteArray xmldata;
        QXmlStreamWriter s(&xmldata);
        EDockAttributes configFlags = CDockConfig::attributes();
        s.setAutoFormatting(configFlags.testFlag(Attr_XmlAutoFormat));
        s.writeStartDocument();
        s.writeStartElement("QtAdvancedDockingSystem");
        s.writeAttribute("Version", QString::number(ESFV_CurrentVersion));
        s.writeAttribute("UserVersion", QString::number(nVersion));
        s.writeAttribute("m_dockPanels", QString::number(impl->m_dockPanels.count()));
        if (impl->m_pCentralWidget)
        {
            s.writeAttribute("m_pCentralWidget", impl->m_pCentralWidget->objectName());
        }
        for (IDockPanel* pPanel : impl->m_dockPanels)
        {
            pPanel->saveState(s);
        }

        s.writeEndElement();
        s.writeEndDocument();

        return configFlags.testFlag(Attr_XmlCompress) ? qCompress(xmldata, 9) : xmldata;
    }

    bool IDockManager::restoreState(const QByteArray& state, r_int32 nVersion)
    {
        // Prevent multiple calls as long as state is not restore. This may
        // happen, if QApplication::processEvents() is called somewhere
        if (impl->m_bRestoringState)
        {
            return false;
        }

        // We hide the complete dock manager here. Restoring the state means
        // that DockWidgets are removed from the m_pDockArea internal stack layout
        // which in turn  means, that each time a widget is removed the stack
        // will show and slotRaise the next available widget which in turn
        // triggers show events for the dock widgets. To avoid this we hide the
        // dock manager. Because there will be no processing of application
        // events until this function is finished, the user will not see this
        // hiding
        bool bHidden = this->isHidden();
        if (!bHidden)
        {
            hide();
        }

        impl->m_bRestoringState = true;
        Q_EMIT sigRestoringState();
        bool bResult = impl->restoreState(state, nVersion);
        impl->m_bRestoringState = false;
        if (!bHidden)
        {
            show();
        }
        Q_EMIT sigStateRestored();
        return bResult;
    }

    CFloatingPanel* IDockManager::addDockWidgetFloating(IDockableWidget* pDockwidget)
    {
        impl->m_dockWidgetsMap.insert(pDockwidget->objectName(), pDockwidget);
        CDockArea* OldDockArea = pDockwidget->dockArea();
        if (OldDockArea)
        {
            OldDockArea->removeDockWidget(pDockwidget);
        }

        pDockwidget->setDockManager(this);
        CFloatingPanel* pFloatingWidget = new CFloatingPanel(pDockwidget);
        pFloatingWidget->resize(pDockwidget->size());
        if (isVisible())
        {
            pFloatingWidget->show();
        }
        else
        {
            impl->m_uninitializedFloatingWidgets.append(pFloatingWidget);
        }
        Q_EMIT sigDockWidgetAdded(pDockwidget);
        return pFloatingWidget;
    }

    void IDockManager::showEvent(QShowEvent* e)
    {
        Super::showEvent(e);

        // Fix Issue #380
        restoreHiddenFloatingWidgets();
        if (impl->m_uninitializedFloatingWidgets.empty())
        {
            return;
        }

        for (CFloatingPanel* pFloatingWidget : impl->m_uninitializedFloatingWidgets)
        {
            // Check, if someone sigClosed a floating dock widget before the dock
            // manager is shown
            if (pFloatingWidget->dockPanel()->hasOpenDockAreas())
            {
                pFloatingWidget->show();
            }
        }
        impl->m_uninitializedFloatingWidgets.clear();
    }

    void IDockManager::restoreHiddenFloatingWidgets()
    {
        if (impl->m_hiddenFloatingWidgets.isEmpty())
        {
            return;
        }

        for (CFloatingPanel* pFloatingWidget : impl->m_hiddenFloatingWidgets)
        {
            bool bHasDockWidgetVisible = false;

            // Needed to prevent CFloatingPanel being shown empty
            // Could make sense to move this to CFloatingPanel::showEvent(QShowEvent *event)
            // if experiencing CFloatingPanel being shown empty in other situations, but let's keep
            // it here for now to make sure changes to fix Issue #380 does not impact existing behaviours
            for (IDockableWidget* dockWidget : pFloatingWidget->dockWidgets())
            {
                if (dockWidget->toggleViewAction()->isChecked())
                {
                    dockWidget->slotToggleView(true);
                    bHasDockWidgetVisible = true;
                }
            }

            if (bHasDockWidgetVisible)
            {
                pFloatingWidget->show();
            }
        }

        impl->m_hiddenFloatingWidgets.clear();
    }

    CDockArea* IDockManager::addDockWidget(EDockAreaState area, IDockableWidget* pDockwidget, CDockArea* pDockArea, r_int32 nIndex)
    {
        impl->m_dockWidgetsMap.insert(pDockwidget->objectName(), pDockwidget);
        IDockPanel* pPanel = pDockArea ? pDockArea->dockPanel() : this;
        CDockArea* pContainerOfAddedDockWidget = pPanel->addDockWidget(area, pDockwidget, pDockArea, nIndex);
        Q_EMIT sigDockWidgetAdded(pDockwidget);
        return pContainerOfAddedDockWidget;
    }

    CDockArea* IDockManager::addDockWidgetToArea(EDockAreaState area, IDockableWidget* pDockwidget, IDockPanel* pDockPanel)
    {
        impl->m_dockWidgetsMap.insert(pDockwidget->objectName(), pDockwidget);
        CDockArea* pContainerOfAddedDockWidget = pDockPanel->addDockWidget(area, pDockwidget);
        Q_EMIT sigDockWidgetAdded(pDockwidget);
        return pContainerOfAddedDockWidget;
    }

    CAutoHidePanel* IDockManager::addAutoHideDockWidget(ESideBarLocation area, IDockableWidget* pDockwidget)
    {
        return addAutoHideDockWidgetToContainer(area, pDockwidget, this);
    }

    CAutoHidePanel* IDockManager::addAutoHideDockWidgetToContainer(ESideBarLocation area, IDockableWidget* pDockwidget,
        IDockPanel* pDockPanel)
    {
        impl->m_dockWidgetsMap.insert(pDockwidget->objectName(), pDockwidget);
        CAutoHidePanel* pContainer = pDockPanel->createAutoHidePanel(area, pDockwidget);
        pContainer->collapseView(true);

        Q_EMIT sigDockWidgetAdded(pDockwidget);
        return pContainer;
    }


    CDockArea* IDockManager::addDockWidgetTab(EDockAreaState area, IDockableWidget* pDockwidget)
    {
        CDockArea* pDockArea = lastAddedDockAreaWidget(area);
        if (pDockArea)
        {
            return addDockWidget(Area_Center, pDockwidget, pDockArea);
        }
        else
        {
            return addDockWidget(area, pDockwidget, nullptr);
        }
    }


    CDockArea* IDockManager::addDockWidgetTabToArea(IDockableWidget* pDockwidget, CDockArea* pDockArea, r_int32 nIndex)
    {
        return addDockWidget(Area_Center, pDockwidget, pDockArea, nIndex);
    }

    IDockableWidget* IDockManager::findDockWidget(const QString& qsObjectName) const
    {
        return impl->m_dockWidgetsMap.value(qsObjectName, nullptr);
    }

    void IDockManager::removeDockWidget(IDockableWidget* pDockwidget)
    {
        Q_EMIT sigDockWidgetAboutToBeRemoved(pDockwidget);
        impl->m_dockWidgetsMap.remove(pDockwidget->objectName());
        IDockPanel::removeDockWidget(pDockwidget);
        pDockwidget->setDockManager(nullptr);
        Q_EMIT sigDockWidgetRemoved(pDockwidget);
    }

    QMap<QString, IDockableWidget*> IDockManager::dockWidgetsMap() const
    {
        return impl->m_dockWidgetsMap;
    }

    void IDockManager::addPerspective(const QString& qsPerspectiveName)
    {
        impl->m_perspectives.insert(qsPerspectiveName, saveState());
        Q_EMIT sigPerspectiveListChanged();
    }

    void IDockManager::removePerspective(const QString& qsName)
    {
        removePerspectives({ qsName });
    }

    void IDockManager::removePerspectives(const QStringList& qsNames)
    {
        r_int32 nCount = 0;
        for (const QString& qsName : qsNames)
        {
            nCount += impl->m_perspectives.remove(qsName);
        }

        if (nCount)
        {
            Q_EMIT sigPerspectivesRemoved();
            Q_EMIT sigPerspectiveListChanged();
        }
    }

    QStringList IDockManager::perspectiveNames() const
    {
        return impl->m_perspectives.keys();
    }

    void IDockManager::slotOpenPerspective(const QString& qsPerspectiveName)
    {
        const QMap<QString, QByteArray>::Iterator iter = impl->m_perspectives.find(qsPerspectiveName);
        if (impl->m_perspectives.end() == iter)
        {
            return;
        }

        Q_EMIT sigOpeningPerspective(qsPerspectiveName);
        restoreState(iter.value());
        Q_EMIT sigPerspectiveOpened(qsPerspectiveName);
    }

    void IDockManager::savePerspectives(QSettings& settings) const
    {
        settings.beginWriteArray("m_perspectives", impl->m_perspectives.size());
        r_int32 i = 0;
        for (QMap<QString, QByteArray>::const_iterator it = impl->m_perspectives.constBegin(); it != impl->m_perspectives.constEnd(); ++it)
        {
            settings.setArrayIndex(i);
            settings.setValue("qsName", it.key());
            settings.setValue("state", it.value());
            ++i;
        }
        settings.endArray();
    }

    void IDockManager::loadPerspectives(QSettings& settings)
    {
        impl->m_perspectives.clear();
        r_int32 nSize = settings.beginReadArray("m_perspectives");
        if (!nSize)
        {
            settings.endArray();
            return;
        }

        for (r_int32 i = 0; i < nSize; ++i)
        {
            settings.setArrayIndex(i);
            QString qsName = settings.value("qsName").toString();
            QByteArray Data = settings.value("state").toByteArray();
            if (qsName.isEmpty() || Data.isEmpty())
            {
                continue;
            }

            impl->m_perspectives.insert(qsName, Data);
        }

        settings.endArray();
        Q_EMIT sigPerspectiveListChanged();
        Q_EMIT sigPerspectiveListLoaded();
    }

    IDockableWidget* IDockManager::centralWidget() const
    {
        return impl->m_pCentralWidget;
    }

    CDockArea* IDockManager::setCentralWidget(IDockableWidget* pWidget)
    {
        if (!pWidget)
        {
            impl->m_pCentralWidget = nullptr;
            return nullptr;
        }

        // Setting a new central widget is now allowed if there is already a central
        // widget or if there are already other dock widgets
        if (impl->m_pCentralWidget)
        {
            qWarning("Setting a central widget not possible because there is already a central widget.");
            return nullptr;
        }

        // Setting a central widget is now allowed if there are already other
        // dock widgets.
        if (!impl->m_dockWidgetsMap.isEmpty())
        {
            qWarning("Setting a central widget not possible - the central widget need to be the first "
                "dock widget that is added to the dock manager.");
            return nullptr;
        }


        pWidget->setFeature(Feat_Closable, false);
        pWidget->setFeature(Feat_Movable, false);
        pWidget->setFeature(Feat_Floatable, false);
        pWidget->setFeature(Feat_Pinnable, false);
        impl->m_pCentralWidget = pWidget;
        CDockArea* pDockArea = addDockWidget(Area_Center, pWidget);
        pDockArea->setDockAreaFlag(CDockArea::EDockAreaFlag::Area_HideSingleTitleBar, true);
        return pDockArea;
    }

    QAction* IDockManager::addToggleViewActionToMenu(QAction* pToggleViewAction, const QString& qsGroup, const QIcon& groupIcon)
    {
        bool bAlphabeticallySorted = (Menu_Alphabetical == impl->m_menuInsertionOrder);
        if (!qsGroup.isEmpty())
        {
            QMenu* pGroupMenu = impl->m_viewMenuGroups.value(qsGroup, 0);
            if (!pGroupMenu)
            {
                pGroupMenu = new QMenu(qsGroup, this);
                pGroupMenu->setIcon(groupIcon);
                impl->addActionToMenu(pGroupMenu->menuAction(), impl->m_pViewMenu, bAlphabeticallySorted);
                impl->m_viewMenuGroups.insert(qsGroup, pGroupMenu);
            }
            else if (pGroupMenu->icon().isNull() && !groupIcon.isNull())
            {
                pGroupMenu->setIcon(groupIcon);
            }

            impl->addActionToMenu(pToggleViewAction, pGroupMenu, bAlphabeticallySorted);
            return pGroupMenu->menuAction();
        }
        else
        {
            impl->addActionToMenu(pToggleViewAction, impl->m_pViewMenu, bAlphabeticallySorted);
            return pToggleViewAction;
        }
    }

    QMenu* IDockManager::viewMenu() const
    {
        return impl->m_pViewMenu;
    }

    void IDockManager::setViewMenuInsertionOrder(EViewMenuInsertionOrder order)
    {
        impl->m_menuInsertionOrder = order;
    }

    bool IDockManager::isRestoringState() const
    {
        return impl->m_bRestoringState;
    }

    r_int32 IDockManager::startDragDistance()
    {
        return QApplication::startDragDistance() * 1.5;
    }

    void IDockManager::notifyWidgetOrAreaRelocation(QWidget* pRelocatedWidget)
    {
        if (impl->m_pFocusController)
        {
            impl->m_pFocusController->notifyWidgetOrAreaRelocation(pRelocatedWidget);
        }
    }

    void IDockManager::notifyFloatingWidgetDrop(CFloatingPanel* pFloatingWidget)
    {
        if (impl->m_pFocusController)
        {
            impl->m_pFocusController->notifyFloatingWidgetDrop(pFloatingWidget);
        }
    }

    void IDockManager::slotDockWidgetFocused(IDockableWidget* pDockWidget)
    {
        if (impl->m_pFocusController)
        {
            impl->m_pFocusController->slotDockWidgetFocused(pDockWidget);
        }
    }

    void IDockManager::slotHideManagerAndFloatingWidgets()
    {
        hide();

        impl->m_hiddenFloatingWidgets.clear();
        // Hide updates of floating widgets from user
        for (CFloatingPanel* pFloatingWidget : impl->m_floatingWidgets)
        {
            if (pFloatingWidget->isVisible())
            {
                QList<IDockableWidget*> visibleWidgets;
                for (IDockableWidget* dockWidget : pFloatingWidget->dockWidgets())
                {
                    if (dockWidget->toggleViewAction()->isChecked())
                    {
                        visibleWidgets.push_back(dockWidget);
                    }
                }

                // save as floating widget to be shown when IDockManager will be shown back
                impl->m_hiddenFloatingWidgets.push_back(pFloatingWidget);
                pFloatingWidget->hide();

                // hiding floating widget automatically marked contained IDockableWidgets as hidden
                // but they must remain marked as bVisible as we want them to be restored bVisible
                // when IDockManager will be shown back
                for (IDockableWidget* pDockWidget : visibleWidgets)
                {
                    pDockWidget->toggleViewAction()->setChecked(true);
                }
            }
        }
    }

    IDockableWidget* IDockManager::focusedDockWidget() const
    {
        if (!impl->m_pFocusController)
        {
            return nullptr;
        }
        else
        {
            return impl->m_pFocusController->focusedDockWidget();
        }
    }

    QList<r_int32> IDockManager::splitterSizes(CDockArea* pContainedDock) const
    {
        if (pContainedDock)
        {
            CDockSplitter* pSplitter = findParent<CDockSplitter*>(pContainedDock);
            if (pSplitter)
            {
                return pSplitter->sizes();
            }
        }
        return QList<r_int32>();
    }

    void IDockManager::setSplitterSizes(CDockArea* pContainedDock, const QList<r_int32>& sizes)
    {
        if (!pContainedDock)
        {
            return;
        }

        CDockSplitter* pSplitter = findParent<CDockSplitter*>(pContainedDock);
        if (pSplitter && pSplitter->count() == sizes.count())
        {
            pSplitter->setSizes(sizes);
        }
    }

    CDockFocusController* IDockManager::dockFocusController() const
    {
        return impl->m_pFocusController;
    }

    void IDockManager::setFloatingContainersTitle(const QString& qsTitle)
    {
        s_qsFloatingContainersTitle = qsTitle;
    }

    QString IDockManager::floatingContainersTitle()
    {
        if (s_qsFloatingContainersTitle.isEmpty())
        {
            return qApp->applicationDisplayName();
        }

        return s_qsFloatingContainersTitle;
    }
} // namespace tkb
// EOF IDockManager.cpp
