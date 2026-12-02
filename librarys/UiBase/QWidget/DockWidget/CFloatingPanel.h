#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CFLOATINGPANEL_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CFLOATINGPANEL_H__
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

#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
#define tFloatingWidgetBase QDockWidget
#else
#define tFloatingWidgetBase QWidget
#endif

namespace tkb
{
    TK_CLS_PTR_DECL(CFloatingPanelPrivate);

    class IDockManager;
    class IDockManagerPrivate;
    class CDockArea;
    class IDockPanel;
    class IDockableWidget;
    class CDockTabBar;
    class CDockTabPage;
    class CDockTabPagePrivate;
    class CDockTitleBar;
    class CDockTitleBarPrivate;
    class CFloatingWidgetTitleBar;
    class CDockingStateReader;

    class DLL_TRANS_DOCKWIDGET IFloatingWidget
    {
    public:
        virtual ~IFloatingWidget() = default;


        virtual void startFloating(const QPoint& ptDragStartMouse, const QSize& size, EDragState dragState, QWidget* pMouseEventHandler) = 0;
        virtual void moveFloating() = 0;
        virtual void finishDragging() = 0;
    };


    class DLL_TRANS_DOCKWIDGET CFloatingPanel : public tFloatingWidgetBase, public IFloatingWidget
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CFloatingPanelPrivate, tFloatingWidgetBase)

        friend class IDockManager;
        friend class IDockManagerPrivate;
        friend class CDockTabBar;
        friend class CDockTabPagePrivate;
        friend class CDockTabPage;
        friend class CDockTitleBar;
        friend class CDockTitleBarPrivate;
        friend class IDockableWidget;
        friend class CDockArea;
        friend class CFloatingWidgetTitleBar;

    private Q_SLOTS:
        void slotDockAreasAddedOrRemoved();
        void slotDockAreaCurrentChanged(r_int32 nIndex);

    protected:
        virtual void changeEvent(QEvent* event) override;
        virtual void closeEvent(QCloseEvent* event) override;
        virtual void hideEvent(QHideEvent* event) override;
        virtual void showEvent(QShowEvent* event) override;
#ifdef Q_OS_MACOS
        virtual bool event(QEvent* e) override;
        virtual void moveEvent(QMoveEvent* event) override;
#elif defined(Q_OS_UNIX)
        virtual void moveEvent(QMoveEvent* event) override;
        virtual void resizeEvent(QResizeEvent* event) override;
        virtual bool event(QEvent* e) override;
#endif

#ifdef Q_OS_WIN
        /**
         * Native event filter for handling WM_MOVING messages on Windows
         */
#if (QT_VERSION < QT_VERSION_CHECK(6, 0, 0))
        virtual bool nativeEvent(const QByteArray& eventType, void* message, long* result) override;
#else
        virtual bool nativeEvent(const QByteArray& eventType, void* message, qintptr* result) override;
#endif
#endif

        virtual void startFloating(const QPoint& ptDragStartMouse, const QSize& size, EDragState dragState, QWidget* pMouseEventHandler) override;
        virtual void finishDragging() override;
        void moveFloating() override;
        
        bool restoreState(CDockingStateReader& stream, bool bTesting);

        void updateWindowTitle();
        void startDragging(const QPoint& ptDragStartMouse, const QSize& size, QWidget* pMouseEventHandler);
        void initFloatingGeometry(const QPoint& ptDragStartMouse, const QSize& size);

    public:
        CFloatingPanel(IDockManager* pDockManager);
        CFloatingPanel(CDockArea* pDockArea);
        CFloatingPanel(IDockableWidget* pDockWidget);
        virtual ~CFloatingPanel();

        IDockPanel* dockPanel() const;

        bool isClosable() const;
        bool hasTopLevelDockWidget() const;

        IDockableWidget* topLevelDockWidget() const;
        QList<IDockableWidget*> dockWidgets() const;

        void hideAndDeleteLater();

#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
        bool isMaximized() const;
        bool hasNativeTitleBar();

        void show();
        void showMaximized();
        void slotShowNormal(bool fixGeometry = false);
        void slotMaximizeRequest();
#endif
    }; // class CFloatingPanel
} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_CFLOATINGPANEL_H__
