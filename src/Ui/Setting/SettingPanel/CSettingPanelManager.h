/**
 *  主面板 - 工具
 *  @since：  2024-12-13
 */

#ifndef __TKC_UI_UIMAIN_CSETTINGPANELMANAGER_H__
#define __TKC_UI_UIMAIN_CSETTINGPANELMANAGER_H__

#include <Ui/BasePanel/IBasePanelManager.h>

namespace tkc
{
    TK_CLS_ADV_DECL(IDockManager);

    TK_CLS_PTR_DECL(CSettingPanelManagerPrivate);

    // 前项声明
    class DLL_TRANS_SETTINGPANEL CSettingPanelManager : public tkc::IBasePanelManager
    {
        TK_CLS_IMPL_DECL(CSettingPanelManagerPrivate, tkc::IBasePanelManager);

    public:
        CSettingPanelManager(QWidget* parent = nullptr);
        virtual ~CSettingPanelManager();


    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void createUi();
    }; // class CSettingPanelManager
} // namespace tkc
#endif // __TKC_UI_UIMAIN_CSETTINGPANELMANAGER_H__
