/***
  *  公共枚举
  *
  *  @since  2022-10-07
***/

#ifndef __TKU_UTILS_UI_COMMONDEF_H__
#define __TKU_UTILS_UI_COMMONDEF_H__

#include "utils/Func/CFlags.h"

namespace tkb
{
    // 对齐信息
    enum EAlign
    {
        ALN_NONE     = 0,
        ALN_LEFT     = Qt::AlignLeft,
        ALN_RIGHT    = Qt::AlignRight,
        ALN_TOP      = Qt::AlignTop,
        ALN_BOTTOM   = Qt::AlignBottom,
        ALN_HCENTER  = Qt::AlignHCenter,
        ALN_VCENTER  = Qt::AlignVCenter,
        ALN_CENTER   = Qt::AlignCenter,

        ALN_HFILL    = 0x1000,
        ALN_VFILL    = 0x2000,
        ALN_FILL     = ALN_HFILL | ALN_VFILL,
    };
    TK_DECLARE_FLAGS(EAligns, EAlign, r_int32);

    // 定义按钮图标对齐方式
    enum EIconAlign
    {
        PIA_INVALID = -1,
        PIA_BEFORE_TEXT,             // 图标位于文本之前
        PIA_AFTER_TEXT,              // 图标位于文本之后
        PIA_ABOVE_TEXT,              // 图标位于文本之上
        PIA_UNDER_TEXT,              // 图标位于文本之下            
    };
}
#endif

