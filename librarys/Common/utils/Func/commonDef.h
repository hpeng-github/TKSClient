/***
  *  公共函数
  *
  *  @since  2022-9-4
***/

#ifndef __TKU_UTILS_COMMONDEF_H__
#define __TKU_UTILS_COMMONDEF_H__

namespace tku
{
    enum EFormatFlag
    {
        FNF_NONE                        = 0x00000000,
        FNF_PRECISION_0                 = 0x00000001,   // 精度0位
        FNF_PRECISION_1                 = 0x00000002,   // 精度1位
        FNF_PRECISION_2                 = 0x00000004,   // 精度2位
        FNF_PRECISION_3                 = 0x00000008,   // 精度3位
        FNF_PRECISION_4                 = 0x00000010,   // 精度4位
        FNF_PRECISION_5                 = 0x00000020,   // 精度5位
        FNF_PRECISION_6                 = 0x00000040,   // 精度6位
        FNF_PRECISION_MASK              = 0x0000007F,   // 精度掩码
        FNF_PERCENTAGE                  = 0x00000100,   // 百分比
        FNF_AUTO_TRIM                   = 0x00000200,   // 自动转换单位万、亿
        FNF_SEGMENTED_THREE             = 0x00000400,   // 按3位分段
        FNF_SEGMENTED_FOUR              = 0x00000800,   // 按4位分段
        FNF_SEGMENTED_COMMA             = 0x00001000,   // 用逗号分段
        FNF_SEGMENTED_SPACE             = 0x00002000,   // 用空格分段
        FNF_SHOW_INVALID                = 0x00004000,   // 非法值显示占位文本
    };

    enum EDataType
    {
        TK_DATA_TYPE_BOOL = 1,
        TK_DATA_TYPE_INT,
        TK_DATA_TYPE_INT8,
        TK_DATA_TYPE_UINT8,
        TK_DATA_TYPE_INT16,
        TK_DATA_TYPE_UINT16,
        TK_DATA_TYPE_INT32,
        TK_DATA_TYPE_UINT32,
        TK_DATA_TYPE_INT64,
        TK_DATA_TYPE_UINT64,
        TK_DATA_TYPE_ENUM,
        TK_DATA_TYPE_STRING,
        TK_DATA_TYPE_FLOAT,
        TK_DATA_TYPE_DOUBLE,
        TK_DATA_TYPE_IDATA,
        TK_DATA_TYPE_CHAR,
        TK_DATA_TYPE_CHARARRAY,
        TK_DATA_TYPE_VECTOR = 100,
        TK_DATA_TYPE_VBOOL,
        TK_DATA_TYPE_VINT,
        TK_DATA_TYPE_VINT8,
        TK_DATA_TYPE_VUINT8,
        TK_DATA_TYPE_VINT16,
        TK_DATA_TYPE_VUINT16,
        TK_DATA_TYPE_VINT32,
        TK_DATA_TYPE_VUINT32,
        TK_DATA_TYPE_VINT64,
        TK_DATA_TYPE_VUINT64,
        TK_DATA_TYPE_VENUM,
        TK_DATA_TYPE_VSTRING,
        TK_DATA_TYPE_VDOUBLE,
        TK_DATA_TYPE_VIDATA,
        TK_DATA_TYPE_SET = 200,
        TK_DATA_TYPE_SBOOL,
        TK_DATA_TYPE_SINT,
        TK_DATA_TYPE_SINT8,
        TK_DATA_TYPE_SUINT8,
        TK_DATA_TYPE_SINT16,
        TK_DATA_TYPE_SUINT16,
        TK_DATA_TYPE_SINT32,
        TK_DATA_TYPE_SUINT32,
        TK_DATA_TYPE_SINT64,
        TK_DATA_TYPE_SUINT64,
        TK_DATA_TYPE_SENUM,
        TK_DATA_TYPE_SSTRING,
        TK_DATA_TYPE_SDOUBLE,
        TK_DATA_TYPE_SIDATA,
    };

    typedef boost::recursive_mutex  RecMutex;
    typedef boost::recursive_mutex::scoped_lock RecLock;

    typedef boost::shared_mutex RWMutex;
    typedef boost::shared_lock<boost::shared_mutex> ReadLock;
    typedef boost::unique_lock<boost::shared_mutex> WriteLock;

    typedef boost::mutex Mutex;
    typedef boost::unique_lock<boost::mutex> Lock;
}
#endif