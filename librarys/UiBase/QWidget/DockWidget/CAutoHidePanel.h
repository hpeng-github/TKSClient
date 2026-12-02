#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CAUTOHIDEPANEL_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CAUTOHIDEPANEL_H__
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
#include <QWidget/BaseWidget/CFrame.h>

QT_FORWARD_DECLARE_CLASS(QXmlStreamWriter)

namespace tkb
{
    TK_CLS_PTR_DECL(CAutoHidePanelPrivate)

    class IDockManager;
    class IDockableWidget;
    class IDockPanel;
    class CAutoHideSideBar;
    class CAutoHideSideBarPrivate;
    class CDockArea;
    class CDockingStateReader;

    class DLL_TRANS_DOCKWIDGET CAutoHidePanel : public CFrame
    {
        Q_OBJECT
        Q_PROPERTY(r_int32 sideBarLocation READ sideBarLocation)

        TK_CLS_IMPL_DECL(CAutoHidePanelPrivate, CFrame)

        friend class CAutoHideSideBar;
        friend class CAutoHideSideBarPrivate;

    protected:
        virtual bool event(QEvent* e) override;
        virtual void leaveEvent(QEvent* e) override;
        virtual void resizeEvent(QResizeEvent* e) override;
        virtual bool eventFilter(QObject* watched, QEvent* e) override;

        void updateSize();
        void saveState(QXmlStreamWriter& stream);

    public:
        CAutoHidePanel(IDockableWidget* pDockWidget, ESideBarLocation area, IDockPanel* parent);
        virtual ~CAutoHidePanel();

        r_int32 tabIndex() const;

        Qt::Orientation orientation() const;
        ESideBarLocation sideBarLocation() const;

        IDockPanel* dockPanel() const;
        IDockableWidget* dockWidget() const;
        CAutoHideTab* autoHideTab() const;
        CDockArea* dockArea() const;
        CAutoHideSideBar* autoHideSideBar() const;

        void cleanupAndDelete();
        void moveContentsToParent();
        void toggleCollapseState();
        void resetToInitialDockWidgetSize();

        void setSize(r_int32 nSize);
        void toggleView(bool bEnable);
        void collapseView(bool bEnable);
        void addDockWidget(IDockableWidget* pDockWidget);
        void setSideBarLocation(ESideBarLocation location);
        void moveToNewSideBarLocation(ESideBarLocation location, r_int32 nIndex = -1);
    };
} // namespace tkb

#endif // __TKB_LIBRARY_CUSTOMWIDGET_CAUTOHIDEPANEL_H__