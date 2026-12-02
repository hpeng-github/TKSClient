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
#include <utils/Serialize/ByteBuffer.h>
#include <utils/Serialize/SchemaContext.h>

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

        // ---- 类型表：X-macro 驱动 get/set 声明 ----
#define CMD_LIST() \
    CMD(Char,   char,       0)\
    CMD(Bool,   bool,       false)\
    CMD(String, string,     "")\
    CMD(Int,    r_int32,        tku::invalidValue<r_int32>())\
    CMD(Int64,  r_int64,    tku::invalidValue<r_int64>())\
    CMD(UInt64, r_uint64,   tku::invalidValue<r_uint64>())\
    CMD(Double, double,     tku::invalidValue<double>())\

#define CMD(name, type, invalid) \
    type    get##name(r_uint32 fieldID) const; \
    void    set##name(r_uint32 fieldID, const type& value);

        CMD_LIST();
#undef CMD
#undef CMD_LIST

        // ---- 拷贝 ----
        IDataPtr copy() const;   // 浅拷贝（字段+指针值，不复制指向对象）
        IDataPtr clone() const;  // 深拷贝（字段+指针指向的对象递归拷贝）

        // ---- 偏移量寻址序列化（基类泛型实现，子类只需提供 getProtoLevels） ----

        // 返回继承链各层字段表（base first），子类 override 追加自身层
        virtual std::vector<tku::ProtoLevel> getProtoLevels() const { return {}; }

        // 泛型序列化：遍历 getProtoLevels，用 offset+typeID 写 bitmap+值
        void serialize(tku::ByteBuffer& buf) const;
        // 泛型反序列化：遍历 getProtoLevels + SchemaContext，用 offset+typeID 读值
        bool deserialize(tku::ByteBuffer& buf, const tku::SchemaContext& ctx);

        // 按 fieldID 取字段值写入 buf（用于增量更新）
        bool getFieldValue(r_uint32 fieldID, tku::ByteBuffer& buf) const;

        // ---- 服务器传输 ----

        // 完整消息序列化（Schema包头 + 数据体），用于网络传输/文件存储
        void serializeMessage(tku::ByteBuffer& buf) const;
        // 完整消息反序列化（读取Schema包头 + 数据体）
        bool deserializeMessage(tku::ByteBuffer& buf);
        // 紧凑模式序列化（仅数据体，双方需同版本代码）
        void serializeCompact(tku::ByteBuffer& buf) const;
        // 紧凑模式反序列化（仅数据体，用自身 schema 解析）
        bool deserializeCompact(tku::ByteBuffer& buf);

        // 元对象工厂（用于 vector<IDataPtr> 反序列化创建元素）
        virtual IDataPtr createInstance() const { return nullptr; }

    protected:
        mutable tku::RecMutex                   m_mutex;
    };
}
#endif // __TK_PROTOCOL_IDATA_IDATA_H__
