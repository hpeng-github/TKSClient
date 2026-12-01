/***
  *  自动初始化单例模板类
  *
  *  @since  2022-8-21
***/

#ifndef __TKU_UTILS_CAUTOSINGLETON_T_H__
#define __TKU_UTILS_CAUTOSINGLETON_T_H__

namespace tku
{
    template<class TypeClass>
    class CAutoSingletonT
    {
    public:
        static TypeClass* instance();
        static void release();

    private:
        static TypeClass* s_pInstance;
    };
}
#endif
