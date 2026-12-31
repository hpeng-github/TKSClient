#ifndef __TKB_UIBASE_AIWIDGET_CAIINSIGHTVIEW_H__
#define __TKB_UIBASE_AIWIDGET_CAIINSIGHTVIEW_H__

#include <Qml/BaseQml/CQmlWidget.h>

namespace tkb
{
    /// QML 实现的 AI 洞察面板视图。
    /// 替代 CAiInsightPanel（C++ QWidget 实现）。
    class DLL_TRANS_AIWIDGET CAiInsightView : public CQmlWidget
    {
        Q_OBJECT

        Q_PROPERTY(QString title   READ title   NOTIFY titleChanged)
        Q_PROPERTY(QString content READ content NOTIFY contentChanged)

    public:
        CAiInsightView(QWidget* pParent = nullptr);
        ~CAiInsightView();

        void setTitle(const QString& qsTitle);
        void setContent(const QString& qsContent);
        void clear();

        QString title() const;
        QString content() const;

    signals:
        void titleChanged();
        void contentChanged();

    protected:
        QUrl qmlSource() const override;
        void registerContext(QQmlContext* ctx) override;

    private:
        QString m_qsTitle;
        QString m_qsContent;
    };
}

#endif // __TKB_UIBASE_AIWIDGET_CAIINSIGHTVIEW_H__
