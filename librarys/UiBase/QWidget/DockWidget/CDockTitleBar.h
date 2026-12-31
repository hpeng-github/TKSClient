#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CDOCKTITLEBAR_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CDOCKTITLEBAR_H__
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
#include <QWidget/BaseWidget/CWidget.h>
#include <QtWidgets/qtoolbutton.h>

QT_FORWARD_DECLARE_CLASS(QAbstractButton)

namespace tkb
{
    TK_CLS_PTR_DECL(CDockTitleBarPrivate)

    class CDockTabBar;
    class CDockArea;
    class CElidingLabel;

    class DLL_TRANS_DOCKWIDGET CTitleBarButton : public QToolButton
    {
        Q_OBJECT
    public:
        using Super = QToolButton;
        CTitleBarButton(bool bShowInTitleBar = true, QWidget* parent = nullptr);

        virtual void setVisible(bool bVisible) override;

        void setShowInTitleBar(bool bShow);

    protected:
        virtual bool event(QEvent* e) override;

    private:
        bool                                     m_bShowInTitleBar;
        bool                                     m_bHideWhenDisabled;
    };

    class DLL_TRANS_DOCKWIDGET CSpacerWidget : public CWidget
    {
        Q_OBJECT
    private:
        using Super = CWidget;

    public:
        CSpacerWidget(QWidget* parent = nullptr);

        virtual QSize sizeHint() const override { return QSize(0, 0); }
        virtual QSize minimumSizeHint() const override { return QSize(0, 0); }
    };


    class DLL_TRANS_DOCKWIDGET CDockTitleBar : public CFrame
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CDockTitleBarPrivate, CFrame)

    public:
        CDockTitleBar(CDockArea* parent);
        virtual ~CDockTitleBar();

        virtual void setVisible(bool bVisible) override;

        r_int32 indexOf(QWidget* widget) const;

        QString titleBarButtonToolTip(ETitleBarButtonID btn) const;

        CDockTabBar* tabBar() const;
        CElidingLabel* autoHideTitleLabel() const;
        CTitleBarButton* button(ETitleBarButtonID which) const;

        void setAreaFloating();
        void updateDockWidgetActionsButtons();
        void insertWidget(r_int32 nIndex, QWidget* pWidget);

    Q_SIGNALS:
        void sigTabBarClicked(r_int32 nIndex);

    private Q_SLOTS:
        void slotTabsMenuAboutToShow();
        void slotCloseButtonClicked();
        void slotUndockButtonClicked();
        void slotTabsMenuActionTriggered(QAction* pAction);
        void slotCurrentTabChanged(r_int32 nIndex);
        void slotAutoHideButtonClicked();
        void slotAutoHideDockAreaActionClicked();
        void slotAutoHideToActionClicked();

    protected:
        virtual void mousePressEvent(QMouseEvent* e) override;
        virtual void mouseReleaseEvent(QMouseEvent* e) override;
        virtual void mouseMoveEvent(QMouseEvent* e) override;
        virtual void mouseDoubleClickEvent(QMouseEvent* e) override;
        virtual void contextMenuEvent(QContextMenuEvent* e) override;

    public Q_SLOTS:
        void markTabsMenuOutdated();
    }; // class CDockTitleBar

} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_CDOCKTITLEBAR_H__
