/****************************************************************************
 *  @brief  ：窗口顶部系统按钮
 *  @author  hxp
 *  @date   : 2025.02.25
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKB_LIBRARY_CUSTOMWIDGET_COMPONENT_CSYSTEMBUTTONBAR_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_COMPONENT_CSYSTEMBUTTONBAR_H__

#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    enum SystemButton
    {
        ID_BtnNone          = 0,
        ID_BtnThemeChange   = 1,
        ID_BtnMinimize      = 1 << 1,
        ID_BtnMaximize      = 1 << 2,
        ID_BtnClose         = 1 << 3,
    };
    TK_DECLARE_FLAGS(SystemButtonFlags, SystemButton, r_int32)

    TK_CLS_PTR_DECL(CSystemButtonBarPrivate)

    class CSystemButtonBar : public CWidget
    {
        TK_CLS_IMPL_DECL(CSystemButtonBarPrivate, CWidget)
    public:
        explicit CSystemButtonBar(SystemButtonFlags btnFalgs, QWidget* parent = nullptr);
        virtual ~CSystemButtonBar();

        void setMaximized(bool bMaximized);

    protected:
        virtual void paintEvent(QPaintEvent* e) override;

    private:
        void createButtons();

    };
}
#endif //__TKB_LIBRARY_CUSTOMWIDGET_COMPONENT_CSYSTEMBUTTONBAR_H__
