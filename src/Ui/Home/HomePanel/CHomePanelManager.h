/*
 *  主面板 - 首页
 *  @since：  2026-11-11
 */

#ifndef __TKC_UI_UIMAIN_CHOMEPANELMANAGER_H__
#define __TKC_UI_UIMAIN_CHOMEPANELMANAGER_H__

#include <Ui/BasePanel/IBasePanelManager.h>

namespace tkc
{
    TK_CLS_PTR_DECL(CHomePanelManagerPrivate);

    // 前项声明
    class DLL_TRANS_HOMEPANEL CHomePanelManager : public tkc::IBasePanelManager
    {
        TK_CLS_IMPL_DECL(CHomePanelManagerPrivate, tkc::IBasePanelManager);

    public:
        CHomePanelManager(QWidget* parent = nullptr);
        virtual ~CHomePanelManager();


    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void createUi();
    }; // class CHomePanelManager
} // namespace tkc
#endif // __TKC_UI_UIMAIN_CHOMEPANELMANAGER_H__
