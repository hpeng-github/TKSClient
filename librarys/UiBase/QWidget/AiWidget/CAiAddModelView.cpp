#include "CAiAddModelView.h"

namespace tkb
{
    CAiAddModelView::CAiAddModelView(QWidget* pParent)
        : CQmlWidget(pParent)
        , m_nApiFormat(0)
        , m_bEditMode(false)
    {
        loadQml();
    }

    CAiAddModelView::~CAiAddModelView()
    {
    }

    QUrl CAiAddModelView::qmlSource() const
    {
        return QUrl(QStringLiteral("qrc:/ai_chat/qml/AiAddModelView.qml"));
    }

    void CAiAddModelView::registerContext(QQmlContext* ctx)
    {
        ctx->setContextProperty(QStringLiteral("addModelView"), this);
    }

    void CAiAddModelView::setDisplayName(const QString& qs)
    {
        if (m_qsDisplayName == qs)
            return;
        m_qsDisplayName = qs;
        emit displayNameChanged();
    }

    void CAiAddModelView::setEndpoint(const QString& qs)
    {
        if (m_qsEndpoint == qs)
            return;
        m_qsEndpoint = qs;
        emit endpointChanged();
    }

    void CAiAddModelView::setModelName(const QString& qs)
    {
        if (m_qsModelName == qs)
            return;
        m_qsModelName = qs;
        emit modelNameChanged();
    }

    void CAiAddModelView::setApiKey(const QString& qs)
    {
        if (m_qsApiKey == qs)
            return;
        m_qsApiKey = qs;
        emit apiKeyChanged();
    }

    void CAiAddModelView::setApiFormat(int nFormat)
    {
        if (m_nApiFormat == nFormat)
            return;
        m_nApiFormat = nFormat;
        emit apiFormatChanged();
    }

    void CAiAddModelView::setEditMode(bool bEdit)
    {
        if (m_bEditMode == bEdit)
            return;
        m_bEditMode = bEdit;
        emit editModeChanged();
    }

    QString CAiAddModelView::displayName() const { return m_qsDisplayName; }
    QString CAiAddModelView::endpoint() const   { return m_qsEndpoint; }
    QString CAiAddModelView::modelName() const  { return m_qsModelName; }
    QString CAiAddModelView::apiKey() const     { return m_qsApiKey; }
    int     CAiAddModelView::apiFormat() const  { return m_nApiFormat; }
    bool    CAiAddModelView::editMode() const   { return m_bEditMode; }

    void CAiAddModelView::onAccepted()
    {
        emit accepted();
    }

    void CAiAddModelView::onRejected()
    {
        emit rejected();
    }
}
