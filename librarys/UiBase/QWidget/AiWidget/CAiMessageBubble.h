#ifndef __TKB_UIBASE_AIWIDGET_CAMESSAGEBUBBLE_H__
#define __TKB_UIBASE_AIWIDGET_CAMESSAGEBUBBLE_H__

#include <QWidget/BaseWidget/CWidget.h>
#include "AiWidgetDef.h"

namespace tkb
{
    TK_CLS_PTR_DECL(CAiMessageBubblePrivate);

    class DLL_TRANS_AIWIDGET CAiMessageBubble : public CWidget
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CAiMessageBubblePrivate, CWidget)
    public:
        CAiMessageBubble(r_int32 nRole, const QString& qsText, QWidget* pParent = nullptr);
        ~CAiMessageBubble();

        void setText(const QString& qsText);
        QString text() const;

        void setThinking(const QString& qsThinking);
        QString thinking() const;

    protected:
        void paintEvent(QPaintEvent* pEvent) override;
        void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd) override;

    private:
        void applyThemeStyle();
    };
}
#endif // __TKB_UIBASE_AIWIDGET_CAMESSAGEBUBBLE_H__
