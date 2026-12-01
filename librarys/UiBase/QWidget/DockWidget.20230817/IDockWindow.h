/**
 *  dock控件的主窗体的基类
 *
 *  @since  2022-09-24
 */

#ifndef __LKB_LIBRARY_CUSTOMWIDGET_IDOCKWINDOW_H__
#define __LKB_LIBRARY_CUSTOMWIDGET_IDOCKWINDOW_H__

#include "CDockDef.h"

namespace LKB
{
    DLL_TRANS_DOCKWIDGET extern const int ID_MAIN_WINDOW;

    // 前项声明
    class CDockPanel;

    class DLL_TRANS_DOCKWIDGET IDockWindow
    {
    public:
        IDockWindow();
        IDockWindow(int nGroupID, bool bIsMain = false);
        virtual ~IDockWindow();

        int id() const;
        int groupID() const;
        bool isMainWindow() const;
        CDockPanel* dockPanel() const;

    protected:

        const int                          c_nID;
        const bool                         c_bIsMain;
        int                                m_nPanelGroupID;
        static int                         s_nWindowID;

        CDockPanel*                        m_pDockPanel;
    };
}
#endif