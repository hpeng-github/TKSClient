#ifndef __TKU_UTILS_CONCURRENCY_CSTRAND_H__
#define __TKU_UTILS_CONCURRENCY_CSTRAND_H__

#include "CThreadPool.h"
#include <functional>
#include <queue>
#include <mutex>
#include <memory>

namespace tku
{
    class CStrand;
    using CStrandPtr = std::shared_ptr<CStrand>;

    /// 串行执行器：同一 strand 上的任务保证顺序执行、不并发。
    /// 不同 strand 可以并发，共享关联的 CThreadPool。
    ///
    /// 用法：
    ///   std::shared_ptr<CStrand> strand = CExecutorHub::instance()->createStrand(POOL_QUOTE);
    ///   strand->post([]{ updateData(); });   // 先执行
    ///   strand->post([]{ notifyUI();  });   // 后执行，保证在 updateData 之后
    class CStrand : public std::enable_shared_from_this<CStrand>
    {
    public:
        explicit CStrand(CThreadPool* pPool)
            : m_pPool(pPool)
            , m_bRunning(false)
        {}

        ~CStrand() = default;

        /// 提交任务到 strand（保证串行执行）
        template<typename F>
        void post(F&& f)
        {
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_tasks.emplace(std::forward<F>(f));
                if (m_bRunning)
                    return;          // drain 正在跑，新任务排队等它处理
                m_bRunning = true;
            }
            std::shared_ptr<CStrand> self = shared_from_this();
            m_pPool->submit([self]() { self->drain(); });
        }

    private:
        void drain()
        {
            while (true)
            {
                std::function<void()> task;
                {
                    std::lock_guard<std::mutex> lock(m_mutex);
                    if (m_tasks.empty())
                    {
                        m_bRunning = false;
                        return;
                    }
                    task = std::move(m_tasks.front());
                    m_tasks.pop();
                }
                task();
            }
        }

        CThreadPool*                         m_pPool;
        std::queue<std::function<void()> >    m_tasks;
        std::mutex                           m_mutex;
        bool                                 m_bRunning;
    };
}

#endif
