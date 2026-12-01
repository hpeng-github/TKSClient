#include "CAutoSingletonT.h"

namespace tku
{
    // 通用模板定义已移除 — instance()/release() 的定义仅在
    // IMPL_AUTOSINGLETONT 宏中作为显式特化提供,
    // 调用方只包含 .h (声明), 编译器无法内联, 生成函数调用,
    // 链接时从 DLL 导入 instance() 函数 (函数符号不需要 dllimport),
    // s_pInstance 数据符号在 DLL 内部访问, 不需要 EXE 直接链接。

#define IMPL_AUTOSINGLETONT(class_) \
    namespace tku \
    { \
        template<> class_* CAutoSingletonT<class_>::s_pInstance = nullptr; \
        template<> class_* CAutoSingletonT<class_>::instance() \
        { \
            if (nullptr == s_pInstance) s_pInstance = new class_(); \
            return s_pInstance; \
        } \
        template<> void CAutoSingletonT<class_>::release() \
        { \
            if (nullptr != s_pInstance) { delete s_pInstance; s_pInstance = nullptr; } \
        } \
    } \
    template class __declspec(dllexport) tku::CAutoSingletonT<class_>
}
