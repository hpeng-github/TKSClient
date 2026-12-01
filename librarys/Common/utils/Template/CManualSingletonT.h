/***
  *  手动初始化单例模板类
  *
  *  @since  2020-5-14
***/

#ifndef __TKU_UTILS_CMANUALSINGLETON_T_H__
#define __TKU_UTILS_CMANUALSINGLETON_T_H__

namespace tku
{
    template<class TypeClass>
    class CManualSingletonT
    {
    public:
        explicit CManualSingletonT();
        virtual ~CManualSingletonT();

        static TypeClass* instance();
        static void release();

        template<typename ...Args>
        static void initInstance(Args&&... args);
        
        CManualSingletonT(const CManualSingletonT&) = delete;  // 禁止拷贝
        CManualSingletonT& operator = (const CManualSingletonT&) = delete;  // 禁止赋值

    private:
        static TypeClass*               s_pInstance;
    };
}
#endif
