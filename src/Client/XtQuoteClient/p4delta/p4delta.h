/**
* PForDelta压缩
*
* @author  hxp
* @date     2012-01-12
*/


#ifndef __RZRK_P4DELTA_H__
#define __RZRK_P4DELTA_H__

namespace p4delta
{
    /*这个宏中实际包含两层定义：1. 基础压缩算法：zlib, lzma, brotli 2. 全推p4d中的压缩算法：newt, zerot
     实际应用于两个场景：全推压缩，普通行情数据压缩。2在这两个场景中定义有冲突，考虑到全推中从未实际使用2，
     所以这次为了兼容性将2改成了zlib，而不是原来的lzma*/
    enum ECompressType
    {
        MIRROR_COMPRESS_DEFAULT_ZLIB           = 0,    // 不提供压缩参数时的默认选择，zlib
        MIRROR_COMPRESS_ZLIB                   = 1,    // zlib, newt, PB全推的默认选项；普通行情压缩中的旧算法
        MIRROR_COMPRESS_ZLIB_NEW               = 2,    // 普通行情数据中的zlib压缩，在压缩中使用了新的p4d算法
        MIRROR_COMPRESS_ZIGZAG_LZMA            = 3,    // lzma, zigzag，暂未有使用
        MIRROR_COMPRESS_BROTLI                 = 4,    // 基础压缩算法，brotli
        MIRROR_COMPRESS_ZIGZAG_BROTLI          = 5,    // brotli, zigzag, 模型全推的默认选项
        MIRROR_COMPRESS_LZMA                   = 6,    //基础压缩算法, lzma
        MIRROR_COMPRESS_V2_ZSTD                = 7,    //v2 列流格式：外层 zstd，内层为 v2 分块列流（分块自适应位宽 + 无异常免/减标记位 + 常数游程块 + 可选二阶差分）。
                                                       //由外围应用协商后指定；注意旧客户端按 zlib 解 T=7 会失败，仅在确认对端支持后使用
        MIRROR_COMPRESS_V1_ZSTD                = 8,    //v1 列格式 + 外层 zstd：实测压缩率和编码效率综合最优（比率 9.16%，编码 3.32×于 v1+zlib），
                                                       //与 T=7 的区别是内层仍走 v1（不换列格式，零格式风险）。由外围应用协商后指定；旧客户端解不开，仅对确认支持 zstd 的对端使用
    };

    template <typename T>
    r_uint32 compressT(const T* psrc, r_uint32 src_len, float ratio, r_uint8* pdst_buf, r_uint32& clen);

    template <typename T>
    r_uint32 decompressT(const r_uint8* psrc, r_uint32 clen, T* pdst_buf, r_uint32& dlen);

    template <typename T>
    r_uint32 compressNewT(const T* psrc, r_uint32 src_len, float ratio, r_uint8* pdst_buf, r_uint32& clen, r_uint8 use_delta);

    template <typename T>
    r_uint32 decompressNewT(const r_uint8* psrc, r_uint32 clen, T* pdst_buf, r_uint32& dlen);

    template <typename T>
    r_uint32 compressZeroT(const T* psrc, r_uint32 src_len, float ratio, r_uint8* pdst_buf, r_uint32& clen, r_uint8 use_delta);

    template <typename T>
    r_uint32 decompressZeroT(const r_uint8* psrc, r_uint32 clen, T* pdst_buf, r_uint32& dlen);

    // 新版p4delta支持64位
    template <typename T>
    r_uint32 compressP4delta(const T* psrc, r_uint32 src_len, float ratio, r_uint8* pdst_buf, r_uint32& clen, r_uint8 use_delta);

    template <typename T>
    r_uint32 decompressP4delta(const r_uint8* psrc, r_uint32 clen, T* pdst_buf, r_uint32& dlen);

    inline r_uint32 zigzag(r_int32 oriData)
    {
        return (oriData << 1) ^ (oriData >> 31);
    }

    inline r_int32 dezigzag(r_uint32 zigData)
    {
        r_int32 mark = (zigData & 1) == 0 ? 1 : -1;
        return ((zigData + 1) >> 1) * mark;
    }
}

#include "p4delta/p4delta.hpp"

#endif  //__RZRK_P4DELTA_H__
