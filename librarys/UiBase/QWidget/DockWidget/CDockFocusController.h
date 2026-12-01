#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CDOCKFOCUSCONTROLLER_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CDOCKFOCUSCONTROLLER_H__


#include "IDockManager.h"

namespace tkb
{
    // 前置声明
    TK_CLS_PTR_DECL(CDockFocusControllerPrivate)
    TK_CLS_ADV_DECL(IDockManager)
    TK_CLS_ADV_DECL(CFloatingPanel)

    class DLL_TRANS_DOCKWIDGET CDockFocusController : public QObject
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CDockFocusControllerPrivate, QObject)
    public:
        CDockFocusController(IDockManager* pDockManager);
        virtual ~CDockFocusController();

        /**
         * A container needs to call this function if a widget has been dropped
         * into it
         */
        void notifyWidgetOrAreaRelocation(QWidget* pRelocatedWidget);

        /**
         * This function is called, if a floating widget has been dropped into
         * an new position.
         * When this function is called, all dock widgets of the pFloatingWidget
         * are already inserted into its new position
         */
        void notifyFloatingWidgetDrop(CFloatingPanel* pFloatingWidget);

        /**
         * Returns the dock widget that has focus style in the ui or a nullptr if
         * not dock widget is painted focused.
         */
        IDockableWidget* focusedDockWidget() const;

        /**
         * Request focus highlighting for the given dock widget assigned to the tab
         * given in Tab parameter
         */
        void setDockWidgetTabFocused(CDockTabPage* pTab);

        /*
         * Request clear focus for a dock widget
         */
        void clearDockWidgetFocus(IDockableWidget* pDockWidget);

        /**
         * Notifies the dock focus controller, that a the mouse is pressed or
         * released
         */
        void setDockWidgetTabPressed(bool bValue);

    public Q_SLOTS:
        /**
         * Request a focus change to the given dock widget
         */
        void slotDockWidgetFocused(IDockableWidget* pFocusedNow);

    private Q_SLOTS:
        void slotStateRestored();
        void slotFocusWindowChanged(QWindow* pFocusWindow);
        void slotFocusedDockAreaViewToggled(bool bOpen);
        void slotDockWidgetVisibilityChanged(bool bVisible);
        void slotApplicationFocusChanged(QWidget* pOldWidget, QWidget* pNowWidget);
    }; // class CDockFocusController
}// namespace tkb

#endif // __TKB_LIBRARY_CUSTOMWIDGET_CDOCKFOCUSCONTROLLER_H__

