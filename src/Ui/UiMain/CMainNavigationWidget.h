/**
 *  @file    CMainNavigationWidget.h
 *  @brief   主导航栏类定义 - 深色科技风
 *  @author  hxp
 *  @since   2023-08-29
 */

#ifndef __TKC_UI_UIMAIN_CMAINNAVIGATIONWIDGET_H__
#define __TKC_UI_UIMAIN_CMAINNAVIGATIONWIDGET_H__

#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    class CIconButton;
}

namespace tkc
{
    TK_CLS_PTR_DECL(CMainNavigationWidgetPrivate);

    class DLL_TRANS_UIMAIN CMainNavigationWidget : public tkb::CWidget
    {
        TK_CLS_IMPL_DECL(CMainNavigationWidgetPrivate, tkb::CWidget);

    public:
        enum Mode
        {
            ID_MODE_UNFOLD = 0, // 展开
            ID_MODE_FOLD,       // 收起
        };

    public:
        CMainNavigationWidget(QWidget* parent = nullptr);
        virtual ~CMainNavigationWidget();

        /** 设置当前激活的导航菜单项（会更新 QSS active 属性） */
        void setActiveMenu(r_int32 nMenuID);

        /** 切换折叠/展开状态（带平滑动画） */
        void toggleExpand();

        /** 获取当前目标宽度（折叠态或展开态） */
        r_int32 navWidth() const;

        void setBadgeCount(r_int32 nMenuID, r_int32 count);
        r_int32 badgeCount(r_int32 nMenuID) const;

    protected:
        virtual void paintEvent(QPaintEvent* e) override;
        virtual void resetLayout(QSize sz) override;

        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void createUi();

    private:
        QMap<r_int32, r_int32> m_badgeMap;
    }; // class CMainNavigationWidget
} // namespace tkc
#endif // __TKC_UI_UIMAIN_CMAINNAVIGATIONWIDGET_H__
