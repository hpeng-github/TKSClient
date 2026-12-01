/**
* PForDelta压缩
*
* @author  hxp
* @date     2012-01-12
*/


#ifndef __RZRK_COMMON_H__
#define __RZRK_COMMON_H__

#include <utils/Func/CTypes.h>

#ifndef WIN32
    #define DLL_EXPORT_P4DELTA
#else
    #ifdef XT_STATIC_P4DELTA
        #define DLL_EXPORT_P4DELTA
    #else
        #ifdef XT_EXPORT_P4DELTA
            #define DLL_EXPORT_P4DELTA __declspec(dllexport)
        #else
            #define DLL_EXPORT_P4DELTA __declspec(dllimport)
        #endif
    #endif
#endif

#ifndef DYNAMIC_POINTER_CAST
    #define DYNAMIC_POINTER_CAST boost::dynamic_pointer_cast
#endif
#ifndef MAKE_SHARED
    #define MAKE_SHARED boost::make_shared
#endif

#define P4DELTA_OK         (0)
#define P4DELTA_ERR        (1)
#define P4DELTA_PARA_ERR   (2)
#define P4DELTA_BUFF_ERR   (3)

#define MAX_UINT64_VALUE        (0xFFFFFFFFFFFFFFFF)

//p4压缩的边界值 1111 1111 1111 1111 1111
#define COMPRESS_SIZE 1048575

typedef struct p4delta_block_head {
    r_uint32    nor_cnt;
    r_uint32    nor_width;
    r_uint32    exp_width;
    r_uint32    src_len;
    r_uint32    src_fst;
} p4delta_block_head_t;

// 最多可以表示100W条数据
// 这样修改最大的好处是将head大小从20字节压缩到12字节
typedef struct p4delta_block_head_new {
    r_uint32    src_fst;        //第一条数据
    r_uint16    src_len;        //src_len << 4 + (ext_len >> 4) & 15 = 实际总数量
    r_uint16    nor_cnt;        //nor_cnt << 4 + ext_len & 15 = 实际数量
    r_uint8     ext_len;        //高4位为src_len低4位 低4位为nor_cnt低4位
    r_uint8     nor_width;      //正常值位宽
    r_uint8     exp_width;      //异常值位宽
    r_uint8     flag;           //按照从低到高的bit位，1 是否有符号，2 是否做差分

    /*r_uint32    nor_cnt;
    r_uint32    nor_width;
    r_uint32    exp_width;
    r_uint32    src_len;
    r_uint32    src_fst;
    r_uint8     has_sigh;
    r_uint8     use_delta;*/
} p4delta_block_head_new_t;

// 超过1048575条到16777215数据时使用
typedef struct p4delta_block_head_new_len {
    r_uint32    src_fst;        //第一条数据
    r_uint16    src_len;        //src_len << 8 + (ext_len >> 8) & 255 = 实际总数量
    r_uint16    nor_cnt;        //nor_cnt << 8 + ext_len & 255 = 实际数量
    r_uint16    ext_len;        //高8位为src_len低8位 低8位为nor_cnt低8位
    r_uint8     nor_width;      //正常值位宽
    r_uint8     exp_width;      //异常值位宽
    r_uint8     flag;           //按照从低到高的bit位，1 是否有符号，2 是否做差分
} p4delta_block_head_new_len_t;


typedef struct p4delta_block_head_64 {
    r_uint64    src_fst;
    r_uint16    src_len;        //src_len << 4 + (ext_len >> 4) & 15 = 实际总数量
    r_uint16    nor_cnt;        //nor_cnt << 4 + ext_len & 15 = 实际数量
    r_uint8     ext_len;
    r_uint8     nor_width;
    r_uint8     exp_width;
    r_uint8     flag;           //按照从低到高的bit位，1 是否有符号，2 是否做差分
} p4delta_block_head_64_t;

typedef struct p4delta_block_head_64_len {
    r_uint64    src_fst;
    r_uint16    src_len;        //src_len << 8 + (ext_len >> 8) & 255 = 实际总数量
    r_uint16    nor_cnt;        //nor_cnt << 8 + ext_len & 255 = 实际数量
    r_uint16    ext_len;
    r_uint8     nor_width;
    r_uint8     exp_width;
    r_uint8     flag;           //按照从低到高的bit位，1 是否有符号，2 是否做差分
} p4delta_block_head_64_len_t;


#endif  //__RZRK_COMMON_H__
