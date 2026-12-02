#ifndef __TKB_LIBRARY_CUSTOMWIDGET_IDOCKABLEWIDGET_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_IDOCKABLEWIDGET_H__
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
#include <QWidget/BaseWidget/CFrame.h>

QT_FORWARD_DECLARE_CLASS(QToolBar)
QT_FORWARD_DECLARE_CLASS(QXmlStreamWriter)

namespace tkb
{
    TK_CLS_PTR_DECL(IDockableWidgetPrivate);

    TK_CLS_ADV_DECL(CDockTabPage);
    TK_CLS_ADV_DECL(IDockPanel);
    TK_CLS_ADV_DECL(IDockManager);
    TK_CLS_ADV_DECL(CDockArea);
    TK_CLS_ADV_DECL(CFloatingPanel);
    TK_CLS_ADV_DECL(CAutoHideTab);
    TK_CLS_ADV_DECL(CAutoHidePanel);
    TK_CLS_ADV_DECL(CAutoHideSideBar);

    class DLL_TRANS_DOCKWIDGET IDockableWidget : public CFrame
    {
        Q_OBJECT

        TK_CLS_IMPL_DECL(IDockableWidgetPrivate, CFrame);

        TK_CLS_FRD_DECL(IDockPanel);
        TK_CLS_FRD_DECL(IDockManager);
        TK_CLS_FRD_DECL(IDockManagerPrivate);
        TK_CLS_FRD_DECL(CDockArea);
        TK_CLS_FRD_DECL(CFloatingPanel);
        TK_CLS_FRD_DECL(CAutoHidePanel);
        TK_CLS_FRD_DECL(CDockTitleBarPrivate);

    public:
        enum EWidgetState{ State_Hidden, State_Docked, State_Floating };
        enum EInsertMode{ Insert_AutoScroll, Insert_ForceScroll, Insert_NoScroll };
        enum EMinimumSizeHintMode{ MinSize_FromDockWidget, MinSize_FromContent, MinSize_FromDockWidgetMinSize, MinSize_FromContentMinSize };
        enum EToggleViewActionMode{ Toggle_Toggle, Toggle_Show };

        IDockableWidget(const QString& qsTitle, QWidget* parent = nullptr);
        virtual ~IDockableWidget();

        virtual bool event(QEvent* e) override;
        virtual QSize minimumSizeHint() const override;
        virtual QList<QAction*> titleBarActions() const;

        void setWidget(QWidget* pWidget, EInsertMode insertMode = Insert_AutoScroll);

        using FactoryFunc = std::function<QWidget* (QWidget*)>;
        void setWidgetFactory(FactoryFunc createWidget, EInsertMode insertMode = Insert_AutoScroll);

        QIcon icon() const;
        void setIcon(const QIcon& icon);

        QToolBar* createDefaultToolBar();
        void setToolBar(QToolBar* pToolBar);

        bool isTabbed() const;
        bool isClosed() const;
        bool isAutoHide() const;
        bool isFloating() const;
        bool isFullScreen() const;
        bool isCurrentTab() const;
        bool isCentralWidget() const;
        bool isInFloatingContainer() const;

        QSize toolBarIconSize(EWidgetState state) const;

        EDockFeatures features() const;
        ESideBarLocation autoHideLocation() const;
        Qt::ToolButtonStyle toolBarStyle(EWidgetState state) const;
        EMinimumSizeHintMode minimumSizeHintMode() const;

        QWidget* widget() const;
        QWidget* takeWidget();
        QAction* toggleViewAction() const;
        QToolBar* toolBar() const;
        IDockPanel* dockPanel() const;
        CAutoHideTab* sideTabWidget() const;
        CDockArea* dockArea() const;
        CDockTabPage* tabWidget() const;
        IDockManager* dockManager() const;
        CFloatingPanel* floatingPanel() const;
        CAutoHidePanel* autoHidePanel() const;

        void setFeatures(EDockFeatures fts);
        void setFeature(EDockFeature flag, bool on);
        void setSideTabWidget(CAutoHideTab* pSideTab) const;
        void setToggleViewActionMode(EToggleViewActionMode eMode);
        void setMinimumSizeHintMode(EMinimumSizeHintMode eMode);
        void setToolBarStyle(Qt::ToolButtonStyle style, EWidgetState state);
        void setToolBarIconSize(const QSize& iconSize, EWidgetState state);
        void setTitleBarActions(QList<QAction*> actions);

#ifndef QT_NO_TOOLTIP
        void setTabToolTip(const QString& qsText);
#endif

    Q_SIGNALS:
        void sigClosed();
        void sigViewToggled(bool bOpen);
        void sigTitleChanged(const QString& qsTitle);
        void sigTopLevelChanged(bool bTopLevel);
        void sigCloseRequested();
        void sigVisibilityChanged(bool bVisible);
        void sigFeaturesChanged(EDockFeatures features);

    private Q_SLOTS:
        void slotSetToolbarFloatingStyle(bool bTopLevel);

    protected:
        static void emitTopLevelEventForWidget(IDockableWidget* pTopLevelDockWidget, bool bFloating);

        void flagAsUnassigned();
        void setDockArea(CDockArea* pDockArea);
        void setDockManager(IDockManager* pDockManager);
        void setToggleViewActionChecked(bool bChecked);
        void saveState(QXmlStreamWriter& stream) const;
        void emitTopLevelChanged(bool bFloating);
        void setClosedState(bool bClosed);
        void toggleViewInternal(bool bOpen);
        bool closeDockWidgetInternal(bool bForceClose = false);

    public Q_SLOTS:
        void slotRaise();
        void slotShowNormal();
        void slotShowFullScreen();
        void slotSetFloating();
        void slotSetAsCurrentTab();
        void slotDeleteDockWidget();
        void slotCloseDockWidget();
        void slotRequestCloseDockWidget();
        void slotToggleView(bool bOpen = true);
        void slotToggleAutoHide(ESideBarLocation location = SB_None);
        void slotSetAutoHide(bool bEnable, ESideBarLocation location = SB_None, r_int32 nIndex = -1);
    }; // class IDockableWidget
} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_IDOCKABLEWIDGET_H__