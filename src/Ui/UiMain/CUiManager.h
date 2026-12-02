/**
 *  @file    CUiManager.h
 *  @brief   界面管理中心类定义
 *  @author  hxp
 *  @since   2022-09-10
 */

#ifndef __TKC_UI_UIMAIN_CUIMANAGER_H__
#define __TKC_UI_UIMAIN_CUIMANAGER_H__

#include <utils/Template/CAutoSingletonT.h>

namespace tkc
{
    // 前项声明
    class CPanelGroup;

    class DLL_TRANS_UIMAIN CUiManager : public tku::CAutoSingletonT<CUiManager>
    {
    public:
        CUiManager();
        virtual ~CUiManager();

        void init();
        void raiseAllWindow();

        CPanelGroup* newPanelGroup(r_int32 nGroupID);
        CPanelGroup* getPanelGroup(r_int32 nGroupID);

    protected:
        void initAllWindow();

    private:

        QMap<r_int32, CPanelGroup*>                            m_allPanelGroups;
    };
}

#endif
