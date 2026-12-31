#ifndef __TKB_UIBASE_AIWIDGET_CAIADDMODELDIALOG_H__
#define __TKB_UIBASE_AIWIDGET_CAIADDMODELDIALOG_H__

#include <QtWidgets/qdialog.h>

namespace tkb
{
    class CAiAddModelView;

    class DLL_TRANS_AIWIDGET CAiAddModelDialog : public QDialog
    {
        Q_OBJECT

    public:
        CAiAddModelDialog(QWidget* parent = nullptr);

        QString displayName() const;
        QString endpoint() const;
        QString modelName() const;
        QString apiKey() const;
        int     apiFormat() const;  // 0=OpenAI, 1=Anthropic, 2=Ollama

        void setDisplayName(const QString& qs);
        void setEndpoint(const QString& qs);
        void setModelName(const QString& qs);
        void setApiKey(const QString& qs);
        void setApiFormat(int nFormat);
        void setEditMode(bool bEdit);

    private:
        CAiAddModelView*    m_pAddModelView;
    };
}

#endif // __TKB_UIBASE_AIWIDGET_CAIADDMODELDIALOG_H__
