/****************************************************************************
 *  @brief  ：双缓冲值类型 (live/display 双值, 定时刷新表格用)
 *           未开启双缓冲时 display() 直接返回 live, 仅多一个 nullptr 指针
 *           自注册: 作为 IBaseTableData 子类成员构造时自动登记,
 *           基类 snapshotDisplay/enableDualDisplay 自动遍历, 子类无需写任何代码
 *  @date   : 2026-11-26
 ****************************************************************************/

#ifndef __TKB_LIBRARY_BASETABLE_DUALVALUE_H__
#define __TKB_LIBRARY_BASETABLE_DUALVALUE_H__

#include <utils/Func/CTypes.h>
#include <utils/Func/commonFunc.h>
#include <vector>

namespace tkb
{
    // ── 双缓冲值接口 (用于基类遍历) ──
    class IDualValueBase
    {
    public:
        virtual ~IDualValueBase() = default;
        virtual void snapshot() = 0;
        virtual void enableDual(bool b) = 0;
    };

    // ── thread_local 注册表访问 (导出函数, 跨 DLL 共享同一变量) ──
    namespace detail
    {
        DLL_TRANS_BASETABLE std::vector<IDualValueBase*>*& currentDualRegistry();
    }

    /****************************************************************************
     *  DualValue<T>
     *  - 作为 IBaseTableData 子类的成员变量使用
     *  - 构造时自动注册到所属 IBaseTableData 的 dual 列表
     *  - operator= 写 live, display() 读 display, 零手动管理
     ****************************************************************************/
    template <typename T>
    class DualValue : public IDualValueBase
    {
    public:
        DualValue()
            : m_live(tku::invalidValue<T>())
            , m_pDisp(nullptr)
        {
            std::vector<IDualValueBase*>*& pReg = detail::currentDualRegistry();
            if (pReg)
                pReg->push_back(this);
        }
        explicit DualValue(const T& v) : m_live(v), m_pDisp(nullptr)
        {
            std::vector<IDualValueBase*>*& pReg = detail::currentDualRegistry();
            if (pReg)
                pReg->push_back(this);
        }
        ~DualValue() override { if (m_pDisp) delete m_pDisp; }

        DualValue(DualValue&& other) noexcept
            : m_live(std::move(other.m_live)), m_pDisp(other.m_pDisp)
        { other.m_pDisp = nullptr; }

        DualValue& operator=(DualValue&& other) noexcept
        {
            if (this != &other)
            {
                if (m_pDisp) delete m_pDisp;
                m_live = std::move(other.m_live);
                m_pDisp = other.m_pDisp;
                other.m_pDisp = nullptr;
            }
            return *this;
        }

        // 禁止拷贝 (管理堆指针)
        DualValue(const DualValue&) = delete;
        DualValue& operator=(const DualValue&) = delete;

        /// 写 live 值 (onPriceChanged 等外部更新)
        inline void setLive(const T& v) { m_live = v; }
        inline DualValue& operator=(const T& v) { m_live = v; return *this; }

        /// 读 display 值 (getDisplayQString 等绘制用)
        /// 未开双缓冲 (m_pDisp==nullptr) 时直接返回 live, 零开销
        inline const T& display() const { return m_pDisp ? *m_pDisp : m_live; }

        /// 读 live 值 (闪烁比较等)
        inline const T& live() const { return m_live; }

        // ── IDualValueBase ──
        inline void snapshot() override { if (m_pDisp) *m_pDisp = m_live; }
        inline void enableDual(bool b) override
        {
            if (b && !m_pDisp) m_pDisp = new T(m_live);
            else if (!b && m_pDisp) { delete m_pDisp; m_pDisp = nullptr; }
        }
        inline bool isDualEnabled() const { return m_pDisp != nullptr; }

        /// 隐式转换 (不开双缓冲 = live, 开了 = display)
        inline operator const T&() const { return display(); }

    private:
        T   m_live;
        T*  m_pDisp;
    };

    using DualDouble  = DualValue<double>;
    using DualInt     = DualValue<r_int32>;
    using DualUInt    = DualValue<r_uint32>;
    using DualInt64   = DualValue<r_int64>;
    using DualUInt64  = DualValue<r_uint64>;
    using DualString  = DualValue<QString>;
}

#endif // __TKB_LIBRARY_BASETABLE_DUALVALUE_H__
