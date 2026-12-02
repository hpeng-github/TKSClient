#ifndef __TKB_LIBRARY_CUSTOMWIDGET_IDOCKMANAGER_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_IDOCKMANAGER_H__
/*******************************************************************************
** Qt Advanced Docking System
** Copyright (C) 2017 Uwe Kindler
**
** This library is free software; you can redistribute it and/or
** modify it under the terms of the GNU Lesser General Public
** License as published by the Free Software Foundation; either
** version 2.1 of the License, or (at your option) any later version.
**
** This library is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
** Lesser General Public License for more details.
**
** You should have received a copy of the GNU Lesser General Public
** License along with this library; If not, see <http://www.gnu.org/licenses/>.
******************************************************************************/

#include "IDockPanel.h"
#include "IDockableWidget.h"
#include "CDockConfig.h"
#include "CFloatingPanel.h"

QT_FORWARD_DECLARE_CLASS(QSettings)
QT_FORWARD_DECLARE_CLASS(QMenu)

namespace tkb
{
    TK_CLS_PTR_DECL(IDockManagerPrivate);

    class CFloatingPanel;
    class CFloatingPanelPrivate;
    class IDockPanel;
    class CDockConfig;
    class IDockPanelPrivate;
    class CDockOverlay;
    class CDockTabBar;
    class CDockTabPage;
    class CDockTabPagePrivate;
    class CDockAreaPrivate;
    class CIconProvider;
    class CDockComponentsFactory;
    class CDockFocusController;
    class CAutoHideSideBar;
    class CAutoHideTab;
    class CAutoHideTabPrivate;

    /**
     * The central dock manager that maintains the complete docking system.
     * With the configuration flags you can globally control the functionality
     * of the docking system. The dock manager uses an internal stylesheet to
     * style its components like splitters, tabs and buttons. If you want to
     * disable this stylesheet because your application uses its own,
     * just call the function for settings the stylesheet with an empty
     * string.
     * \code
     * IDockManager->setStyleSheet("");
     * \endcode
     **/
    class DLL_TRANS_DOCKWIDGET IDockManager : public IDockPanel
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(IDockManagerPrivate, IDockPanel)

        friend class CFloatingPanel;
        friend class CFloatingPanelPrivate;
        friend class IDockPanel;
        friend class IDockPanelPrivate;
        friend class CDockTabBar;
        friend class CDockTabPage;
        friend class CDockAreaPrivate;
        friend class CDockTabPagePrivate;
        friend class CFloatingDragPreview;
        friend class CFloatingDragPreviewPrivate;
        friend class CDockTitleBar;
        friend class CAutoHidePanel;
        friend class CAutoHideSideBar;
        friend class CAutoHideTab;
        friend class CAutoHideTabPrivate;

    public:
        enum EViewMenuInsertionOrder
        {
            Menu_SortedByInsertion,
            Menu_Alphabetical
        };

        IDockManager(QWidget* parent = nullptr);
        virtual ~IDockManager() override;

        static r_int32 startDragDistance();
        static QString floatingContainersTitle();
        static void setFloatingContainersTitle(const QString& qsTitle);
        template <class QWidgetPtr>
        static void setWidgetFocus(QWidgetPtr widget)
        {
            if (!CDockConfig::testAttribute(Attr_FocusHighlight))
            {
                return;
            }

            widget->setFocus(Qt::OtherFocusReason);
        }

        QMenu* viewMenu() const;
        QAction* addToggleViewActionToMenu(QAction* pToggleViewAction, const QString& qsGroup = QString(), const QIcon& groupIcon = QIcon());

        IDockableWidget* focusedDockWidget() const;
        IDockableWidget* findDockWidget(const QString& qsObjectName) const;
        IDockableWidget* centralWidget() const;

        CDockArea* setCentralWidget(IDockableWidget* pWidget);
        CDockArea* addDockWidgetTab(EDockAreaState area, IDockableWidget* pDockwidget);
        CDockArea* addDockWidget(EDockAreaState area, IDockableWidget* pDockwidget, CDockArea* pDockArea = nullptr, r_int32 nIndex = -1);
        CDockArea* addDockWidgetToArea(EDockAreaState area, IDockableWidget* pDockwidget, IDockPanel* pDockPanel);
        CDockArea* addDockWidgetTabToArea(IDockableWidget* pDockwidget, CDockArea* pDockArea, r_int32 nIndex = -1);

        CFloatingPanel* addDockWidgetFloating(IDockableWidget* pDockwidget);
        CAutoHidePanel* addAutoHideDockWidget(ESideBarLocation location, IDockableWidget* pDockwidget);
        CAutoHidePanel* addAutoHideDockWidgetToContainer(ESideBarLocation location, IDockableWidget* pDockwidget, IDockPanel* pDockPanel);

        r_uint32 zOrderIndex() const override;

        bool restoreState(const QByteArray& state, r_int32 version = 0);
        bool isRestoringState() const;
        bool isLeavingMinimizedState() const;
        bool eventFilter(QObject* obj, QEvent* e) override;

        QByteArray saveState(r_int32 version = 0) const;
        QStringList perspectiveNames() const;

        QList<r_int32> splitterSizes(CDockArea* pContainedDock) const;
        const QList<IDockPanel*> dockContainers() const;
        const QList<CFloatingPanel*> floatingWidgets() const;
        QMap<QString, IDockableWidget*> dockWidgetsMap() const;

        void removeDockWidget(IDockableWidget* pDockwidget);
        void addPerspective(const QString& qsPerspectiveName);
        void removePerspective(const QString& qsName);
        void removePerspectives(const QStringList& qsNames);
        void savePerspectives(QSettings& settings) const;
        void loadPerspectives(QSettings& settings);
        void setSplitterSizes(CDockArea* pContainedDock, const QList<r_int32>& sizes);
        void setViewMenuInsertionOrder(EViewMenuInsertionOrder order);

    Q_SIGNALS:
        void sigPerspectiveListChanged();
        void sigPerspectiveListLoaded();
        void sigPerspectivesRemoved();
        void sigRestoringState();
        void sigStateRestored();
        void sigOpeningPerspective(const QString& qsPerspectiveName);
        void sigPerspectiveOpened(const QString& qsPerspectiveName);
        void sigFloatingWidgetCreated(CFloatingPanel* pFloatingWidget);
        void sigDockAreaCreated(CDockArea* pDockArea);
        void sigDockWidgetAdded(IDockableWidget* pDockWidget);
        void sigDockWidgetAboutToBeRemoved(IDockableWidget* pDockWidget);
        void sigDockWidgetRemoved(IDockableWidget* pDockWidget);
        void sigFocusedDockWidgetChanged(IDockableWidget* old, IDockableWidget* now);

    public Q_SLOTS:
        void slotEndLeavingMinimizedState();
        void slotOpenPerspective(const QString& qsPerspectiveName);
        void slotDockWidgetFocused(IDockableWidget* pDockWidget);
        void slotHideManagerAndFloatingWidgets();

    protected:
        virtual void showEvent(QShowEvent* e) override;

        void restoreHiddenFloatingWidgets();
        void registerFloatingWidget(CFloatingPanel* pFloatingWidget);
        void removeFloatingWidget(CFloatingPanel* pFloatingWidget);
        void registerDockContainer(IDockPanel* pDockArea);
        void removeDockContainer(IDockPanel* pDockArea);

        CDockOverlay* areaOverlay() const;
        CDockOverlay* dockAreaOverlay() const;
        CDockFocusController* dockFocusController() const;

        void notifyWidgetOrAreaRelocation(QWidget* pRelocatedWidget);
        void notifyFloatingWidgetDrop(CFloatingPanel* pFloatingWidget);

    }; // class IDockManager
} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_IDOCKMANAGER_H__
