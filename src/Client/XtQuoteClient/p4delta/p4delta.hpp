/**
* PForDelta压缩
*
* @author  hxp
* @date     2012-01-12
*/


#ifndef __RZRK_P4DELTA_HPP__
#define __RZRK_P4DELTA_HPP__

#include "p4delta/func.hpp"
#include "p4delta/common.h"
#include <utils/Func/CMathex.h>
#include <malloc.h>
#include <string.h>
#ifndef _WIN32
#include <alloca.h>
#endif
namespace p4delta
{
    // 根据 正常值比例(ratio) 计算出正常值位宽、异常值位宽、正常值个数
    template <typename T>
    r_uint32 p4d_get_the_bits(const T* psrc, r_uint32 src_len, float ratio, r_uint32& nor_width, r_uint32& exp_width, r_uint32& nor_cnt)
    {
        r_uint32 status = P4DELTA_OK;
        if (psrc == NULL || src_len == 0)
            return status;

        if( tku::isLessThanZero(ratio) || tku::isGreater(ratio, 1.0))
        {
            status = P4DELTA_PARA_ERR;
            return status;
        }

        r_uint32 i;
        T max = 0; // 数据最大值
        r_uint32 bits_num[65]; // 数据位数统计 下标为位数，数值为对应位数数据条数
        memset(bits_num, 0, sizeof(bits_num));
        r_uint64 exp_upper_cnt = src_len;
        r_uint32 min_size = src_len * sizeof(T) * 8;
        r_uint32 sum = 0, size = 0;

        //找出最大值
        //计算bits宽度出现的次数
        for (i = 0; i < src_len; ++i)
        {
            if (psrc[i] > max)
                max = psrc[i];
            bits_num[calc_bits_width<T>(psrc[i])]++;
        }

        //若最大值为0，则直接返回
        if (max == 0)
        {
            nor_width = 1;
            exp_width = 0;
            nor_cnt = src_len;
            return status;
        }

        //若异常率为0，则计算正常值宽度后直接返回
        if (tku::isZero(ratio))
        {
            nor_width = calc_bits_width<T>(max);
            exp_width = 0;
            nor_cnt = src_len;
            return status;
        }

        //有异常值，计算异常宽度
        exp_width = calc_bits_width<T>(max);

        //计算异常个数上限
        if (!tku::isZero(ratio))
        {
            exp_upper_cnt = (r_uint64)((double)src_len * (1.0 - ratio));
        }

        //计算在异常上限下，最优的正常值宽度
        for (i = 1; i <= sizeof(T) * 8; ++i)
        {
            sum += bits_num[i];
            size = sum * i + (src_len - sum) * exp_width;

            if (size <= min_size && (src_len - sum) <= exp_upper_cnt)
            {
                min_size = size;
                nor_width = i;
                nor_cnt = sum;
            }
        }

        return status;
    }

    template <typename T>
    r_uint32 p4d_get_the_bits_zigzag(const T* psrc, r_uint32 src_len, float ratio, r_uint32& nor_width, r_uint32& exp_width, r_uint32& nor_cnt, r_uint32 &zero_cnt, r_uint8 has_sign)
    {
        r_uint32 status = P4DELTA_OK;
        if (psrc == NULL || src_len == 0)
            return status;

        if( tku::isLessThanZero(ratio) || tku::isGreater(ratio, 1.0))
        {
            status = P4DELTA_PARA_ERR;
            return status;
        }

        r_uint32 i;
        T max = 0;
        r_uint32 bits_num[65];
        memset(bits_num, 0, sizeof(bits_num));
        r_uint64 exp_upper_cnt = src_len;
        r_uint32 min_size = src_len * sizeof(T) * 8;
        r_uint32 sum = 0, size = 0;
        zero_cnt = 0;

        //找出最大值
        //计算bits宽度出现的次数
        for (i = 0; i < src_len; ++i)
        {
            if (psrc[i] > max)
                max = psrc[i];
            if(has_sign && psrc[i] == 0)
                ++zero_cnt;
            else
                bits_num[calc_bits_width<T>(psrc[i])]++;
        }

        //若最大值为0，则直接返回
        if (max == 0)
        {
            nor_width = 1;
            exp_width = 0;
            if(has_sign)
            {
                nor_cnt = 0;
                zero_cnt = src_len;
            } else {
                nor_cnt = src_len;
                zero_cnt = 0;
            }
            return status;
        }

        //若异常率为0，则计算正常值宽度后直接返回
        if (tku::isZero(ratio))
        {
            nor_width = calc_bits_width<T>(max);
            exp_width = 0;
            nor_cnt = src_len - zero_cnt;
            return status;
        }

        //有异常值，计算异常宽度
        exp_width = calc_bits_width<T>(max);

        //计算异常个数上限
        if (!tku::isZero(ratio))
        {
            exp_upper_cnt = (r_uint64)((double)(src_len) * (1.0 - ratio));
        }

        //计算在异常上限下，最优的正常值宽度
        for (i = 1; i <= sizeof(T) * 8; ++i)
        {
            sum += bits_num[i];
            size = sum * i + (src_len - sum - zero_cnt) * exp_width;

            if (size <= min_size && (src_len - sum - zero_cnt) <= exp_upper_cnt)
            {
                min_size = size;
                nor_width = i;
                nor_cnt = sum;
            }
        }

        return status;
    }

    template <typename T>
    r_uint32 p4d_compress_block(const T* psrc, r_int8* mark, r_uint32 src_len, r_uint8* pdst,
        r_uint32& nor_width, r_uint32& exp_width, r_uint32& nor_cnt, r_uint32& clen)
    {
        r_uint32 status = P4DELTA_OK;
        if (src_len == 0)
        {
            return status;
        }

        r_uint32 i;
        r_uint32 exp_cnt = src_len - nor_cnt;
        //计算rlen
        clen = bit_cnt_to_byte_cnt(src_len * 2 + nor_cnt * nor_width + exp_cnt * exp_width) + 8;
        //清空压缩数组
        memset(pdst, 0, clen);

        r_uint64 max_nor_value;
        if (nor_width == 64)
        {
            max_nor_value = MAX_UINT64_VALUE;
        }
        else
        {
            max_nor_value = ((r_uint64)1 << nor_width) - 1;
        }

        r_uint8 j_exp = 0;//异常值计数
        r_uint8 j_nor = 0;//正常值计数
        r_uint8 j_mark = 0;//正常值计数
        r_uint32 s_exp = 0;//异常值和
        r_uint32 s_nor = 0;//正常值和
        r_uint32 s_mark = 0;//标记值和
        r_uint32 mark_bits_off = 0;
        r_uint32 nor_bits_off = src_len * 2;
        r_uint32 exp_bits_off = src_len * 2 + nor_cnt * nor_width;
        r_uint32 temp;
        r_uint32 max_bits = 32;

        for (i = 0; i < src_len; ++i)
        {
            if (psrc[i] > (T)max_nor_value)//压缩异常值
            {
                //压缩符号
                temp = mark[i];
                s_mark += (temp << 1) << (2 * j_mark);
                ++j_mark;
                if((r_uint32)(j_mark + 1) * 2 > max_bits)
                {
                    set_bit_value<r_uint64>(pdst, mark_bits_off, 2 * j_mark, s_mark);
                    mark_bits_off += 2 * j_mark;
                    s_mark = 0;
                    j_mark = 0;
                }

                //压缩异常值数值
                temp = psrc[i];
                s_exp += temp << (exp_width * j_exp);
                ++j_exp;
                if((j_exp + 1) * exp_width > max_bits)
                {
                    set_bit_value<r_uint64>(pdst, exp_bits_off, exp_width * j_exp, s_exp);
                    exp_bits_off += exp_width * j_exp;
                    s_exp = 0;
                    j_exp = 0;
                }
            }
            else//压缩正常值
            {
                //压缩符号
                temp = mark[i];
                s_mark += ((temp << 1) + 1) << (2 * j_mark);
                ++j_mark;
                if((r_uint32)(j_mark + 1) * 2  > max_bits)
                {
                    set_bit_value<r_uint64>(pdst, mark_bits_off, 2 * j_mark, s_mark);
                    mark_bits_off += 2 * j_mark;
                    s_mark = 0;
                    j_mark = 0;
                }

                //压缩正常值数值
                temp = psrc[i];
                s_nor += temp << (nor_width * j_nor);
                ++j_nor;
                if((j_nor + 1) * nor_width > max_bits)
                {
                    set_bit_value<r_uint64>(pdst, nor_bits_off, nor_width * j_nor, s_nor);
                    nor_bits_off += nor_width * j_nor;
                    s_nor = 0;
                    j_nor = 0;
                }
            }
        }
        if(j_mark > 0)
            set_bit_value<r_uint64>(pdst, mark_bits_off, 2 * j_mark, s_mark);
        if(j_exp > 0)
            set_bit_value<r_uint64>(pdst, exp_bits_off, exp_width * j_exp, s_exp);
        if(j_nor > 0)
            set_bit_value<r_uint64>(pdst, nor_bits_off, nor_width * j_nor, s_nor);

        return status;
    }

    template <typename T>
    r_uint32 p4d_compress_block_zigzag(const T* psrc, r_int8* mark, r_uint32 src_len, r_uint8* pdst,
        r_uint32& nor_width, r_uint32& exp_width, r_uint32& nor_cnt, r_uint32 &zero_cnt, r_uint32& clen, r_uint8& has_sign)
    {
        r_uint32 status = P4DELTA_OK;
        if (src_len == 0)
        {
            return status;
        }

        r_uint32* pos = NULL;
        r_uint32 i,j;
        r_uint32 exp_cnt = src_len - nor_cnt - zero_cnt;
        //计算rlen, 末尾加上额外的8字节(r_uint64)，防止解压缩时swap64读到合法内存区域以外的值, 导致崩溃
        clen = bit_cnt_to_byte_cnt(src_len * (has_sign == 0 ? 1 : 2) + nor_cnt * nor_width + exp_cnt * exp_width) + 8;
        //清空压缩数组
        memset(pdst, 0, clen);

        r_uint64 max_nor_value;
        if (nor_width == 64)
        {
            max_nor_value = MAX_UINT64_VALUE;
        }
        else
        {
            max_nor_value = ((r_uint64)1 << nor_width) - 1;
        }

        r_uint8 j_exp = 0;//异常值计数
        r_uint8 j_nor = 0;//正常值计数
        r_uint8 j_mark = 0;//正常值计数
        r_uint32 s_exp = 0;//异常值和
        r_uint32 s_nor = 0;//正常值和
        r_uint32 s_mark = 0;//标记值和

        r_uint32 mark_bits_off = 0;
        r_uint32 nor_bits_off = src_len * (has_sign == 0 ? 1 : 2);
        r_uint32 exp_bits_off = src_len * (has_sign == 0 ? 1 : 2) + nor_cnt * nor_width;
        r_uint32 temp;
        r_uint32 bits_off = 0;
        r_uint32 max_bits = 32;

        for (i = 0; i < src_len; ++i)
        {
            if ((r_uint64)psrc[i] > max_nor_value)//压缩异常值
            {
                //压缩符号
                if (has_sign)
                {
                    temp = 0;
                    s_mark += (temp << 1) << (2 * j_mark);
                    ++j_mark;
                    if(r_uint32((j_mark + 1) * 2) > max_bits)
                    {
                        set_bit_value<r_uint64>(pdst, mark_bits_off, 2 * j_mark, s_mark);
                        mark_bits_off += 2 * j_mark;
                        s_mark = 0;
                        j_mark = 0;
                    }
                }
                else
                {
                    ++j_mark;
                    if(r_uint32(j_mark + 1) > max_bits)
                    {
                        set_bit_value<r_uint64>(pdst, mark_bits_off, j_mark, s_mark);
                        mark_bits_off += j_mark;
                        s_mark = 0;
                        j_mark = 0;
                    }
                }

                //压缩异常值数值
                temp = static_cast<r_uint32>(psrc[i]);
                s_exp += temp << (exp_width * j_exp);
                ++j_exp;
                if((j_exp + 1) * exp_width > max_bits)
                {
                    set_bit_value<r_uint64>(pdst, exp_bits_off, exp_width * j_exp, s_exp);
                    exp_bits_off += exp_width * j_exp;
                    s_exp = 0;
                    j_exp = 0;
                }
            }
            else//压缩正常值
            {
                //压缩符号
                if (has_sign)
                {
                    temp = psrc[i] == 0 ? 0 : 1;
                    s_mark += ((temp << 1) + 1) << (2 * j_mark);
                    ++j_mark;
                    if(r_uint32((j_mark + 1) * 2)  > max_bits)
                    {
                        set_bit_value<r_uint64>(pdst, mark_bits_off, 2 * j_mark, s_mark);
                        mark_bits_off += 2 * j_mark;
                        s_mark = 0;
                        j_mark = 0;
                    }
                }
                else
                {
                    s_mark += 1 << j_mark;
                    ++j_mark;
                    if(r_uint32(j_mark + 1) > max_bits)
                    {
                        set_bit_value<r_uint64>(pdst, mark_bits_off, j_mark, s_mark);
                        mark_bits_off += j_mark;
                        s_mark = 0;
                        j_mark = 0;
                    }
                }

                //压缩正常值数值
                temp = static_cast<r_uint32>(psrc[i]);
                if(!has_sign || (has_sign && temp > 0))//在has_sign的情况下，0用符号位来传递
                {
                    s_nor += temp << (nor_width * j_nor);
                    ++j_nor;
                    if((j_nor + 1) * nor_width > max_bits)
                    {
                        set_bit_value<r_uint64>(pdst, nor_bits_off, nor_width * j_nor, s_nor);
                        nor_bits_off += nor_width * j_nor;
                        s_nor = 0;
                        j_nor = 0;
                    }
                }
            }
        }
        if(j_mark > 0)
        {
            if (has_sign)
            {
                set_bit_value<r_uint64>(pdst, mark_bits_off, 2 * j_mark, s_mark);
            }
            else
            {
                set_bit_value<r_uint64>(pdst, mark_bits_off, j_mark, s_mark);
            }
        }

        if(j_exp > 0)
        {
            set_bit_value<r_uint64>(pdst, exp_bits_off, exp_width * j_exp, s_exp);
        }

        if(j_nor > 0)
        {
            set_bit_value<r_uint64>(pdst, nor_bits_off, nor_width * j_nor, s_nor);
        }

        return status;
    }

    template <typename T>
    r_uint32 pfordelta_enc(const T* psrc, r_uint32 src_len, float ratio, r_uint8* pdst,
        r_uint32& nor_width, r_uint32& exp_width, r_uint32& nor_cnt, r_uint32& clen)
    {
        r_uint32 status = P4DELTA_OK;
        if (src_len == 0)
        {
            return status;
        }

        r_int8* mark = (r_int8*)malloc(sizeof(r_int8) * src_len + 1);//符号位
        T* psrc2 = (T*)malloc(sizeof(T) * src_len + 1);//副本
        if (NULL == mark || NULL == psrc2)
        {
            if (NULL != mark)
            {
                free(mark);
            }
            if (NULL != psrc2)
            {
                free(psrc2);
            }
            return P4DELTA_ERR;
        }
        nor_width = 0;
        exp_width = 0;
        nor_cnt = 0;

        //求差分
        for (r_int32 i = src_len - 1; i > 0; i--)
        {
            mark[i] = 1;
            psrc2[i] = psrc[i] - psrc[i - 1];
            if(psrc2[i]<0)
            {
                psrc2[i]=-psrc2[i];
                mark[i]=0;
            }
        }
        psrc2[0]=0;
        mark[0]=1;
        status = p4d_get_the_bits<T>(psrc2, src_len, ratio, nor_width, exp_width, nor_cnt);

        if (status != P4DELTA_OK)
        {
            if( NULL != mark)
            {
                free(mark);
            }
            if( NULL != psrc2)
            {
                free(psrc2);
            }
            return status;
        }
        status = p4d_compress_block<T>(psrc2, mark, src_len, pdst, nor_width, exp_width, nor_cnt, clen);

        if( NULL != mark)
        {
            free(mark);
        }
        if( NULL != psrc2)
        {
            free(psrc2);
        }
        return status;
    }


    //顺序解压所有的值
    template <typename T>
    r_uint32 pfordelta_dec(const r_uint8* psrc, r_uint32 src_len, r_int32 src_fst, T* dst_buf, r_uint32 nor_width,
        r_uint32 exp_width, r_uint32 nor_cnt, r_uint32 clen)
    {
        r_uint32 status = P4DELTA_OK;
        if(src_len == 0)
        {
            return status;
        }

        // 异常数据头（nor_width=0 将导致 64/nor_width 除零；nor_cnt>src_len 或超宽位将导致越界）直接报参数错误
        if (nor_width == 0 || nor_width > sizeof(T) * 8 || exp_width > sizeof(T) * 8 || nor_cnt > src_len)
        {
            return P4DELTA_PARA_ERR;
        }

        T v = 0, sum_v = src_fst;
        r_uint32 i;
        r_int32 mark;//符号标记
        r_int32 flag;//异常标记
        r_uint32 j_exp = 0;//异常值计数
        r_uint32 j_nor = 0;//正常值计数
        r_uint32 j_mark = 0;//正常值计数
        r_uint64 s_exp = 0;//异常值和
        r_uint64 s_nor = 0;//正常值和
        r_uint64 s_mark = 0;//标记值和
        r_uint32 mark_bits_off = 0;
        r_uint32 nor_bits_off = src_len * 2;
        r_uint32 exp_bits_off = src_len * 2 + nor_cnt * nor_width;
        r_uint32 max_bits = 64;
        r_uint64 mask_nor = width_mask(nor_width);
        r_uint64 mask_exp = width_mask(exp_width);

        //读边界：老格式标记位恒 2 bit/值；按编码端 clen 公式算块长 get_bit_value
        //的读取（调用方 decompressT 传 0，原两字读可达 p+15 越过块尾边界）
        clen = bit_cnt_to_byte_cnt(src_len * 2 + nor_cnt * nor_width + (src_len - nor_cnt) * exp_width) + 8;

        for (i = 0; i < src_len; ++i)
        {
            //解压符号
            if(j_mark == 0)
            {
                j_mark = max_bits / 2;
                get_bit_value(psrc, mark_bits_off, j_mark * 2, s_mark, clen);
                mark_bits_off += j_mark * 2;
            }
            mark = s_mark & 3;
            s_mark >>= 2;
            j_mark--;
            flag = mark & 1;
            mark >>= 1;
            if (flag == 0)//解压异常
            {
                if(j_exp == 0)
                {
                    if(exp_width > 0)
                    {
                        j_exp = max_bits / exp_width;
                    }
                    else
                    {
                    }
                    get_bit_value(psrc, exp_bits_off, j_exp * exp_width, s_exp, clen);
                    exp_bits_off += exp_width * j_exp;
                }
                v = (T)(s_exp & mask_exp);
                s_exp >>= exp_width;
                j_exp--;
            }
            else//解压正常
            {
                if(j_nor == 0)
                {
                    j_nor = max_bits / nor_width;
                    get_bit_value(psrc, nor_bits_off, j_nor * nor_width, s_nor, clen);
                    nor_bits_off += nor_width * j_nor;
                }
                v = (T)(s_nor & mask_nor);
                s_nor >>= nor_width;
                j_nor--;
            }

            //恢复差分
            sum_v += v * ((mark == 1) ? 1 : -1);
            dst_buf[i] = sum_v;
        }

        return status;
    }

    //压缩输出缓冲上界：头(12~24B) + 标记位(<=2 bit/值) + 数值位(<= elem_size*8 bit/值)
    //+ 8 字节尾。调用方必须按"实际送入压缩的数值个数"传 value_count——多值拼接列
    //（如 OHLC 3n、千档 10n/20n）须传拼接后的总个数；原 elemCount*2+600 在
    //拼接上低于实际上界（3n 值需 24.75n 字节而仅分配 16n+600），存在堆越界写隐患。
    static inline size_t p4d_buf_capacity(r_uint32 value_count, r_uint32 elem_size)
    {
        return (size_t)value_count * elem_size + value_count / 4 + 64;
    }

    //按 p4d_get_the_bits 判断预测总位数（标记 + 正常 + 异常），
    //提供 p4d_predict_clen / p4d_choose_use_delta 按编码器比较代价
    template <typename T>
    static inline r_uint64 p4d_predict_plane_bits(const r_uint32* bits_num, T max, r_uint32 src_len,
        r_uint8 has_sign, float ratio)
    {
        r_uint32 nor_width = 0;
        r_uint32 exp_width = 0;
        r_uint32 nor_cnt = 0;
        if (max == 0)
        {
            nor_width = 1;
            nor_cnt = src_len;
        }
        else if (tku::isZero(ratio))
        {
            nor_width = calc_bits_width<T>(max);
            nor_cnt = src_len;
        }
        else
        {
            r_uint64 exp_upper_cnt = (r_uint64)((double)src_len * (1.0 - ratio));
            exp_width = calc_bits_width<T>(max);
            r_uint32 min_size = src_len * sizeof(T) * 8;
            r_uint32 sum = 0, size = 0;
            for (r_uint32 i = 1; i <= sizeof(T) * 8; ++i)
            {
                sum += bits_num[i];
                size = sum * i + (src_len - sum) * exp_width;

                if (size <= min_size && (src_len - sum) <= exp_upper_cnt)
                {
                    min_size = size;
                    nor_width = i;
                    nor_cnt = sum;
                }
            }
        }
        r_uint32 exp_cnt = src_len - nor_cnt;
        r_uint32 mark_bits = (has_sign == 0) ? 1 : 2;
        return (r_uint64)src_len * mark_bits + (r_uint64)nor_cnt * nor_width + (r_uint64)exp_cnt * exp_width;
    }

    //预测 compressNewT 在指定变换下的实际 clen（12 字节头 + 位平面 + 8 字节尾垫），
    //与实际编码输出一致；仅适用于 compressNewT
    template <typename T>
    static inline r_uint32 p4d_predict_clen(const T* psrc, r_uint32 src_len, r_uint8 use_delta, float ratio)
    {
        if (src_len == 0)
        {
            return 0;
        }

        r_uint32 bits_num[65]; // 数据位数统计 下标为位数，数值为对应位数数据条数
        memset(bits_num, 0, sizeof(bits_num));
        T max = 0; // 数据最大值（绝对值口径）
        r_uint8 has_sign = 0;
        for (r_uint32 i = 0; i < src_len; ++i)
        {
            T v = (i == 0) ? (use_delta ? (T)0 : psrc[0]) : (use_delta ? (psrc[i] - psrc[i - 1]) : psrc[i]);
            if (v < 0)
            {
                v = -v;
                has_sign = 1;
            }
            if (v > max)
            {
                max = v;
            }
            bits_num[calc_bits_width<T>(v)]++;
        }

        r_uint64 bits = p4d_predict_plane_bits<T>(bits_num, max, src_len, has_sign, ratio);
        return (r_uint32)sizeof(p4delta_block_head_new_t) + bit_cnt_to_byte_cnt((r_uint32)bits) + 8;
    }

    //自适应 use_delta 选择：按 p4d_predict_clen 预测两种变换的实际 clen 取小者。
    //仅返回 0/1（块头 flag 只有 1 位）。不改变线上
    //格式：解码端本就按块头 flag 逐块解读，旧版本解压器可正常解。
    template <typename T>
    static inline r_uint8 p4d_choose_use_delta(const T* psrc, r_uint32 src_len, float ratio)
    {
        if (src_len == 0)
        {
            return 1;
        }
        r_uint32 rawClen = p4d_predict_clen<T>(psrc, src_len, 0, ratio);
        r_uint32 dltClen = p4d_predict_clen<T>(psrc, src_len, 1, ratio);
        return (dltClen < rawClen) ? 1 : 0;
    }

    template <typename T>
    r_uint32 pfordelta_enc_new(const T* psrc, r_uint32 src_len, float ratio, r_uint8* pdst,
        r_uint32& nor_width, r_uint32& exp_width, r_uint32& nor_cnt, r_uint32& clen, r_uint8& has_sign, r_int8 use_delta)
    {
        r_uint32 status = P4DELTA_OK;
        if (src_len == 0)
        {
            return status;
        }

        //融合编码（三遍并两遍）：第一遍对源数据边做差分/取绝对值边累计位宽直方图与最大值，
        //不存 psrc2/mark 中间副本（省去两次 malloc 与四遍中间数组读写）；
        //第二遍打包时按同一表达式重算差分/符号，输出字节与融合前完全一致。
        nor_width = 0;
        exp_width = 0;
        nor_cnt = 0;
        has_sign = 0;

        if (tku::isLessThanZero(ratio) || tku::isGreater(ratio, 1.0))
        {
            return P4DELTA_PARA_ERR;
        }

        r_uint32 bits_num[65]; // 数据位数统计 下标为位数，数值为对应位数数据条数
        memset(bits_num, 0, sizeof(bits_num));
        T max = 0; // 数据最大值（差分绝对值口径）
        for (r_uint32 i = 0; i < src_len; ++i)
        {
            T v;
            if (i == 0)
            {
                v = use_delta ? (T)0 : psrc[0];
            }
            else if (use_delta == 1)
            {
                v = psrc[i] - psrc[i - 1];
            }
            else
            {
                v = psrc[i];
            }
            if (v < 0)
            {
                v = -v;
                has_sign = 1;
            }
            if (v > max)
            {
                max = v;
            }
            bits_num[calc_bits_width<T>(v)]++;
        }

        //位宽选择（与 p4d_get_the_bits 一致）
        if (max == 0)
        {
            nor_width = 1;
            exp_width = 0;
            nor_cnt = src_len;
        }
        else if (tku::isZero(ratio))
        {
            nor_width = calc_bits_width<T>(max);
            exp_width = 0;
            nor_cnt = src_len;
        }
        else
        {
            r_uint64 exp_upper_cnt = (r_uint64)((double)src_len * (1.0 - ratio));
            exp_width = calc_bits_width<T>(max);
            r_uint32 min_size = src_len * sizeof(T) * 8;
            r_uint32 sum = 0, size = 0;
            for (r_uint32 i = 1; i <= sizeof(T) * 8; ++i)
            {
                sum += bits_num[i];
                size = sum * i + (src_len - sum) * exp_width;

                if (size <= min_size && (src_len - sum) <= exp_upper_cnt)
                {
                    min_size = size;
                    nor_width = i;
                    nor_cnt = sum;
                }
            }
        }

        //打包：所有标记值[符号位(1为正0为负)+正常/异常位] 所有正常值[nor_width] 所有异常值[exp_width]
        r_uint32 exp_cnt = src_len - nor_cnt; // 异常值数量
        clen = bit_cnt_to_byte_cnt(src_len * (has_sign == 0 ? 1 : 2) + nor_cnt * nor_width + exp_cnt * exp_width) + 8; // 多加8字节
        memset(pdst, 0, clen);

        r_uint64 max_nor_value; // 最大正常值
        if (nor_width == 64)
        {
            max_nor_value = MAX_UINT64_VALUE;
        }
        else
        {
            max_nor_value = ((r_uint64)1 << nor_width) - 1;
        }

        r_uint32 j_exp = 0;//异常值计数
        r_uint32 j_nor = 0;//正常值计数
        r_uint32 j_mark = 0;//标记值计数
        r_uint64 s_exp = 0;//异常值和
        r_uint64 s_nor = 0;//正常值和
        r_uint64 s_mark = 0;//标记值和
        r_uint32 mark_bits_off = 0;
        r_uint32 nor_bits_off = src_len * (has_sign == 0 ? 1 : 2);
        r_uint32 exp_bits_off = src_len * (has_sign == 0 ? 1 : 2) + nor_cnt * nor_width;
        r_uint64 temp; //数据临时存放
        r_uint32 max_bits = 32;

        for (r_uint32 i = 0; i < src_len; ++i)
        {
            //差分/符号按与第一遍相同的表达式重算
            T v;
            if (i == 0)
            {
                v = use_delta ? (T)0 : psrc[0];
            }
            else if (use_delta == 1)
            {
                v = psrc[i] - psrc[i - 1];
            }
            else
            {
                v = psrc[i];
            }
            T mag = v;
            r_int32 mk = 1;
            if (mag < 0)
            {
                mag = -mag;
                mk = 0;
            }

            if (mag > (T)max_nor_value)//压缩异常值
            {
                //压缩符号
                if (has_sign)
                {
                    temp = mk;
                    s_mark += (temp << 1) << (2 * j_mark);
                    ++j_mark;
                    if(r_uint32((j_mark + 1) * 2) > max_bits)
                    {
                        set_bit_value<r_uint64>(pdst, mark_bits_off, 2 * j_mark, s_mark);
                        mark_bits_off += 2 * j_mark;
                        s_mark = 0;
                        j_mark = 0;
                    }
                }
                else
                {
                    ++j_mark;
                    if(r_uint32(j_mark + 1) > max_bits)
                    {
                        set_bit_value<r_uint64>(pdst, mark_bits_off, j_mark, s_mark);
                        mark_bits_off += j_mark;
                        s_mark = 0;
                        j_mark = 0;
                    }
                }

                //压缩异常值数值
                temp = mag;
                s_exp += temp << (exp_width * j_exp);
                ++j_exp;
                if((j_exp + 1) * exp_width > max_bits)
                {
                    set_bit_value<r_uint64>(pdst, exp_bits_off, exp_width * j_exp, s_exp);
                    exp_bits_off += exp_width * j_exp;
                    s_exp = 0;
                    j_exp = 0;
                }
            }
            else//压缩正常值
            {
                //压缩符号
                if (has_sign)
                {
                    temp = mk;
                    s_mark += ((temp << 1) + 1) << (2 * j_mark);
                    ++j_mark;
                    if(r_uint32((j_mark + 1) * 2)  > max_bits)
                    {
                        set_bit_value<r_uint64>(pdst, mark_bits_off, 2 * j_mark, s_mark);
                        mark_bits_off += 2 * j_mark;
                        s_mark = 0;
                        j_mark = 0;
                    }
                }
                else
                {
                    s_mark += (r_uint64)1 << j_mark;
                    ++j_mark;
                    if(r_uint32(j_mark + 1) > max_bits)
                    {
                        set_bit_value<r_uint64>(pdst, mark_bits_off, j_mark, s_mark);
                        mark_bits_off += j_mark;
                        s_mark = 0;
                        j_mark = 0;
                    }
                }

                //压缩正常值数值
                temp = mag;
                s_nor += temp << (nor_width * j_nor);
                ++j_nor;
                if((j_nor + 1) * nor_width > max_bits)
                {
                    set_bit_value<r_uint64>(pdst, nor_bits_off, nor_width * j_nor, s_nor);
                    nor_bits_off += nor_width * j_nor;
                    s_nor = 0;
                    j_nor = 0;
                }
            }
        }
        if(j_mark > 0)
        {
            if (has_sign)
            {
                set_bit_value<r_uint64>(pdst, mark_bits_off, 2 * j_mark, s_mark);
            }
            else
            {
                set_bit_value<r_uint64>(pdst, mark_bits_off, j_mark, s_mark);
            }
        }

        if(j_exp > 0)
        {
            set_bit_value<r_uint64>(pdst, exp_bits_off, exp_width * j_exp, s_exp);
        }

        if(j_nor > 0)
        {
            set_bit_value<r_uint64>(pdst, nor_bits_off, nor_width * j_nor, s_nor);
        }

        return status;
    }


    //顺序解压所有的值
    template <typename T>
    r_uint32 pfordelta_dec_new(const r_uint8* psrc, r_uint32 src_len, r_int64 src_fst, T* dst_buf, r_uint32 nor_width,
        r_uint32 exp_width, r_uint32 nor_cnt, r_uint8 has_sign, r_uint8 use_delta, r_uint32 clen)
    {
        r_uint32 status = P4DELTA_OK;
        if(src_len == 0)
        {
            return status;
        }

        // 异常数据头（nor_width=0 将导致 64/nor_width 除零；nor_cnt>src_len 或超宽位将导致越界）直接报参数错误
        if (nor_width == 0 || nor_width > sizeof(T) * 8 || exp_width > sizeof(T) * 8 || nor_cnt > src_len)
        {
            return P4DELTA_PARA_ERR;
        }

        //解码：三个位（mark/正常值/异常值）各自独立游标（字节游标+字节内位偏移），
        //取代原累加器；游标归一化到字节内偏移后，位宽<=56 为单字读取
        //（两字拼接仅在位宽>=58 且跨 8 字节边界时出现，读法与原 get_bit_value 一致，依赖块尾 +8 字节）。
        //差分值先全部落入 dst_buf（值与值之间无依赖，指令级并行不受串行累加限制），再由分块
        //前缀和恢复差分：串行链长度降为 1/8；整数加法满足结合律，结果与原逐值累加一致。
        r_uint32 i;
        r_uint64 mask_nor = width_mask(nor_width);
        r_uint64 mask_exp = width_mask(exp_width);
        const r_uint32 mark_bits = (has_sign == 0) ? 1 : 2;
        const r_uint32 nor_first_bit = src_len * mark_bits;
        const r_uint32 exp_first_bit = nor_first_bit + nor_cnt * nor_width;
        const r_uint64 mark_mask = (r_uint64)((1 << mark_bits) - 1);

        //读边界：按位公式算块长（与编码端 clen 公式一致），取代调用方传入的 clen
        const r_uint32 blkLen = bit_cnt_to_byte_cnt(src_len * mark_bits + nor_cnt * nor_width
            + (src_len - nor_cnt) * exp_width) + 8;

        //与原实现的 j_nor/j_exp 累加器完全一致
        //每批从绝对位偏移读 floor(64/w) 个值（批位宽<=64，跨 8 字节边界时两字拼接），
        //批内仅移位截取、无函数调用与逐值加载；
        //读越界范围与原实现一致，依赖块尾 +8 字节。
        r_uint64 mAcc = 0; r_uint32 mLeft = 0; r_uint32 mOff = 0;
        r_uint64 nAcc = 0; r_uint32 nLeft = 0; r_uint32 nOff = nor_first_bit;
        r_uint64 eAcc = 0; r_uint32 eLeft = 0; r_uint32 eOff = exp_first_bit;

        for (i = 0; i < src_len; ++i)
        {
            //mark：1~2 bit（bit0=正常/异常，bit1=符号）
            if (mLeft == 0)
            {
                mLeft = 64 / mark_bits;
                mAcc = p4d_load64(psrc, mOff >> 3, blkLen) >> (mOff & 7);
                mOff += 64;
            }
            r_uint64 m = mAcc & mark_mask;
            mAcc >>= mark_bits;
            --mLeft;

            T t;
            if (m & 1)//正常值
            {
                if (nLeft == 0)
                {
                    r_uint32 batch = (nor_width >= 64) ? 1 : (64 / nor_width);
                    r_uint32 bw = batch * nor_width;
                    if ((nOff & 7) + bw > 64)
                    {
                        nAcc = (p4d_load64(psrc, nOff >> 3, blkLen) >> (nOff & 7))
                             | (p4d_load64(psrc, (nOff >> 3) + 8, blkLen) << (64 - (nOff & 7)));
                    }
                    else
                    {
                        nAcc = p4d_load64(psrc, nOff >> 3, blkLen) >> (nOff & 7);
                    }
                    nLeft = batch;
                    nOff += bw;
                }
                r_uint64 v = nAcc & mask_nor;
                if (nor_width < 64)
                {
                    nAcc >>= nor_width;
                }
                else
                {
                    nAcc = 0;
                }
                --nLeft;
                t = (T)v;
                if (has_sign != 0 && (m & 2) == 0)
                {
                    t = -t;
                }
            }
            else//异常值
            {
                if (eLeft == 0)
                {
                    r_uint32 batch = (exp_width == 0 || exp_width >= 64) ? 1 : (64 / exp_width);
                    r_uint32 bw = batch * exp_width;
                    if ((eOff & 7) + bw > 64)
                    {
                        eAcc = (p4d_load64(psrc, eOff >> 3, blkLen) >> (eOff & 7))
                             | (p4d_load64(psrc, (eOff >> 3) + 8, blkLen) << (64 - (eOff & 7)));
                    }
                    else
                    {
                        eAcc = p4d_load64(psrc, eOff >> 3, blkLen) >> (eOff & 7);
                    }
                    eLeft = batch;
                    eOff += bw;
                }
                r_uint64 v = eAcc & mask_exp;
                if (exp_width < 64)
                {
                    eAcc >>= exp_width;
                }
                else
                {
                    eAcc = 0;
                }
                --eLeft;
                t = (T)v;
                if (has_sign != 0 && (m & 2) == 0)
                {
                    t = -t;
                }
            }
            dst_buf[i] = t;
        }

        //恢复差分
        if (use_delta)
        {
            T base = (T)src_fst;
            for (r_uint32 j = 0; j < src_len; )
            {
                r_uint32 cnt = src_len - j;
                if (cnt > 8)
                {
                    cnt = 8;
                }
                T s = 0;
                for (r_uint32 k = 0; k < cnt; ++k)
                {
                    s += dst_buf[j + k];
                    dst_buf[j + k] = base + s;
                }
                base += s;
                j += cnt;
            }
        }

        return status;
    }

    template <typename T>
    r_uint32 compressT(const T* psrc,  r_uint32 src_len, float ratio, r_uint8* pdst_buf, r_uint32& clen)
    {
        r_uint32 status = P4DELTA_OK;
        if (src_len == 0)
        {
            // 原实现会在 clen 未初始化时写 pdst+clen-8（堆下溢）并读 psrc[0]（越界），此处直接报参数错误
            clen = 0;
            return P4DELTA_PARA_ERR;
        }
        r_uint8* pdst = pdst_buf;

        p4delta_block_head_t* head = (p4delta_block_head_t*)pdst;
        pdst += sizeof(p4delta_block_head_t);

        r_uint32 nor_width, exp_width, nor_cnt;

        status = pfordelta_enc<T>(psrc, src_len, ratio, pdst, nor_width, exp_width, nor_cnt, clen);
        if (status != P4DELTA_OK)
        {
            return status;
        }
        clen += sizeof(p4delta_block_head_t);
        head->nor_cnt = nor_cnt;
        head->nor_width = nor_width;
        head->exp_width = exp_width;
        head->src_len = src_len;
        head->src_fst = (r_int32)psrc[0];

        return status;
    }

    template <typename T>
    r_uint32 decompressT(const r_uint8* psrc, r_uint32 clen, T* pdst_buf, r_uint32& dlen)
    {
        r_int32 status = P4DELTA_OK;

        p4delta_block_head_t* head = (p4delta_block_head_t*)psrc;
        psrc += sizeof(p4delta_block_head_t);

        status = pfordelta_dec<T>(psrc, head->src_len, head->src_fst, pdst_buf, head->nor_width, head->exp_width, head->nor_cnt, 0);
        dlen=head->src_len;
        return status;
    }

    template <typename T>
    r_uint32 compressNewT(const T* psrc,  r_uint32 src_len, float ratio, r_uint8* pdst_buf, r_uint32& clen, r_uint8 use_delta)
    {
        r_uint32 status = P4DELTA_OK;
        if (src_len == 0)
        {
            // 原实现会在 clen 未初始化时写 pdst+clen-8（堆下溢）并读 psrc[0]（越界），此处直接报参数错误
            clen = 0;
            return P4DELTA_PARA_ERR;
        }
        r_uint8* pdst = pdst_buf;

        p4delta_block_head_new_t* head = (p4delta_block_head_new_t*)pdst;
        pdst += sizeof(p4delta_block_head_new_t);

        r_uint32 nor_width, exp_width, nor_cnt;
        r_uint8 has_sign = 0;

        status = pfordelta_enc_new<T>(psrc, src_len, ratio, pdst, nor_width, exp_width, nor_cnt, clen, has_sign, use_delta);
        if (status != P4DELTA_OK)
        {
            return status;
        }
        // 将第一个元素的值放到数据尾部
        r_int64* f = (r_int64*)(pdst + clen - 8);
        *f = psrc[0];
        clen += sizeof(p4delta_block_head_new_t);
        head->src_len = (r_uint16)(src_len >> 4);
        head->nor_cnt = (r_uint16)(nor_cnt >> 4);
        head->ext_len = (r_uint8)((r_uint8)((src_len & 15) << 4) + (r_uint8)(nor_cnt & 15));
        head->nor_width = (r_uint8)nor_width;
        head->exp_width = (r_uint8)exp_width;
        head->src_fst = (r_int32)psrc[0];
        head->flag = (r_uint8)((has_sign & 1) + ((use_delta << 1) & 2));

        return status;
    }

    template <typename T>
    r_uint32 decompressNewT(const r_uint8* psrc, r_uint32 clen, T* pdst_buf, r_uint32& dlen)
    {
        r_int32 status = P4DELTA_OK;

        p4delta_block_head_new_t* head = (p4delta_block_head_new_t*)psrc;
        psrc += sizeof(p4delta_block_head_new_t);

        r_uint32 src_len = head->src_len;
        src_len = (src_len << 4) + ((head->ext_len >> 4) & 15);
        r_uint32 nor_cnt = head->nor_cnt;
        nor_cnt = (nor_cnt << 4) + (head->ext_len & 15);
        r_uint8 has_sign = (head->flag & 1);
        r_uint8 use_delta = ((head->flag >> 1) & 1);
        //兼容老的压缩取到第一个元素
        r_int64 src_fst = (r_int32)head->src_fst;
        r_int64 f = *(r_int64*)(psrc + clen - sizeof(p4delta_block_head_new_t) - 8);
        if (f != 0)
        {
            src_fst = f;
        }
        status = pfordelta_dec_new<T>(psrc, src_len, src_fst, pdst_buf, head->nor_width, head->exp_width, nor_cnt, has_sign, use_delta, 0);
        dlen = src_len;
        return status;
    }

    template <typename T>
    r_uint32 compressNewLenT(const T* psrc, r_uint32 src_len, float ratio, r_uint8* pdst_buf, r_uint32& clen, r_uint8 use_delta)
    {
        r_uint32 status = P4DELTA_OK;
        if (src_len == 0)
        {
            // 原实现会在 clen 未初始化时写 pdst+clen-8（堆下溢）并读 psrc[0]（越界），此处直接报参数错误
            clen = 0;
            return P4DELTA_PARA_ERR;
        }
        r_uint8* pdst = pdst_buf;

        p4delta_block_head_new_len_t* head = (p4delta_block_head_new_len_t*)pdst;
        pdst += sizeof(p4delta_block_head_new_len_t);

        r_uint32 nor_width, exp_width, nor_cnt;
        r_uint8 has_sign = 0;

        status = pfordelta_enc_new<T>(psrc, src_len, ratio, pdst, nor_width, exp_width, nor_cnt, clen, has_sign, use_delta);
        if (status != P4DELTA_OK)
        {
            return status;
        }
        // 将第一个元素的值放到数据尾部
        r_int64* f = (r_int64*)(pdst + clen - 8);
        *f = psrc[0];
        clen += sizeof(p4delta_block_head_new_len_t);
        head->src_len = (r_uint16)(src_len >> 8);
        head->nor_cnt = (r_uint16)(nor_cnt >> 8);
        head->ext_len = (r_uint16)((r_uint16)((src_len & 255) << 8) + (r_uint16)(nor_cnt & 255));
        head->nor_width = (r_uint8)nor_width;
        head->exp_width = (r_uint8)exp_width;
        head->src_fst = (r_int32)psrc[0];
        head->flag = (r_uint8)((has_sign & 1) + ((use_delta << 1) & 2));

        return status;
    }

    template <typename T>
    r_uint32 decompressNewLenT(const r_uint8* psrc, r_uint32 clen, T* pdst_buf, r_uint32& dlen, r_uint64 data_len)
    {
        r_int32 status = P4DELTA_OK;

        p4delta_block_head_new_len_t* head = (p4delta_block_head_new_len_t*)psrc;
        psrc += sizeof(p4delta_block_head_new_len_t);

        r_uint32 src_len = head->src_len;
        src_len = (src_len << 8) + ((head->ext_len >> 8) & 255);
        r_uint32 nor_cnt = head->nor_cnt;
        nor_cnt = (nor_cnt << 8) + (head->ext_len & 255);
        r_uint8 has_sign = (head->flag & 1);
        r_uint8 use_delta = ((head->flag >> 1) & 1);

        if (head->nor_width == 0 || src_len > data_len)
        {
            return 0;
        }
        //兼容老的压缩取到第一个元素
        r_int64 src_fst = (r_int32)head->src_fst;
        r_int64 f = *(r_int64*)(psrc + clen - sizeof(p4delta_block_head_new_len_t) - 8);
        if (f != 0)
        {
            src_fst = f;
        }
        status = pfordelta_dec_new<T>(psrc, src_len, src_fst, pdst_buf, head->nor_width, head->exp_width, nor_cnt, has_sign, use_delta, 0);
        dlen = src_len;
        return status;
    }

    template <typename T>
    r_uint32 decompressNewLenT(const r_uint8* psrc)
    {
        p4delta_block_head_new_len_t* head = (p4delta_block_head_new_len_t*)psrc;
        r_uint32 src_len = head->src_len;
        return (src_len << 8) + ((head->ext_len >> 8) & 255);
    }

    template <typename T>
    r_uint32 pfordelta_enc_zigzag(const T* psrc, r_uint32 src_len, float ratio, r_uint8* pdst,
        r_uint32& nor_width, r_uint32& exp_width, r_uint32& nor_cnt, r_uint32 &zero_cnt, r_uint32& clen, r_uint8& has_sign, r_int8 use_delta)
    {
        r_uint32 status = P4DELTA_OK;
        if (src_len == 0)
        {
            return status;
        }

        r_int8* mark = (r_int8*)malloc(sizeof(r_int8) * src_len + 1);//符号位
        T* psrc2 = (T*)malloc(sizeof(T) * src_len + 1);//副本
        if (NULL == mark || NULL == psrc2)
        {
            if (NULL != mark)
            {
                free(mark);
            }
            if (NULL != psrc2)
            {
                free(psrc2);
            }
            return P4DELTA_ERR;
        }
        nor_width = 0;
        exp_width = 0;
        nor_cnt = 0;

        //求差分
        has_sign = 0;
        for (r_int32 i = src_len - 1; i > 0; i--)
        {
            mark[i] = 1;
            if (use_delta == 1)
            {
                psrc2[i] = psrc[i] - psrc[i - 1];
            }
            else
            {
                psrc2[i] = psrc[i];
            }
            if(psrc2[i] < 0)
            {
                mark[i] = 0;
                has_sign = 1;
            }
        }
        mark[0]=1;
        if (use_delta)
        {
            psrc2[0] = 0;
        }
        else
        {
            psrc2[0] = psrc[0];
            if(psrc2[0] < 0)
            {
                mark[0] = 0;
                has_sign = 1;
            }
        }

        //使用zigzag消除符号位，这样符号位可以用来编码0
        if(has_sign)
        {
            for(r_uint32 i = 0; i < src_len; ++i)
                psrc2[i] = zigzag(static_cast<r_int32>(psrc2[i]));
        }

        status = p4d_get_the_bits_zigzag<T>(psrc2, src_len, ratio, nor_width, exp_width, nor_cnt, zero_cnt, has_sign);

        if (status != P4DELTA_OK)
        {
            if( NULL != mark)
            {
                free(mark);
            }
            if( NULL != psrc2)
            {
                free(psrc2);
            }
            return status;
        }

        status = p4d_compress_block_zigzag<T>(psrc2, mark, src_len, pdst, nor_width, exp_width, nor_cnt, zero_cnt, clen, has_sign);

        if( NULL != mark)
        {
            free(mark);
        }
        if( NULL != psrc2)
        {
            free(psrc2);
        }
        return status;
    }


    //顺序解压所有的值
    template <typename T>
    r_uint32 pfordelta_dec_zigzag(const r_uint8* psrc, r_uint32 src_len, r_int32 src_fst, T* dst_buf, r_uint32 nor_width,
        r_uint32 exp_width, r_uint32 nor_cnt, r_uint8 has_sign, r_uint8 use_delta, r_uint32 clen)
    {
        r_uint32 status = P4DELTA_OK;
        if(src_len == 0)
        {
            return status;
        }

        // 异常数据头（nor_width=0 将导致 64/nor_width 除零；nor_cnt>src_len 或超宽位将导致越界）直接报参数错误
        if (nor_width == 0 || nor_width > sizeof(T) * 8 || exp_width > sizeof(T) * 8 || nor_cnt > src_len)
        {
            return P4DELTA_PARA_ERR;
        }

        T v = 0, sum_v = src_fst;
        r_uint32 i;
        r_int32 mark;//符号标记
        r_int32 flag;//异常标记
        r_uint32 j_exp = 0;//异常值计数
        r_uint32 j_nor = 0;//正常值计数
        r_uint32 j_mark = 0;//正常值计数
        r_uint64 s_exp = 0;//异常值和
        r_uint64 s_nor = 0;//正常值和
        r_uint64 s_mark = 0;//标记值和
        r_uint32 mark_bits_off = 0;
        r_uint32 nor_bits_off = src_len * (has_sign == 0 ? 1 : 2);
        r_uint32 exp_bits_off = src_len * (has_sign == 0 ? 1 : 2) + nor_cnt * nor_width;
        r_uint32 max_bits = 64;
        r_uint64 mask_nor = width_mask(nor_width);
        r_uint64 mask_exp = width_mask(exp_width);

        for (i = 0; i < src_len; ++i)
        {
            //解压符号
            if (has_sign == 1)
            {
                if(j_mark == 0)
                {
                    j_mark = max_bits / 2;
                    get_bit_value(psrc, mark_bits_off, j_mark * 2, s_mark, clen);
                    mark_bits_off += j_mark * 2;
                }
                mark = s_mark & 3;
                s_mark >>= 2;
                --j_mark;
                flag = mark & 1;
                mark >>= 1;
            }
            else
            {
                if(j_mark == 0)
                {
                    j_mark = max_bits / 2;
                    get_bit_value(psrc, mark_bits_off, j_mark, s_mark, clen);
                    mark_bits_off += j_mark;
                }
                flag = s_mark & 1;
                s_mark >>= 1;
                --j_mark;
                mark = 1;
            }

            //解压异常
            if (flag == 0)
            {
                if(j_exp == 0)
                {
                    if(exp_width > 0)
                    {
                        j_exp = max_bits / exp_width;
                    }
                    else
                    {
                    }
                    get_bit_value(psrc, exp_bits_off, j_exp * exp_width, s_exp, clen);
                    exp_bits_off += exp_width * j_exp;
                }
                v = (T)(s_exp & mask_exp);
                s_exp >>= exp_width;
                --j_exp;
            }
            else//解压正常
            {
                if(j_nor == 0)
                {
                    j_nor = max_bits / nor_width;
                    get_bit_value(psrc, nor_bits_off, j_nor * nor_width, s_nor, clen);
                    nor_bits_off += nor_width * j_nor;
                }
                if(has_sign == 1 && mark == 0)
                    v = 0;
                else
                {
                    v = (T)(s_nor & mask_nor);
                    s_nor >>= nor_width;
                    --j_nor;
                }
            }

            r_int32 tmp = static_cast<r_int32>(v);
            if(has_sign == 1)
                tmp = dezigzag(static_cast<r_uint32>(v));
            //恢复差分
            if (use_delta)
            {
                sum_v += tmp;
                dst_buf[i] = sum_v;
            }
            else
            {
                dst_buf[i] = tmp;
            }
        }

        return status;
    }

    template <typename T>
    r_uint32 compressZeroT(const T* psrc,  r_uint32 src_len, float ratio, r_uint8* pdst_buf, r_uint32& clen, r_uint8 use_delta)
    {
        r_uint32 status = P4DELTA_OK;
        if (src_len == 0)
        {
            // 原实现会在 clen 未初始化时写 pdst+clen-8（堆下溢）并读 psrc[0]（越界），此处直接报参数错误
            clen = 0;
            return P4DELTA_PARA_ERR;
        }
        r_uint8* pdst = pdst_buf;

        p4delta_block_head_new_t* head = (p4delta_block_head_new_t*)pdst;
        pdst += sizeof(p4delta_block_head_new_t);

        r_uint32 nor_width, exp_width, nor_cnt, zero_cnt;
        r_uint8 has_sign;

        status = pfordelta_enc_zigzag<T>(psrc, src_len, ratio, pdst, nor_width, exp_width, nor_cnt, zero_cnt, clen, has_sign, use_delta);
        if (status != P4DELTA_OK)
        {
            return status;
        }
        clen += sizeof(p4delta_block_head_new_t);
        head->src_len = (r_uint16)(src_len >> 4);
        head->nor_cnt = (r_uint16)(nor_cnt >> 4);
        head->ext_len = (r_uint8)((r_uint8)((src_len & 15) << 4) + (r_uint8)(nor_cnt & 15));
        head->nor_width = (r_uint8)nor_width;
        head->exp_width = (r_uint8)exp_width;
        head->src_fst = (r_int32)psrc[0];
        head->flag = (r_uint8)((has_sign & 1) + ((use_delta << 1) & 2));

        return status;
    }

    template <typename T>
    r_uint32 decompressZeroT(const r_uint8* psrc, r_uint32 clen, T* pdst_buf, r_uint32& dlen)
    {
        r_int32 status = P4DELTA_OK;

        p4delta_block_head_new_t* head = (p4delta_block_head_new_t*)psrc;
        r_uint32 headSize = sizeof(p4delta_block_head_new_t);
        psrc += headSize;

        r_uint32 src_len = head->src_len;
        src_len = (src_len << 4) + ((head->ext_len >> 4) & 15);
        r_uint32 nor_cnt = head->nor_cnt;
        nor_cnt = (nor_cnt << 4) + (head->ext_len & 15);
        r_uint8 has_sign = (head->flag & 1);
        r_uint8 use_delta = ((head->flag >> 1) & 1);

        status = pfordelta_dec_zigzag<T>(psrc, src_len, head->src_fst, pdst_buf, head->nor_width, head->exp_width, nor_cnt, has_sign, use_delta, clen - headSize);
        dlen=src_len;
        return status;
    }

    template <typename T>
    r_uint32 pfordelta_enc_64(const T* psrc, r_uint32 src_len, float ratio, r_uint8* pdst,
        r_uint32& nor_width, r_uint32& exp_width, r_uint32& nor_cnt, r_uint32& clen, r_uint8& has_sign, r_int8 use_delta)
    {
        r_uint32 status = P4DELTA_OK;
        if (src_len == 0)
        {
            return status;
        }

        //融合编码（三遍并两遍）：第一遍对源数据边做差分/取绝对值边累计位宽直方图与最大值，
        //不存 psrc2/mark 中间副本（省去两次 malloc 与四遍中间数组读写）；
        //第二遍打包时按同一表达式重算差分/符号，输出字节与融合前完全一致。
        nor_width = 0;
        exp_width = 0;
        nor_cnt = 0;
        has_sign = 0;

        if (tku::isLessThanZero(ratio) || tku::isGreater(ratio, 1.0))
        {
            return P4DELTA_PARA_ERR;
        }

        r_uint32 bits_num[65]; // 数据位数统计 下标为位数，数值为对应位数数据条数
        memset(bits_num, 0, sizeof(bits_num));
        T max = 0; // 数据最大值（差分绝对值口径）
        for (r_uint32 i = 0; i < src_len; ++i)
        {
            T v;
            if (i == 0)
            {
                v = use_delta ? (T)0 : psrc[0];
            }
            else if (use_delta == 1)
            {
                v = psrc[i] - psrc[i - 1];
            }
            else
            {
                v = psrc[i];
            }
            if (v < 0)
            {
                v = -v;
                has_sign = 1;
            }
            if (v > max)
            {
                max = v;
            }
            bits_num[calc_bits_width<T>(v)]++;
        }

        //位宽选择（与 p4d_get_the_bits 一致）
        if (max == 0)
        {
            nor_width = 1;
            exp_width = 0;
            nor_cnt = src_len;
        }
        else if (tku::isZero(ratio))
        {
            nor_width = calc_bits_width<T>(max);
            exp_width = 0;
            nor_cnt = src_len;
        }
        else
        {
            r_uint64 exp_upper_cnt = (r_uint64)((double)src_len * (1.0 - ratio));
            exp_width = calc_bits_width<T>(max);
            r_uint32 min_size = src_len * sizeof(T) * 8;
            r_uint32 sum = 0, size = 0;
            for (r_uint32 i = 1; i <= sizeof(T) * 8; ++i)
            {
                sum += bits_num[i];
                size = sum * i + (src_len - sum) * exp_width;

                if (size <= min_size && (src_len - sum) <= exp_upper_cnt)
                {
                    min_size = size;
                    nor_width = i;
                    nor_cnt = sum;
                }
            }
        }

        //打包：按位写出（仿照 p4d_compress_block_64）
        r_uint32 exp_cnt = src_len - nor_cnt;
        clen = bit_cnt_to_byte_cnt(src_len * (has_sign == 0 ? 1 : 2) + nor_cnt * nor_width + exp_cnt * exp_width) + 8;
        memset(pdst, 0, clen);

        r_uint64 max_nor_value;
        if (nor_width == 64)
        {
            max_nor_value = MAX_UINT64_VALUE;
        }
        else
        {
            max_nor_value = ((r_uint64)1 << nor_width) - 1;
        }

        r_uint32 j_exp = 0;//异常值计数
        r_uint32 j_nor = 0;//正常值计数
        r_uint32 j_mark = 0;//正常值计数
        r_uint64 s_exp = 0;//异常值和
        r_uint64 s_nor = 0;//正常值和
        r_uint32 s_mark = 0;//标记值和
        r_uint32 mark_bits_off = 0;
        r_uint32 nor_bits_off = src_len * (has_sign == 0 ? 1 : 2);
        r_uint32 exp_bits_off = src_len * (has_sign == 0 ? 1 : 2) + nor_cnt * nor_width;
        r_uint64 temp;
        r_uint32 max_bits = 32;

        for (r_uint32 i = 0; i < src_len; ++i)
        {
            //差分/符号按与第一遍相同的表达式重算
            T v;
            if (i == 0)
            {
                v = use_delta ? (T)0 : psrc[0];
            }
            else if (use_delta == 1)
            {
                v = psrc[i] - psrc[i - 1];
            }
            else
            {
                v = psrc[i];
            }
            T mag = v;
            r_int32 mk = 1;
            if (mag < 0)
            {
                mag = -mag;
                mk = 0;
            }

            if ((r_uint64)mag > max_nor_value)//压缩异常值
            {
                //压缩符号
                if (has_sign)
                {
                    temp = mk;
                    s_mark += (temp << 1) << (2 * j_mark);
                    ++j_mark;
                    if (r_uint32((j_mark + 1) * 2) > max_bits)
                    {
                        set_bit_value<r_uint64>(pdst, mark_bits_off, 2 * j_mark, s_mark);
                        mark_bits_off += 2 * j_mark;
                        s_mark = 0;
                        j_mark = 0;
                    }
                }
                else
                {
                    ++j_mark;
                    if (r_uint32(j_mark + 1) > max_bits)
                    {
                        set_bit_value<r_uint64>(pdst, mark_bits_off, j_mark, s_mark);
                        mark_bits_off += j_mark;
                        s_mark = 0;
                        j_mark = 0;
                    }
                }

                //压缩异常值数值
                temp = mag;
                s_exp += temp << (exp_width * j_exp);
                ++j_exp;
                if ((j_exp + 1) * exp_width > max_bits)
                {
                    set_bit_value<r_uint64>(pdst, exp_bits_off, exp_width * j_exp, s_exp);
                    exp_bits_off += exp_width * j_exp;
                    s_exp = 0;
                    j_exp = 0;
                }
            }
            else//压缩正常值
            {
                //压缩符号
                if (has_sign)
                {
                    temp = mk;
                    s_mark += ((temp << 1) + 1) << (2 * j_mark);
                    j_mark++;
                    if (r_uint32((j_mark + 1) * 2) > max_bits)
                    {
                        set_bit_value<r_uint64>(pdst, mark_bits_off, 2 * j_mark, s_mark);
                        mark_bits_off += 2 * j_mark;
                        s_mark = 0;
                        j_mark = 0;
                    }
                }
                else
                {
                    s_mark += 1 << j_mark;
                    ++j_mark;
                    if (r_uint32(j_mark + 1) > max_bits)
                    {
                        set_bit_value<r_uint64>(pdst, mark_bits_off, j_mark, s_mark);
                        mark_bits_off += j_mark;
                        s_mark = 0;
                        j_mark = 0;
                    }
                }

                //压缩正常值数值
                temp = mag;
                s_nor += temp << (nor_width * j_nor);
                ++j_nor;
                if ((j_nor + 1) * nor_width > max_bits)
                {
                    set_bit_value<r_uint64>(pdst, nor_bits_off, nor_width * j_nor, s_nor);
                    nor_bits_off += nor_width * j_nor;
                    s_nor = 0;
                    j_nor = 0;
                }
            }
        }
        if (j_mark > 0)
        {
            if (has_sign)
            {
                set_bit_value<r_uint64>(pdst, mark_bits_off, 2 * j_mark, s_mark);
            }
            else
            {
                set_bit_value<r_uint64>(pdst, mark_bits_off, j_mark, s_mark);
            }
        }

        if (j_exp > 0)
        {
            set_bit_value<r_uint64>(pdst, exp_bits_off, exp_width * j_exp, s_exp);
        }

        if (j_nor > 0)
        {
            set_bit_value<r_uint64>(pdst, nor_bits_off, nor_width * j_nor, s_nor);
        }

        return status;
    }

    //顺序解压所有的值
    template <typename T>
    r_uint32 pfordelta_dec_64(const r_uint8* psrc, r_uint32 src_len, r_uint64 src_fst, T* dst_buf, r_uint32 nor_width,
        r_uint32 exp_width, r_uint32 nor_cnt, r_uint8 has_sign, r_uint8 use_delta, r_uint32 clen)
    {
        r_uint32 status = P4DELTA_OK;
        if(src_len == 0)
        {
            return status;
        }

        // 异常数据头（nor_width=0 将导致 64/nor_width 除零；nor_cnt>src_len 或超宽位将导致越界）直接报参数错误
        if (nor_width == 0 || nor_width > sizeof(T) * 8 || exp_width > sizeof(T) * 8 || nor_cnt > src_len)
        {
            return P4DELTA_PARA_ERR;
        }

        // 解码（与 pfordelta_dec_new 同构，src_fst 为 r_uint64 全量首值）
        r_uint32 i;
        r_uint64 mask_nor = width_mask(nor_width);
        r_uint64 mask_exp = width_mask(exp_width);
        const r_uint32 mark_bits = (has_sign == 0) ? 1 : 2;
        const r_uint32 nor_first_bit = src_len * mark_bits;
        const r_uint32 exp_first_bit = nor_first_bit + nor_cnt * nor_width;
        const r_uint64 mark_mask = (r_uint64)((1 << mark_bits) - 1);

        //读边界：按位公式算块长（与编码端 clen 公式一致），取代调用方传入的 clen
        const r_uint32 blkLen = bit_cnt_to_byte_cnt(src_len * mark_bits + nor_cnt * nor_width
            + (src_len - nor_cnt) * exp_width) + 8;

        //与原实现的 j_nor/j_exp 累加器完全一致
        //每批从绝对位偏移读 floor(64/w) 个值（批位宽<=64，跨 8 字节边界时两字拼接），
        //批内仅移位截取、无函数调用与逐值加载；
        //读越界范围与原实现一致，依赖块尾 +8 字节。
        r_uint64 mAcc = 0; r_uint32 mLeft = 0; r_uint32 mOff = 0;
        r_uint64 nAcc = 0; r_uint32 nLeft = 0; r_uint32 nOff = nor_first_bit;
        r_uint64 eAcc = 0; r_uint32 eLeft = 0; r_uint32 eOff = exp_first_bit;

        for (i = 0; i < src_len; ++i)
        {
            //mark：1~2 bit（bit0=正常/异常，bit1=符号）
            if (mLeft == 0)
            {
                mLeft = 64 / mark_bits;
                mAcc = p4d_load64(psrc, mOff >> 3, blkLen) >> (mOff & 7);
                mOff += 64;
            }
            r_uint64 m = mAcc & mark_mask;
            mAcc >>= mark_bits;
            --mLeft;

            T t;
            if (m & 1)//正常值
            {
                if (nLeft == 0)
                {
                    r_uint32 batch = (nor_width >= 64) ? 1 : (64 / nor_width);
                    r_uint32 bw = batch * nor_width;
                    if ((nOff & 7) + bw > 64)
                    {
                        nAcc = (p4d_load64(psrc, nOff >> 3, blkLen) >> (nOff & 7))
                             | (p4d_load64(psrc, (nOff >> 3) + 8, blkLen) << (64 - (nOff & 7)));
                    }
                    else
                    {
                        nAcc = p4d_load64(psrc, nOff >> 3, blkLen) >> (nOff & 7);
                    }
                    nLeft = batch;
                    nOff += bw;
                }
                r_uint64 v = nAcc & mask_nor;
                if (nor_width < 64)
                {
                    nAcc >>= nor_width;
                }
                else
                {
                    nAcc = 0;
                }
                --nLeft;
                t = (T)v;
                if (has_sign != 0 && (m & 2) == 0)
                {
                    t = -t;
                }
            }
            else//异常值
            {
                if (eLeft == 0)
                {
                    r_uint32 batch = (exp_width == 0 || exp_width >= 64) ? 1 : (64 / exp_width);
                    r_uint32 bw = batch * exp_width;
                    if ((eOff & 7) + bw > 64)
                    {
                        eAcc = (p4d_load64(psrc, eOff >> 3, blkLen) >> (eOff & 7))
                             | (p4d_load64(psrc, (eOff >> 3) + 8, blkLen) << (64 - (eOff & 7)));
                    }
                    else
                    {
                        eAcc = p4d_load64(psrc, eOff >> 3, blkLen) >> (eOff & 7);
                    }
                    eLeft = batch;
                    eOff += bw;
                }
                r_uint64 v = eAcc & mask_exp;
                if (exp_width < 64)
                {
                    eAcc >>= exp_width;
                }
                else
                {
                    eAcc = 0;
                }
                --eLeft;
                t = (T)v;
                if (has_sign != 0 && (m & 2) == 0)
                {
                    t = -t;
                }
            }
            dst_buf[i] = t;
        }

        //恢复差分
        if (use_delta)
        {
            T base = (T)src_fst;
            for (r_uint32 j = 0; j < src_len; )
            {
                r_uint32 cnt = src_len - j;
                if (cnt > 8)
                {
                    cnt = 8;
                }
                T s = 0;
                for (r_uint32 k = 0; k < cnt; ++k)
                {
                    s += dst_buf[j + k];
                    dst_buf[j + k] = base + s;
                }
                base += s;
                j += cnt;
            }
        }

        return status;
    }

    template <typename T>
    r_uint32 compressP4delta(const T* psrc, r_uint32 src_len, float ratio, r_uint8* pdst_buf, r_uint32& clen, r_uint8 use_delta)
    {
        r_uint32 status = P4DELTA_OK;
        if (src_len == 0)
        {
            // 原实现会在 clen 未初始化时写 pdst+clen-8（堆下溢）并读 psrc[0]（越界），此处直接报参数错误
            clen = 0;
            return P4DELTA_PARA_ERR;
        }
        r_uint8* pdst = pdst_buf;

        p4delta_block_head_64_t* head = (p4delta_block_head_64_t*)pdst;
        pdst += sizeof(p4delta_block_head_64_t);

        r_uint32 nor_width, exp_width, nor_cnt;
        r_uint8 has_sign = 0;

        status = pfordelta_enc_64<T>(psrc, src_len, ratio, pdst, nor_width, exp_width, nor_cnt, clen, has_sign, use_delta);
        if (status != P4DELTA_OK)
        {
            return status;
        }
        clen += sizeof(p4delta_block_head_64_t);
        head->src_len = (r_uint16)(src_len >> 4);
        head->nor_cnt = (r_uint16)(nor_cnt >> 4);
        head->ext_len = (r_uint8)((r_uint8)((src_len & 15) << 4) + (r_uint8)(nor_cnt & 15));
        head->nor_width = (r_uint8)nor_width;
        head->exp_width = (r_uint8)exp_width;
        head->src_fst = psrc[0];
        head->flag = (r_uint8)((has_sign & 1) + ((use_delta << 1) & 2));

        return status;
    }

    template <typename T>
    r_uint32 decompressP4delta(const r_uint8* psrc, r_uint32 clen, T* pdst_buf, r_uint32& dlen)
    {
        r_int32 status = P4DELTA_OK;

        p4delta_block_head_64_t* head = (p4delta_block_head_64_t*)psrc;
        psrc += sizeof(p4delta_block_head_64_t);

        r_uint32 src_len = head->src_len;
        src_len = (src_len << 4) + ((head->ext_len >> 4) & 15);
        r_uint32 nor_cnt = head->nor_cnt;
        nor_cnt = (nor_cnt << 4) + (head->ext_len & 15);
        r_uint8 has_sign = (head->flag & 1);
        r_uint8 use_delta = ((head->flag >> 1) & 1);

        status = pfordelta_dec_64<T>(psrc, src_len, head->src_fst, pdst_buf, head->nor_width, head->exp_width, nor_cnt, has_sign, use_delta, 0);
        dlen = src_len;
        return status;
    }

    template <typename T>
    r_uint32 compressP4deltaLen(const T* psrc, r_uint32 src_len, float ratio, r_uint8* pdst_buf, r_uint32& clen, r_uint8 use_delta)
    {
        r_uint32 status = P4DELTA_OK;
        if (src_len == 0)
        {
            // 原实现会在 clen 未初始化时写 pdst+clen-8（堆下溢）并读 psrc[0]（越界），此处直接报参数错误
            clen = 0;
            return P4DELTA_PARA_ERR;
        }
        r_uint8* pdst = pdst_buf;

        p4delta_block_head_64_len_t* head = (p4delta_block_head_64_len_t*)pdst;
        pdst += sizeof(p4delta_block_head_64_len_t);

        r_uint32 nor_width, exp_width, nor_cnt;
        r_uint8 has_sign = 0;

        status = pfordelta_enc_64<T>(psrc, src_len, ratio, pdst, nor_width, exp_width, nor_cnt, clen, has_sign, use_delta);
        if (status != P4DELTA_OK)
        {
            return status;
        }
        clen += sizeof(p4delta_block_head_64_len_t);
        head->src_len = (r_uint16)(src_len >> 8);
        head->nor_cnt = (r_uint16)(nor_cnt >> 8);
        head->ext_len = (r_uint16)((r_uint16)((src_len & 255) << 8) + (r_uint16)(nor_cnt & 255));
        head->nor_width = (r_uint8)nor_width;
        head->exp_width = (r_uint8)exp_width;
        head->src_fst = psrc[0];
        head->flag = (r_uint8)((has_sign & 1) + ((use_delta << 1) & 2));

        return status;
    }

    template <typename T>
    r_uint32 decompressP4deltaLen(const r_uint8* psrc, r_uint32 clen, T* pdst_buf, r_uint32& dlen, r_uint64 data_len)
    {
        r_int32 status = P4DELTA_OK;

        p4delta_block_head_64_len_t* head = (p4delta_block_head_64_len_t*)psrc;
        psrc += sizeof(p4delta_block_head_64_len_t);

        r_uint32 src_len = head->src_len;
        src_len = (src_len << 8) + ((head->ext_len >> 8) & 255);
        r_uint32 nor_cnt = head->nor_cnt;
        nor_cnt = (nor_cnt << 8) + (head->ext_len & 255);
        r_uint8 has_sign = (head->flag & 1);
        r_uint8 use_delta = ((head->flag >> 1) & 1);
        if (head->nor_width == 0 || src_len > data_len)
        {
            return 0;
        }
        status = pfordelta_dec_64<T>(psrc, src_len, head->src_fst, pdst_buf, head->nor_width, head->exp_width, nor_cnt, has_sign, use_delta, 0);
        dlen = src_len;
        return status;
    }

    template <typename T>
    r_uint32 decompressP4deltaLen(const r_uint8* psrc)
    {
        p4delta_block_head_64_len_t* head = (p4delta_block_head_64_len_t*)psrc;
        r_uint32 src_len = head->src_len;
        return (src_len << 8) + ((head->ext_len >> 8) & 255);
    }

    ////////////////////////////////////////////////////////////////////////////
    // v2 列流格式：分块自适应位宽 + 无异常免/减标记位 + 常数块 + 可选二阶差分
    //
    //结构（T=MIRROR_COMPRESS_V2_ZSTD 时的内层格式）：
    //  [u8 版本=2][u32 总条数 n][u8 变换 transform(0=原值,1=差分,2=二阶差分)]
    //  逐块（每块 <= P4D_V2_BLOCK_VALUES 值）：
    //    [u8 flags]      bit0=has_sign bit1=no_exc bit2=const_run（其余保留）
    //    [u8 nor_width][u8 exp_width][u16 block_len][u16 nor_cnt][i64 first(块首原始值)]
    //    const_run: (zigzag varint 值, varint 游程)*，游程之和==block_len
    //    否则: 标记位平面(mb=(has_sign?1:0)+(no_exc?0:1) bit/值，no_exc 且无符号则整平面省略)
    //          + 正常值平面(nor_cnt*nor_width) + 异常值平面((block_len-nor_cnt)*exp_width)
    //块内位平面序与 v1 一致（标记在前，随后正常值、异常值，LSB 起）；变换为列级参数，
    //const_run 块与 transform 无关（游程即原始值）。解码端逐块自描述，所有读取按流长
    //由外围应用协商指定 T=7 后启用，旧客户端收到后按 zlib 解外层、 内层无法识别即失败。
    ////////////////////////////////////////////////////////////////////////////
#define P4D_V2_VERSION         2
#define P4D_V2_BLOCK_VALUES    2048
#define P4D_V2_FLAG_HAS_SIGN   0x01
#define P4D_V2_FLAG_NO_EXC     0x02
#define P4D_V2_FLAG_CONST_RUN  0x04

    //varint（LEB128）编码：把数字拆成 7 bit 一段，每段最高位标记"还有后续"。
    //小数字（0~127）只需 1 字节，大数字也最多 10 字节。游程编码用它存"值"和"重复次数"。
    //与 protobuf 同款编码，简单且紧凑。
    static inline r_uint32 p4d_v2_put_uvarint(r_uint8* dst, r_uint64 v)
    {
        r_uint32 n = 0;
        while (v >= 0x80)
        {
            dst[n++] = (r_uint8)(v | 0x80);
            v >>= 7;
        }
        dst[n++] = (r_uint8)v;
        return n;
    }

    //varint 解码：从流中读出一个数字。avail 是流的总长度，防止读越界。
    static inline r_uint32 p4d_v2_get_uvarint(const r_uint8* src, r_uint32 avail, r_uint32& pos, r_uint64& v)
    {
        v = 0;
        r_uint32 shift = 0;
        while (pos < avail && shift <= 63)
        {
            r_uint8 b = src[pos++];
            v |= (r_uint64)(b & 0x7F) << shift;
            if (!(b & 0x80))
            {
                return 1;
            }
            shift += 7;
        }
        return 0;
    }

    //zigzag 编码：把有符号数映射为无符号数（0→0, -1→1, 1→2, -2→3...），
    //这样负数也能用 varint 紧凑存储。解码用 unzz 还原。
    //例：价格差分经常出现 -100，zigzag 后变成 199，只需 1 字节 varint。
    static inline r_uint64 p4d_v2_zz(r_int64 v)
    {
        return ((r_uint64)v << 1) ^ (r_uint64)(v >> 63);
    }

    static inline r_int64 p4d_v2_unzz(r_uint64 v)
    {
        return (r_int64)((v >> 1) ^ (~(v & 1) + 1));
    }

    //v2 块内位宽选择：与 v1 代价搜索同构。
    //核心逻辑：遍历 1~64 的每种位宽 i，算出"用 i 位存正常值 + 其余当异常值存"的总比特数，
    //选总比特数最小的 i。v2 的改进是：如果选出的位宽能装下所有值（没有异常值），
    //标志位的代价从 2 bit/值 降为 has_sign 决定的 1 或 0 bit/值（免标志位）。
    template <typename T>
    static inline void p4d_v2_pick_widths(const r_uint32* bits_num, T max, r_uint32 len,
        r_uint8 has_sign, float ratio, r_uint32& nor_width, r_uint32& exp_width, r_uint32& nor_cnt)
    {
        nor_width = 1;
        exp_width = 0;
        nor_cnt = len;
        if (max == 0)
        {
            return;
        }
        if (tku::isZero(ratio))
        {
            nor_width = calc_bits_width<T>(max);
            nor_cnt = len;
            return;
        }
        r_uint64 exp_upper_cnt = (r_uint64)((double)len * (1.0 - ratio));
        exp_width = calc_bits_width<T>(max);
        r_uint64 min_size = (r_uint64)len * sizeof(T) * 8;
        r_uint32 sum = 0;
        for (r_uint32 i = 1; i <= sizeof(T) * 8; ++i)
        {
            sum += bits_num[i];
            r_uint64 nc = sum;                       //该宽度下的正常值个数
            r_uint64 mb = has_sign + ((nc >= len) ? 0 : 1);  //无异常时免异常标记位
            r_uint64 size = (r_uint64)len * mb + nc * i + (len - nc) * exp_width;
            if (size <= min_size && (len - nc) <= exp_upper_cnt)
            {
                min_size = size;
                nor_width = i;
                nor_cnt = sum;
            }
        }
    }

    //v2 列流缓冲容量上界：最坏情况是每个值都当"异常值"用完整 8 字节存（8.26B/值），
    //加上块头和流头的固定开销。调用方按"实际压缩的数值个数"分配，确保永远不越界。
    static inline size_t p4d_v2_buf_capacity(r_uint32 value_count, r_uint32 elem_size)
    {
        return (size_t)value_count * (elem_size + 1) + value_count / 8 + 128;
    }

    //v2 块决策：判断一个块应该用什么方式编码（游程还是位打包），并给出编码后的字节数。
    //编码器和变换选择器共用这个函数：变换选择器只需要知道"用这种变换编码后有多大"，
    //不需要真正把数据写出来（所以叫"只估算不打包"）。
    //
    //判断流程：
    //  1. 对数据做变换（原值/差分/二阶差分），取绝对值，统计符号
    //  2. 用位宽搜索找出最优的正常值位宽和异常值位宽
    //  3. 试算游程编码的体积（有多少连续重复的值）
    //  4. 游程体积 < 位打包体积 → 用游程块；否则用位打包块
    template <typename T>
    static inline r_uint32 p4d_v2_block_estimate(const T* psrc, r_uint32 len, r_int8 transform,
        float ratio, r_uint32& flags, r_uint32& nor_width, r_uint32& exp_width, r_uint32& nor_cnt)
    {
        //变换值（块局部）：raw 原值；delta t0=0、ti=vi-v(i-1)；delta2 t0=0、t1=v1-v0、ti=d1(i)-d1(i-1)
        T t[P4D_V2_BLOCK_VALUES];
        r_uint8 has_sign = 0;
        for (r_uint32 i = 0; i < len; ++i)
        {
            T v;
            if (transform == 0)
            {
                v = psrc[i];
            }
            else if (transform == 1)
            {
                v = (i == 0) ? (T)0 : (psrc[i] - psrc[i - 1]);
            }
            else
            {
                if (i == 0)
                {
                    v = (T)0;
                }
                else if (i == 1)
                {
                    v = psrc[1] - psrc[0];
                }
                else
                {
                    v = (psrc[i] - psrc[i - 1]) - (psrc[i - 1] - psrc[i - 2]);
                }
            }
            if (v < 0)
            {
                v = -v;
                has_sign = 1;
            }
            t[i] = v;
        }

        //直方图与位宽选择（M1 折扣内折）
        r_uint32 bits_num[65];
        memset(bits_num, 0, sizeof(bits_num));
        T max = 0;
        for (r_uint32 i = 0; i < len; ++i)
        {
            if (t[i] > max)
            {
                max = t[i];
            }
            bits_num[calc_bits_width<T>(t[i])]++;
        }
        p4d_v2_pick_widths<T>(bits_num, max, len, has_sign, ratio, nor_width, exp_width, nor_cnt);

        r_uint32 exp_cnt = len - nor_cnt;
        r_uint32 mb = (has_sign != 0 ? 1 : 0) + ((exp_cnt == 0) ? 0 : 1);
        r_uint32 total_bits = len * mb + nor_cnt * nor_width + exp_cnt * exp_width;
        r_uint32 plen = bit_cnt_to_byte_cnt(total_bits) + 8;   //尾垫与 v1 同界

        //RLE 试算：对原始值计数游程，(zigzag varint 值 + varint 游程)
        r_uint32 rle_bytes = 0;
        {
            r_uint32 i = 0;
            while (i < len)
            {
                r_uint32 run = 1;
                while (i + run < len && psrc[i + run] == psrc[i])
                {
                    ++run;
                }
                r_uint8 tmp[10 + 5];
                rle_bytes += p4d_v2_put_uvarint(tmp, p4d_v2_zz(psrc[i]));
                rle_bytes += p4d_v2_put_uvarint(tmp, run);
                i += run;
            }
        }

        if (rle_bytes > 0 && rle_bytes < plen)
        {
            flags = P4D_V2_FLAG_CONST_RUN;
            nor_width = 0;
            exp_width = 0;
            nor_cnt = 0;
            return rle_bytes;
        }
        flags = (has_sign != 0 ? P4D_V2_FLAG_HAS_SIGN : 0)
              | ((exp_cnt == 0) ? P4D_V2_FLAG_NO_EXC : 0);
        return plen;
    }

    //v2 单块编码（内部）：先调 block_estimate 决定用游程还是位打包，
    //然后根据决策结果把数据真正写出来。游程块写 (值,次数) 的 varint 序列；
    //位打包块写 标志位平面 + 正常值平面 + 异常值平面 三个区域，位级连续、LSB 起。
    template <typename T>
    static inline r_uint32 p4d_v2_encode_block(const T* psrc, r_uint32 len, r_int8 transform,
        float ratio, r_uint8* pdst, r_uint32& flags, r_uint32& nor_width, r_uint32& exp_width, r_uint32& nor_cnt)
    {
        r_uint32 bytes = p4d_v2_block_estimate<T>(psrc, len, transform, ratio, flags, nor_width, exp_width, nor_cnt);

        if ((flags & P4D_V2_FLAG_CONST_RUN) != 0)
        {
            //M2 常数游程块：payload 为 (值, 游程) varint 序列
            r_uint32 off = 0;
            r_uint32 i = 0;
            while (i < len)
            {
                r_uint32 run = 1;
                while (i + run < len && psrc[i + run] == psrc[i])
                {
                    ++run;
                }
                off += p4d_v2_put_uvarint(pdst + off, p4d_v2_zz(psrc[i]));
                off += p4d_v2_put_uvarint(pdst + off, run);
                i += run;
            }
            return bytes;
        }

        //P4D 块：标记位平面 + 正常值平面 + 异常值平面（批式累加写，与融合编码器同构）
        //变换值重算（与 estimate 同一表达式，确定性一致）
        T t[P4D_V2_BLOCK_VALUES];
        r_uint8 mk[P4D_V2_BLOCK_VALUES];
        r_uint8 has_sign = 0;
        for (r_uint32 i = 0; i < len; ++i)
        {
            T v;
            if (transform == 0)
            {
                v = psrc[i];
            }
            else if (transform == 1)
            {
                v = (i == 0) ? (T)0 : (psrc[i] - psrc[i - 1]);
            }
            else
            {
                if (i == 0)
                {
                    v = (T)0;
                }
                else if (i == 1)
                {
                    v = psrc[1] - psrc[0];
                }
                else
                {
                    v = (psrc[i] - psrc[i - 1]) - (psrc[i - 1] - psrc[i - 2]);
                }
            }
            mk[i] = 1;
            if (v < 0)
            {
                v = -v;
                mk[i] = 0;
                has_sign = 1;
            }
            t[i] = v;
        }

        r_uint32 exp_cnt = len - nor_cnt;
        r_uint32 mb = (has_sign != 0 ? 1 : 0) + ((exp_cnt == 0) ? 0 : 1);
        memset(pdst, 0, bytes);
        r_uint64 max_nor_value;
        if (nor_width == 64)
        {
            max_nor_value = MAX_UINT64_VALUE;
        }
        else
        {
            max_nor_value = ((r_uint64)1 << nor_width) - 1;
        }
        r_uint32 j_mark = 0;
        r_uint32 j_nor = 0;
        r_uint32 j_exp = 0;
        r_uint64 s_mark = 0;
        r_uint64 s_nor = 0;
        r_uint64 s_exp = 0;
        r_uint32 mark_bits_off = 0;
        r_uint32 nor_bits_off = len * mb;
        r_uint32 exp_bits_off = len * mb + nor_cnt * nor_width;
        r_uint64 temp;
        r_uint32 max_bits = 32;

        for (r_uint32 i = 0; i < len; ++i)
        {
            r_uint8 is_exc = (t[i] > (T)max_nor_value) ? 1 : 0;
            //标记位：mb 为 0 时无平面；1 位时为符号或异常标记；2 位时 (符号<<1|异常取反)
            if (mb > 0)
            {
                if (mb == 2)
                {
                    temp = ((r_uint64)mk[i] << 1) | (is_exc ? 0 : 1);
                    s_mark += temp << (2 * j_mark);
                    ++j_mark;
                    if (r_uint32((j_mark + 1) * 2) > max_bits)
                    {
                        set_bit_value<r_uint64>(pdst, mark_bits_off, 2 * j_mark, s_mark);
                        mark_bits_off += 2 * j_mark;
                        s_mark = 0;
                        j_mark = 0;
                    }
                }
                else
                {
                    temp = (exp_cnt > 0) ? (is_exc ? 0 : 1) : (mk[i] ? 1 : 0);
                    s_mark += temp << j_mark;
                    ++j_mark;
                    if (r_uint32(j_mark + 1) > max_bits)
                    {
                        set_bit_value<r_uint64>(pdst, mark_bits_off, j_mark, s_mark);
                        mark_bits_off += j_mark;
                        s_mark = 0;
                        j_mark = 0;
                    }
                }
            }

            if (is_exc)
            {
                temp = t[i];
                s_exp += temp << (exp_width * j_exp);
                ++j_exp;
                if ((j_exp + 1) * exp_width > max_bits)
                {
                    set_bit_value<r_uint64>(pdst, exp_bits_off, exp_width * j_exp, s_exp);
                    exp_bits_off += exp_width * j_exp;
                    s_exp = 0;
                    j_exp = 0;
                }
            }
            else
            {
                temp = t[i];
                s_nor += temp << (nor_width * j_nor);
                ++j_nor;
                if ((j_nor + 1) * nor_width > max_bits)
                {
                    set_bit_value<r_uint64>(pdst, nor_bits_off, nor_width * j_nor, s_nor);
                    nor_bits_off += nor_width * j_nor;
                    s_nor = 0;
                    j_nor = 0;
                }
            }
        }
        if (j_mark > 0)
        {
            set_bit_value<r_uint64>(pdst, mark_bits_off, mb * j_mark, s_mark);
        }
        if (j_exp > 0)
        {
            set_bit_value<r_uint64>(pdst, exp_bits_off, exp_width * j_exp, s_exp);
        }
        if (j_nor > 0)
        {
            set_bit_value<r_uint64>(pdst, nor_bits_off, nor_width * j_nor, s_nor);
        }
        return bytes;
    }

    //v2 列流编码入口：写流头（版本号/总条数/变换方式），然后把整列切成最多 2048 值的块，
    //每块调 p4d_v2_encode_block 打包，块头 15 字节 + payload。调用方先用
    //chooseTransformV2 选好变换再调这个函数。p4deltaApi.cpp 里 K 线接口的接线示例见
    // p4deltaCompressKline2 中 useV2 分支。
    template <typename T>
    r_uint32 compressColumnV2(const T* psrc, r_uint32 src_len, r_int8 transform, float ratio,
        r_uint8* pdst_buf, r_uint32& clen)
    {
        r_uint32 status = P4DELTA_OK;
        clen = 0;
        if (src_len == 0 || psrc == NULL)
        {
            return P4DELTA_PARA_ERR;
        }
        if (transform < 0 || transform > 2)
        {
            return P4DELTA_PARA_ERR;
        }

        r_uint8* pdst = pdst_buf;
        //流头：版本 + 总条数 + 变换
        *pdst++ = (r_uint8)P4D_V2_VERSION;
        r_uint32 n = src_len;
        memcpy(pdst, &n, 4);
        pdst += 4;
        *pdst++ = (r_uint8)transform;
        clen = 6;

        r_uint32 off = 0;
        while (off < src_len)
        {
            r_uint32 blen = src_len - off;
            if (blen > P4D_V2_BLOCK_VALUES)
            {
                blen = P4D_V2_BLOCK_VALUES;
            }
            r_uint8* bdst = pdst;
            r_uint32 flags = 0;
            r_uint32 nor_width = 0;
            r_uint32 exp_width = 0;
            r_uint32 nor_cnt = 0;
            r_uint32 payload = p4d_v2_encode_block<T>(psrc + off, blen, transform, ratio,
                bdst + 15, flags, nor_width, exp_width, nor_cnt);
            bdst[0] = (r_uint8)flags;
            bdst[1] = (r_uint8)nor_width;
            bdst[2] = (r_uint8)exp_width;
            r_uint16 bl16 = (r_uint16)blen;
            memcpy(bdst + 3, &bl16, 2);
            r_uint16 nc16 = (r_uint16)nor_cnt;
            memcpy(bdst + 5, &nc16, 2);
            r_int64 first = psrc[off];
            memcpy(bdst + 7, &first, 8);
            pdst += 15 + payload;
            clen += 15 + payload;
            off += blen;
        }
        return status;
    }

    //v2 单块解码（内部）：先读 15 字节块头判断块类型，然后解出数据写入 dst。
    //游程块直接解析 (值,次数) 序列；位打包块按三个位平面（标志/正常值/异常值）
    //逐值读取并做逆变换还原原始值。所有内存读取用 p4d_load64 按流长收口，不越界。
    //块头字段有检测：块长 1~2048、nor_cnt 不超块长、位宽 1~64、标志位与字段一致，
    //坏数据返回参数错误而不是崩溃。
    template <typename T>
    static inline r_uint32 p4d_v2_decode_block(const r_uint8* psrc, r_uint32 avail, r_uint32& pos,
        r_int8 transform, T* dst, r_uint32 out_cap, r_uint32& out_cnt)
    {
        if (pos + 15 > avail)
        {
            return P4DELTA_PARA_ERR;
        }
        r_uint8 flags = psrc[pos];
        r_uint32 nor_width = psrc[pos + 1];
        r_uint32 exp_width = psrc[pos + 2];
        r_uint16 bl16 = 0;
        memcpy(&bl16, psrc + pos + 3, 2);
        r_uint32 blen = bl16;
        r_uint16 nc16 = 0;
        memcpy(&nc16, psrc + pos + 5, 2);
        r_uint32 nor_cnt = nc16;
        r_int64 first = 0;
        memcpy(&first, psrc + pos + 7, 8);
        r_uint32 head = pos;
        pos += 15;

        //检测：块字段自洽
        if (blen == 0 || blen > P4D_V2_BLOCK_VALUES || out_cnt + blen > out_cap)
        {
            return P4DELTA_PARA_ERR;
        }
        if (nor_cnt > blen)
        {
            return P4DELTA_PARA_ERR;
        }
        r_uint32 exp_cnt = blen - nor_cnt;
        if ((flags & P4D_V2_FLAG_NO_EXC) != 0 && exp_cnt != 0)
        {
            return P4DELTA_PARA_ERR;
        }
        if ((flags & P4D_V2_FLAG_CONST_RUN) == 0)
        {
            if (nor_width == 0 || nor_width > sizeof(T) * 8 || exp_width > sizeof(T) * 8)
            {
                return P4DELTA_PARA_ERR;
            }
            //有异常值时异常位宽必须至少 1（否则解码除零；比特损坏可构造此组合）
            if (exp_cnt > 0 && exp_width == 0)
            {
                return P4DELTA_PARA_ERR;
            }
        }

        T* out = dst + out_cnt;

        if ((flags & P4D_V2_FLAG_CONST_RUN) != 0)
        {
            //M2 常数游程块：varint (值, 游程)
            r_uint32 filled = 0;
            while (filled < blen)
            {
                r_uint64 zz = 0;
                if (p4d_v2_get_uvarint(psrc, avail, pos, zz) == 0)
                {
                    return P4DELTA_PARA_ERR;
                }
                r_uint64 run = 0;
                if (p4d_v2_get_uvarint(psrc, avail, pos, run) == 0)
                {
                    return P4DELTA_PARA_ERR;
                }
                if (run == 0 || filled + run > blen)
                {
                    return P4DELTA_PARA_ERR;
                }
                T v = (T)p4d_v2_unzz(zz);
                for (r_uint64 k = 0; k < run; ++k)
                {
                    out[filled + (r_uint32)k] = v;
                }
                filled += (r_uint32)run;
            }
            out_cnt += blen;
            return P4DELTA_OK;
        }

        //P4D 块：三个位平面各自按位偏移批式读取（v1 M4 同构），全部按流长收口
        r_uint8 has_sign = (flags & P4D_V2_FLAG_HAS_SIGN) ? 1 : 0;
        r_uint32 mb = (has_sign != 0 ? 1 : 0) + ((exp_cnt == 0) ? 0 : 1);
        r_uint32 payload = pos;   //payload 起点（流内绝对偏移，字节对齐）
        r_uint32 mLeft = 0;
        r_uint64 mAcc = 0;
        r_uint32 mOff = 0;        //payload 内位偏移（标记平面从 0 起）
        r_uint32 nLeft = 0;
        r_uint64 nAcc = 0;
        r_uint32 nOff = blen * mb;
        r_uint32 eLeft = 0;
        r_uint64 eAcc = 0;
        r_uint32 eOff = blen * mb + nor_cnt * nor_width;
        r_uint64 mask_nor = width_mask(nor_width);
        r_uint64 mask_exp = width_mask(exp_width);

        //变换重建状态
        T prev = (T)first;
        T d1 = 0;
        for (r_uint32 i = 0; i < blen; ++i)
        {
            r_uint32 sign = 1;
            r_uint8 is_exc = 0;
            if (mb == 2)
            {
                if (mLeft == 0)
                {
                    mLeft = 32;   //64/2 个标记
                    mAcc = p4d_load64(psrc, payload + (mOff >> 3), avail) >> (mOff & 7);
                    mOff += 64;
                }
                r_uint32 mkv = (r_uint32)(mAcc & 3);
                mAcc >>= 2;
                --mLeft;
                is_exc = (mkv & 1) ? 0 : 1;
                sign = (mkv >> 1) & 1;
            }
            else if (mb == 1)
            {
                if (mLeft == 0)
                {
                    mLeft = 64;   //64/1 个标记
                    mAcc = p4d_load64(psrc, payload + (mOff >> 3), avail) >> (mOff & 7);
                    mOff += 64;
                }
                r_uint32 mkv = (r_uint32)(mAcc & 1);
                mAcc >>= 1;
                --mLeft;
                if (exp_cnt > 0)
                {
                    is_exc = mkv ? 0 : 1;
                }
                else
                {
                    sign = mkv;
                }
            }

            r_uint64 v;
            if (is_exc)
            {
                if (eLeft == 0)
                {
                    //exp_width==0 时 exp_cnt 必为 0（检测已拦截），此处 exp_width 至少 1
                    r_uint32 batch = (exp_width == 0 || exp_width >= 64) ? 1 : (64 / exp_width);
                    r_uint32 bw = batch * exp_width;
                    if ((eOff & 7) + bw > 64)
                    {
                        eAcc = (p4d_load64(psrc, payload + (eOff >> 3), avail) >> (eOff & 7))
                             | (p4d_load64(psrc, payload + (eOff >> 3) + 8, avail) << (64 - (eOff & 7)));
                    }
                    else
                    {
                        eAcc = p4d_load64(psrc, payload + (eOff >> 3), avail) >> (eOff & 7);
                    }
                    eLeft = batch;
                    eOff += bw;
                }
                v = eAcc & mask_exp;
                eAcc = (exp_width < 64) ? (eAcc >> exp_width) : 0;
                --eLeft;
            }
            else
            {
                if (nLeft == 0)
                {
                    r_uint32 batch = (nor_width >= 64) ? 1 : (64 / nor_width);
                    r_uint32 bw = batch * nor_width;
                    if ((nOff & 7) + bw > 64)
                    {
                        nAcc = (p4d_load64(psrc, payload + (nOff >> 3), avail) >> (nOff & 7))
                             | (p4d_load64(psrc, payload + (nOff >> 3) + 8, avail) << (64 - (nOff & 7)));
                    }
                    else
                    {
                        nAcc = p4d_load64(psrc, payload + (nOff >> 3), avail) >> (nOff & 7);
                    }
                    nLeft = batch;
                    nOff += bw;
                }
                v = nAcc & mask_nor;
                nAcc = (nor_width < 64) ? (nAcc >> nor_width) : 0;
                --nLeft;
            }
            T mag = (T)v;

            //逆变换重建
            T val;
            if (transform == 0)
            {
                val = sign ? mag : -mag;
            }
            else if (transform == 1)
            {
                T step = sign ? mag : -mag;
                val = (i == 0) ? (T)first : (T)(prev + step);
                prev = val;
            }
            else
            {
                T step = sign ? mag : -mag;
                if (i == 0)
                {
                    val = (T)first;
                }
                else
                {
                    d1 = (T)(d1 + step);
                    val = (T)(prev + d1);
                }
                prev = val;
            }
            out[i] = val;
        }
        out_cnt += blen;

        //游标推进到块尾（含 8 字节尾垫，与编码端 plen 公式一致）
        r_uint32 total_bits = blen * mb + nor_cnt * nor_width + exp_cnt * exp_width;
        pos = payload + bit_cnt_to_byte_cnt(total_bits) + 8;
        return P4DELTA_OK;
    }

    //v2 列流解码入口：读流头（版本号必须是 2、总条数、变换方式），
    //然后逐块调 p4d_v2_decode_block 直到填满全部条数。
    //data_len 是调用方目标缓冲的实际容量——流头里的 n 只表示"流声称有多少条"，
    //如果损坏数据的 n 超过调用方缓冲容量，这里直接报参数错误而非越界写。
    //版本号不匹配或块损坏时返回参数错误，不会产生错误数据也不会崩溃。
    template <typename T>
    r_uint32 decompressColumnV2(const r_uint8* psrc, r_uint32 clen, T* pdst_buf, r_uint32& dlen, r_uint64 data_len)
    {
        dlen = 0;
        if (psrc == NULL || clen < 6)
        {
            return P4DELTA_PARA_ERR;
        }
        if (psrc[0] != (r_uint8)P4D_V2_VERSION)
        {
            return P4DELTA_PARA_ERR;
        }
        r_uint32 n = 0;
        memcpy(&n, psrc + 1, 4);
        r_int8 transform = (r_int8)psrc[5];
        if (transform < 0 || transform > 2)
        {
            return P4DELTA_PARA_ERR;
        }
        if (n == 0)
        {
            return P4DELTA_OK;
        }
        //流声称的条数超过调用方缓冲容量：坏数据，不越界写
        if ((r_uint64)n > data_len)
        {
            return P4DELTA_PARA_ERR;
        }

        r_uint32 pos = 6;
        r_uint32 out_cnt = 0;
        while (out_cnt < n)
        {
            r_uint32 st = p4d_v2_decode_block<T>(psrc, clen, pos, transform, pdst_buf, n, out_cnt);
            if (st != P4DELTA_OK)
            {
                return st;
            }
            if (pos > clen)
            {
                return P4DELTA_PARA_ERR;
            }
        }
        if (out_cnt != n)
        {
            return P4DELTA_PARA_ERR;
        }
        dlen = n;
        return P4DELTA_OK;
    }

    //v2 变换自动选择：对整列数据分别用 原值(0)/差分(1)/二阶差分(2) 三种变换试算体积，
    //选体积最小的那个返回。调用方拿到返回值后传给 compressColumnV2 的 transform 参数。
    //时间类数据（等间隔时间戳）通常选 2（二阶差分后全零走游程），
    //价格类数据通常选 1（差分后值变小），随机数据选 0（变换反而更大就不变换）。
    template <typename T>
    static inline r_int8 chooseTransformV2(const T* psrc, r_uint32 src_len, float ratio)
    {
        if (src_len == 0 || psrc == NULL)
        {
            return 1;
        }
        r_uint64 best = 0;
        r_int8 best_tr = 1;
        for (r_int8 tr = 0; tr <= 2; ++tr)
        {
            r_uint64 total = 0;
            r_uint32 off = 0;
            while (off < src_len)
            {
                r_uint32 blen = src_len - off;
                if (blen > P4D_V2_BLOCK_VALUES)
                {
                    blen = P4D_V2_BLOCK_VALUES;
                }
                r_uint32 flags = 0;
                r_uint32 nw = 0;
                r_uint32 ew = 0;
                r_uint32 nc = 0;
                total += p4d_v2_block_estimate<T>(psrc + off, blen, tr, ratio, flags, nw, ew, nc) + 15;
                off += blen;
            }
            if (tr == 0 || total < best)
            {
                best = total;
                best_tr = tr;
            }
        }
        return best_tr;
    }
}
#endif  //__RZRK_P4DELTA_HPP__
