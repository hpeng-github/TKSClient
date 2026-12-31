#ifndef __TKU_UTILS_CONCURRENCY_CTHREADPOOL_H__
#define __TKU_UTILS_CONCURRENCY_CTHREADPOOL_H__

#include <utils/UtilsCommon.h>
#include "declspec_3rd.hpp"
#include <utils/Func/commonFunc.h>
#include <functional>
#include <future>
#include <queue>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <type_traits>

namespace tku
{
    TK_CLS_PTR_DECL(CThreadPoolPrivate);

    /// 通用线程池：N 个 worker 线程 + 任务队列
    class DLL_TRANS_UTILS CThreadPool
    {
        TK_CLS_IMPL_DECL(CThreadPoolPrivate, CThreadPool)
    public:
        CThreadPool();
        ~CThreadPool();

        /// 启动线程池（nThreads=0 → hardware_concurrency）
        void start(std::size_t nThreads = 0);

        /// 停止线程池（等待所有任务完成）
        void stop();

        /// 工作线程数
        std::size_t threadCount() const;

        /// 是否正在运行
        bool isRunning() const;

        /// 提交任务，返回 future
        template<typename F>
        std::future<std::invoke_result_t<F> > submit(F&& f)
        {
            using RetType = std::invoke_result_t<F>;
            std::shared_ptr<std::packaged_task<RetType()> > task =
                std::make_shared<std::packaged_task<RetType()> >(std::forward<F>(f));
            std::future<RetType> fut = task->get_future();
            enqueueTask([task]() { (*task)(); });
            return fut;
        }

    private:
        void enqueueTask(std::function<void()> task);
    };
}

#endif
