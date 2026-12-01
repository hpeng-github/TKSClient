#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CDOCKTABPAGE_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CDOCKTABPAGE_H__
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

#include <QWidget/BaseWidget/CFrame.h>



namespace tkb
{
    TK_CLS_PTR_DECL(CDockTabPagePrivate)

    class IDockableWidget;
    class CDockArea;
    class IDockManager;

    class DLL_TRANS_DOCKWIDGET CDockTabPage : public CFrame
    {
        Q_OBJECT
        Q_PROPERTY(bool activeTab READ isActiveTab WRITE setActiveTab NOTIFY sigActiveTabChanged)
        Q_PROPERTY(QSize iconSize READ iconSize WRITE setIconSize)
        TK_CLS_IMPL_DECL(CDockTabPagePrivate, CFrame)

        friend class IDockableWidget;
        friend class IDockManager;
        friend class CAutoHidePanel;

    public:
        CDockTabPage(IDockableWidget* pDockWidget, QWidget* parent = nullptr);
        virtual ~CDockTabPage();

        virtual bool event(QEvent* e) override;

        bool isActiveTab() const;
        void setActiveTab(bool bActive);

        const QIcon& icon() const;
        void setIcon(const QIcon& icon);

        QSize iconSize() const;
        void setIconSize(const QSize& size);

        QString text() const;
        void setText(const QString& qsTitle);

        CDockArea* dockArea() const;
        void setDockAreaWidget(CDockArea* pDockArea);


        bool isClosable() const;
        bool isTitleElided() const;
        IDockableWidget* dockWidget() const;


        void updateStyle();
        void setElideMode(Qt::TextElideMode mode);

    Q_SIGNALS:
        void sigActiveTabChanged();
        void sigClicked();
        void sigCloseRequested();
        void sigCloseOtherTabsRequested();
        void sigMoved(const QPoint& ptGlobal);
        void sigElidedChanged(bool elided);

    public Q_SLOTS:
        virtual void setVisible(bool bVisible) override;

    private Q_SLOTS:
        void slotDetachDockWidget();
        void slotAutoHideDockWidget();
        void slotAutoHideToActionClicked();

    protected:
        virtual void mousePressEvent(QMouseEvent* e) override;
        virtual void mouseReleaseEvent(QMouseEvent* e) override;
        virtual void mouseMoveEvent(QMouseEvent* e) override;
        virtual void contextMenuEvent(QContextMenuEvent* e) override;
        virtual void mouseDoubleClickEvent(QMouseEvent* e) override;

    private:
        void updateDockWidgetFeatures();
    }; // class CDockTabPage
} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_CDOCKTABPAGE_H__
