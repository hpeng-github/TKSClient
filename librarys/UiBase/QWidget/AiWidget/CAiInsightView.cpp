#include "CAiInsightView.h"

namespace tkb
{
    CAiInsightView::CAiInsightView(QWidget* pParent)
        : CQmlWidget(pParent)
    {
        loadQml();
    }

    CAiInsightView::~CAiInsightView()
    {
    }

    QUrl CAiInsightView::qmlSource() const
    {
        return QUrl(QStringLiteral("qrc:/ai_chat/qml/AiInsightView.qml"));
    }

    void CAiInsightView::registerContext(QQmlContext* ctx)
    {
        ctx->setContextProperty(QStringLiteral("insightView"), this);
    }

    void CAiInsightView::setTitle(const QString& qsTitle)
    {
        if (m_qsTitle == qsTitle)
            return;
        m_qsTitle = qsTitle;
        emit titleChanged();
    }

    void CAiInsightView::setContent(const QString& qsContent)
    {
        m_qsContent = qsContent;
        emit contentChanged();
    }

    void CAiInsightView::clear()
    {
        m_qsTitle.clear();
        m_qsContent.clear();
        emit titleChanged();
        emit contentChanged();
    }

    QString CAiInsightView::title() const
    {
        return m_qsTitle;
    }

    QString CAiInsightView::content() const
    {
        return m_qsContent;
    }
}
