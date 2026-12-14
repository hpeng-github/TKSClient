/**
 *  @file    CMainTitleBar.h
 *  @brief   主窗口标题栏类定义 - Fluent Design 风格
 *  @author  hxp
 *  @since   2024-01-01
 */

#ifndef __TKC_UI_UIMAIN_CMAINTITLEBAR_H__
#define __TKC_UI_UIMAIN_CMAINTITLEBAR_H__

#include <QWidget/BaseWidget/CWidget.h>
#include <QtWidgets/qpushbutton.h>

namespace tkc
{
    TK_CLS_PTR_DECL(CMainTitleBarPrivate);

    class DLL_TRANS_UIMAIN CMainTitleBar : public tkb::CWidget
    {
        TK_CLS_IMPL_DECL(CMainTitleBarPrivate, tkb::CWidget);

    public:
        CMainTitleBar(QWidget* parent = nullptr);
        virtual ~CMainTitleBar();

        QPushButton* menuButton() const;
        QPushButton* minButton() const;
        QPushButton* maxButton() const;
        QPushButton* closeButton() const;

    protected:
        virtual void paintEvent(QPaintEvent* e) override;
        virtual void resetLayout(QSize sz) override;
        virtual void mousePressEvent(QMouseEvent* e) override;
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void createUi();
    }; // class CMainTitleBar
} // namespace tkc

#endif // __TKC_UI_UIMAIN_CMAINTITLEBAR_H__
