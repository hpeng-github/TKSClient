#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CDOCKAREA_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CDOCKAREA_H__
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
#include "CAutoHideTab.h"
#include "IDockableWidget.h"
#include <QWidget/BaseWidget/CFrame.h>

QT_FORWARD_DECLARE_CLASS(QAbstractButton)
QT_FORWARD_DECLARE_CLASS(QXmlStreamWriter)

namespace tkb
{
    TK_CLS_PTR_DECL(CDockAreaPrivate);

    class IDockManager;
    class IDockPanel;
    class IDockPanelPrivate;
    class CDockTitleBar;
    class CDockingStateReader;
    class CDockTabPage;

    class DLL_TRANS_DOCKWIDGET CDockArea : public CFrame
    {
        Q_OBJECT

        TK_CLS_IMPL_DECL(CDockAreaPrivate, CFrame);

        friend class IDockPanel;
        friend class IDockPanelPrivate;
        friend class CDockTabPage;
        friend class IDockableWidgetPrivate;
        friend class IDockableWidget;
        friend class IDockManagerPrivate;
        friend class IDockManager;
        friend class CAutoHidePanel;

    public:
        enum EDockAreaFlag
        {
            Area_HideSingleTitleBar = 0x0001,
            Area_DefaultFlags             = 0x0000
        };
        TK_DECLARE_FLAGS(EDockAreaFlags, EDockAreaFlag, r_int32)

    public:
        CDockArea(IDockManager* pDockManager, IDockPanel* parent);
        virtual ~CDockArea();

        virtual QSize minimumSizeHint() const override;
        virtual void setVisible(bool bVisible) override;

        static bool restoreState(CDockingStateReader& stream, CDockArea*& pCreatedWidget, bool bTesting, IDockPanel* pParentContainer);

        bool isAutoHide() const;
        void setAutoHidePanel(CAutoHidePanel* pAutoHidePanel);

        EDockAreaFlags dockAreaFlags() const;
        void setDockAreaFlag(EDockAreaFlag eFlag, bool bOn);
        void setDockAreaFlags(EDockAreaFlags eFlags);

        r_int32 currentIndex() const;
        r_int32 dockWidgetsCount() const;
        r_int32 openDockWidgetsCount() const;
        r_int32 indexOfFirstOpenDockWidget() const;
        bool isTopLevelArea() const;
        bool isCentralWidgetArea() const;
        bool containsCentralWidget() const;

        QRect titleBarGeometry() const;
        QRect contentAreaGeometry() const;
        EDockAreaStates allowedAreas() const;
        EDockFeatures features(EBitwiseOperator eMode = OP_And) const;

        IDockPanel* dockPanel() const;
        IDockManager* dockManager() const;
        IDockableWidget* dockWidget(r_int32 nIndex) const;
        IDockableWidget* currentDockWidget() const;
        CDockTitleBar* titleBar() const;
        QAbstractButton* titleBarButton(ETitleBarButtonID eButton) const;
        CAutoHidePanel* autoHidePanel() const;

        QList<IDockableWidget*> dockWidgets() const;
        QList<IDockableWidget*> openedDockWidgets() const;

        void saveState(QXmlStreamWriter& stream) const;
        void setAllowedAreas(EDockAreaStates areas);
        void setCurrentDockWidget(IDockableWidget* pDockWidget);

    Q_SIGNALS:
        void sigViewToggled(bool bOpen);
        void sigTabBarClicked(r_int32 nIndex);
        void sigCurrentChanging(r_int32 nIndex);
        void sigCurrentChanged(r_int32 nIndex);

    public Q_SLOTS:
        void slotSetFloating();
        void slotCloseArea();
        void slotCloseOtherAreas();
        void slotSetCurrentIndex(r_int32 nIndex);
        void slotToggleAutoHide(ESideBarLocation location = SB_None);
        void slotSetAutoHide(bool bEnable, ESideBarLocation location = SB_None, r_int32 nIndex = -1);

    private Q_SLOTS:
        void slotToggleView(bool bOpen);
        void slotTabCloseRequested(r_int32 nIndex);
        void slotReorderDockWidget(r_int32 nFromIndex, r_int32 nToIndex);
        void slotUpdateAutoHideButtonCheckState();
        void slotUpdateTitleBarButtonsToolTips();
        ESideBarLocation slotCalculateSideTabBarArea() const;

    protected:
#ifdef Q_OS_WIN
        virtual bool event(QEvent* e) override;
#endif
        r_int32 index(IDockableWidget* pDockWidget);

        IDockableWidget* nextOpenDockWidget(IDockableWidget* pDockWidget) const;

        void markTitleBarMenuOutdated();
        void updateTitleBarVisibility();
        void hideAreaWithNoVisibleContent();
        void addDockWidget(IDockableWidget* pDockWidget);
        void removeDockWidget(IDockableWidget* pDockWidget);
        void insertDockWidget(r_int32 nIndex, IDockableWidget* pDockWidget, bool bActivate = true);
        void internalSetCurrentDockWidget(IDockableWidget* pDockWidget);
        void toggleDockWidgetView(IDockableWidget* pDockWidget, bool bOpen);
        void updateTitleBarButtonVisibility(bool bIsTopLevel) const;

    private:
        void updateDockWidgetFeatures();

    }; // class CDockArea
} // namespace tkb

Q_DECLARE_OPERATORS_FOR_FLAGS(tkb::CDockArea::EDockAreaFlags)

#endif // __TKB_LIBRARY_CUSTOMWIDGET_CDOCKAREA_H__
