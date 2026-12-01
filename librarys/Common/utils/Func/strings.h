/****************************************************************************
 *  @brief  ：string辅助类
 *  @author  hxp
 *  @date   : 2025.07.06
 *  @notices：
 *     - 1.0：支持 const char* 和 char 哈希
 ****************************************************************************/

#ifndef __TKU_UTILS_STRINGS_H__
#define __TKU_UTILS_STRINGS_H__

#include "CTypes.h"

constexpr uint64_t FNV_PRIME = 1099511628211ULL;
constexpr uint64_t FNV_OFFSET_BASIS = 14695981039346656037ULL;

constexpr inline uint64_t hash_fnv1a(const char* str, size_t len, r_uint64 hash = FNV_OFFSET_BASIS)
{
    return (len == 0) ? hash : hash_fnv1a(str + 1, len - 1, (hash ^ static_cast<r_uint8>(*str)) * FNV_PRIME);
}

constexpr r_uint64 operator"" _hash(const char* str, size_t len) {
    return hash_fnv1a(str, len);
}

inline uint64_t hash_append(uint64_t h, const char* p, size_t len)
{
    for (size_t i = 0; i < len; ++i)
        h = (h ^ static_cast<uint8_t>(p[i])) * FNV_PRIME;
    return h;
}

namespace tku
{
    inline r_uint64 hash(const string& s)
    { 
        return hash_fnv1a(s.c_str(), s.size());
    }

    inline r_uint64 hash(const char* s)
    {
        return hash_fnv1a(s, char_traits<char>::length(s)); 
    }

    inline r_uint64 hash(const char* s, size_t len)
    {
        return hash_fnv1a(s, len); 
    }

    // 以下基础类型禁用hash
    template <typename T>
    inline r_uint64 genHash(r_uint64, T*) = delete;

    inline r_uint64 genHash(r_uint64 h, float val) = delete;
    inline r_uint64 genHash(r_uint64 h, double val) = delete;
    inline r_uint64 genHash(r_uint64, std::nullptr_t) = delete;

    // --- 通用数值 -> 字符串转换 buffer ---
    template <typename T>
    inline char* to_decimal_string(char* end, T val)
    {
        char* p = end;
        using UnsignedT = typename std::make_unsigned<T>::type;

        UnsignedT u = static_cast<UnsignedT>(val);
        if constexpr (std::is_signed<T>::value)
        {
            if (val < 0)
            {
                u = static_cast<UnsignedT>(-val);
            }
        }

        do {
            *--p = '0' + (u % 10);
            u /= 10;
        } while (u);

        if constexpr (std::is_signed<T>::value)
        {
            if (val < 0) *--p = '-';
        }

        return p;
    }

    // --- int8 ~ int64, uint8 ~ uint64 ---
    template <typename T>
    inline typename std::enable_if<std::is_integral<T>::value, r_uint64>::type
    genHash(r_uint64 h, T val)
    {
        char buf[32];
        char* end = buf + sizeof(buf);
        char* p = to_decimal_string(end, val);
        return hash_append(h, p, end - p);
    }

    // --- bool ---
    inline r_uint64 genHash(r_uint64 h, bool val)
    {
        return hash_append(h, val ? "1" : "0", 1);
    }

    // --- char ---
    inline r_uint64 genHash(r_uint64 h, char c)
    {
        return hash_append(h, &c, 1);
    }

    // --- const char* + len ---
    inline r_uint64 genHash(r_uint64 h, const char* p, size_t len)
    {
        return hash_append(h, p, len);
    }

    // --- const char*（自动长度） ---
    inline r_uint64 genHash(r_uint64 h, const char* p)
    {
        return hash_append(h, p, std::strlen(p));
    }

    // --- std::string ---
    inline r_uint64 genHash(r_uint64 h, const std::string& s)
    {
        return hash_append(h, s.c_str(), s.size());
    }

    // --- string_view（可选） ---
    inline r_uint64 genHash(r_uint64 h, std::string_view s)
    {
        return hash_append(h, s.data(), s.size());
    }

    // --- 带hash的string封装 ---
    class HString {
    public:
        HString(const char* s)
            : str(s)
            , hash(tku::hash(s))
        {

        }

        HString(const string& s)
            : str(s), hash(tku::hash(s))
        {

        }

        // --- operator== ---
        friend bool operator==(const HString& lhs, const string& rhs) {
            return lhs.str == rhs;
        }

        friend bool operator==(const string& lhs, const HString& rhs) {
            return lhs == rhs.str;
        }

        friend bool operator==(const HString& lhs, const char* rhs) {
            return lhs.str == rhs;
        }

        friend bool operator==(const char* lhs, const HString& rhs) {
            return lhs == rhs.str;
        }

        friend bool operator==(const HString& lhs, const HString& rhs) {
            return lhs.str == rhs.str;
        }

        // --- operator!= ---
        friend bool operator!=(const HString& lhs, const string& rhs) {
            return !(lhs == rhs);
        }

        friend bool operator!=(const string& lhs, const HString& rhs) {
            return !(lhs == rhs);
        }

        friend bool operator!=(const HString& lhs, const char* rhs) {
            return !(lhs == rhs);
        }

        friend bool operator!=(const char* lhs, const HString& rhs) {
            return !(lhs == rhs);
        }

        friend bool operator!=(const HString& lhs, const HString& rhs) {
            return !(lhs == rhs);
        }

        // --- 支持输出（可选）---
        friend ostream& operator<<(ostream& os, const HString& hs) {
            return os << hs.str;
        }

        const string str;
        const r_uint64 hash;
    };
}
#endif // __TKU_UTILS_STRINGS_H__