/**
 *  stdafx.h — 应用层预编译头
 *  包含 stdafx_ui.h（传递引入 stdafx_3rd.h）+ fmt + src 特有头
**/

#ifndef __TK_SRC_STDAFX_H__
#define __TK_SRC_STDAFX_H__

// UI 层 PCH（→ stdafx_3rd.h + Qt + utils/Func + QuoteMeta.h + fmt）
#include "stdafx_ui.h"

// boost 扩展（src 特有）
#include <boost/property_tree/ptree.hpp>

#endif // __TK_SRC_STDAFX_H__
