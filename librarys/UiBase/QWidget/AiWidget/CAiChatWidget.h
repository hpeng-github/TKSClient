#ifndef __TKB_UIBASE_AIWIDGET_CAICHATWIDGET_H__
#define __TKB_UIBASE_AIWIDGET_CAICHATWIDGET_H__

#include "IAiWidgetObserver.h"
#include "AiWidgetDef.h"
#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CAiChatWidgetPrivate);

    class DLL_TRANS_AIWIDGET CAiChatWidget : public CWidget
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CAiChatWidgetPrivate, CWidget)
    public:
        CAiChatWidget(QWidget* pParent = nullptr);
        ~CAiChatWidget();

        void setObserver(IAiWidgetObserver* pObserver);
        void appendAiStreamChunk(const QString& qsChunk);
        void finishAiStream();
        void appendSuggestionCard(const QString& qsTitle,
                                  const QString& qsDesc,
                                  r_int32 nActionID,
                                  const QString& qsParam);
        void appendUserMessage(const QString& qsText);
        void appendAssistantMessage(const QString& qsText);
        void appendStockSelectCard(const QList<SAiStockItem>& vStocks);
        void clearMessages();

        r_int32 currentModel() const;
        void setCurrentModel(r_int32 nModel);
        void setCustomModelDisplayName(const QString& qsName);

    signals:
        void closeRequested();

    protected:
        void paintEvent(QPaintEvent* pEvent) override;
        void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd) override;

    private:
        void showWelcome();
        void hideWelcome();
        void showThinking();
        void hideThinking();
        void scrollToBottom(bool bForce = false);
        void retryLastMessage();
        Q_SLOT void onSendClicked();
        Q_SLOT void onAbortClicked();
        Q_SLOT void onModelChanged(r_int32 nModel);
        Q_SLOT void onSettingsClicked();
        Q_SLOT void onClearChatClicked();
        Q_SLOT void onCloseClicked();
        Q_SLOT void onCustomModelDeleted();
        Q_SLOT void onEditCustomModel();
        Q_SLOT void onQuickAction(r_int32 nActionID, const QString& qsParam);
        Q_SLOT void onWelcomeAction(r_int32 nActionID);
    };
}

#endif // __TKB_UIBASE_AIWIDGET_CAICHATWIDGET_H__
