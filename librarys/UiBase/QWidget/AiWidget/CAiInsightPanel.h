#ifndef __TKB_UIBASE_AIWIDGET_CAIINSIGHTPANEL_H__
#define __TKB_UIBASE_AIWIDGET_CAIINSIGHTPANEL_H__

#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CAiInsightPanelPrivate);

    class DLL_TRANS_AIWIDGET CAiInsightPanel : public CWidget
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CAiInsightPanelPrivate, CWidget)
    public:
        CAiInsightPanel(QWidget* pParent = nullptr);
        ~CAiInsightPanel();

        void setTitle(const QString& qsTitle);
        void setContent(const QString& qsContent);
        void clear();

    protected:
        void paintEvent(QPaintEvent* pEvent) override;
        void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd) override;
    };
}

#endif // __TKB_UIBASE_AIWIDGET_CAIINSIGHTPANEL_H__
