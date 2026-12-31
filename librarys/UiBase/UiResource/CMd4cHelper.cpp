#include "CMd4cHelper.h"

namespace tkb
{

r_int32 CMd4cHelper::parse(const MD_CHAR* pText, MD_SIZE nSize, const MD_PARSER* pParser, void* pUserData)
{
    return md_parse(pText, nSize, pParser, pUserData);
}

} // namespace tkb
