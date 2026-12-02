/****************************************************************************
 *  @brief  ：颜色配置中心
 *  @author  hxp
 *  @date   : 2025.01.18
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKB_LIBRARYS_UIRESOURCE_CCOLORCENTER_H__
#define __TKB_LIBRARYS_UIRESOURCE_CCOLORCENTER_H__

#include "CThemeDef.h"

namespace tkb
{
    TK_CLS_PTR_DECL(CColorCenterPrivate);

    class CColorCenter
    {
        TK_CLS_IMPL_DECL(CColorCenterPrivate, CColorCenter);
    public:
        explicit CColorCenter();
        virtual ~CColorCenter();

        void initColors();
        void setCurrentTheme(EThemeMode eThemeMode);

        /** 切换涨跌颜色方案（A股/美股） */
        void setPriceColorScheme(r_int32 eScheme);

        const QColor* getColor(EThemeColor eThemeColor) const;
        const QColor& getColorRef(EThemeColor eThemeColor) const;
        const QColor* getCstColor(EThemeColor eThemeColor) const;
        tkb::EThemeColor getColor2Cst(EThemeColor eThemeColor) const;

    protected:
        EThemeColor cstColor(EThemeColor eColor) const;  // 对比色
    };
}
#endif