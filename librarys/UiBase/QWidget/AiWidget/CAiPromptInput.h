#ifndef __TKB_UIBASE_AIWIDGET_CAIPROMPTINPUT_H__
#define __TKB_UIBASE_AIWIDGET_CAIPROMPTINPUT_H__

#include <QWidget/BaseWidget/CWidget.h>
#include "AiWidgetDef.h"

namespace tkb
{
    TK_CLS_PTR_DECL(CAiPromptInputPrivate);

    class DLL_TRANS_AIWIDGET CAiPromptInput : public CWidget
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CAiPromptInputPrivate, CWidget)
    public:
        CAiPromptInput(QWidget* pParent = nullptr);
        ~CAiPromptInput();

        QString text() const;
        void clear();
        void setStreaming(bool bStreaming);

    signals:
        void sendRequested(const QString& qsText);
        void abortRequested();
        void quickActionTriggered(r_int32 nActionID, const QString& qsParam);

    protected:
        bool eventFilter(QObject* pObj, QEvent* pEvent) override;
        void paintEvent(QPaintEvent* pEvent) override;
        void resizeEvent(QResizeEvent* pEvent) override;
        void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd) override;

    private:
        QString buildStyleSheet();
        void adjustInputHeight();
    };
}

#endif // __TKB_UIBASE_AIWIDGET_CAIPROMPTINPUT_H__
