#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CAUTOHIDESIDEBAR_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CAUTOHIDESIDEBAR_H__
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
#include <QtWidgets/qscrollarea.h>

QT_FORWARD_DECLARE_CLASS(QXmlStreamWriter)

namespace tkb
{
    TK_CLS_PTR_DECL(CAutoHideSideBarPrivate);

    class IDockPanelPrivate;
    class IDockPanel;
    class CAutoHideTab;
    class CAutoHidePanel;
    class CDockingStateReader;

    /**
     * Side tab bar widget that is shown at the edges of a dock container.
     * The tab bar is only bVisible, if it contains bVisible content, that means if
     * it contains bVisible tabs. If it is empty or all tabs are hidden, then the
     * side bar is also hidden. As soon as one single tab becomes bVisible, this
     * tab bar will be shown.
     * The CAutoHideSideBar uses a QScrollArea here, to enable proper resizing.
     * If the side bar contains many tabs, then the tabs are simply clipped - this
     * is the same like in visual studio
     */
    class DLL_TRANS_DOCKWIDGET CAutoHideSideBar : public QScrollArea
    {
        Q_OBJECT
        Q_PROPERTY(r_int32 sideBarLocation READ sideBarLocation)
        Q_PROPERTY(Qt::Orientation orientation READ orientation)
        Q_PROPERTY(r_int32 spacing READ spacing WRITE setSpacing)

        TK_CLS_IMPL_DECL(CAutoHideSideBarPrivate, QScrollArea);

        friend class CAutoHideTab;
        friend class IDockPanelPrivate;
        friend class IDockPanel;

    public:
        CAutoHideSideBar(IDockPanel* parent, ESideBarLocation area);
        virtual ~CAutoHideSideBar();

        virtual QSize sizeHint() const override;
        virtual QSize minimumSizeHint() const override;

        r_int32 count() const;
        r_int32 visibleTabCount() const;
        r_int32 spacing() const;
        r_int32 tabAt(const QPoint& pt) const;
        r_int32 indexOfTab(const CAutoHideTab& tab) const;
        r_int32 tabInsertIndexAt(const QPoint& pt) const;

        bool hasVisibleTabs() const;

        CAutoHideTab* tab(r_int32 index) const;
        ESideBarLocation sideBarLocation() const;
        Qt::Orientation orientation() const;
        IDockPanel* dockPanel() const;
        CAutoHidePanel* insertDockWidget(r_int32 nIndex, IDockableWidget* pDockWidget);

        void setSpacing(r_int32 nSpacing);
        void removeTab(CAutoHideTab* pSideTab);
        void removeAutoHideWidget(CAutoHidePanel* pAutoHidePanel);
        void addAutoHideWidget(CAutoHidePanel* pAutoHidePanel, r_int32 nIndex = Tab_DefaultInsert);

    protected:
        virtual bool eventFilter(QObject* watched, QEvent* e) override;

        void saveState(QXmlStreamWriter& stream) const;
        void insertTab(r_int32 nIndex, CAutoHideTab* pSideTab);
    };
} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_CAUTOHIDESIDEBAR_H__
