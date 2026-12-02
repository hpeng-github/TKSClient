/****************************************************************************
 *  @brief  ：二进制序列化读写缓冲区
 *  @author  hxp
 *  @date   : 2025.12.01
 *  @notices：header-only，tku:: 命名空间
 ****************************************************************************/

#ifndef __TKU_SERIALIZE_BYTEBUFFER_H__
#define __TKU_SERIALIZE_BYTEBUFFER_H__

#include <string>
#include <cstring>
#include <utils/Func/CTypes.h>

namespace tku
{
    // 二进制读写缓冲区
    // 写入模式：默认构造，数据累积到内部 std::string
    // 读取模式：用 (data, size) 构造，从外部内存读取
    class ByteBuffer
    {
    public:
        // 默认构造：写入模式
        ByteBuffer()
            : m_bWriteMode(true)
            , m_bGood(true)
            , m_pReadData(nullptr)
            , m_nReadSize(0)
            , m_nReadPos(0)
        {
            
        }

        // 从现有内存构造：读取模式
        ByteBuffer(const char* pData, size_t nSize)
            : m_bWriteMode(false)
            , m_bGood(pData != nullptr)
            , m_pReadData(pData)
            , m_nReadSize(nSize)
            , m_nReadPos(0)
        {
            
        }

        // ---- 写入 ----

        void writeRaw(const void* p, size_t nLen)
        {
            if (!m_bWriteMode || !m_bGood) return;
            m_strWriteBuf.append(static_cast<const char*>(p), nLen);
        }

        template<typename T>
        void writePod(const T& val)
        {
            writeRaw(&val, sizeof(T));
        }

        void writeUInt8(r_uint8 v)    { writePod(v); }
        void writeUInt16(r_uint16 v)  { writePod(v); }
        void writeUInt32(r_uint32 v)  { writePod(v); }
        void writeInt32(r_int32 v)    { writePod(v); }
        void writeInt64(r_int64 v)    { writePod(v); }
        void writeUInt64(r_uint64 v)  { writePod(v); }
        void writeDouble(double v)    { writePod(v); }
        void writeBool(bool v)        { writePod(v); }
        void writeChar(char v)        { writePod(v); }

        // string: u32 长度 + 数据（不含 '\0'）
        void writeString(const std::string& strVal)
        {
            r_uint32 nLen = static_cast<r_uint32>(strVal.size());
            writePod(nLen);
            if (nLen > 0) writeRaw(strVal.data(), nLen);
        }

        // ---- 读取 ----

        void readRaw(void* p, size_t nLen)
        {
            if (!m_bGood) { std::memset(p, 0, nLen); return; }
            if (m_nReadPos + nLen > m_nReadSize) { m_bGood = false; std::memset(p, 0, nLen); return; }
            std::memcpy(p, m_pReadData + m_nReadPos, nLen);
            m_nReadPos += nLen;
        }

        template<typename T>
        T readPod()
        {
            T val;
            readRaw(&val, sizeof(T));
            return val;
        }

        r_uint8  readUInt8()   { return readPod<r_uint8>(); }
        r_uint16 readUInt16()  { return readPod<r_uint16>(); }
        r_uint32 readUInt32()  { return readPod<r_uint32>(); }
        r_int32  readInt32()   { return readPod<r_int32>(); }
        r_int64  readInt64()   { return readPod<r_int64>(); }
        r_uint64 readUInt64()  { return readPod<r_uint64>(); }
        double   readDouble()  { return readPod<double>(); }
        bool     readBool()    { return readPod<bool>(); }
        char     readChar()    { return readPod<char>(); }

        std::string readString()
        {
            r_uint32 nLen = readUInt32();
            if (!m_bGood || nLen > m_nReadSize - m_nReadPos) { m_bGood = false; return {}; }
            std::string strVal(m_pReadData + m_nReadPos, nLen);
            m_nReadPos += nLen;
            return strVal;
        }

        // 跳过 len 字节（仅读取模式）
        void skip(size_t nLen)
        {
            if (!m_bGood) return;
            if (m_nReadPos + nLen > m_nReadSize) { m_bGood = false; return; }
            m_nReadPos += nLen;
        }

        // ---- 状态 ----

        bool good() const { return m_bGood; }
        size_t size() const { return m_bWriteMode ? m_strWriteBuf.size() : m_nReadSize; }
        size_t readPos() const { return m_nReadPos; }
        const char* data() const { return m_bWriteMode ? m_strWriteBuf.data() : m_pReadData; }
        const std::string& buffer() const { return m_strWriteBuf; }

    private:
        bool                            m_bWriteMode;
        bool                            m_bGood;
        std::string                     m_strWriteBuf;      // 写入模式缓冲区
        const char*                     m_pReadData;        // 读取模式数据指针
        size_t                          m_nReadSize;        // 读取模式数据总大小
        size_t                          m_nReadPos;         // 读取模式当前位置
    };
}

#endif // __TKU_SERIALIZE_BYTEBUFFER_H__
