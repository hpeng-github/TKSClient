/*
 *  主面板 - AI 智能助手
 *  集成 AiWidget 界面 + AiEngine 引擎
 */

#ifndef __TKC_UI_UIMAIN_CAIPANELMANAGER_H__
#define __TKC_UI_UIMAIN_CAIPANELMANAGER_H__

#include <Ui/BasePanel/IBasePanelManager.h>
#include <QWidget/AiWidget/IAiWidgetObserver.h>

namespace tkc
{
    class CAiEngine;

    TK_CLS_PTR_DECL(CAiPanelManagerPrivate);

    class DLL_TRANS_AIPANEL CAiPanelManager : public tkc::IBasePanelManager, public tkb::IAiWidgetObserver
    {
        TK_CLS_IMPL_DECL(CAiPanelManagerPrivate, tkc::IBasePanelManager);

    public:
        CAiPanelManager(QWidget* parent = nullptr);
        virtual ~CAiPanelManager();

    protected:
        // IAiWidgetObserver
        void onAiUserMessage(const QString& qsMessage) override;
        void onAiCardAction(r_int32 nActionID, const QString& qsParam) override;
        void onAiAbortRequest() override;
        void onAiModelChanged(r_int32 nModel) override;
        void onAiQuickAction(r_int32 nActionID, const QString& qsParam) override;
        void onAiSettingsRequested() override;
        void onAiClearChatRequested() override;

        // IBasePanelManager
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void createUi();
    };
}

#endif // __TKC_UI_UIMAIN_CAIPANELMANAGER_H__
