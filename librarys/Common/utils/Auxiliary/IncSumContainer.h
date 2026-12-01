/****************************************************************************
 *  @brief   增量快速统计模板类(非线程安全)
 *
 *  @author  hxp
 *  @date    2025-10-15
 *
 *  @details
 *    用户统计数据
 *
 *  @notes
 *    - 1.0：map
 *
 ****************************************************************************/

#ifndef __TKU_UTILS_TINCSUMMAP_H__
#define __TKU_UTILS_TINCSUMMAP_H__

namespace tku
{
    template <typename VType>
    class TIncSumMap
    {
    public:
        TIncSumMap();
        virtual ~TIncSumMap();

        void clear();
        void update(const string& strKey, VType value);
        void update(const r_uint64& uKey, VType value);
        void remove(const string& strKey);
        void remove(const r_uint64& uKey);

        bool empty() const;
        bool contain(const string& strKey) const;
        bool contain(const r_uint64& uKey) const;

        size_t size() const;
        VType sum() const;
        VType value(const string& key) const;
        VType value(const r_uint64& nKey) const;

    protected:
        VType                               m_sum;
        unordered_map<r_uint64, VType>      m_datas;
    };
}

#include "IncSumContainer.inl"

#endif // __TKU_UTILS_TINCSUMMAP_H__
