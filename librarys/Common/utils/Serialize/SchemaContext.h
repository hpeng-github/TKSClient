/****************************************************************************
 *  @brief  ：序列化 Schema 上下文 — 字段映射 + 跳过逻辑
 *  @author  hxp
 *  @date   : 2025.12.01
 *  @notices：header-only，tku:: 命名空间
 ****************************************************************************/

#ifndef __TKU_SERIALIZE_SCHEMACONTEXT_H__
#define __TKU_SERIALIZE_SCHEMACONTEXT_H__

#include <vector>
#include <memory>
#include <cstddef>
#include <utils/Func/CTypes.h>
#include <utils/Serialize/ByteBuffer.h>

namespace tku
{
    struct SchemaContext;  // 前向声明（FieldEntry 中使用 shared_ptr<SchemaContext>）

    // ---- 编译期字段元信息（生成器填充，含内存偏移量） ----
    struct ProtoFieldInfo
    {
        ProtoFieldInfo(r_uint32 fieldID = 0, r_uint16 offset = 0, r_uint8 typeID = TYPE_ID_INVALID,
                       r_uint8 elemTypeID = TYPE_ID_INVALID, r_uint8 keyTypeID = TYPE_ID_INVALID,
                       r_uint8 valTypeID = TYPE_ID_INVALID)
            : m_nFieldID(fieldID)
            , m_nTypeID(typeID)
            , m_nElemTypeID(elemTypeID)
            , m_nKeyTypeID(keyTypeID)
            , m_nValTypeID(valTypeID)
            , m_nOffset(offset)
        {
            
        }

        r_uint32                        m_nFieldID;     // classID * 1000 + fid

        r_uint8                         m_nTypeID;      // TYPE_ID_DOUBLE, TYPE_ID_OBJECT, TYPE_ID_VECTOR, ...
        r_uint8                         m_nElemTypeID;  // VECTOR/SET 元素类型；其他为 INVALID
        r_uint8                         m_nKeyTypeID;   // MAP key 类型；其他为 INVALID
        r_uint8                         m_nValTypeID;   // MAP value 类型；其他为 INVALID
        r_uint16                        m_nOffset;      // offsetof(ClassName, fieldName)
    };

    // 一层继承的字段表指针（指向静态数组）
    struct ProtoLevel
    {
        ProtoLevel(const ProtoFieldInfo* pFields = nullptr, r_uint16 count = 0, r_uint32 classID = 0)
            : m_nCount(count)
            , m_nClassID(classID)
            , m_pFields(pFields)
        {
            
        }

        r_uint16                        m_nCount;
        r_uint32                        m_nClassID;
        const ProtoFieldInfo*           m_pFields;
    };

    // 文件 schema 中的一个字段条目
    struct FieldEntry
    {
        FieldEntry()
            : m_nFieldID(0)
            , m_nCodeIdx(0xFF)
            , m_nSchemaTypeID(TYPE_ID_INVALID)
            , m_nCodeTypeID(TYPE_ID_INVALID)
            , m_nElemTypeID(TYPE_ID_INVALID)
            , m_nKeyTypeID(TYPE_ID_INVALID)
            , m_nValTypeID(TYPE_ID_INVALID)
        {
            
        }

        r_uint32                        m_nFieldID;       // 文件中的 fieldID（classID*1000+fid）

        r_uint8                         m_nCodeIdx;       // 代码中的字段索引，0xFF=已删除/无匹配
        r_uint8                         m_nSchemaTypeID;  // 文件中的类型 ID
        r_uint8                         m_nCodeTypeID;    // 代码中的预期类型 ID
        r_uint8                         m_nElemTypeID;    // VECTOR/SET 元素类型
        r_uint8                         m_nKeyTypeID;     // MAP key 类型
        r_uint8                         m_nValTypeID;     // MAP value 类型
        std::shared_ptr<SchemaContext>  m_ptrSubCtx;      // OBJECT 的嵌套 schema
    };

    // 一层继承的字段映射（对应一个类）
    struct LevelMapping
    {
        LevelMapping()
            : m_nFieldCount(0)
            , m_nClassID(0)
        {
            
        }

        r_uint8                         m_nFieldCount;
        r_uint32                        m_nClassID;      // .tks 中的 id
        std::vector<FieldEntry>         m_entries;
    };

    // 完整 Schema 上下文（继承链各层，base first）
    struct SchemaContext
    {
        SchemaContext()
            : m_nCurLevel(0)
        {
            
        }

        mutable size_t                  m_nCurLevel;     // 反序列化当前层级（mutable，const ref 可改）
        std::vector<LevelMapping>       m_levels;
    };

    // ---- 读取 Schema 包头（原始，不做字段匹配） ----

    inline void readNestedSchema(ByteBuffer& buf, FieldEntry& entry);

    inline void readRawSchema(ByteBuffer& buf, SchemaContext& ctx)
    {
        r_uint8 nLevelCount = buf.readUInt8();
        for (r_uint8 nI = 0; nI < nLevelCount && buf.good(); ++nI)
        {
            LevelMapping lvl;
            lvl.m_nClassID    = buf.readUInt32();
            lvl.m_nFieldCount = buf.readUInt8();
            for (r_uint8 nJ = 0; nJ < lvl.m_nFieldCount && buf.good(); ++nJ)
            {
                FieldEntry entry;
                entry.m_nFieldID      = buf.readUInt32();
                entry.m_nSchemaTypeID = buf.readUInt8();
                readNestedSchema(buf, entry);
                lvl.m_entries.push_back(entry);
            }
            ctx.m_levels.push_back(lvl);
        }
    }

    inline void readNestedSchema(ByteBuffer& buf, FieldEntry& entry)
    {
        if (entry.m_nSchemaTypeID == TYPE_ID_OBJECT)
        {
            entry.m_ptrSubCtx = std::make_shared<SchemaContext>();
            readRawSchema(buf, *entry.m_ptrSubCtx);
        }
        else if (entry.m_nSchemaTypeID == TYPE_ID_VECTOR || entry.m_nSchemaTypeID == TYPE_ID_SET)
        {
            entry.m_nElemTypeID = buf.readUInt8();
            if (entry.m_nElemTypeID == TYPE_ID_OBJECT)
            {
                entry.m_ptrSubCtx = std::make_shared<SchemaContext>();
                readRawSchema(buf, *entry.m_ptrSubCtx);
            }
        }
        else if (entry.m_nSchemaTypeID == TYPE_ID_MAP)
        {
            entry.m_nKeyTypeID = buf.readUInt8();
            entry.m_nValTypeID = buf.readUInt8();
            if (entry.m_nValTypeID == TYPE_ID_OBJECT)
            {
                entry.m_ptrSubCtx = std::make_shared<SchemaContext>();
                readRawSchema(buf, *entry.m_ptrSubCtx);
            }
        }
    }

    // ---- 跳过值（用于字段已删除或类型不匹配时） ----

    inline void skipField(ByteBuffer& buf, const FieldEntry& entry);

    // 跳过一个对象（多层级 bitmap + 字段值）
    inline void skipObject(ByteBuffer& buf, const SchemaContext& ctx)
    {
        for (const LevelMapping& lvl : ctx.m_levels)
        {
            if (!buf.good()) return;
            r_uint8 nBitmapBytes = (lvl.m_nFieldCount + 7) / 8;
            r_uint8 nBitmap[32] = {0};
            for (r_uint8 nB = 0; nB < nBitmapBytes; ++nB)
                nBitmap[nB] = buf.readUInt8();
            for (r_uint8 nF = 0; nF < lvl.m_nFieldCount && buf.good(); ++nF)
            {
                if (nBitmap[nF / 8] & (1u << (nF % 8)))
                    skipField(buf, lvl.m_entries[nF]);
            }
        }
    }

    inline void skipField(ByteBuffer& buf, const FieldEntry& entry)
    {
        if (!buf.good()) return;
        r_uint8 nSz = typeSize(entry.m_nSchemaTypeID);
        if (nSz > 0)
        {
            buf.skip(nSz);
        }
        else if (entry.m_nSchemaTypeID == TYPE_ID_STRING)
        {
            r_uint32 nLen = buf.readUInt32();
            buf.skip(nLen);
        }
        else if (entry.m_nSchemaTypeID == TYPE_ID_OBJECT)
        {
            if (entry.m_ptrSubCtx)
                skipObject(buf, *entry.m_ptrSubCtx);
        }
        else if (entry.m_nSchemaTypeID == TYPE_ID_VECTOR || entry.m_nSchemaTypeID == TYPE_ID_SET)
        {
            r_uint32 nCount = buf.readUInt32();
            for (r_uint32 nI = 0; nI < nCount && buf.good(); ++nI)
            {
                FieldEntry elem;
                elem.m_nSchemaTypeID = entry.m_nElemTypeID;
                elem.m_ptrSubCtx     = entry.m_ptrSubCtx;
                skipField(buf, elem);
            }
        }
        else if (entry.m_nSchemaTypeID == TYPE_ID_MAP)
        {
            r_uint32 nCount = buf.readUInt32();
            for (r_uint32 nI = 0; nI < nCount && buf.good(); ++nI)
            {
                FieldEntry keyEntry;
                keyEntry.m_nSchemaTypeID = entry.m_nKeyTypeID;
                skipField(buf, keyEntry);
                FieldEntry valEntry;
                valEntry.m_nSchemaTypeID = entry.m_nValTypeID;
                valEntry.m_ptrSubCtx     = entry.m_ptrSubCtx;
                skipField(buf, valEntry);
            }
        }
    }
}

#endif // __TKU_SERIALIZE_SCHEMACONTEXT_H__
