#ifndef __TKC_UI_PROFILE_CPROFILEPANELMANAGER_H__
#define __TKC_UI_PROFILE_CPROFILEPANELMANAGER_H__
#include <Ui/BasePanel/IBasePanelManager.h>
namespace tkc
{
    TK_CLS_PTR_DECL(CProfilePanelManagerPrivate);
    class DLL_TRANS_PROFILEPANEL CProfilePanelManager : public tkc::IBasePanelManager
    {
        TK_CLS_IMPL_DECL(CProfilePanelManagerPrivate, tkc::IBasePanelManager);
    public:
        CProfilePanelManager(QWidget* parent = nullptr);
        virtual ~CProfilePanelManager();
    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        void createUi();
    };
}
#endif
