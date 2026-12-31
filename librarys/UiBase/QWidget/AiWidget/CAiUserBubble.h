#ifndef __TKB_UIBASE_AIWIDGET_CAIUSERBUBBLE_H__
#define __TKB_UIBASE_AIWIDGET_CAIUSERBUBBLE_H__

#include <QWidget/BaseWidget/CWidget.h>
#include "AiWidgetDef.h"

namespace tkb
{
    TK_CLS_PTR_DECL(CAiUserBubblePrivate);

    class DLL_TRANS_AIWIDGET CAiUserBubble : public CWidget
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CAiUserBubblePrivate, CWidget)
    public:
        CAiUserBubble(const QString& qsText, QWidget* pParent = nullptr);
        ~CAiUserBubble();

        void setText(const QString& qsText);
        QString text() const;

    protected:
        void paintEvent(QPaintEvent* pEvent) override;
        void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd) override;
        QSize sizeHint() const override;

    private:
        void applyThemeStyle();
    };
}
#endif // __TKB_UIBASE_AIWIDGET_CAIUSERBUBBLE_H__
