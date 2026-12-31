/**
 *  @brief  md4c Markdown 解析包装（跨 DLL 导出）
 *  @notices：封装 md4c，供所有 DLL 通过 UiResource 间接调用
 */

#ifndef __TKB_LIBRARYS_UIRESOURCE_CMD4CHELPER_H__
#define __TKB_LIBRARYS_UIRESOURCE_CMD4CHELPER_H__

#include <md4c/md4c.h>

namespace tkb
{

class DLL_TRANS_UIRESOURCE CMd4cHelper
{
public:
    /// 解析 Markdown 文本（参数与 md_parse 一致，返回 0 表示成功）
    static r_int32 parse(const MD_CHAR* pText, MD_SIZE nSize, const MD_PARSER* pParser, void* pUserData);
};

} // namespace tkb

#endif // __TKB_LIBRARYS_UIRESOURCE_CMD4CHELPER_H__
