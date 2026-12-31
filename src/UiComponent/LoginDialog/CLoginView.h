/**
 *  @file    CLoginView.h
 *  @brief   登录界面 QML 视图 - 右侧表单区
 *  @author  hxp
 *  @since   2022-09-10
 *
 *  重构说明（2026-12-21）：
 *    - 由 CLoginDialog 中的 C++ 手工控件布局改为 CLoginView (QML) 渲染表单
 *    - CLoginDialog 保留为对话框宿主（窗口圆角 + 背景图 + 拖动）
 *    - CLoginModel 暴露用户名/密码/记住密码/自动登录/登录状态到 QML
 *    - QML 中 TextField 替代 ComboBox + SoftKeyboardLineEdit
 */

#ifndef __TKC_LOGINDIALOG_CLOGINVIEW_H__
#define __TKC_LOGINDIALOG_CLOGINVIEW_H__

#include <Qml/BaseQml/CQmlWidget.h>
#include <QtCore/qstring.h>
#include <boost/function.hpp>

namespace tkc
{

    /************************************************************************/
    /* CLoginModel — 登录表单数据桥接                                      */
    /************************************************************************/
    class DLL_TRANS_LOGINDIALOG CLoginModel : public QObject
    {
        Q_OBJECT

        Q_PROPERTY(QString userName READ userName WRITE setUserName NOTIFY userNameChanged)
        Q_PROPERTY(QString password READ password WRITE setPassword NOTIFY passwordChanged)
        Q_PROPERTY(bool   rememberPwd READ rememberPwd WRITE setRememberPwd NOTIFY rememberPwdChanged)
        Q_PROPERTY(bool   autoLogin READ autoLogin WRITE setAutoLogin NOTIFY autoLoginChanged)
        Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
        Q_PROPERTY(bool   isLoggingIn READ isLoggingIn NOTIFY loggingStateChanged)

    public:
        explicit CLoginModel(QObject* pParent = nullptr);
        ~CLoginModel();

        QString userName() const;
        QString password() const;
        bool    rememberPwd() const;
        bool    autoLogin() const;
        QString statusMessage() const;
        bool    isLoggingIn() const;

        void setUserName(const QString& qsUser);
        void setPassword(const QString& qsPwd);
        void setRememberPwd(bool bRemember);
        void setAutoLogin(bool bAuto);
        void setStatusMessage(const QString& qsMsg);
        void setLoggingIn(bool bLogging);

        Q_INVOKABLE void onLoginClicked();
        Q_INVOKABLE void onCloseClicked();

    signals:
        void userNameChanged();
        void passwordChanged();
        void rememberPwdChanged();
        void autoLoginChanged();
        void statusMessageChanged();
        void loggingStateChanged();
        void loginRequested(const QString& qsUser, const QString& qsPwd);
        void closeRequested();

    private:
        QString m_qsUserName;
        QString m_qsPassword;
        bool    m_bRememberPwd;
        bool    m_bAutoLogin;
        QString m_qsStatusMessage;
        bool    m_bLoggingIn;
    };

    /************************************************************************/
    /* CLoginView — 登录表单 QML 宿主控件                                   */
    /************************************************************************/
    class DLL_TRANS_LOGINDIALOG CLoginView : public tkb::CQmlWidget
    {
        Q_OBJECT

    public:
        explicit CLoginView(QWidget* pParent = nullptr);
        virtual ~CLoginView();

        CLoginModel* loginModel() const;

        void setInitManagerFunc(const boost::function<void(const QString&)>& func);

    protected:
        QUrl qmlSource() const override;
        void registerContext(QQmlContext* ctx) override;

    private:
        CLoginModel*        m_pLoginModel;
        boost::function<void(const QString&)> m_funcInitManager;
    };

} // namespace tkc

#endif // __TKC_LOGINDIALOG_CLOGINVIEW_H__
