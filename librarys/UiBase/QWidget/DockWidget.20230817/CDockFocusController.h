/**
  * dock面板焦点控制器
 **/

#ifndef __LKB_LIBRARY_CUSTOMWIDGET_CDOCKFOCUSCONTROLLER_H__
#define __LKB_LIBRARY_CUSTOMWIDGET_CDOCKFOCUSCONTROLLER_H__

namespace LKB
{
    // 前项声明
    class CDockFocusControllerPrivate;
    using CDockFocusControllerPrivatePtr = boost::shared_ptr<CDockFocusControllerPrivate>;

    class CDockTabPage;
    class CDockContainer;
    class IDockPreview;
    class IDockableWidget;

    class DLL_TRANS_DOCKWIDGET CDockFocusController : public QObject
    {
        Q_OBJECT
    private:
        CDockFocusControllerPrivatePtr impl;
        friend class CDockFocusControllerPrivate;

    public:
        CDockFocusController(QObject* parent = NULL);
        virtual ~CDockFocusController();

        /**
         * A container needs to call this function if a widget has been dropped
         * into it
         */
        void notifyWidgetOrAreaRelocation(QWidget* pWidget);

        /**
         * This function is called, if a floating widget has been dropped into
         * an new position.
         * When this function is called, all dock widgets of the FloatingWidget
         * are already inserted into its new position
         */
        void notifyFloatingWidgetDrop(IDockPreview* pPreview);

        /**
         * Returns the dock widget that has focus style in the ui or a nullptr if
         * not dock widget is painted focused.
         */
        IDockableWidget* focusedDockableWidget() const;

        /**
         * Request focus highlighting for the given dock widget assigned to the tab
         * given in Tab parameter
         */
        void setDockWidgetTabFocused(CDockTabPage* pPage);
        void setDockWidgetFocused(IDockableWidget* pWidget);

    public Q_SLOTS:
        void slotApplicationFocusChanged(QWidget* old, QWidget* now);
        void slotFocusWindowChanged(QWindow* pFocusWindow);
        void slotFocusedDockAreaViewToggled(bool Open);

    protected:
        void updateDockWidgetFocus(IDockableWidget* pWidget);
        void updateDockWidgetFocusStyle(IDockableWidget* pWidget, bool bFocused);
        void updateDockContainerFocusStyle(CDockContainer* pContainer, bool bFocused);
    }; 
}
#endif // __LKB_LIBRARY_CUSTOMWIDGET_CDOCKFOCUSCONTROLLER_H__