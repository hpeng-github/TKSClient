#include "CUiMainDef.h"
#include <Env/CPathProvider.h>
#include <UiResource/CThemeManager.h>

using namespace tkb;

namespace tkc
{
    void initResources()
    {
        // 先 init 创建子中心（含 CStyleSheetCenter），再 setSourceRootDir 传播到子中心
        tkb::CThemeManager::instance()->init();
        tkb::CThemeManager::instance()->setSourceRootDir(resourceDir());
        tkb::CThemeManager::instance()->setCurrentTheme(tkb::MODE_ThemeDaytime);
        tkb::CThemeManager::instance()->initPostfix(TK_FNT(FNT_Normal));
    }
}