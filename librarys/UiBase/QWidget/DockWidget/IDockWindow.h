/**
 *  dock控件的主窗体的基类
 *
 *  @since  2022-09-24
 */

#ifndef __TKB_LIBRARY_CUSTOMWIDGET_IDOCKWINDOW_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_IDOCKWINDOW_H__

#include "CDockDef.h"
#include <QWidget/CustomWidget/CCustomWindow.h>

namespace tkb
{
    DLL_TRANS_DOCKWIDGET extern const int ID_MAIN_WINDOW;

    class DLL_TRANS_DOCKWIDGET IDockWindow : public CCustomWindow
    {
    public:
        IDockWindow(QWidget* parent = nullptr, int nGroupID = -1, bool bIsMain = false);
        virtual ~IDockWindow();

        int id() const;
        int groupID() const;
        bool isMainWindow() const;

    protected:

        const int                          c_nID;
        const bool                         c_bIsMain;
        int                                m_nPanelGroupID;
        static int                         s_nWindowID;
    };
} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_IDOCKWINDOW_H__