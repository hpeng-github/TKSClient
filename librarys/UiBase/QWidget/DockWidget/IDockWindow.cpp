#include "IDockWindow.h"
#include "IDockManager.h"

namespace tkb
{
    const int ID_MAIN_WINDOW = 0;
    int IDockWindow::s_nWindowID = 0;
    /************************************************************************/
    /* class IDockWindow                                                    */
    /************************************************************************/
    IDockWindow::IDockWindow(QWidget* parent/* = nullptr*/, int nGroupID/* = -1*/, bool bIsMain/* = false*/)
        : CCustomWindow(50, "万花筒", "", parent, Qt::FramelessWindowHint | Qt::WindowMaximizeButtonHint | Qt::WindowMinimizeButtonHint | Qt::WindowSystemMenuHint | Qt::CustomizeWindowHint)
        , c_bIsMain(bIsMain)
        , c_nID(s_nWindowID++)
        , m_nPanelGroupID(nGroupID)
    {
        setMouseTracking(true);
        //setAttribute(Qt::WA_TranslucentBackground);
    }

    IDockWindow::~IDockWindow()
    {

    }

    int IDockWindow::id() const
    {
        return c_nID;
    }

    int IDockWindow::groupID() const
    {
        return m_nPanelGroupID;
    }

    bool IDockWindow::isMainWindow() const
    {
        return c_bIsMain;
    }
}