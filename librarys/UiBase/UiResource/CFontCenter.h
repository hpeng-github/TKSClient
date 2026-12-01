/****************************************************************************
 *  @brief  ：字体配置中心
 *  @author  hxp
 *  @date   : 2025.01.18
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKB_LIBRARYS_UIRESOURCE_CFONTCENTER_H__
#define __TKB_LIBRARYS_UIRESOURCE_CFONTCENTER_H__

#include "CThemeDef.h"

namespace tkb
{
    TK_CLS_PTR_DECL(CFontCenterPrivate);

    class CFontCenter
    {
        TK_CLS_IMPL_DECL(CFontCenterPrivate, CFontCenter);
    public:
        explicit CFontCenter();
        virtual ~CFontCenter();

        void initFonts();
        void setCurrentTheme(EThemeMode eThemMode);

        const QFont* getFont(EThemeFont eThemeFont) const;
        const QFont& getFontRef(EThemeFont eThemeFont) const;
    };
}
#endif