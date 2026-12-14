/*
 *  主面板 - 策略
 *  @since：  2026-11-11
 */

#ifndef __TKC_UI_UIMAIN_CSTRATEGYPANELMANAGER_H__
#define __TKC_UI_UIMAIN_CSTRATEGYPANELMANAGER_H__

#include <Ui/BasePanel/IBasePanelManager.h>

namespace tkc
{
    TK_CLS_PTR_DECL(CStrategyPanelManagerPrivate);

    class CStrategyEditorPage;
    class CStrategyListPage;
    class CStrategyManager;
    class IStrategyEngine;

    // 前项声明
    class DLL_TRANS_STRATEGYPANEL CStrategyPanelManager : public tkc::IBasePanelManager
    {
        TK_CLS_IMPL_DECL(CStrategyPanelManagerPrivate, tkc::IBasePanelManager);

    public:
        CStrategyPanelManager(QWidget* parent = nullptr);
        virtual ~CStrategyPanelManager();

        // 页面切换
        void showListPage();
        void showEditorPage(r_int32 nStrategyID = -1);

    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void createUi();
    }; // class CStrategyPanelManager
} // namespace tkc
#endif // __TKC_UI_UIMAIN_CSTRATEGYPANELMANAGER_H__
