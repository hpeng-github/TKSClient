/****************************************************************************
 *  @brief   常用排序算法
 *
 *  @author  hxp
 *  @date    2025-09-12
 *
 *  @details
 *    1.二分查找
 *
 *  @notes
 *    - 1.0：none
 *
 ****************************************************************************/

namespace tku
{
    enum EBinarySearchMode
    {
        BSM_ACCURATE,       // 精确查找：必须由traits compare返回0时才认为找到
        BSM_BLUR,           // 模糊查找：如果未找到compare返回0的元素，则返回一个合适的插入位置
    };

    template <typename TContainer, typename TData, typename TCompareTraits>
    r_int32 blurResult(const TContainer& v, r_int32 nSize, const TData& t, const TCompareTraits& traits, r_int32 nStart, r_int32 nEnd)
    {
        if (nStart >= 0 && nStart < nSize)
        {
            const TData& sd = v[nStart];
            r_int32 nCompare1 = traits->compare(t, sd);
            if (nCompare1 > 0)
            {
                return nStart + 1;
            }
            else
            {
                if (nEnd >= 0 && nEnd < nSize)
                {
                    const TData& ed = v[nEnd];
                    r_int32 nCompare2 = traits->compare(t, ed);
                    return (nCompare2 < 0) ? nEnd : nStart;
                }
                else
                {
                    return 0;
                }
            }
        }
        else if (nEnd >= 0 && nEnd < nSize)
        {
            const TData& ed = v[nEnd];
            r_int32 nCompare2 = traits->compare(t, ed);
            return (nCompare2 < 0) ? nEnd : nSize;
        }
        return -1;
    }


    /**
     *  二分查找
     *  目前对数据的要求：
     *  容器类TContainer：数组，或重载了[]运算符的容器类。
     *  元素类TData：目标数据 简单数据类型，或自定义类型（需要重定义TCompareTraits）。
     *  比较工具类TCompareTraits：提供元素比较接口。
     *
     *  @param  t       查找目标
     *  @param  v       源数组或其它容器类
     *  @param  nSize   容器大小
     *  @param  traits  比较工具
     *  @return         下标 如未找到返回-1
     */
    template <typename TContainer, typename TData, typename TCompareTraits>
    r_int32 binarySearch(const TContainer& v, r_int32 nSize, const TData& t, const TCompareTraits& traits, EBinarySearchMode mode = BSM_ACCURATE)
    {
        if (nSize <= 0)
        {
            return (BSM_BLUR == mode) ? 0 : -1;
        }

        r_int32 nStart = 0;
        r_int32 nEnd = nSize - 1;

        while (nStart < nEnd)
        {
            r_int32 nMid = (nStart + nEnd) >> 1;
            r_int32 nCompare = traits->compare(t, v[nMid]);
            if (nCompare < 0)
            {
                nEnd = nMid - 1;
            }
            else if (nCompare > 0)
            {
                nStart = nMid + 1;
            }
            else
            {
                return nMid;
            }
        }

        if (nStart == nEnd)
        {
            r_int32 nCompare = traits->compare(t, v[nStart]);
            if (0 == nCompare)
            {
                return nStart;
            }
        }

        return (BSM_BLUR == mode) ? blurResult<TContainer, TData, TCompareTraits>(v, nSize, t, traits, nStart, nEnd) : -1;
    }
}
