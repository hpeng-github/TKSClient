/****************************************************************************
 *  @brief  ：基础数据结构
 *  @author  hxp
 *  @date   : 2025.04.30
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TK_PROTOCOL_IDATA_IDATA_H__
#define __TK_PROTOCOL_IDATA_IDATA_H__

#include "IDataCommon.h"
#include <utils/Func/commonFunc.h>
#include <utils/Func/CTypes.h>
#include <utils/Func/commonDef.h>

#define TK_SPLITTER "____"

namespace tks
{
    TK_CLS_PTR_DECL(IData)

    class DLL_TRANS_IDATA IData
    {
    public:
        IData();
        IData(const IData& right);
        virtual ~IData();

#define CMD_LIST() \
    CMD(Char, char, 0)\
    CMD(Bool, bool, false)\
    CMD(String, string, "")\
    CMD(Int, int, tku::invalidValue<int>())\
    CMD(Int64, r_int64, tku::invalidValue<r_int64>())\
    CMD(Double, double, tku::invalidValue<double>())\
    CMD(IData, IDataPtr, IDataPtr())\

#define CMD(name, type, value) \

        CMD_LIST();
#undef CMD
#undef CMD_LIST

        // 取得结构说明
        //virtual IDataPtr copy() const = 0;  // 浅拷贝(包含基础类型)
        //virtual IDataPtr clone() const = 0; // 深拷贝(包含基础类型和指针)

    protected:
        mutable tku::RecMutex                   m_mutex;
    };
}
#endif // __TK_PROTOCOL_IDATA_IDATA_H__
