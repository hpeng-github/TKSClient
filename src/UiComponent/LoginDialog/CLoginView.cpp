/**
 *  @file    CLoginView.cpp
 *  @brief   登录界面 QML 视图实现
 *  @author  hxp
 *  @since   2022-09-10
 *
 *  重构说明（2026-12-21）：
 *    - 表单渲染由 QML LoginView.qml 接管
 *    - CLoginModel 处理登录逻辑，通过 loginRequested 信号通知 CLoginDialog
 *    - QML TextField 替代 CSoftKeyboardLineEdit（软键盘功能暂不迁移）
 */

#include "CLoginView.h"
#include <UiResource/CThemeManager.h>

using namespace tkb;

namespace tkc
{
    /************************************************************************/
    /* class CLoginModel                                                    */
    /************************************************************************/
    CLoginModel::CLoginModel(QObject* pParent)
        : QObject(pParent)
        , m_bRememberPwd(false)
        , m_bAutoLogin(false)
        , m_bLoggingIn(false)
    {
    }

    CLoginModel::~CLoginModel()
    {
    }

    QString CLoginModel::userName() const
    {
        return m_qsUserName;
    }

    QString CLoginModel::password() const
    {
        return m_qsPassword;
    }

    bool CLoginModel::rememberPwd() const
    {
        return m_bRememberPwd;
    }

    bool CLoginModel::autoLogin() const
    {
        return m_bAutoLogin;
    }

    QString CLoginModel::statusMessage() const
    {
        return m_qsStatusMessage;
    }

    bool CLoginModel::isLoggingIn() const
    {
        return m_bLoggingIn;
    }

    void CLoginModel::setUserName(const QString& qsUser)
    {
        if (m_qsUserName == qsUser)
            return;
        m_qsUserName = qsUser;
        emit userNameChanged();
    }

    void CLoginModel::setPassword(const QString& qsPwd)
    {
        if (m_qsPassword == qsPwd)
            return;
        m_qsPassword = qsPwd;
        emit passwordChanged();
    }

    void CLoginModel::setRememberPwd(bool bRemember)
    {
        if (m_bRememberPwd == bRemember)
            return;
        m_bRememberPwd = bRemember;
        emit rememberPwdChanged();
    }

    void CLoginModel::setAutoLogin(bool bAuto)
    {
        if (m_bAutoLogin == bAuto)
            return;
        m_bAutoLogin = bAuto;
        emit autoLoginChanged();
    }

    void CLoginModel::setStatusMessage(const QString& qsMsg)
    {
        if (m_qsStatusMessage == qsMsg)
            return;
        m_qsStatusMessage = qsMsg;
        emit statusMessageChanged();
    }

    void CLoginModel::setLoggingIn(bool bLogging)
    {
        if (m_bLoggingIn == bLogging)
            return;
        m_bLoggingIn = bLogging;
        emit loggingStateChanged();
    }

    void CLoginModel::onLoginClicked()
    {
        setLoggingIn(true);
        emit loginRequested(m_qsUserName, m_qsPassword);
    }

    void CLoginModel::onCloseClicked()
    {
        emit closeRequested();
    }

    /************************************************************************/
    /* class CLoginView                                                     */
    /************************************************************************/
    CLoginView::CLoginView(QWidget* pParent)
        : CQmlWidget(pParent)
        , m_pLoginModel(nullptr)
    {
        setObjectName(QStringLiteral("login_view"));

        m_pLoginModel = new CLoginModel(this);

        loadQml();
    }

    CLoginView::~CLoginView()
    {
    }

    CLoginModel* CLoginView::loginModel() const
    {
        return m_pLoginModel;
    }

    void CLoginView::setInitManagerFunc(const boost::function<void(const QString&)>& func)
    {
        m_funcInitManager = func;
    }

    QUrl CLoginView::qmlSource() const
    {
        return QUrl(QStringLiteral("qrc:/logindialog/qml/LoginView.qml"));
    }

    void CLoginView::registerContext(QQmlContext* ctx)
    {
        ctx->setContextProperty(QStringLiteral("loginModel"), m_pLoginModel);
    }

} // namespace tkc
