/**
* PForDelta压缩
*
* @author  hxp
* @date     2012-01-12
*/
#ifndef  __RZRK_FUNC_H_
#define  __RZRK_FUNC_H_

#include <stdio.h>
#include <utils/Func/CTypes.h>

#ifdef _MSC_VER
    #include <intrin.h>
    #if (defined(_M_AMD64) || defined(_M_IA64))
        #pragma intrinsic(_BitScanReverse64)
    #else
        #pragma intrinsic(_BitScanReverse)
    #endif
    //计算一个数需要几个 bit 来存：valid_bit_size(255)=8, valid_bit_size(256)=9
    //v=0 时结果是未定义的，但所有调用方（calc_bits_width、位宽搜索的 max!=0 判断）已容错
    //v1 和 v2 的位宽选择都依赖这个函数
    static inline r_uint32 valid_bit_size(r_uint64 v)
    {
        unsigned long  r = 0;
#if (defined(_M_AMD64) || defined(_M_IA64))
        _BitScanReverse64(&r, v);
        return (r_uint32)(r + 1);
#else
        //32 位平台：必须先查高 32 位——直接截断 _BitScanReverse 时，v>=2^32 且低 32 位
        //为 0 的值（如 2^40）会触发 _BitScanReverse(0) 的未定义行为（r 为异常值）
        if (v >> 32)
        {
            _BitScanReverse(&r, (r_uint32)(v >> 32));
            return (r_uint32)(r + 33);
        }
        _BitScanReverse(&r, (r_uint32)v);
        return (r_uint32)(r + 1);
#endif
    }
#else
    static inline r_uint32 valid_bit_size(r_uint64 v)
    {
        r_uint64 m = 0;
        m = (r_uint64)v;
        return 64 - __builtin_clzl(m);
    }
#endif

static union
{
    char c[4];
    unsigned long mylong;
}endian_test = {{ 'l', '?', '?', 'b' }};

#define IS_BIG_ENDIAN ((char)endian_test.mylong == 'b')


namespace p4delta
{
    //计算给定值v的最大bit宽度
    template <typename T>
    static inline r_uint32 calc_bits_width(T v)
    {
        if (v != 0)
            return valid_bit_size(v);
        else
            return 1;
    }

    //计算给定个bit位数对应的byte个数
    static inline r_uint32 bit_cnt_to_byte_cnt(const r_uint32 bit_count)
    {
        //return (bit_count >> 3) + ((bit_count & 0x07) == 0 ? 0 : 1);
        return (bit_count + 7) >> 3;
    }

    //按位宽计算掩码；width>=64 时返回全 1（原 (1<<width)/((r_uint64)1<<width) 写法在 width 达到类型位宽上限时为移位 UB，解码侧统一改用本函数）
    static inline r_uint64 width_mask(r_uint32 width)
    {
        return width >= 64 ? ~(r_uint64)0 : (((r_uint64)1 << width) - 1);
    }

    //int64按字节翻转 大端转小端，小端不变
    //端序判定编译期化：全部支持平台为小端（小端直通，消除热路径上对全局 endian_test
    //的运行时读取与分支）；若未来出现真实大端目标，走下方字节翻转分支（届时块头多字节
    //字段与首值的本机序裸写需一并处理，原实现的端序可移植性本就未成立）
    static inline r_uint64 swap64(r_uint32 is_big, r_uint64 v)
    {
#if defined(__BIG_ENDIAN__) || (defined(__BYTE_ORDER__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__))
        (void)is_big;
        r_uint8 out[8];
        r_uint8* in = (r_uint8*)(&v);
        for (r_uint32 i = 0; i<8; ++i)
        {
            out[i] = in[7-i];
        }
        return *((r_uint64*)&out);
#else
        (void)is_big;
        return v;
#endif
    }

    //边界受限的 8 字节读取：不足 8 字节（或超 clen）时零填充局部缓冲，避免越界
    //末页的越界读（原 get_bit_value 的两字读可达 p+15，块尾 +8 字节垫盖不住，堆布局
    //落在页边界时直接段错误）。被读位的必要比特必在 clen 内（逻辑位总长 <= 8*(clen-8)），
    //零填充只影响不够的字节，解码结果不变
    static inline r_uint64 p4d_load64(const r_uint8* src, r_uint32 byte_off, r_uint32 clen)
    {
        if (byte_off + 8 <= clen)
        {
            return *(const r_uint64*)(src + byte_off);
        }
        r_uint8 tmp[8] = {0, 0, 0, 0, 0, 0, 0, 0};
        r_uint32 avail = (clen > byte_off) ? (clen - byte_off) : 0;
        if (avail > 8)
        {
            avail = 8;
        }
        for (r_uint32 b = 0; b < avail; ++b)
        {
            tmp[b] = src[byte_off + b];
        }
        return *(const r_uint64*)tmp;
    }

    //读取给定位置的值
    template <typename T>
    static inline void get_bit_value(const r_uint8* src, r_uint64 off,//in bit
        r_uint32 width, T& value, r_uint32 clen)
    {
        r_uint64* p = (r_uint64 *)(src + (off >> 3));
        r_uint64 v = swap64(IS_BIG_ENDIAN, p4d_load64(src, r_uint32(off >> 3), clen));
        r_uint32 pos = off & 0x07;
        r_uint32 left = 64 - pos;

        value = 0;
        if (left < width)
        {
            value |= v >> pos;
            //第二字同样按 clen 收口读取（原实现 clen>0 时直接跳过会丢必要位，
            //clen=0 时裸越界读；调用方现均传真实 clen）
            r_uint32 off2 = r_uint32(((r_uint8*)p - src)) + 8;
            v = swap64(IS_BIG_ENDIAN, p4d_load64(src, off2, clen));
            value |= (v << (64 - width + left)) >> (64 - width);
        }
        else
        {
            value |= ((v << (left - width)) >> (64 - width));
        }
    }

    //给指定的位置设置给定的值
    template <typename T>
    static inline void set_bit_value(r_uint8* dst, r_uint64 off,//in bit
        r_uint32 width, T value)
    {
        r_uint64* p = (r_uint64 *)(dst + (off >> 3));
        r_uint64 v = (r_uint64)value;
        r_uint32 pos1 = off & 0x07;
        r_uint32 pos2 = pos1 + width;

        if (pos2 <= 64)
        {
            //赋值
            *p |= swap64(IS_BIG_ENDIAN, v << pos1);
        }
        else
        {
            //赋值低位
            *p |= swap64(IS_BIG_ENDIAN, v << pos1);
            //赋值高位
            *(p + 1) |= swap64(IS_BIG_ENDIAN, v >> (64 - pos1));
        }
    }
}
#endif  //__RZRK_FUNC_H_
