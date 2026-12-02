/***
  *  公共函数
  *
  *  @since  2022-8-22
***/

#ifndef __TKU_UTILS_COMMONFUNC_H__
#define __TKU_UTILS_COMMONFUNC_H__

#include <string>

namespace tku
{
    template <typename T>
    inline T invalidValue()
    {
        return (numeric_limits<T>::max)();
    }

    template <>
    inline bool invalidValue()
    {
        return false;
    }

    template <>
    inline char invalidValue()
    {
        return 0;
    }

    template <>
    inline vector<r_int32> invalidValue()
    {
        vector<r_int32> vec(5, 0);
        return vec;
    }

    template <>
    inline vector<double> invalidValue()
    {
        vector<double> vec(5, 0);
        return vec;
    }

    template <>
    inline const vector<double>& invalidValue()
    {
        static vector<double> vec(5, 0);
        return vec;
    }

    template <typename T>
    inline bool isInvalidValue(T t)
    {
        return t == invalidValue<T>();
    }

    template <typename T>
    inline void safeDeletePtr(T*& p)
    {
        if (nullptr != p)
        {
            delete p;
            p = nullptr;
        }
    }

    template <typename T>
    inline void safeDeleteArr(T*& p)
    {
        if (nullptr != p)
        {
            delete[] p;
            p = nullptr;
        }
    }

    template <typename TContainer>
    inline void safeClearContainer(TContainer& container)
    {
        typedef typename TContainer::iterator Iterator;
        for (Iterator it = container.begin(); it != container.end(); ++it)
        {
            if (*it != NULL)
            {
                delete* it;
                *it = NULL;
            }
        }
        container.clear();
    }

    template<typename T>
    T max(const T& a, const T& b)
    {
        return a < b ? b : a;
    }

    template<typename T>
    T min(const T& a, const T& b)
    {
        return a > b ? b : a;
    }

    inline string str_s(const char* const sz)
    {
        return (nullptr != sz) ? sz : "";
    }

    inline r_int32 atoi_s(const char* const sz)
    {
        return (nullptr != sz) ? atoi(sz) : invalidValue<r_int32>();
    }

    inline double atof_s(const char* const sz)
    {
        return (nullptr != sz) ? atof(sz) : invalidValue<double>();
    }
}

#define FMT  fmt::format
#define TK_CLS_ADV_DECL(cls) class cls;
#define TK_CLS_ADV_DECL_EXTRA(spc, cls) namespace ##spc{ class cls; }
#define TKB_CLS_ADV_DECL(cls) namespace tkb{ class cls; }
#define TKC_CLS_ADV_DECL(cls) namespace tkc{ class cls; }
#define TKU_CLS_ADV_DECL(cls) namespace tku{ class cls; }
#define TK_CLS_PTR_DECL(cls) class cls; using cls##Ptr = boost::shared_ptr<cls>;
#define TK_CLS_FRD_DECL(cls) friend class cls;
#define TK_CLS_SUP_DECL(parent) using Super = ##parent;
#define TK_CLS_IMPL_DECL(cls, parent) using Super = ##parent; cls##Ptr impl; friend class cls;
#define TK_NULL(ptr, ...) if ((ptr) == nullptr) return __VA_ARGS__;
#define TK_CALLFUNC(ptr, func, ...) if (ptr) (ptr)->func(__VA_ARGS__)
#define TK_GETFUNC(ptr, func, deft, ...) ([&]() -> decltype((ptr)->func(__VA_ARGS__)) { if(ptr) return (ptr)->func(__VA_ARGS__); return deft; }())

#endif
