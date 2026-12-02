#include "IDataField.h"

namespace tks
{
    /************************************************************************/
    /* struct FieldProp                                                     */
    /************************************************************************/
    FieldProp::FieldProp(r_int32 nID, tku::EDataType eType, const string& strName, r_int8 nPrecision/* = 2*/, const string& strFieldName/* = ""*/)
        : m_nID(nID)
        , m_eType(eType)
        , m_nPrecision(nPrecision)
        , m_strName(strName)
        , m_strFieldName(strName)
    {

    }


    /************************************************************************/
    /* struct FieldProp                                                     */
    /************************************************************************/
    StructInfo::StructInfo()
        : m_nID(-1)
        , m_nBaseID(-1)
        , m_nParentID(-1)
    {

    }

    void StructInfo::insertField(r_int32 nID, tku::EDataType eType, const string& strName, r_int8 nPrecision /*= 2*/, const string& strFieldName /*= ""*/)
    {
        m_fields[nID] = boost::make_shared<FieldProp>(nID, eType, strName, nPrecision, strFieldName);
    }

}
