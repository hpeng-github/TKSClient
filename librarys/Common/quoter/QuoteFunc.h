/****************************************************************************
 *  @brief  ：行情相关函数
 *  @author  hxp
 *  @date   : 2025.07.10
 *  @notices：
 *     - 1.0：市场
 ****************************************************************************/

#ifndef __TKQ_UTILS_QUOTEFUNC_H__
#define __TKQ_UTILS_QUOTEFUNC_H__

#include "QuoteMeta.h"
#include <utils/Func/strings.h>

namespace tkq
{
    DLL_TRANS_QUOTER string stockKey(const string& strMarket, const string& strCode);
    DLL_TRANS_QUOTER string stockKey(const tku::HString& strMarket, const string& strCode);
    DLL_TRANS_QUOTER r_uint64 stockHash(const string& strMarket, const string& strCode);
    DLL_TRANS_QUOTER r_uint64 stockHash(const tku::HString& strMarket, const string& strCode);
}
#endif // __TKQ_UTILS_QUOTEFUNC_H__
