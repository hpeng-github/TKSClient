#ifndef __TKB_UIBASE_AIWIDGET_CAIASSISTANTBUBBLE_H__
#define __TKB_UIBASE_AIWIDGET_CAIASSISTANTBUBBLE_H__

#include <QWidget/BaseWidget/CWidget.h>
#include "AiWidgetDef.h"

namespace tkb
{
    TK_CLS_PTR_DECL(CAiAssistantBubblePrivate);

    class DLL_TRANS_AIWIDGET CAiAssistantBubble : public CWidget
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CAiAssistantBubblePrivate, CWidget)
    public:
        CAiAssistantBubble(const QString& qsText, QWidget* pParent = nullptr);
        ~CAiAssistantBubble();

        void setText(const QString& qsText);
        QString text() const;

        void setThinking(const QString& qsThinking);
        QString thinking() const;

    signals:
        void retryRequested(const QString& qsText);
        void stockCodeClicked(const QString& qsCode);

    protected:
        void paintEvent(QPaintEvent* pEvent) override;
        void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd) override;
        QSize sizeHint() const override;

    private:
        void applyThemeStyle();
    };
}
#endif // __TKB_UIBASE_AIWIDGET_CAIASSISTANTBUBBLE_H__
