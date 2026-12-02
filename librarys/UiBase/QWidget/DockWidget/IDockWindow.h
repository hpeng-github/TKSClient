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
    DLL_TRANS_DOCKWIDGET extern const r_int32 ID_MAIN_WINDOW;

    class DLL_TRANS_DOCKWIDGET IDockWindow : public CCustomWindow
    {
    public:
        IDockWindow(QWidget* parent = nullptr, r_int32 nGroupID = -1, bool bIsMain = false);
        virtual ~IDockWindow();

        r_int32 id() const;
        r_int32 groupID() const;
        bool isMainWindow() const;

    protected:

        const r_int32                          c_nID;
        const bool                         c_bIsMain;
        r_int32                                m_nPanelGroupID;
        static r_int32                         s_nWindowID;
    };
} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_IDOCKWINDOW_H__