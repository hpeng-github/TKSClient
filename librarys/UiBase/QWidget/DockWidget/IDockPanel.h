#ifndef __TKB_LIBRARY_CUSTOMWIDGET_IDOCKPANEL_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_IDOCKPANEL_H__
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

#include "CAutoHideTab.h"
#include "IDockableWidget.h"
#include <QWidget/BaseWidget/CFrame.h>
#include <QtWidgets/qsplitter.h>

QT_FORWARD_DECLARE_CLASS(QXmlStreamWriter)

namespace tkb
{
    TK_CLS_PTR_DECL(IDockPanelPrivate)

    class CDockArea;
    class CDockAreaPrivate;
    class IDockableWidget;
    class IDockManager;
    class IDockManagerPrivate;
    class CFloatingPanel;
    class CFloatingPanelPrivate;
    class CFloatingDragPreview;
    class CFloatingDragPreviewPrivate;
    class CDockingStateReader;
    class CAutoHideSideBar;
    class CAutoHideTab;
    class CAutoHideTabPrivate;
    class CAutoHidePanelPrivate;

    class DLL_TRANS_DOCKWIDGET IDockPanel : public CFrame
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(IDockPanelPrivate, CFrame)

        friend class IDockManager;
        friend class IDockManagerPrivate;
        friend class CDockArea;
        friend class CDockAreaPrivate;
        friend class CFloatingPanel;
        friend class CFloatingPanelPrivate;
        friend class IDockableWidget;
        friend class CFloatingDragPreview;
        friend class CAutoHidePanelPrivate;
        friend class CFloatingDragPreviewPrivate;
        friend class CAutoHidePanel;
        friend class CAutoHideTab;
        friend class CAutoHideTabPrivate;
        friend class CAutoHideSideBar;

    public:
        IDockPanel(IDockManager* pDockManager, QWidget* parent = nullptr);
        virtual ~IDockPanel();

        virtual r_uint32 zOrderIndex() const;

        r_int32 dockAreaCount() const;
        r_int32 visibleDockAreaCount() const;

        bool isFloating() const;
        bool hasOpenDockAreas() const;
        bool hasTopLevelDockWidget() const;
        bool isInFrontOf(IDockPanel* pOther) const;

        QRect contentRect() const;
        QRect contentRectGlobal() const;

        EDockFeatures features() const;

        IDockManager* dockManager() const;
        CDockArea* dockArea(r_int32 nIndex) const;
        CDockArea* dockAreaAt(const QPoint& ptGlobal) const;
        CDockArea* addDockWidget(EDockAreaState area, IDockableWidget* pDockwidget, CDockArea* pDockArea = nullptr, r_int32 nIndex = -1);
        CAutoHideSideBar* autoHideSideBar(ESideBarLocation area) const;
        CFloatingPanel* floatingWidget() const;

        QList<IDockableWidget*> openedDockWidgets() const;
        QList<CDockArea*> openedDockAreas() const;
        QList<CAutoHidePanel*> autoHideWidgets() const;

        void dumpLayout();
        void removeDockWidget(IDockableWidget* pDockwidget);
        void closeOtherAreas(CDockArea* pKeepOpenArea);

    Q_SIGNALS:
        void sigDockAreasAdded();
        void sigAutoHideWidgetCreated(CAutoHidePanel* pAutoHidePanel);
        void sigDockAreasRemoved();
        void sigDockAreaViewToggled(CDockArea* pDockArea, bool bOpen);

    protected:
        virtual bool event(QEvent* e) override;

        bool restoreState(CDockingStateReader& stream, bool bTesting);

        QSplitter* rootSplitter() const;
        IDockableWidget* topLevelDockWidget() const;
        CDockArea* topLevelDockArea() const;
        CDockArea* lastAddedDockAreaWidget(EDockAreaState area) const;
        CAutoHidePanel* createAutoHidePanel(ESideBarLocation area, IDockableWidget* pDockWidget, r_int32 nIndex = -1);

        QList<IDockableWidget*> dockWidgets() const;

        void createRootSplitter();
        void createSideTabBarWidgets();
        void dropFloatingWidget(CFloatingPanel* pFloatingWidget, const QPoint& ptTarget);
        void dropWidget(QWidget* pWidget, EDockAreaState eDropArea, CDockArea* pTargetContainer, r_int32 nIndex = -1);
        void addDockArea(CDockArea* pDockArea, EDockAreaState area = Area_Center);
        void removeDockArea(CDockArea* pDockArea);
        void saveState(QXmlStreamWriter& stream) const;
        void updateSplitterHandles(QSplitter* splitter);
        void registerAutoHideWidget(CAutoHidePanel* pAutoHidePanel);
        void removeAutoHideWidget(CAutoHidePanel* pAutoHidePanel);
        void handleAutoHideWidgetEvent(QEvent* e, QWidget* w);
    }; // class IDockPanel
} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_IDOCKPANEL_H__
