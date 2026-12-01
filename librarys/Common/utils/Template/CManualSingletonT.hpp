#include "CManualSingletonT.h"

namespace tku
{
    template<class TypeClass>
    CManualSingletonT<TypeClass>::CManualSingletonT()
    {

    }

    template<class TypeClass>
    CManualSingletonT<TypeClass>::~CManualSingletonT()
    { 
        release();
    }

    template<class TypeClass>
    TypeClass* CManualSingletonT<TypeClass>::instance()
    {
        return s_pInstance;
    }

    template<class TypeClass>
    template<typename ...Args>
    void CManualSingletonT<TypeClass>::initInstance(Args&&... args)
    {
        if (nullptr == s_pInstance)
        {
            s_pInstance = new TypeClass(std::forward<Args>(args)...);
        }
    }

    template<class TypeClass>
    void CManualSingletonT<TypeClass>::release()
    {
        if (nullptr != s_pInstance)
        {
            delete s_pInstance;
            s_pInstance = nullptr;
        }
    }

#define IMPL_MANUALSINGLETONT(class_) \
    namespace tku \
    { \
        template<> class_* CManualSingletonT<class_>::s_pInstance = nullptr; \
    } \
    template class tku::CManualSingletonT<class_>
}