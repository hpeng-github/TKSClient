#include "IDockWindow.h"
#include "CDockManager.h"

namespace LKB
{
    const int ID_MAIN_WINDOW = 0;
    int IDockWindow::s_nWindowID = 0;
    /************************************************************************/
    /* class IDockWindow                                                    */
    /************************************************************************/
    IDockWindow::IDockWindow()
        : IDockWindow(false, ID_MAIN_WINDOW)
    {
        CDockManager::instance()->addWindow(this);
    }

    IDockWindow::IDockWindow(int nGroupID, bool bIsMain /*= false*/)
        : c_bIsMain(bIsMain)
        , c_nID(s_nWindowID++)
        , m_nPanelGroupID(nGroupID)
        , m_pDockPanel(NULL)
    {
        CDockManager::instance()->delWindow(this);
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

    CDockPanel* IDockWindow::dockPanel() const
    {
        return m_pDockPanel;
    }
}