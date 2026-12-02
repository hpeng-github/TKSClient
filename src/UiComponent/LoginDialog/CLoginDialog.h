/**
 *  @file    CLoginDialog.h
 *  @brief   登录对话框类定义
 *  @author  hxp
 *  @since   2022-09-10
 */
#ifndef __TKC_LOGINDIALOG_CLOGINDIALOG_H__
#define __TKC_LOGINDIALOG_CLOGINDIALOG_H__

#include <QWidget/BaseDialog/CCustomDialog.h>

namespace tkb
{
    class CPushButton;
    class CImageWidget;
    class CSoftKeyboardLineEdit;
    class CCheckBox;
}

QT_BEGIN_NAMESPACE
class QLabel;
QT_END_NAMESPACE

namespace tkc
{
    using InitManagerFunc = boost::function<void(const QString&)>;

    // 前项声明
    class CUserLoginComboBox;

    class DLL_TRANS_LOGINDIALOG CLoginDialog : public tkb::CCustomDialog
    {
    public:
        CLoginDialog(
            r_int32 nBorderMargin = 13,
            r_int32 nTitleHeight = 377,
            const char* szImageFile = ":/dialog_login/image/png/other/img_bg_login_dialog_horizontal.jpg",
            r_int32 nSrcImageX1 = 15,
            r_int32 nSrcImageX2 = 38,
            r_int32 nSrcImageY1 = 15,
            r_int32 nSrcImageY2 = 38,
            QWidget* parent = nullptr
        );
        ~CLoginDialog();

        void setInitManagerFuc(const InitManagerFunc& func);

    protected:
        virtual void resizeEvent(QResizeEvent* e) override;
        virtual void paintEvent(QPaintEvent* e) override;
        virtual void mousePressEvent(QMouseEvent* e) override;
        virtual void mouseMoveEvent(QMouseEvent* e) override;
        virtual void mouseReleaseEvent(QMouseEvent* e) override;

    protected:
        virtual void resetLayout(QSize size);
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 nIntParam, QString qsParam, void* pParam) override;
        virtual bool handleButtonClicked(r_int32 nSenderID, r_int32 nIntParam, QString qsParam, void* pParam);

        void createUi();

        // 回调
        InitManagerFunc                                      m_funcInitManager;

        // 控件
        tkb::CPushButton*                                    m_pBtnClose;
        tkb::CPushButton*                                    m_pBtnLogin;
        tkb::CImageWidget*                                   m_pLogoWidget;
        CUserLoginComboBox*                                  m_pUserComboBox;
        tkb::CSoftKeyboardLineEdit*                          m_pEditPassword;
        QLabel*                                              m_pTxtUsernameLabel; // 用户名标签
        QLabel*                                              m_pTxtPasswordLabel; // 密码标签
        QLabel*                                              m_pTxtForgot;        // 找回密码
        QLabel*                                              m_pTxtRegister;      // 注册新用户
        tkb::CCheckBox*                                      m_pChkRememberPwd;   // 记住密码
        tkb::CCheckBox*                                      m_pChkAutoLogin;     // 自动登录

        // 拖动相关
        bool                                                 m_bDragging;         // 是否正在拖动
        QPoint                                               m_dragStartPoint;    // 拖动起始点
    };
}
#endif