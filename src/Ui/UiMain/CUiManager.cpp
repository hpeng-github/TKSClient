#include "CUiManager.h"
#include "CUiMainDef.h"
#include "CPanelGroup.h"
#include "CMainWindow.h"
#include <utils/Func/commonFunc.h>
#include <utils/Template/CAutoSingletonT.hpp>

IMPL_AUTOSINGLETONT(tkc::CUiManager);

namespace tkc
{
    /************************************************************************/
    /* class CUiManager                                                     */
    /************************************************************************/
    CUiManager::CUiManager()
    {

    }

    CUiManager::~CUiManager()
    {

    }

    void CUiManager::init()
    {
        initAllWindow();
        raiseAllWindow();
    }

    CPanelGroup* CUiManager::newPanelGroup(r_int32 nGroupID)
    {
        CPanelGroup* pGroup = new CPanelGroup(nGroupID);
        m_allPanelGroups[nGroupID] = pGroup;
        return pGroup;
    }

    CPanelGroup* CUiManager::getPanelGroup(r_int32 nGroupID)
    {
        QMap<r_int32, CPanelGroup*>::const_iterator cIter = m_allPanelGroups.find(nGroupID);
        if (m_allPanelGroups.end() != cIter)
        {
            return cIter.value();
        }
        return newPanelGroup(nGroupID);
    }

    void CUiManager::raiseAllWindow()
    {
        QMap<r_int32, CPanelGroup*>::const_iterator cIter = m_allPanelGroups.begin();
        for (; m_allPanelGroups.end() != cIter; ++cIter)
        {
            CPanelGroup* pGroup = cIter.value();
            if (nullptr != pGroup)
            {
                pGroup->raiseAllWindow();
            }
        }
    }

    void CUiManager::initAllWindow()
    {
        CPanelGroup* pGroup = newPanelGroup(0);
        pGroup->addWindow(new CMainWindow(nullptr));
        pGroup->initAllWindow();
    }

}