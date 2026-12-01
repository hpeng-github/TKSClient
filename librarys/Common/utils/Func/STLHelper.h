#ifndef __TKU_UTILS_STLHELPER_H__
#define __TKU_UTILS_STLHELPER_H__

namespace tku
{
    // ===============================
    // 查找系列
    // ===============================
    template <typename Key, typename Value>
    bool find(const std::map<Key, Value>& m, const Key& key)
    {
        typename std::map<Key, Value>::const_iterator iter = m.find(key);
        return iter != m.end();
    }

    template <typename T>
    bool contain(const std::set<T>& m, const T& key)
    {
        typename std::set<T>::const_iterator iter = m.find(key);
        return iter != m.end();
    }

    template <typename T>
    bool contain(const std::vector<T>& m, const T& key)
    {
        typename std::vector<T>::const_iterator iter = std::find(m.begin(), m.end(), key);
        return iter != m.end();
    }

    template <typename T>
    bool contain(const std::list<T>& m, const T& key)
    {
        typename std::list<T>::const_iterator iter = std::find(m.begin(), m.end(), key);
        return iter != m.end();
    }

    template <typename Key, typename Value>
    bool contain(const std::map<Key, Value>& m, const Key& key)
    {
        typename std::map<Key, Value>::const_iterator iter = m.find(key);
        return iter != m.end();
    }

    template <typename Key, typename Value>
    bool contain(const unordered_map<Key, Value>& m, const Key& key)
    {
        typename unordered_map<Key, Value>::const_iterator iter = m.find(key);
        return iter != m.end();
    }

    // ===============================
    // 删除系列
    // ===============================
    template <typename T>
    bool remove(std::set<T>& m, const T& key)
    {
        typename std::set<T>::iterator iter = m.find(key);
        if (iter != m.end())
        {
            m.erase(iter);
            return true;
        }
        return false;
    }

    template <typename Key, typename Value>
    bool remove(std::map<Key, Value>& m, const Key& key)
    {
        typename std::map<Key, Value>::iterator iter = m.find(key);
        if (iter != m.end())
        {
            m.erase(iter);
            return true;
        }
        return false;
    }

    template <typename Key, typename Value>
    bool remove(unordered_map<Key, Value>& m, const Key& key)
    {
        typename unordered_map<Key, Value>::iterator iter = m.find(key);
        if (iter != m.end())
        {
            m.erase(iter);
            return true;
        }
        return false;
    }

    template <typename T>
    bool remove(std::vector<T>& m, const T& key)
    {
        typename std::vector<T>::iterator iter = std::find(m.begin(), m.end(), key);
        if (iter != m.end())
        {
            m.erase(iter);
            return true;
        }
        return false;
    }

    template <typename T>
    bool remove(std::list<T>& m, const T& key)
    {
        typename std::list<T>::iterator iter = std::find(m.begin(), m.end(), key);
        if (iter != m.end())
        {
            m.erase(iter);
            return true;
        }
        return false;
    }

    // ===============================
    // 取值系列
    // ===============================
    template <typename Map, typename Key>
    typename Map::mapped_type getMapValue(const Map& m, const Key& key, const typename Map::mapped_type& defaultV = typename Map::mapped_type())
    {
        typename Map::const_iterator iter = m.find(key);
        if (iter != m.end())
        {
            return iter->second;
        }
        return defaultV;
    }

    template <typename Map, typename Key>
    bool getMapValue(const Map& m, const Key& key, typename Map::mapped_type& retValue)
    {
        typename Map::const_iterator iter = m.find(key);
        if (iter != m.end())
        {
            retValue = iter->second;
            return true;
        }
        return false;
    }

    template <typename AssocContainer>
    vector<typename AssocContainer::key_type> keys(const AssocContainer& c)
    {
        vector<typename AssocContainer::key_type> ret;
        if (!c.empty())
        {
            ret.reserve(c.size());

            typename AssocContainer::const_iterator it = c.begin();
            for (; it != c.end(); ++it)
            {
                ret.push_back(it->first);
            }
        }
        return ret;
    }
}
#endif //__TKU_UTILS_STLHELPER_H__
