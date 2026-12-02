/**
 *  @file    CUiMainDef.h
 *  @brief   主界面相关定义和资源初始化
 *  @author  hxp
 *  @since   2022-09-10
 */

#ifndef __TKC_UI_UIMAIN_CUIMAINDEF_H__
#define __TKC_UI_UIMAIN_CUIMAINDEF_H__

namespace tkc
{
#define TK_MAIN_ICON "tk.png"

    const r_int32 ID_MAIN_WINDOW = 0;

    DLL_TRANS_UIMAIN void initResources();
}
#endif