#include "CPanelGroup.h"
#include "CMainWindow.h"
//#include <QWidget/DockWidget/IDockPanel.h>
//#include <QWidget/DockWidget/CDockArea.h>
//#include <QWidget/DockWidget/IDockableWidget.h>

namespace tkc
{
    /************************************************************************/
    /* class CPanelGroup                                                    */
    /************************************************************************/
    CPanelGroup::CPanelGroup(r_int32 nGroupID, QObject* parent/* = nullptr*/)
        : QObject(parent)
        , m_nGroupID(nGroupID)
    {

    }

    CPanelGroup::~CPanelGroup()
    {

    }

    r_int32 CPanelGroup::groupID() const
    {
        return m_nGroupID;
    }

    void CPanelGroup::initAllWindow()
    {
        mainWindow()->showInScreen(0);
    }

    void CPanelGroup::raiseAllWindow()
    {
        QSet<tkb::CWindow*> l;
        for (QMap<r_int32, tkb::IDockWindow*>::iterator iter = m_windows.begin(); iter != m_windows.end(); ++iter)
        {
            tkb::CWindow* pWindow = dynamic_cast<tkb::CWindow*>(iter.value());
            CMainWindow* pMainWindow = dynamic_cast<CMainWindow*>(iter.value());
            if (nullptr != pMainWindow)
            {
                pMainWindow->showNormal();

                pMainWindow->raise();
                pMainWindow->show();
            }
            else if (nullptr != pWindow)
            {
                l.insert(pWindow);
            }
        }

        for (tkb::CWindow* pWindow : l)
        {
            if (nullptr != pWindow)
            {
                pWindow->showNormal();
                pWindow->raise();
                pWindow->show();
            }
        }
    }

    void CPanelGroup::addWindow(tkb::IDockWindow* pWindow)
    {
        if (nullptr != pWindow)
        {
            m_windows.insert(pWindow->id(), pWindow);
        }
    }

    void CPanelGroup::delWindow(tkb::IDockWindow* pWindow)
    {
        if (nullptr != pWindow)
        {
            m_windows.remove(pWindow->id());
        }
    }

    CMainWindow* CPanelGroup::mainWindow()
    {
        QMap<r_int32, tkb::IDockWindow*>::const_iterator cIter = m_windows.find(tkb::ID_MAIN_WINDOW);
        if (m_windows.end() != cIter)
        {
            CMainWindow* pWindow = dynamic_cast<CMainWindow*>(cIter.value());
            if (nullptr != pWindow)
            {
                return pWindow;
            }
        }

        cIter = m_windows.begin();
        for (; m_windows.end() != cIter; ++cIter)
        {
            CMainWindow* pWindow = dynamic_cast<CMainWindow*>(cIter.value());
            if (nullptr != pWindow)
            {
                return pWindow;
            }
        }
        return nullptr;
    }

}