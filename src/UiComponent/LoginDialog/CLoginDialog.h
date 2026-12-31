/**
 *  @file    CLoginDialog.h
 *  @brief   登录对话框类定义
 *  @author  hxp
 *  @since   2022-09-10
 *
 *  重构说明（2026-12-21）：
 *    - 右侧表单由 CLoginView (QML) 渲染，替代手工 C++ 控件
 *    - CLoginDialog 保留为对话框宿主（窗口圆角 + 背景图 + 拖动）
 *    - 关闭按钮仍用 C++ CPushButton（QQuickWidget 无法显示在标题栏区域）
 */

#ifndef __TKC_LOGINDIALOG_CLOGINDIALOG_H__
#define __TKC_LOGINDIALOG_CLOGINDIALOG_H__

#include <QWidget/BaseDialog/CCustomDialog.h>

namespace tkb
{
    class CPushButton;
}

namespace tkc
{
    using InitManagerFunc = boost::function<void(const QString&)>;

    class CLoginView;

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

    private:
        void createUi();
        void resetLayout(QSize size);

        // 回调
        InitManagerFunc                                      m_funcInitManager;

        // 对话框宿主控件
        tkb::CPushButton*                                    m_pBtnClose;
        CLoginView*                                          m_pLoginView;

        // 拖动相关
        bool                                                 m_bDragging;
        QPoint                                               m_dragStartPoint;
    };
}
#endif // __TKC_LOGINDIALOG_CLOGINDIALOG_H__
