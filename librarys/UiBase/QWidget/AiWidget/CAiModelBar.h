#ifndef __TKB_UIBASE_AIWIDGET_AIMODELBAR_H__
#define __TKB_UIBASE_AIWIDGET_AIMODELBAR_H__

#include <QWidget/BaseWidget/CWidget.h>
#include "AiWidgetDef.h"

namespace tkb
{
    TK_CLS_PTR_DECL(CAiModelBarPrivate);

    class DLL_TRANS_AIWIDGET CAiModelBar : public CWidget
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CAiModelBarPrivate, CWidget)
    public:
        CAiModelBar(QWidget* pParent = nullptr);
        ~CAiModelBar();

        r_int32 currentModel() const;
        void setCurrentModel(r_int32 nModel);
        void setCustomModelDisplayName(const QString& qsName);
        bool isAutoMode() const;

    signals:
        void modelChanged(r_int32 nModel);
        void autoModeChanged(bool bAuto);
        void settingsClicked();
        void clearChatClicked();
        void closeRequested();
        void customModelDeleted();
        void editCustomModel();

    protected:
        void paintEvent(QPaintEvent* pEvent) override;
        void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd) override;

    private:
        QString buildStyleSheet();
        void showModelPopup();
    };
}

#endif // __TKB_UIBASE_AIWIDGET_AIMODELBAR_H__
