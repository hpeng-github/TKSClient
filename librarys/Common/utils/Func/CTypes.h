/**
* 类型定义
*
*/
#ifndef __TKU_UTILS_CTYPES_H__
#define __TKU_UTILS_CTYPES_H__

#ifdef __cplusplus
extern "C" {
#endif
        typedef unsigned int uint;

    #ifdef _MSC_VER
        typedef __int8  r_int8;
        typedef __int16 r_int16;
        typedef __int32 r_int32;
        typedef __int64 r_int64;

        typedef unsigned __int8  r_uint8;
        typedef unsigned __int16 r_uint16;
        typedef unsigned __int32 r_uint32;
        typedef unsigned __int64 r_uint64;

        typedef float           r_float32;
        typedef double          r_float64;
    #else
        #include <stdint.h>
        typedef int8_t  r_int8;
        typedef int16_t r_int16;
        typedef int32_t r_int32;
        typedef long long int r_int64;

        typedef uint8_t  r_uint8;
        typedef uint16_t r_uint16;
        typedef uint32_t r_uint32;
        typedef unsigned long long int r_uint64;

        typedef float           r_float32;
        typedef double          r_float64;
    #endif

        typedef r_uint8 BYTE, * PBYTE;  // 8 bits 

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus

namespace tku
{
    // 序列化类型 ID — 用于 Schema 包头描述字段类型
    enum TypeID : r_uint8 {
        TYPE_ID_INVALID  = 0,
        TYPE_ID_BOOL     = 1,
        TYPE_ID_INT8     = 2,
        TYPE_ID_UINT8    = 3,
        TYPE_ID_INT16    = 4,
        TYPE_ID_UINT16   = 5,
        TYPE_ID_INT32    = 6,
        TYPE_ID_UINT32   = 7,
        TYPE_ID_INT64    = 8,
        TYPE_ID_UINT64   = 9,
        TYPE_ID_INT      = 10,
        TYPE_ID_DOUBLE   = 11,
        TYPE_ID_STRING   = 12,
        TYPE_ID_CHAR     = 13,
        TYPE_ID_OBJECT   = 14,
        TYPE_ID_PTR      = 15,
        TYPE_ID_VECTOR   = 16,
        TYPE_ID_SET      = 17,
        TYPE_ID_MAP      = 18,
    };

    // 返回定长类型的字节大小，变长类型(string/object/container)返回 0
    inline r_uint8 typeSize(r_uint8 typeID)
    {
        switch (typeID) {
        case TYPE_ID_BOOL:    return 1;
        case TYPE_ID_INT8:    return 1;
        case TYPE_ID_UINT8:   return 1;
        case TYPE_ID_CHAR:    return 1;
        case TYPE_ID_INT16:   return 2;
        case TYPE_ID_UINT16:  return 2;
        case TYPE_ID_INT32:   return 4;
        case TYPE_ID_UINT32:  return 4;
        case TYPE_ID_INT:     return sizeof(r_int32);
        case TYPE_ID_INT64:   return 8;
        case TYPE_ID_UINT64:  return 8;
        case TYPE_ID_DOUBLE:  return 8;
        default:              return 0;
        }
    }
}

#endif

#endif

