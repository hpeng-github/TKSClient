/***
  *  定义flag
  *
  *  @since  2022-9-4
***/

#ifndef __TKU_UTILS_CFLAGS_H__
#define __TKU_UTILS_CFLAGS_H__

#include <type_traits>
#include <initializer_list>

template<typename Enum, typename Type>
class CFlags
{
    static_assert((std::is_enum<Enum>::value), "CFlags is only usable on enumeration types.");

    typedef void** Zero;
    Type flag;
public:
    typedef Enum enum_type;
    constexpr inline CFlags(const CFlags& f) noexcept : flag(f.flag) {}
    constexpr inline CFlags(Enum f) noexcept : flag(f) {}
    constexpr inline CFlags(Zero = 0) noexcept : flag(0) {}
    constexpr inline CFlags(Type f) noexcept  : flag(f) {}
    constexpr inline CFlags(std::initializer_list<Enum> flags) noexcept : flag(initializer_list_helper_tk(flags.begin(), flags.end())) {}

    constexpr inline void operator+(CFlags other) const noexcept = delete;
    constexpr inline void operator+(Enum other) const noexcept = delete;
    constexpr inline void operator+(r_int32 other) const noexcept = delete;
    constexpr inline void operator-(CFlags other) const noexcept = delete;
    constexpr inline void operator-(Enum other) const noexcept = delete;
    constexpr inline void operator-(r_int32 other) const noexcept = delete;

    constexpr inline CFlags& operator=(const CFlags& f) noexcept { flag = f.flag; return *this; }
    constexpr inline CFlags& operator&=(r_int32 mask) noexcept { flag &= mask; return *this; }
    constexpr inline CFlags& operator|=(CFlags f) noexcept { flag |= f.flag; return *this; }
    constexpr inline CFlags& operator|=(Enum f) noexcept { flag |= f; return *this; }
    constexpr inline CFlags& operator^=(CFlags f) noexcept { flag ^= f.flag; return *this; }
    constexpr inline CFlags& operator^=(Enum f) noexcept { flag ^= f; return *this; }

    constexpr inline operator r_int32() const noexcept { return flag; }

    constexpr inline CFlags operator|(CFlags f) const noexcept { return CFlags(Enum(flag | f.flag)); }
    constexpr inline CFlags operator|(Enum f) const noexcept { return CFlags(Enum(flag | f)); }
    constexpr inline CFlags operator^(CFlags f) const noexcept { return CFlags(Enum(flag ^ f.flag)); }
    constexpr inline CFlags operator^(Enum f) const noexcept { return CFlags(Enum(flag ^ f)); }
    constexpr inline CFlags operator&(r_int32 mask) const noexcept { return CFlags(Enum(flag & mask)); }
    constexpr inline CFlags operator&(Enum f) const noexcept { return CFlags(Enum(flag & f)); }
    constexpr inline CFlags operator~() const noexcept { return CFlags(Enum(~flag)); }

    constexpr inline bool operator!() const noexcept { return !flag; }

    constexpr static inline CFlags fromType(Type f) noexcept { return CFlags(CFlags(f)); }
    constexpr inline Type toType() const noexcept { return flag; }

    constexpr inline bool testFlag(Enum f) const noexcept { return (flag & f) == f && (f != 0 || flag == r_int32(f)); }
    constexpr inline CFlags& setFlag(Enum f, bool on = true) noexcept { return on ? (*this |= f) : (*this &= ~CFlags(f)); }

    friend constexpr inline bool operator==(CFlags lhs, CFlags rhs) noexcept { return lhs.flag == rhs.flag; }
    friend constexpr inline bool operator!=(CFlags lhs, CFlags rhs) noexcept { return lhs.flag != rhs.flag; }
    friend constexpr inline bool operator==(CFlags lhs, Enum rhs) noexcept { return lhs == CFlags(rhs); }
    friend constexpr inline bool operator!=(CFlags lhs, Enum rhs) noexcept { return lhs != CFlags(rhs); }
    friend constexpr inline bool operator==(Enum lhs, CFlags rhs) noexcept { return CFlags(lhs) == rhs; }
    friend constexpr inline bool operator!=(Enum lhs, CFlags rhs) noexcept { return CFlags(lhs) != rhs; }

private:
    constexpr static inline Type initializer_list_helper_tk(typename std::initializer_list<Enum>::const_iterator it,\
        typename std::initializer_list<Enum>::const_iterator end) noexcept {
        return (it == end ? Type(0) : (Type(*it) | initializer_list_helper_tk(it + 1, end)));
    }
};

#define TK_DECLARE_FLAGS(Flags, Enum, Type)\
    using Flags = CFlags<Enum, Type>;

#endif