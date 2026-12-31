#include "CAiAddModelDialog.h"
#include "CAiAddModelView.h"
#include <UiResource/CThemeManager.h>
#include <QtWidgets/qlayout.h>

namespace tkb
{
    CAiAddModelDialog::CAiAddModelDialog(QWidget* parent)
        : QDialog(parent)
        , m_pAddModelView(nullptr)
    {
        setWindowTitle(QStringLiteral("添加自定义模型"));
        setFixedSize(460, 380);

        QColor clrBg = TK_CLR(CLR_WIDGET_Normal);
        setStyleSheet(QStringLiteral(
            "QDialog { background-color: %1; }")
            .arg(clrBg.name()));

        // Embed QML content view
        m_pAddModelView = new CAiAddModelView(this);

        QVBoxLayout* pLayout = new QVBoxLayout(this);
        pLayout->setContentsMargins(0, 0, 0, 0);
        pLayout->setSpacing(0);
        pLayout->addWidget(m_pAddModelView);

        // Connect QML view signals to dialog accept/reject
        connect(m_pAddModelView, &CAiAddModelView::accepted, this, &QDialog::accept);
        connect(m_pAddModelView, &CAiAddModelView::rejected, this, &QDialog::reject);
    }

    QString CAiAddModelDialog::displayName() const
    { return m_pAddModelView ? m_pAddModelView->displayName() : QString(); }

    QString CAiAddModelDialog::endpoint() const
    { return m_pAddModelView ? m_pAddModelView->endpoint() : QString(); }

    QString CAiAddModelDialog::modelName() const
    { return m_pAddModelView ? m_pAddModelView->modelName() : QString(); }

    QString CAiAddModelDialog::apiKey() const
    { return m_pAddModelView ? m_pAddModelView->apiKey() : QString(); }

    int CAiAddModelDialog::apiFormat() const
    { return m_pAddModelView ? m_pAddModelView->apiFormat() : 0; }

    void CAiAddModelDialog::setDisplayName(const QString& qs)
    { if (m_pAddModelView) m_pAddModelView->setDisplayName(qs); }

    void CAiAddModelDialog::setEndpoint(const QString& qs)
    { if (m_pAddModelView) m_pAddModelView->setEndpoint(qs); }

    void CAiAddModelDialog::setModelName(const QString& qs)
    { if (m_pAddModelView) m_pAddModelView->setModelName(qs); }

    void CAiAddModelDialog::setApiKey(const QString& qs)
    { if (m_pAddModelView) m_pAddModelView->setApiKey(qs); }

    void CAiAddModelDialog::setApiFormat(int nFormat)
    { if (m_pAddModelView) m_pAddModelView->setApiFormat(nFormat); }

    void CAiAddModelDialog::setEditMode(bool bEdit)
    {
        setWindowTitle(bEdit ? QStringLiteral("编辑自定义模型") : QStringLiteral("添加自定义模型"));
        if (m_pAddModelView) m_pAddModelView->setEditMode(bEdit);
    }
}
