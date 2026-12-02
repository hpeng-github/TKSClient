#include "IData.h"
#include <vector>
#include <string>
#include <map>
#include <cstddef>

namespace tks
{
    // ---- 文件局部辅助函数 ----

    // 判断字段是否有有效值（是否应在 bitmap 中置位）
    static bool fieldHasValue(const void* pObj, const tku::ProtoFieldInfo& field)
    {
        const char* pBase = static_cast<const char*>(pObj);
        switch (field.m_nTypeID)
        {
        case tku::TYPE_ID_BOOL:    return *reinterpret_cast<const bool*>(pBase + field.m_nOffset);
        case tku::TYPE_ID_INT:     return !tku::isInvalidValue(*reinterpret_cast<const r_int32*>(pBase + field.m_nOffset));
        case tku::TYPE_ID_INT8:    return !tku::isInvalidValue(*reinterpret_cast<const r_int8*>(pBase + field.m_nOffset));
        case tku::TYPE_ID_UINT8:   return !tku::isInvalidValue(*reinterpret_cast<const r_uint8*>(pBase + field.m_nOffset));
        case tku::TYPE_ID_INT16:   return !tku::isInvalidValue(*reinterpret_cast<const r_int16*>(pBase + field.m_nOffset));
        case tku::TYPE_ID_UINT16:  return !tku::isInvalidValue(*reinterpret_cast<const r_uint16*>(pBase + field.m_nOffset));
        case tku::TYPE_ID_INT32:   return !tku::isInvalidValue(*reinterpret_cast<const r_int32*>(pBase + field.m_nOffset));
        case tku::TYPE_ID_UINT32:  return !tku::isInvalidValue(*reinterpret_cast<const r_uint32*>(pBase + field.m_nOffset));
        case tku::TYPE_ID_INT64:   return !tku::isInvalidValue(*reinterpret_cast<const r_int64*>(pBase + field.m_nOffset));
        case tku::TYPE_ID_UINT64:  return !tku::isInvalidValue(*reinterpret_cast<const r_uint64*>(pBase + field.m_nOffset));
        case tku::TYPE_ID_DOUBLE:  return !tku::isInvalidValue(*reinterpret_cast<const double*>(pBase + field.m_nOffset));
        case tku::TYPE_ID_CHAR:    return *reinterpret_cast<const char*>(pBase + field.m_nOffset) != 0;
        case tku::TYPE_ID_STRING:  return !reinterpret_cast<const std::string*>(pBase + field.m_nOffset)->empty();
        case tku::TYPE_ID_OBJECT:  return true;
        case tku::TYPE_ID_PTR:     return reinterpret_cast<const IDataPtr*>(pBase + field.m_nOffset)->get() != nullptr;
        case tku::TYPE_ID_VECTOR:
        case tku::TYPE_ID_SET:
            switch (field.m_nElemTypeID)
            {
            case tku::TYPE_ID_DOUBLE:  return !reinterpret_cast<const std::vector<double>*>(pBase + field.m_nOffset)->empty();
            case tku::TYPE_ID_INT:     return !reinterpret_cast<const std::vector<r_int32>*>(pBase + field.m_nOffset)->empty();
            case tku::TYPE_ID_INT64:   return !reinterpret_cast<const std::vector<r_int64>*>(pBase + field.m_nOffset)->empty();
            case tku::TYPE_ID_STRING:  return !reinterpret_cast<const std::vector<std::string>*>(pBase + field.m_nOffset)->empty();
            case tku::TYPE_ID_BOOL:    return !reinterpret_cast<const std::vector<bool>*>(pBase + field.m_nOffset)->empty();
            case tku::TYPE_ID_OBJECT:  return !reinterpret_cast<const std::vector<IDataPtr>*>(pBase + field.m_nOffset)->empty();
            default: return false;
            }
        case tku::TYPE_ID_MAP:
            switch (field.m_nValTypeID)
            {
            case tku::TYPE_ID_DOUBLE:  return !reinterpret_cast<const std::map<string, double>*>(pBase + field.m_nOffset)->empty();
            case tku::TYPE_ID_INT:     return !reinterpret_cast<const std::map<string, r_int32>*>(pBase + field.m_nOffset)->empty();
            case tku::TYPE_ID_INT64:   return !reinterpret_cast<const std::map<string, r_int64>*>(pBase + field.m_nOffset)->empty();
            case tku::TYPE_ID_STRING:  return !reinterpret_cast<const std::map<string, string>*>(pBase + field.m_nOffset)->empty();
            case tku::TYPE_ID_BOOL:    return !reinterpret_cast<const std::map<string, bool>*>(pBase + field.m_nOffset)->empty();
            case tku::TYPE_ID_OBJECT:  return !reinterpret_cast<const std::map<string, IDataPtr>*>(pBase + field.m_nOffset)->empty();
            default: return false;
            }
        default: return false;
        }
    }

    // 写入字段值到 buf
    static void writeField(tku::ByteBuffer& buf, const void* pObj, const tku::ProtoFieldInfo& field)
    {
        const char* pBase = static_cast<const char*>(pObj);
        switch (field.m_nTypeID)
        {
        case tku::TYPE_ID_BOOL:    buf.writeBool(*reinterpret_cast<const bool*>(pBase + field.m_nOffset)); break;
        case tku::TYPE_ID_INT:     buf.writeInt32(*reinterpret_cast<const r_int32*>(pBase + field.m_nOffset)); break;
        case tku::TYPE_ID_INT8:    buf.writeUInt8(*reinterpret_cast<const r_int8*>(pBase + field.m_nOffset)); break;
        case tku::TYPE_ID_UINT8:   buf.writeUInt8(*reinterpret_cast<const r_uint8*>(pBase + field.m_nOffset)); break;
        case tku::TYPE_ID_INT16:   buf.writeUInt16(*reinterpret_cast<const r_int16*>(pBase + field.m_nOffset)); break;
        case tku::TYPE_ID_UINT16:  buf.writeUInt16(*reinterpret_cast<const r_uint16*>(pBase + field.m_nOffset)); break;
        case tku::TYPE_ID_INT32:   buf.writeInt32(*reinterpret_cast<const r_int32*>(pBase + field.m_nOffset)); break;
        case tku::TYPE_ID_UINT32:  buf.writeUInt32(*reinterpret_cast<const r_uint32*>(pBase + field.m_nOffset)); break;
        case tku::TYPE_ID_INT64:   buf.writeInt64(*reinterpret_cast<const r_int64*>(pBase + field.m_nOffset)); break;
        case tku::TYPE_ID_UINT64:  buf.writeUInt64(*reinterpret_cast<const r_uint64*>(pBase + field.m_nOffset)); break;
        case tku::TYPE_ID_DOUBLE:  buf.writeDouble(*reinterpret_cast<const double*>(pBase + field.m_nOffset)); break;
        case tku::TYPE_ID_CHAR:    buf.writeChar(*reinterpret_cast<const char*>(pBase + field.m_nOffset)); break;
        case tku::TYPE_ID_STRING:  buf.writeString(*reinterpret_cast<const std::string*>(pBase + field.m_nOffset)); break;
        case tku::TYPE_ID_OBJECT:
            reinterpret_cast<const IData*>(pBase + field.m_nOffset)->serialize(buf);
            break;
        case tku::TYPE_ID_PTR:
            {
                const IData* p = reinterpret_cast<const IDataPtr*>(pBase + field.m_nOffset)->get();
                if (p) p->serialize(buf);
            }
            break;
        case tku::TYPE_ID_VECTOR:
        case tku::TYPE_ID_SET:
            switch (field.m_nElemTypeID)
            {
            case tku::TYPE_ID_DOUBLE:
                {
                    const std::vector<double>& vec = *reinterpret_cast<const std::vector<double>*>(pBase + field.m_nOffset);
                    buf.writeUInt32(static_cast<r_uint32>(vec.size()));
                    for (double v : vec) buf.writeDouble(v);
                }
                break;
            case tku::TYPE_ID_INT:
                {
                    const std::vector<r_int32>& vec = *reinterpret_cast<const std::vector<r_int32>*>(pBase + field.m_nOffset);
                    buf.writeUInt32(static_cast<r_uint32>(vec.size()));
                    for (r_int32 v : vec) buf.writeInt32(v);
                }
                break;
            case tku::TYPE_ID_INT64:
                {
                    const std::vector<r_int64>& vec = *reinterpret_cast<const std::vector<r_int64>*>(pBase + field.m_nOffset);
                    buf.writeUInt32(static_cast<r_uint32>(vec.size()));
                    for (r_int64 v : vec) buf.writeInt64(v);
                }
                break;
            case tku::TYPE_ID_STRING:
                {
                    const std::vector<std::string>& vec = *reinterpret_cast<const std::vector<std::string>*>(pBase + field.m_nOffset);
                    buf.writeUInt32(static_cast<r_uint32>(vec.size()));
                    for (const std::string& v : vec) buf.writeString(v);
                }
                break;
            case tku::TYPE_ID_BOOL:
                {
                    const std::vector<bool>& vec = *reinterpret_cast<const std::vector<bool>*>(pBase + field.m_nOffset);
                    buf.writeUInt32(static_cast<r_uint32>(vec.size()));
                    for (size_t nI = 0; nI < vec.size(); ++nI) buf.writeBool(vec[nI]);
                }
                break;
            case tku::TYPE_ID_OBJECT:
                {
                    const std::vector<IDataPtr>& vec = *reinterpret_cast<const std::vector<IDataPtr>*>(pBase + field.m_nOffset);
                    buf.writeUInt32(static_cast<r_uint32>(vec.size()));
                    for (const IDataPtr& p : vec)
                    {
                        if (p) p->serialize(buf);
                    }
                }
                break;
            default: break;
            }
            break;
        case tku::TYPE_ID_MAP:
            switch (field.m_nValTypeID)
            {
            case tku::TYPE_ID_DOUBLE:
                {
                    const std::map<string, double>& m = *reinterpret_cast<const std::map<string, double>*>(pBase + field.m_nOffset);
                    buf.writeUInt32(static_cast<r_uint32>(m.size()));
                    for (std::map<string, double>::const_iterator iter = m.begin(); iter != m.end(); ++iter) { buf.writeString(iter->first); buf.writeDouble(iter->second); }
                }
                break;
            case tku::TYPE_ID_INT:
                {
                    const std::map<string, r_int32>& m = *reinterpret_cast<const std::map<string, r_int32>*>(pBase + field.m_nOffset);
                    buf.writeUInt32(static_cast<r_uint32>(m.size()));
                    for (std::map<string, r_int32>::const_iterator iter = m.begin(); iter != m.end(); ++iter) { buf.writeString(iter->first); buf.writeInt32(iter->second); }
                }
                break;
            case tku::TYPE_ID_INT64:
                {
                    const std::map<string, r_int64>& m = *reinterpret_cast<const std::map<string, r_int64>*>(pBase + field.m_nOffset);
                    buf.writeUInt32(static_cast<r_uint32>(m.size()));
                    for (std::map<string, r_int64>::const_iterator iter = m.begin(); iter != m.end(); ++iter) { buf.writeString(iter->first); buf.writeInt64(iter->second); }
                }
                break;
            case tku::TYPE_ID_STRING:
                {
                    const std::map<string, string>& m = *reinterpret_cast<const std::map<string, string>*>(pBase + field.m_nOffset);
                    buf.writeUInt32(static_cast<r_uint32>(m.size()));
                    for (std::map<string, string>::const_iterator iter = m.begin(); iter != m.end(); ++iter) { buf.writeString(iter->first); buf.writeString(iter->second); }
                }
                break;
            case tku::TYPE_ID_BOOL:
                {
                    const std::map<string, bool>& m = *reinterpret_cast<const std::map<string, bool>*>(pBase + field.m_nOffset);
                    buf.writeUInt32(static_cast<r_uint32>(m.size()));
                    for (std::map<string, bool>::const_iterator iter = m.begin(); iter != m.end(); ++iter) { buf.writeString(iter->first); buf.writeBool(iter->second); }
                }
                break;
            case tku::TYPE_ID_OBJECT:
                {
                    const std::map<string, IDataPtr>& m = *reinterpret_cast<const std::map<string, IDataPtr>*>(pBase + field.m_nOffset);
                    buf.writeUInt32(static_cast<r_uint32>(m.size()));
                    for (std::map<string, IDataPtr>::const_iterator iter = m.begin(); iter != m.end(); ++iter) { buf.writeString(iter->first); if (iter->second) iter->second->serialize(buf); }
                }
                break;
            default: break;
            }
            break;
        default: break;
        }
    }

    // 从 buf 读取字段值
    static void readField(tku::ByteBuffer& buf, void* pObj, const tku::ProtoFieldInfo& field, const tku::FieldEntry* schemaEntry)
    {
        char* pBase = static_cast<char*>(pObj);
        switch (field.m_nTypeID)
        {
        case tku::TYPE_ID_BOOL:    *reinterpret_cast<bool*>(pBase + field.m_nOffset) = buf.readBool(); break;
        case tku::TYPE_ID_INT:     *reinterpret_cast<r_int32*>(pBase + field.m_nOffset) = buf.readInt32(); break;
        case tku::TYPE_ID_INT8:    *reinterpret_cast<r_int8*>(pBase + field.m_nOffset) = static_cast<r_int8>(buf.readUInt8()); break;
        case tku::TYPE_ID_UINT8:   *reinterpret_cast<r_uint8*>(pBase + field.m_nOffset) = buf.readUInt8(); break;
        case tku::TYPE_ID_INT16:   *reinterpret_cast<r_int16*>(pBase + field.m_nOffset) = static_cast<r_int16>(buf.readUInt16()); break;
        case tku::TYPE_ID_UINT16:  *reinterpret_cast<r_uint16*>(pBase + field.m_nOffset) = buf.readUInt16(); break;
        case tku::TYPE_ID_INT32:   *reinterpret_cast<r_int32*>(pBase + field.m_nOffset) = buf.readInt32(); break;
        case tku::TYPE_ID_UINT32:  *reinterpret_cast<r_uint32*>(pBase + field.m_nOffset) = buf.readUInt32(); break;
        case tku::TYPE_ID_INT64:   *reinterpret_cast<r_int64*>(pBase + field.m_nOffset) = buf.readInt64(); break;
        case tku::TYPE_ID_UINT64:  *reinterpret_cast<r_uint64*>(pBase + field.m_nOffset) = buf.readUInt64(); break;
        case tku::TYPE_ID_DOUBLE:  *reinterpret_cast<double*>(pBase + field.m_nOffset) = buf.readDouble(); break;
        case tku::TYPE_ID_CHAR:    *reinterpret_cast<char*>(pBase + field.m_nOffset) = buf.readChar(); break;
        case tku::TYPE_ID_STRING:  *reinterpret_cast<std::string*>(pBase + field.m_nOffset) = buf.readString(); break;
        case tku::TYPE_ID_OBJECT:
            {
                IData* p = reinterpret_cast<IData*>(pBase + field.m_nOffset);
                if (schemaEntry && schemaEntry->m_ptrSubCtx)
                {
                    schemaEntry->m_ptrSubCtx->m_nCurLevel = 0;
                    p->deserialize(buf, *schemaEntry->m_ptrSubCtx);
                }
            }
            break;
        case tku::TYPE_ID_PTR:
            {
                IDataPtr* pp = reinterpret_cast<IDataPtr*>(pBase + field.m_nOffset);
                if (schemaEntry && schemaEntry->m_ptrSubCtx)
                {
                    schemaEntry->m_ptrSubCtx->m_nCurLevel = 0;
                    IDataPtr p = static_cast<const IData*>(pObj)->createInstance();
                    if (p)
                    {
                        p->deserialize(buf, *schemaEntry->m_ptrSubCtx);
                        *pp = p;
                    }
                    else
                        tku::skipObject(buf, *schemaEntry->m_ptrSubCtx);
                }
            }
            break;
        case tku::TYPE_ID_VECTOR:
        case tku::TYPE_ID_SET:
            switch (field.m_nElemTypeID)
            {
            case tku::TYPE_ID_DOUBLE:
                {
                    std::vector<double>& vec = *reinterpret_cast<std::vector<double>*>(pBase + field.m_nOffset);
                    r_uint32 nCount = buf.readUInt32();
                    vec.clear();
                    vec.reserve(nCount);
                    for (r_uint32 nI = 0; nI < nCount && buf.good(); ++nI)
                        vec.push_back(buf.readDouble());
                }
                break;
            case tku::TYPE_ID_INT:
                {
                    std::vector<r_int32>& vec = *reinterpret_cast<std::vector<r_int32>*>(pBase + field.m_nOffset);
                    r_uint32 nCount = buf.readUInt32();
                    vec.clear();
                    vec.reserve(nCount);
                    for (r_uint32 nI = 0; nI < nCount && buf.good(); ++nI)
                        vec.push_back(buf.readInt32());
                }
                break;
            case tku::TYPE_ID_INT64:
                {
                    std::vector<r_int64>& vec = *reinterpret_cast<std::vector<r_int64>*>(pBase + field.m_nOffset);
                    r_uint32 nCount = buf.readUInt32();
                    vec.clear();
                    vec.reserve(nCount);
                    for (r_uint32 nI = 0; nI < nCount && buf.good(); ++nI)
                        vec.push_back(buf.readInt64());
                }
                break;
            case tku::TYPE_ID_STRING:
                {
                    std::vector<std::string>& vec = *reinterpret_cast<std::vector<std::string>*>(pBase + field.m_nOffset);
                    r_uint32 nCount = buf.readUInt32();
                    vec.clear();
                    vec.reserve(nCount);
                    for (r_uint32 nI = 0; nI < nCount && buf.good(); ++nI)
                        vec.push_back(buf.readString());
                }
                break;
            case tku::TYPE_ID_BOOL:
                {
                    std::vector<bool>& vec = *reinterpret_cast<std::vector<bool>*>(pBase + field.m_nOffset);
                    r_uint32 nCount = buf.readUInt32();
                    vec.clear();
                    vec.resize(nCount);
                    for (r_uint32 nI = 0; nI < nCount && buf.good(); ++nI)
                        vec[nI] = buf.readBool();
                }
                break;
            case tku::TYPE_ID_OBJECT:
                {
                    // vector<IDataPtr> 反序列化：用 createInstance() 创建元素
                    std::vector<IDataPtr>& vec = *reinterpret_cast<std::vector<IDataPtr>*>(pBase + field.m_nOffset);
                    r_uint32 nCount = buf.readUInt32();
                    vec.clear();
                    vec.reserve(nCount);
                    if (schemaEntry && schemaEntry->m_ptrSubCtx)
                    {
                        for (r_uint32 nI = 0; nI < nCount && buf.good(); ++nI)
                        {
                            IDataPtr ptrElem = pObj ? static_cast<const IData*>(pObj)->createInstance() : nullptr;
                            if (ptrElem)
                            {
                                schemaEntry->m_ptrSubCtx->m_nCurLevel = 0;
                                ptrElem->deserialize(buf, *schemaEntry->m_ptrSubCtx);
                            }
                            else
                                tku::skipObject(buf, *schemaEntry->m_ptrSubCtx);
                            vec.push_back(ptrElem);
                        }
                    }
                }
                break;
            default: break;
            }
            break;
        case tku::TYPE_ID_MAP:
            switch (field.m_nValTypeID)
            {
            case tku::TYPE_ID_DOUBLE:
                {
                    std::map<string, double>& m = *reinterpret_cast<std::map<string, double>*>(pBase + field.m_nOffset);
                    r_uint32 nCount = buf.readUInt32();
                    m.clear();
                    for (r_uint32 nI = 0; nI < nCount && buf.good(); ++nI)
                    {
                        string strK = buf.readString();
                        m[strK] = buf.readDouble();
                    }
                }
                break;
            case tku::TYPE_ID_INT:
                {
                    std::map<string, r_int32>& m = *reinterpret_cast<std::map<string, r_int32>*>(pBase + field.m_nOffset);
                    r_uint32 nCount = buf.readUInt32();
                    m.clear();
                    for (r_uint32 nI = 0; nI < nCount && buf.good(); ++nI)
                    {
                        string strK = buf.readString();
                        m[strK] = buf.readInt32();
                    }
                }
                break;
            case tku::TYPE_ID_INT64:
                {
                    std::map<string, r_int64>& m = *reinterpret_cast<std::map<string, r_int64>*>(pBase + field.m_nOffset);
                    r_uint32 nCount = buf.readUInt32();
                    m.clear();
                    for (r_uint32 nI = 0; nI < nCount && buf.good(); ++nI)
                    {
                        string strK = buf.readString();
                        m[strK] = buf.readInt64();
                    }
                }
                break;
            case tku::TYPE_ID_STRING:
                {
                    std::map<string, string>& m = *reinterpret_cast<std::map<string, string>*>(pBase + field.m_nOffset);
                    r_uint32 nCount = buf.readUInt32();
                    m.clear();
                    for (r_uint32 nI = 0; nI < nCount && buf.good(); ++nI)
                    {
                        string strK = buf.readString();
                        m[strK] = buf.readString();
                    }
                }
                break;
            case tku::TYPE_ID_BOOL:
                {
                    std::map<string, bool>& m = *reinterpret_cast<std::map<string, bool>*>(pBase + field.m_nOffset);
                    r_uint32 nCount = buf.readUInt32();
                    m.clear();
                    for (r_uint32 nI = 0; nI < nCount && buf.good(); ++nI)
                    {
                        string strK = buf.readString();
                        m[strK] = buf.readBool();
                    }
                }
                break;
            case tku::TYPE_ID_OBJECT:
                {
                    std::map<string, IDataPtr>& m = *reinterpret_cast<std::map<string, IDataPtr>*>(pBase + field.m_nOffset);
                    r_uint32 nCount = buf.readUInt32();
                    m.clear();
                    for (r_uint32 nI = 0; nI < nCount && buf.good(); ++nI)
                    {
                        string strK = buf.readString();
                        IDataPtr ptrV = static_cast<const IData*>(pObj)->createInstance();
                        if (ptrV && schemaEntry && schemaEntry->m_ptrSubCtx)
                        {
                            schemaEntry->m_ptrSubCtx->m_nCurLevel = 0;
                            ptrV->deserialize(buf, *schemaEntry->m_ptrSubCtx);
                        }
                        else if (schemaEntry && schemaEntry->m_ptrSubCtx)
                            tku::skipObject(buf, *schemaEntry->m_ptrSubCtx);
                        m[strK] = ptrV;
                    }
                }
                break;
            default: break;
            }
            break;
        default: break;
        }
    }

    // 按 fieldID 在继承链中查找字段元信息
    static const tku::ProtoFieldInfo* findFieldMeta(const std::vector<tku::ProtoLevel>& protoLevels, r_uint32 fieldID)
    {
        for (const tku::ProtoLevel& level : protoLevels)
        {
            for (size_t nI = 0; nI < level.m_nCount; ++nI)
            {
                if (level.m_pFields[nI].m_nFieldID == fieldID)
                    return &level.m_pFields[nI];
            }
        }
        return nullptr;
    }

    // ---- IData 构造/析构 ----

    IData::IData()
    {
    }

    IData::IData(const IData& right)
    {
        (void)right;
    }

    IData::~IData()
    {
    }

    // ---- 按 fieldID 赋值（模板驱动，宏展开生成各类型 set 方法） ----

    template<typename T>
    static void assignField(void* pObj, const std::vector<tku::ProtoLevel>& protoLevels,
                            r_uint32 fieldID, r_uint8 expectedTypeID, const T& value)
    {
        char* pBase = static_cast<char*>(pObj);
        for (const tku::ProtoLevel& level : protoLevels)
        {
            for (size_t nI = 0; nI < level.m_nCount; ++nI)
            {
                const tku::ProtoFieldInfo& field = level.m_pFields[nI];
                if (field.m_nFieldID == fieldID && field.m_nTypeID == expectedTypeID)
                {
                    *reinterpret_cast<T*>(pBase + field.m_nOffset) = value;
                    return;
                }
            }
        }
    }

#define IMPLEMENT_SETTER(name, type, typeIdConst) \
    void IData::set##name(r_uint32 fieldID, const type& value) \
    { \
        assignField(this, getProtoLevels(), fieldID, typeIdConst, value); \
    }

    IMPLEMENT_SETTER(Char,   char,     tku::TYPE_ID_CHAR)
    IMPLEMENT_SETTER(Bool,   bool,     tku::TYPE_ID_BOOL)
    IMPLEMENT_SETTER(String, string,   tku::TYPE_ID_STRING)
    IMPLEMENT_SETTER(Int,    r_int32,      tku::TYPE_ID_INT)
    IMPLEMENT_SETTER(Int64,  r_int64,  tku::TYPE_ID_INT64)
    IMPLEMENT_SETTER(UInt64, r_uint64, tku::TYPE_ID_UINT64)
    IMPLEMENT_SETTER(Double, double,   tku::TYPE_ID_DOUBLE)

#undef IMPLEMENT_SETTER

    // ---- 拷贝/克隆 ----

    // 浅拷贝字段：定长 memcpy，string 赋值，OBJECT 递归浅拷贝，PTR 拷贝指针值
    static void copyFieldsShallow(IData* pDst, const IData* pSrc)
    {
        std::vector<tku::ProtoLevel> protoLevels = pSrc->getProtoLevels();
        const char* src = reinterpret_cast<const char*>(pSrc);
        char*       dst = reinterpret_cast<char*>(pDst);
        for (const tku::ProtoLevel& level : protoLevels)
        {
            for (size_t nI = 0; nI < level.m_nCount; ++nI)
            {
                const tku::ProtoFieldInfo& field = level.m_pFields[nI];
                r_uint8 nSz = tku::typeSize(field.m_nTypeID);
                if (nSz > 0)
                {
                    std::memcpy(dst + field.m_nOffset, src + field.m_nOffset, nSz);
                    continue;
                }
                switch (field.m_nTypeID)
                {
                case tku::TYPE_ID_STRING:
                    *reinterpret_cast<string*>(dst + field.m_nOffset) = *reinterpret_cast<const string*>(src + field.m_nOffset);
                    break;
                case tku::TYPE_ID_OBJECT:
                    copyFieldsShallow(reinterpret_cast<IData*>(dst + field.m_nOffset),
                                      reinterpret_cast<const IData*>(src + field.m_nOffset));
                    break;
                case tku::TYPE_ID_PTR:
                    *reinterpret_cast<IDataPtr*>(dst + field.m_nOffset) = *reinterpret_cast<const IDataPtr*>(src + field.m_nOffset);
                    break;
                case tku::TYPE_ID_VECTOR:
                case tku::TYPE_ID_SET:
                    switch (field.m_nElemTypeID)
                    {
                    case tku::TYPE_ID_DOUBLE:  *reinterpret_cast<std::vector<double>*>(dst + field.m_nOffset)    = *reinterpret_cast<const std::vector<double>*>(src + field.m_nOffset);    break;
                    case tku::TYPE_ID_INT:     *reinterpret_cast<std::vector<r_int32>*>(dst + field.m_nOffset)       = *reinterpret_cast<const std::vector<r_int32>*>(src + field.m_nOffset);       break;
                    case tku::TYPE_ID_INT64:   *reinterpret_cast<std::vector<r_int64>*>(dst + field.m_nOffset)  = *reinterpret_cast<const std::vector<r_int64>*>(src + field.m_nOffset);  break;
                    case tku::TYPE_ID_STRING:  *reinterpret_cast<std::vector<string>*>(dst + field.m_nOffset)   = *reinterpret_cast<const std::vector<string>*>(src + field.m_nOffset);   break;
                    case tku::TYPE_ID_BOOL:    *reinterpret_cast<std::vector<bool>*>(dst + field.m_nOffset)     = *reinterpret_cast<const std::vector<bool>*>(src + field.m_nOffset);     break;
                    case tku::TYPE_ID_OBJECT:  *reinterpret_cast<std::vector<IDataPtr>*>(dst + field.m_nOffset) = *reinterpret_cast<const std::vector<IDataPtr>*>(src + field.m_nOffset); break;
                    default: break;
                    }
                    break;
                case tku::TYPE_ID_MAP:
                    switch (field.m_nValTypeID)
                    {
                    case tku::TYPE_ID_DOUBLE:  *reinterpret_cast<std::map<string, double>*>(dst + field.m_nOffset)    = *reinterpret_cast<const std::map<string, double>*>(src + field.m_nOffset);    break;
                    case tku::TYPE_ID_INT:     *reinterpret_cast<std::map<string, r_int32>*>(dst + field.m_nOffset)       = *reinterpret_cast<const std::map<string, r_int32>*>(src + field.m_nOffset);       break;
                    case tku::TYPE_ID_INT64:   *reinterpret_cast<std::map<string, r_int64>*>(dst + field.m_nOffset)  = *reinterpret_cast<const std::map<string, r_int64>*>(src + field.m_nOffset);  break;
                    case tku::TYPE_ID_STRING:  *reinterpret_cast<std::map<string, string>*>(dst + field.m_nOffset)   = *reinterpret_cast<const std::map<string, string>*>(src + field.m_nOffset);   break;
                    case tku::TYPE_ID_BOOL:    *reinterpret_cast<std::map<string, bool>*>(dst + field.m_nOffset)     = *reinterpret_cast<const std::map<string, bool>*>(src + field.m_nOffset);     break;
                    case tku::TYPE_ID_OBJECT:  *reinterpret_cast<std::map<string, IDataPtr>*>(dst + field.m_nOffset) = *reinterpret_cast<const std::map<string, IDataPtr>*>(src + field.m_nOffset); break;
                    default: break;
                    }
                    break;
                default: break;
                }
            }
        }
    }

    // 深拷贝字段：与浅拷贝相同，但 PTR 克隆指向对象，VECTOR<OBJECT> 递归克隆元素
    static void copyFieldsDeep(IData* pDst, const IData* pSrc)
    {
        std::vector<tku::ProtoLevel> protoLevels = pSrc->getProtoLevels();
        const char* src = reinterpret_cast<const char*>(pSrc);
        char*       dst = reinterpret_cast<char*>(pDst);
        for (const tku::ProtoLevel& level : protoLevels)
        {
            for (size_t nI = 0; nI < level.m_nCount; ++nI)
            {
                const tku::ProtoFieldInfo& field = level.m_pFields[nI];
                r_uint8 nSz = tku::typeSize(field.m_nTypeID);
                if (nSz > 0)
                {
                    std::memcpy(dst + field.m_nOffset, src + field.m_nOffset, nSz);
                    continue;
                }
                switch (field.m_nTypeID)
                {
                case tku::TYPE_ID_STRING:
                    *reinterpret_cast<string*>(dst + field.m_nOffset) = *reinterpret_cast<const string*>(src + field.m_nOffset);
                    break;
                case tku::TYPE_ID_OBJECT:
                    copyFieldsDeep(reinterpret_cast<IData*>(dst + field.m_nOffset),
                                   reinterpret_cast<const IData*>(src + field.m_nOffset));
                    break;
                case tku::TYPE_ID_PTR:
                    {
                        const IDataPtr& ptrSrc = *reinterpret_cast<const IDataPtr*>(src + field.m_nOffset);
                        *reinterpret_cast<IDataPtr*>(dst + field.m_nOffset) = ptrSrc ? ptrSrc->clone() : nullptr;
                    }
                    break;
                case tku::TYPE_ID_VECTOR:
                case tku::TYPE_ID_SET:
                    switch (field.m_nElemTypeID)
                    {
                    case tku::TYPE_ID_DOUBLE:  *reinterpret_cast<std::vector<double>*>(dst + field.m_nOffset)    = *reinterpret_cast<const std::vector<double>*>(src + field.m_nOffset);    break;
                    case tku::TYPE_ID_INT:     *reinterpret_cast<std::vector<r_int32>*>(dst + field.m_nOffset)       = *reinterpret_cast<const std::vector<r_int32>*>(src + field.m_nOffset);       break;
                    case tku::TYPE_ID_INT64:   *reinterpret_cast<std::vector<r_int64>*>(dst + field.m_nOffset)  = *reinterpret_cast<const std::vector<r_int64>*>(src + field.m_nOffset);  break;
                    case tku::TYPE_ID_STRING:  *reinterpret_cast<std::vector<string>*>(dst + field.m_nOffset)   = *reinterpret_cast<const std::vector<string>*>(src + field.m_nOffset);   break;
                    case tku::TYPE_ID_BOOL:    *reinterpret_cast<std::vector<bool>*>(dst + field.m_nOffset)     = *reinterpret_cast<const std::vector<bool>*>(src + field.m_nOffset);     break;
                    case tku::TYPE_ID_OBJECT:
                        {
                            const std::vector<IDataPtr>& srcVec = *reinterpret_cast<const std::vector<IDataPtr>*>(src + field.m_nOffset);
                            std::vector<IDataPtr>& dstVec = *reinterpret_cast<std::vector<IDataPtr>*>(dst + field.m_nOffset);
                            dstVec.clear();
                            dstVec.reserve(srcVec.size());
                            for (const IDataPtr& p : srcVec)
                                dstVec.push_back(p ? p->clone() : nullptr);
                        }
                        break;
                    default: break;
                    }
                    break;
                case tku::TYPE_ID_MAP:
                    switch (field.m_nValTypeID)
                    {
                    case tku::TYPE_ID_DOUBLE:  *reinterpret_cast<std::map<string, double>*>(dst + field.m_nOffset)    = *reinterpret_cast<const std::map<string, double>*>(src + field.m_nOffset);    break;
                    case tku::TYPE_ID_INT:     *reinterpret_cast<std::map<string, r_int32>*>(dst + field.m_nOffset)       = *reinterpret_cast<const std::map<string, r_int32>*>(src + field.m_nOffset);       break;
                    case tku::TYPE_ID_INT64:   *reinterpret_cast<std::map<string, r_int64>*>(dst + field.m_nOffset)  = *reinterpret_cast<const std::map<string, r_int64>*>(src + field.m_nOffset);  break;
                    case tku::TYPE_ID_STRING:  *reinterpret_cast<std::map<string, string>*>(dst + field.m_nOffset)   = *reinterpret_cast<const std::map<string, string>*>(src + field.m_nOffset);   break;
                    case tku::TYPE_ID_BOOL:    *reinterpret_cast<std::map<string, bool>*>(dst + field.m_nOffset)     = *reinterpret_cast<const std::map<string, bool>*>(src + field.m_nOffset);     break;
                    case tku::TYPE_ID_OBJECT:
                        {
                            const std::map<string, IDataPtr>& srcMap = *reinterpret_cast<const std::map<string, IDataPtr>*>(src + field.m_nOffset);
                            std::map<string, IDataPtr>& dstMap = *reinterpret_cast<std::map<string, IDataPtr>*>(dst + field.m_nOffset);
                            dstMap.clear();
                            for (std::map<string, IDataPtr>::const_iterator iter = srcMap.begin(); iter != srcMap.end(); ++iter)
                                dstMap[iter->first] = iter->second ? iter->second->clone() : nullptr;
                        }
                        break;
                    default: break;
                    }
                    break;
                default: break;
                }
            }
        }
    }

    IDataPtr IData::copy() const
    {
        IDataPtr p = createInstance();
        if (p)
            copyFieldsShallow(p.get(), this);
        return p;
    }

    IDataPtr IData::clone() const
    {
        IDataPtr p = createInstance();
        if (p)
            copyFieldsDeep(p.get(), this);
        return p;
    }

    // ---- 泛型序列化 ----

    void IData::serialize(tku::ByteBuffer& buf) const
    {
        std::vector<tku::ProtoLevel> protoLevels = getProtoLevels();
        for (const tku::ProtoLevel& level : protoLevels)
        {
            r_uint8 nFieldCount = static_cast<r_uint8>(level.m_nCount);
            r_uint8 nBitmapBytes = (nFieldCount + 7) / 8;
            r_uint8 nBitmap[32] = {0};
            for (size_t nI = 0; nI < level.m_nCount; ++nI)
            {
                if (fieldHasValue(this, level.m_pFields[nI]))
                    nBitmap[nI / 8] |= static_cast<r_uint8>(1u << (nI % 8));
            }
            buf.writeRaw(nBitmap, nBitmapBytes);
            for (size_t nI = 0; nI < level.m_nCount; ++nI)
            {
                if (nBitmap[nI / 8] & (1u << (nI % 8)))
                    writeField(buf, this, level.m_pFields[nI]);
            }
        }
    }

    bool IData::deserialize(tku::ByteBuffer& buf, const tku::SchemaContext& ctx)
    {
        std::vector<tku::ProtoLevel> protoLevels = getProtoLevels();
        for (size_t nLevelIdx = 0; nLevelIdx < protoLevels.size() && ctx.m_nCurLevel < ctx.m_levels.size(); ++nLevelIdx)
        {
            const tku::ProtoLevel& codeLevel   = protoLevels[nLevelIdx];
            const tku::LevelMapping& schemaLevel = ctx.m_levels[ctx.m_nCurLevel++];
            r_uint8 nBitmapBytes = (schemaLevel.m_nFieldCount + 7) / 8;
            r_uint8 nBitmap[32] = {0};
            for (r_uint8 nB = 0; nB < nBitmapBytes && nB < 32; ++nB)
                nBitmap[nB] = buf.readUInt8();
            for (r_uint8 nFieldIdx = 0; nFieldIdx < schemaLevel.m_nFieldCount && buf.good(); ++nFieldIdx)
            {
                if (!(nBitmap[nFieldIdx / 8] & (1u << (nFieldIdx % 8))))
                    continue;
                const tku::FieldEntry& schemaEntry = schemaLevel.m_entries[nFieldIdx];
                // 在代码字段表中查找匹配的 fieldID
                const tku::ProtoFieldInfo* fieldMeta = nullptr;
                for (size_t nCodeIdx = 0; nCodeIdx < codeLevel.m_nCount; ++nCodeIdx)
                {
                    if (codeLevel.m_pFields[nCodeIdx].m_nFieldID == schemaEntry.m_nFieldID)
                    {
                        fieldMeta = &codeLevel.m_pFields[nCodeIdx];
                        break;
                    }
                }
                if (!fieldMeta || fieldMeta->m_nTypeID != schemaEntry.m_nSchemaTypeID)
                {
                    tku::skipField(buf, schemaEntry);
                    continue;
                }
                readField(buf, this, *fieldMeta, &schemaEntry);
            }
        }
        return buf.good();
    }

    bool IData::getFieldValue(r_uint32 fieldID, tku::ByteBuffer& buf) const
    {
        std::vector<tku::ProtoLevel> protoLevels = getProtoLevels();
        const tku::ProtoFieldInfo* fieldMeta = findFieldMeta(protoLevels, fieldID);
        if (!fieldMeta)
            return false;
        writeField(buf, this, *fieldMeta);
        return true;
    }

    // ---- 按 fieldID 取值 ----

    double IData::getDouble(r_uint32 fieldID) const
    {
        std::vector<tku::ProtoLevel> protoLevels = getProtoLevels();
        const char* pBase = reinterpret_cast<const char*>(this);
        for (const tku::ProtoLevel& level : protoLevels)
        {
            for (size_t nI = 0; nI < level.m_nCount; ++nI)
            {
                const tku::ProtoFieldInfo& field = level.m_pFields[nI];
                if (field.m_nFieldID != fieldID)
                    continue;
                switch (field.m_nTypeID)
                {
                case tku::TYPE_ID_DOUBLE:  return *reinterpret_cast<const double*>(pBase + field.m_nOffset);
                case tku::TYPE_ID_INT:     return static_cast<double>(*reinterpret_cast<const r_int32*>(pBase + field.m_nOffset));
                case tku::TYPE_ID_INT64:   return static_cast<double>(*reinterpret_cast<const r_int64*>(pBase + field.m_nOffset));
                case tku::TYPE_ID_UINT64:  return static_cast<double>(*reinterpret_cast<const r_uint64*>(pBase + field.m_nOffset));
                default: return tku::invalidValue<double>();
                }
            }
        }
        return tku::invalidValue<double>();
    }

    r_int32 IData::getInt(r_uint32 fieldID) const
    {
        std::vector<tku::ProtoLevel> protoLevels = getProtoLevels();
        const char* pBase = reinterpret_cast<const char*>(this);
        for (const tku::ProtoLevel& level : protoLevels)
        {
            for (size_t nI = 0; nI < level.m_nCount; ++nI)
            {
                const tku::ProtoFieldInfo& field = level.m_pFields[nI];
                if (field.m_nFieldID != fieldID)
                    continue;
                switch (field.m_nTypeID)
                {
                case tku::TYPE_ID_INT:     return *reinterpret_cast<const r_int32*>(pBase + field.m_nOffset);
                case tku::TYPE_ID_INT32:   return static_cast<r_int32>(*reinterpret_cast<const r_int32*>(pBase + field.m_nOffset));
                case tku::TYPE_ID_BOOL:    return *reinterpret_cast<const bool*>(pBase + field.m_nOffset) ? 1 : 0;
                case tku::TYPE_ID_INT8:    return static_cast<r_int32>(*reinterpret_cast<const r_int8*>(pBase + field.m_nOffset));
                case tku::TYPE_ID_UINT8:   return static_cast<r_int32>(*reinterpret_cast<const r_uint8*>(pBase + field.m_nOffset));
                case tku::TYPE_ID_INT16:   return static_cast<r_int32>(*reinterpret_cast<const r_int16*>(pBase + field.m_nOffset));
                case tku::TYPE_ID_UINT16:  return static_cast<r_int32>(*reinterpret_cast<const r_uint16*>(pBase + field.m_nOffset));
                case tku::TYPE_ID_DOUBLE:  return static_cast<r_int32>(*reinterpret_cast<const double*>(pBase + field.m_nOffset));
                default: return tku::invalidValue<r_int32>();
                }
            }
        }
        return tku::invalidValue<r_int32>();
    }

    r_int64 IData::getInt64(r_uint32 fieldID) const
    {
        std::vector<tku::ProtoLevel> protoLevels = getProtoLevels();
        const char* pBase = reinterpret_cast<const char*>(this);
        for (const tku::ProtoLevel& level : protoLevels)
        {
            for (size_t nI = 0; nI < level.m_nCount; ++nI)
            {
                const tku::ProtoFieldInfo& field = level.m_pFields[nI];
                if (field.m_nFieldID != fieldID)
                    continue;
                switch (field.m_nTypeID)
                {
                case tku::TYPE_ID_INT64:   return *reinterpret_cast<const r_int64*>(pBase + field.m_nOffset);
                case tku::TYPE_ID_INT:     return static_cast<r_int64>(*reinterpret_cast<const r_int32*>(pBase + field.m_nOffset));
                case tku::TYPE_ID_INT32:   return static_cast<r_int64>(*reinterpret_cast<const r_int32*>(pBase + field.m_nOffset));
                default: return tku::invalidValue<r_int64>();
                }
            }
        }
        return tku::invalidValue<r_int64>();
    }

    r_uint64 IData::getUInt64(r_uint32 fieldID) const
    {
        std::vector<tku::ProtoLevel> protoLevels = getProtoLevels();
        const char* pBase = reinterpret_cast<const char*>(this);
        for (const tku::ProtoLevel& level : protoLevels)
        {
            for (size_t nI = 0; nI < level.m_nCount; ++nI)
            {
                const tku::ProtoFieldInfo& field = level.m_pFields[nI];
                if (field.m_nFieldID != fieldID)
                    continue;
                switch (field.m_nTypeID)
                {
                case tku::TYPE_ID_UINT64:  return *reinterpret_cast<const r_uint64*>(pBase + field.m_nOffset);
                case tku::TYPE_ID_UINT32:  return static_cast<r_uint64>(*reinterpret_cast<const r_uint32*>(pBase + field.m_nOffset));
                default: return tku::invalidValue<r_uint64>();
                }
            }
        }
        return tku::invalidValue<r_uint64>();
    }

    bool IData::getBool(r_uint32 fieldID) const
    {
        std::vector<tku::ProtoLevel> protoLevels = getProtoLevels();
        const char* pBase = reinterpret_cast<const char*>(this);
        for (const tku::ProtoLevel& level : protoLevels)
        {
            for (size_t nI = 0; nI < level.m_nCount; ++nI)
            {
                const tku::ProtoFieldInfo& field = level.m_pFields[nI];
                if (field.m_nFieldID != fieldID)
                    continue;
                if (field.m_nTypeID == tku::TYPE_ID_BOOL)
                    return *reinterpret_cast<const bool*>(pBase + field.m_nOffset);
            }
        }
        return false;
    }

    char IData::getChar(r_uint32 fieldID) const
    {
        std::vector<tku::ProtoLevel> protoLevels = getProtoLevels();
        const char* pBase = reinterpret_cast<const char*>(this);
        for (const tku::ProtoLevel& level : protoLevels)
        {
            for (size_t nI = 0; nI < level.m_nCount; ++nI)
            {
                const tku::ProtoFieldInfo& field = level.m_pFields[nI];
                if (field.m_nFieldID != fieldID)
                    continue;
                if (field.m_nTypeID == tku::TYPE_ID_CHAR)
                    return *reinterpret_cast<const char*>(pBase + field.m_nOffset);
            }
        }
        return 0;
    }

    string IData::getString(r_uint32 fieldID) const
    {
        std::vector<tku::ProtoLevel> protoLevels = getProtoLevels();
        const char* pBase = reinterpret_cast<const char*>(this);
        for (const tku::ProtoLevel& level : protoLevels)
        {
            for (size_t nI = 0; nI < level.m_nCount; ++nI)
            {
                const tku::ProtoFieldInfo& field = level.m_pFields[nI];
                if (field.m_nFieldID != fieldID)
                    continue;
                if (field.m_nTypeID == tku::TYPE_ID_STRING)
                    return *reinterpret_cast<const std::string*>(pBase + field.m_nOffset);
            }
        }
        return string();
    }

    // ---- 服务器传输 ----

    // 从实例构建 SchemaContext（用于紧凑模式反序列化）
    static void buildSchemaContext(const IData* obj, tku::SchemaContext& ctx)
    {
        std::vector<tku::ProtoLevel> protoLevels = obj->getProtoLevels();
        for (const tku::ProtoLevel& level : protoLevels)
        {
            tku::LevelMapping lvl;
            lvl.m_nClassID    = level.m_nClassID;
            lvl.m_nFieldCount = static_cast<r_uint8>(level.m_nCount);
            for (size_t nI = 0; nI < level.m_nCount; ++nI)
            {
                const tku::ProtoFieldInfo& field = level.m_pFields[nI];
                tku::FieldEntry entry;
                entry.m_nFieldID      = field.m_nFieldID;
                entry.m_nSchemaTypeID = field.m_nTypeID;
                entry.m_nCodeTypeID   = field.m_nTypeID;
                entry.m_nElemTypeID   = field.m_nElemTypeID;
                entry.m_nKeyTypeID    = field.m_nKeyTypeID;
                entry.m_nValTypeID    = field.m_nValTypeID;
                // OBJECT 字段：从嵌入对象递归构建嵌套 schema
                if (field.m_nTypeID == tku::TYPE_ID_OBJECT)
                {
                    const IData* pSub = reinterpret_cast<const IData*>(reinterpret_cast<const char*>(obj) + field.m_nOffset);
                    entry.m_ptrSubCtx = std::make_shared<tku::SchemaContext>();
                    buildSchemaContext(pSub, *entry.m_ptrSubCtx);
                }
                // VECTOR/SET<OBJECT>：从首个元素构建嵌套 schema（空向量写空 schema）
                else if ((field.m_nTypeID == tku::TYPE_ID_VECTOR || field.m_nTypeID == tku::TYPE_ID_SET)
                         && field.m_nElemTypeID == tku::TYPE_ID_OBJECT)
                {
                    const std::vector<IDataPtr>& vec = *reinterpret_cast<const std::vector<IDataPtr>*>(
                        reinterpret_cast<const char*>(obj) + field.m_nOffset);
                    if (!vec.empty() && vec[0])
                    {
                        entry.m_ptrSubCtx = std::make_shared<tku::SchemaContext>();
                        buildSchemaContext(vec[0].get(), *entry.m_ptrSubCtx);
                    }
                }
                // MAP<OBJECT>：从首个 value 元素构建嵌套 schema
                else if (field.m_nTypeID == tku::TYPE_ID_MAP && field.m_nValTypeID == tku::TYPE_ID_OBJECT)
                {
                    const std::map<string, IDataPtr>& m = *reinterpret_cast<const std::map<string, IDataPtr>*>(
                        reinterpret_cast<const char*>(obj) + field.m_nOffset);
                    if (!m.empty() && m.begin()->second)
                    {
                        entry.m_ptrSubCtx = std::make_shared<tku::SchemaContext>();
                        buildSchemaContext(m.begin()->second.get(), *entry.m_ptrSubCtx);
                    }
                }
                lvl.m_entries.push_back(entry);
            }
            ctx.m_levels.push_back(lvl);
        }
    }

    // 从实例写 Schema 包头（处理嵌套 OBJECT / VECTOR<OBJECT>）
    static void writeSchemaFromInstance(const IData* obj, tku::ByteBuffer& buf)
    {
        std::vector<tku::ProtoLevel> protoLevels = obj->getProtoLevels();
        buf.writeUInt8(static_cast<r_uint8>(protoLevels.size()));
        for (const tku::ProtoLevel& level : protoLevels)
        {
            buf.writeUInt32(level.m_nClassID);
            buf.writeUInt8(static_cast<r_uint8>(level.m_nCount));
            for (size_t nI = 0; nI < level.m_nCount; ++nI)
            {
                const tku::ProtoFieldInfo& field = level.m_pFields[nI];
                buf.writeUInt32(field.m_nFieldID);
                buf.writeUInt8(field.m_nTypeID);
                if (field.m_nTypeID == tku::TYPE_ID_OBJECT)
                {
                    const IData* pSub = reinterpret_cast<const IData*>(
                        reinterpret_cast<const char*>(obj) + field.m_nOffset);
                    writeSchemaFromInstance(pSub, buf);
                }
                else if (field.m_nTypeID == tku::TYPE_ID_VECTOR || field.m_nTypeID == tku::TYPE_ID_SET)
                {
                    buf.writeUInt8(field.m_nElemTypeID);
                    if (field.m_nElemTypeID == tku::TYPE_ID_OBJECT)
                    {
                        const std::vector<IDataPtr>& vec = *reinterpret_cast<const std::vector<IDataPtr>*>(
                            reinterpret_cast<const char*>(obj) + field.m_nOffset);
                        if (!vec.empty() && vec[0])
                            writeSchemaFromInstance(vec[0].get(), buf);
                        else
                            buf.writeUInt8(0);
                    }
                }
                else if (field.m_nTypeID == tku::TYPE_ID_MAP)
                {
                    buf.writeUInt8(field.m_nKeyTypeID);
                    buf.writeUInt8(field.m_nValTypeID);
                    if (field.m_nValTypeID == tku::TYPE_ID_OBJECT)
                    {
                        const std::map<string, IDataPtr>& m = *reinterpret_cast<const std::map<string, IDataPtr>*>(
                            reinterpret_cast<const char*>(obj) + field.m_nOffset);
                        if (!m.empty() && m.begin()->second)
                            writeSchemaFromInstance(m.begin()->second.get(), buf);
                        else
                            buf.writeUInt8(0);
                    }
                }
            }
        }
    }

    void IData::serializeMessage(tku::ByteBuffer& buf) const
    {
        writeSchemaFromInstance(this, buf);
        serialize(buf);
    }

    bool IData::deserializeMessage(tku::ByteBuffer& buf)
    {
        tku::SchemaContext ctx;
        tku::readRawSchema(buf, ctx);
        return deserialize(buf, ctx);
    }

    void IData::serializeCompact(tku::ByteBuffer& buf) const
    {
        serialize(buf);
    }

    bool IData::deserializeCompact(tku::ByteBuffer& buf)
    {
        tku::SchemaContext ctx;
        buildSchemaContext(this, ctx);
        return deserialize(buf, ctx);
    }
}
