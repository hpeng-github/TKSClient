#ifndef __TKC_UI_STRATEGYPANEL_CCODECOLORUTILS_H__
#define __TKC_UI_STRATEGYPANEL_CCODECOLORUTILS_H__

#include <UiResource/CCodeColorScheme.h>
#include <UiResource/CThemeDef.h>

namespace tkc
{
    /// 解析方案 + 应用 CUserSettings 中的逐项颜色覆盖, 返回副本
    DLL_TRANS_STRATEGYPANEL SCodeColors resolveColorsWithOverrides(const QString& name, tkb::EThemeMode mode);
}

#endif // __TKC_UI_STRATEGYPANEL_CCODECOLORUTILS_H__
