#include "CTableStruct.h"

namespace tkb
{
    // ── thread_local 注册表 (定义在 BaseTable DLL, 通过导出函数跨 DLL 共享) ──
    namespace detail
    {
        thread_local std::vector<IDualValueBase*>* g_pCurrentDualRegistry = nullptr;

        std::vector<IDualValueBase*>*& currentDualRegistry()
        {
            return g_pCurrentDualRegistry;
        }
    }

    /************************************************************************/
    /* class IBaseTableData                                                 */
    /************************************************************************/
    IBaseTableData::IBaseTableData()
        : m_uHashKey(0)
        , m_nAddSeq(-1)
    {
        // 设置 thread_local 注册指针, 子类 DualValue 成员构造时自动注册
        detail::currentDualRegistry() = &m_dualFields;
    }

    IBaseTableData::~IBaseTableData()
    {
        if (detail::currentDualRegistry() == &m_dualFields)
            detail::currentDualRegistry() = nullptr;
    }

    QString IBaseTableData::key()
    {
        return QString::number(m_nAddSeq);
    }

    void IBaseTableData::snapshotDisplay()
    {
        for (IDualValueBase* p : m_dualFields)
            p->snapshot();
    }

    void IBaseTableData::enableDualDisplay(bool b)
    {
        for (IDualValueBase* p : m_dualFields)
            p->enableDual(b);
    }

    r_uint64 IBaseTableData::hashKey(bool bGenerate)
    {
        if (bGenerate)
        {
            m_uHashKey = tkb::hash(key());
        }
        return m_uHashKey;
    }

    EAligns IBaseTableData::alignFlag(r_int32 nColID) const
    {
        return tkb::ALN_NONE;
    }

}
