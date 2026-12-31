#ifndef __TKB_UIBASE_AIWIDGET_CAIADDMODELVIEW_H__
#define __TKB_UIBASE_AIWIDGET_CAIADDMODELVIEW_H__

#include <Qml/BaseQml/CQmlWidget.h>

namespace tkb
{
    /// QML 实现的添加自定义模型视图。
    /// 嵌入 CAiAddModelDialog (QDialog 外壳) 使用。
    class DLL_TRANS_AIWIDGET CAiAddModelView : public CQmlWidget
    {
        Q_OBJECT

        Q_PROPERTY(QString displayName READ displayName NOTIFY displayNameChanged)
        Q_PROPERTY(QString endpoint   READ endpoint   NOTIFY endpointChanged)
        Q_PROPERTY(QString modelName  READ modelName  NOTIFY modelNameChanged)
        Q_PROPERTY(QString apiKey     READ apiKey     NOTIFY apiKeyChanged)
        Q_PROPERTY(int     apiFormat  READ apiFormat  NOTIFY apiFormatChanged)
        Q_PROPERTY(bool    editMode   READ editMode   NOTIFY editModeChanged)

    public:
        CAiAddModelView(QWidget* pParent = nullptr);
        ~CAiAddModelView();

        // Setters (C++ → QML)
        void setDisplayName(const QString& qs);
        void setEndpoint(const QString& qs);
        void setModelName(const QString& qs);
        void setApiKey(const QString& qs);
        void setApiFormat(int nFormat);
        void setEditMode(bool bEdit);

        // Getters
        QString displayName() const;
        QString endpoint() const;
        QString modelName() const;
        QString apiKey() const;
        int     apiFormat() const;
        bool    editMode() const;

        // QML → C++ (called from QML buttons)
        Q_INVOKABLE void onAccepted();
        Q_INVOKABLE void onRejected();

    signals:
        void displayNameChanged();
        void endpointChanged();
        void modelNameChanged();
        void apiKeyChanged();
        void apiFormatChanged();
        void editModeChanged();

        void accepted();
        void rejected();

    protected:
        QUrl qmlSource() const override;
        void registerContext(QQmlContext* ctx) override;

    private:
        QString m_qsDisplayName;
        QString m_qsEndpoint;
        QString m_qsModelName;
        QString m_qsApiKey;
        int     m_nApiFormat;
        bool    m_bEditMode;
    };
}

#endif // __TKB_UIBASE_AIWIDGET_CAIADDMODELVIEW_H__
