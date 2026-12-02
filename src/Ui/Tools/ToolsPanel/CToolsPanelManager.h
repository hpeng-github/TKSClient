/**
 *  主面板 - 工具
 *  @since：  2024-02-04
 */

#ifndef __TKC_UI_UIMAIN_CTOOLSPANELMANAGER_H__
#define __TKC_UI_UIMAIN_CTOOLSPANELMANAGER_H__

#include <Ui/BasePanel/IBasePanelManager.h>

namespace tkc
{
    TK_CLS_ADV_DECL(IDockManager);

    TK_CLS_PTR_DECL(CToolsPanelManagerPrivate);

    // 前项声明
    class DLL_TRANS_TOOLSPANEL CToolsPanelManager : public tkc::IBasePanelManager
    {
        TK_CLS_IMPL_DECL(CToolsPanelManagerPrivate, tkc::IBasePanelManager);

    public:
        CToolsPanelManager(QWidget* parent = nullptr);
        virtual ~CToolsPanelManager();


    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void createUi();
    }; // class CToolsPanelManager
} // namespace tkc
#endif // __TKC_UI_UIMAIN_CTOOLSPANELMANAGER_H__
