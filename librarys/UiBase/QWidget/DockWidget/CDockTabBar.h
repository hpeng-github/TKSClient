#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CDOCKTABBAR_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CDOCKTABBAR_H__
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

namespace tkb
{
    TK_CLS_PTR_DECL(CDockTabBarPrivate);

    class CDockArea;
    class CDockTabPage;
    class CDockTitleBar;
    class CFloatingPanel;
    class IFloatingWidget;

    class DLL_TRANS_DOCKWIDGET CDockTabBar : public QScrollArea
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CDockTabBarPrivate, QScrollArea)
        friend class CDockTitleBar;

    public:
        CDockTabBar(QWidget* parent);
        virtual ~CDockTabBar();

        virtual bool eventFilter(QObject* watched, QEvent* event) override;
        virtual QSize sizeHint() const override;
        virtual QSize minimumSizeHint() const override;

        int count() const;
        int currentIndex() const;
        int tabAt(const QPoint& pt) const;
        int tabInsertIndexAt(const QPoint& pt) const;

        bool isTabOpen(int nIndex) const;

        CDockTabPage* currentTab() const;
        CDockTabPage* tab(int nIndex) const;

        void addTab(CDockTabPage* pTab);
        void removeTab(CDockTabPage* pTab);
        void insertTab(int nIndex, CDockTabPage* pTab);

    Q_SIGNALS:
        void sigCurrentChanging(int nIndex);
        void sigCurrentChanged(int nIndex);
        void sigTabBarClicked(int nIndex);
        void sigTabCloseRequested(int nIndex);
        void sigTabClosed(int nIndex);
        void sigTabOpened(int nIndex);
        void sigTabMoved(int nFrom, int nTo);
        void sigRemovingTab(int nIndex);
        void sigTabInserted(int nIndex);
        void sigElidedChanged(bool bElided);

    public Q_SLOTS:
        void slotCloseTab(int nIndex);
        void slotSetCurrentIndex(int nIndex);

    private Q_SLOTS:
        void slotTabClicked();
        void slotTabCloseRequested();
        void slotCloseOtherTabsRequested();
        void slotTabWidgetMoved(const QPoint& ptGlobal);

    protected:
        virtual void wheelEvent(QWheelEvent* e) override;
    }; // class CDockTabBar
} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_CDOCKTABBAR_H__