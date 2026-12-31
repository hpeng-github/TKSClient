#ifndef __TKB_UIBASE_AIWIDGET_IAIWIDGETOBSERVER_H__
#define __TKB_UIBASE_AIWIDGET_IAIWIDGETOBSERVER_H__

#include "AiWidgetDef.h"

namespace tkb
{
    class IAiWidgetObserver
    {
    public:
        virtual ~IAiWidgetObserver() {}
        virtual void onAiUserMessage(const QString& qsMessage) = 0;
        virtual void onAiCardAction(r_int32 nActionID, const QString& qsParam) = 0;
        virtual void onAiAbortRequest() = 0;
        virtual void onAiModelChanged(r_int32 nModel) = 0;
        virtual void onAiQuickAction(r_int32 nActionID, const QString& qsParam) = 0;
        virtual void onAiSettingsRequested() = 0;
        virtual void onAiClearChatRequested() = 0;
        virtual void onAiCustomModelDeleted() = 0;
        virtual void onAiEditCustomModel() = 0;
        virtual SAiWelcomeConfig welcomeConfig() const = 0;
    };
}

#endif // __TKB_UIBASE_AIWIDGET_IAIWIDGETOBSERVER_H__
