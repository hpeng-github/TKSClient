/****************************************************************************
 *  @brief  ：基础数据结构字段属性
 *  @author  hxp
 *  @date   : 2025.04.30
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TK_PROTOCOL_IDATA_IDATAFIELD_H__
#define __TK_PROTOCOL_IDATA_IDATAFIELD_H__

#include "IDataCommon.h"

namespace tks
{
    // 成员属性
    struct DLL_TRANS_IDATA FieldProp
    {
        FieldProp(const FieldProp&) = delete;
        FieldProp& operator=(const FieldProp&) = delete;

        FieldProp(r_int32 nID, tku::EDataType eType, const string& strName, r_int8 nPrecision = 2, const string& strFieldName = "");

        r_int32                     m_nID;          // 编号
        tku::EDataType          m_eType;        // 类型
        r_int8                  m_nPrecision;   // 精度
        string                  m_strName;      // 展示的名称
        string                  m_strFieldName; // Field的名称
        string                  m_strTypeName;  // 类型名称        
    };
    using FieldPropPtr = boost::shared_ptr<FieldProp>;

    // 结构属性
    struct StructInfo
    {
        StructInfo();

        DLL_TRANS_IDATA void insertField(r_int32 nID, tku::EDataType eType, const string& strName, r_int8 nPrecision = 2, const string& strFieldName = "");

        r_int32                     m_nID;          // 编号
        r_int32                     m_nBaseID;      // 基类编号
        r_int32                     m_nParentID;    // 父类编号
        string                  m_strName;      // 名称
        map<r_int32, FieldPropPtr>  m_fields;       // Field
    };
    using StructInfoPtr = boost::shared_ptr<FieldProp>;
}
#endif // __TK_PROTOCOL_IDATA_IDATAFIELD_H__