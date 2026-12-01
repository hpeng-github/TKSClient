/****************************************************************************
 *  @brief  ：默认值
 *  @author  hxp
 *  @date   : 2025.07.06
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKU_UTILS_DEFAULTVALUE_H__
#define __TKU_UTILS_DEFAULTVALUE_H__

namespace tku
{
    template <typename T>
    inline T defaultValue()
    {
        return (numeric_limits<T>::max)();
    }

    template <>
    inline bool defaultValue()
    {
        return false;
    }

    template <>
    inline char defaultValue()
    {
        return 0;
    }
}
#endif // __TKU_UTILS_DEFAULTVALUE_H__