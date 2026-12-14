#ifndef __TKB_UIBASE_AIWIDGET_CAISUGGESTIONCARD_H__
#define __TKB_UIBASE_AIWIDGET_CAISUGGESTIONCARD_H__

#include <QWidget/BaseWidget/CWidget.h>
#include "AiWidgetDef.h"

namespace tkb
{
    TK_CLS_PTR_DECL(CAiSuggestionCardPrivate);

    class DLL_TRANS_AIWIDGET CAiSuggestionCard : public CWidget
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CAiSuggestionCardPrivate, CWidget)
    public:
        CAiSuggestionCard(const QString& qsTitle,
                          const QString& qsDesc,
                          r_int32 nActionID,
                          const QString& qsParam,
                          QWidget* pParent = nullptr);
        ~CAiSuggestionCard();

    signals:
        void actionTriggered(r_int32 nActionID, const QString& qsParam);

    protected:
        void paintEvent(QPaintEvent* pEvent) override;
        void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd) override;
        void applyThemeStyle();
    };
}

#endif // __TKB_UIBASE_AIWIDGET_CAISUGGESTIONCARD_H__
