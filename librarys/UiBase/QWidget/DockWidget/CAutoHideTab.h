#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CAUTOHIDETAB_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CAUTOHIDETAB_H__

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

#include "CDockDef.h"
#include <QWidget/BaseWidget/CPushButton.h>



namespace tkb
{
    TK_CLS_PTR_DECL(CAutoHideTabPrivate)

    class IDockableWidget;
    class CAutoHideSideBar;
    class CDockTabPage;
    class IDockPanelPrivate;

    enum ETabOrientation {
        Orient_Horizontal,
        Orient_VerticalTB,
        Orient_VerticalBT
    };

    class DLL_TRANS_DOCKWIDGET CAutoHideTab : public CPushButton
    {
        Q_OBJECT

        Q_PROPERTY(r_int32 sideBarLocation READ sideBarLocation)
        Q_PROPERTY(bool iconOnly READ isIconOnly)
        Q_PROPERTY(bool activeTab READ isActiveTab)
        Q_PROPERTY(Qt::Orientation orientation READ orientation)
        TK_CLS_IMPL_DECL(CAutoHideTabPrivate, CPushButton)

        friend class IDockableWidget;
        friend class CAutoHidePanel;
        friend class CAutoHideSideBar;
        friend class CDockArea;
        friend class IDockPanel;
        friend class IDockPanelPrivate;

    public:
        CAutoHideTab(QWidget* parent = nullptr);
        virtual ~CAutoHideTab();

        virtual QSize sizeHint() const override;

        void setOrientation(Qt::Orientation orientation);
        Qt::Orientation orientation() const;

        IDockableWidget* dockWidget() const;
        void setDockWidget(IDockableWidget* pDockWidget);

        ETabOrientation buttonOrientation() const;
        void setButtonOrientation(ETabOrientation eOrientation);

        void updateStyle();

        r_int32 tabIndex() const;
        bool isIconOnly() const;
        bool isActiveTab() const;
        CAutoHideSideBar* sideBar() const;
        ESideBarLocation sideBarLocation() const;

    public Q_SLOTS:
        void slotUnpinDockWidget();
        void slotDockWidgetFloating();
        void slotRequestCloseDockWidget();

    private Q_SLOTS:
        void slotAutoHideToActionClicked();

    protected:
        virtual bool event(QEvent* e) override;
        virtual void paintEvent(QPaintEvent* e) override;
        virtual void contextMenuEvent(QContextMenuEvent* e) override;
        virtual void mousePressEvent(QMouseEvent* e) override;
        virtual void mouseReleaseEvent(QMouseEvent* e) override;
        virtual void mouseMoveEvent(QMouseEvent* e) override;

        void removeFromSideBar();
        void setSideBar(CAutoHideSideBar* pSideBar);
    }; // class CAutoHideTab
} // namespace tkb

#endif // __TKB_LIBRARY_CUSTOMWIDGET_CAUTOHIDETAB_H__
