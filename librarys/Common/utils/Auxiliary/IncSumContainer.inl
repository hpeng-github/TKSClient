namespace tku
{
    template<typename VType>
    TIncSumMap<VType>::TIncSumMap()
        : m_sum(0)
    {

    }

    template<typename VType>
    TIncSumMap<VType>::~TIncSumMap()
    {

    }

    template<typename VType>
    void TIncSumMap<VType>::update(const r_uint64& uKey, VType value)
    {
        VType oldValue = 0;
        typename unordered_map<r_uint64, VType>::iterator iter = m_datas.find(uKey);
        if (m_datas.end() != iter)
        {
            oldValue = iter->second;
            iter->second = value;
        }
        else
        {
            m_datas[uKey] = value;
        }
        m_sum += (value - oldValue);
    }

    template<typename VType>
    void TIncSumMap<VType>::update(const string& strKey, VType value) 
    {
        const r_uint64 uKey = tku::hash(strKey);
        update(uKey, value);
    }

    template<typename VType>
    VType TIncSumMap<VType>::value(const r_uint64& uKey) const
    {
        return tku::getMapValue(m_datas, uKey, 0);
    }

    template<typename VType>
    VType TIncSumMap<VType>::value(const string& strKey) const
    {
        const r_uint64 uKey = tku::hash(strKey);
        return tku::getMapValue(m_datas, uKey, 0);
    }

    template<typename VType>
    bool TIncSumMap<VType>::contain(const r_uint64& uKey) const
    {
        return tku::contain(m_datas, uKey);
    }

    template<typename VType>
    bool TIncSumMap<VType>::contain(const string& strKey) const
    {
        const r_uint64& uKey = tku::hash(strKey);
        return tku::contain(m_datas, uKey);
    }

    template<typename VType>
    void TIncSumMap<VType>::remove(const r_uint64& uKey)
    {
        VType value = getMapValue(m_datas, uKey, 0);
        m_sum -= value;
        tku::remove(m_datas, uKey);
    }

    template<typename VType>
    void TIncSumMap<VType>::remove(const string& strKey)
    {
        const r_uint64& uKey = tku::hash(strKey);
        typename map<r_uint64, VType>::iterator iter = m_datas.find(uKey);
        if (iter != m_datas.end())
        {
            m_sum -= iter->second;
            m_datas.erase(iter);
        }
    }

    template<typename VType>
    VType TIncSumMap<VType>::sum() const
    {
        return m_sum;
    }

    template<typename VType>
    size_t TIncSumMap<VType>::size() const
    {
        return m_datas.size();
    }

    template<typename VType>
    bool TIncSumMap<VType>::empty() const
    {
        return m_datas.empty();
    }

    template<typename VType>
    void TIncSumMap<VType>::clear()
    {
        m_datas.clear();
        m_sum = 0;
    }
}