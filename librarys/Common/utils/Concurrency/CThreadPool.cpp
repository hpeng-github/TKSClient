#include "CThreadPool.h"

namespace tku
{
    /************************************************************************/
    /* CThreadPoolPrivate                                                   */
    /************************************************************************/
    class CThreadPoolPrivate
    {
    public:
        CThreadPoolPrivate(CThreadPool* _this)
            : impl(_this)
            , m_bRunning(false)
            , m_nThreadCount(0)
        {}

        CThreadPool*                         impl;
        std::atomic<bool>                    m_bRunning;
        std::size_t                          m_nThreadCount;
        std::vector<std::jthread>            m_workers;
        std::queue<std::function<void()> >    m_tasks;
        std::mutex                           m_mutex;
        std::condition_variable              m_cv;
    };

    /************************************************************************/
    /* CThreadPool                                                          */
    /************************************************************************/
    CThreadPool::CThreadPool()
    {
        impl = boost::make_shared<CThreadPoolPrivate>(this);
    }

    CThreadPool::~CThreadPool()
    {
        stop();
    }

    void CThreadPool::start(std::size_t nThreads)
    {
        if (impl->m_bRunning.load())
            return;

        if (nThreads == 0)
            nThreads = std::jthread::hardware_concurrency();
        if (nThreads == 0)
            nThreads = 2;

        impl->m_nThreadCount = nThreads;
        impl->m_bRunning.store(true);

        for (std::size_t i = 0; i < nThreads; ++i)
        {
            impl->m_workers.emplace_back([this]() {
                while (true)
                {
                    std::function<void()> task;
                    {
                        std::unique_lock<std::mutex> lock(impl->m_mutex);
                        impl->m_cv.wait(lock, [this]() {
                            return !impl->m_bRunning.load() || !impl->m_tasks.empty();
                        });
                        if (!impl->m_bRunning.load() && impl->m_tasks.empty())
                            return;
                        task = std::move(impl->m_tasks.front());
                        impl->m_tasks.pop();
                    }
                    task();
                }
            });
        }
    }

    void CThreadPool::stop()
    {
        if (!impl->m_bRunning.load())
            return;

        impl->m_bRunning.store(false);
        impl->m_cv.notify_all();

        for (std::jthread& w : impl->m_workers)
        {
            if (w.joinable())
                w.join();
        }
        impl->m_workers.clear();
    }

    void CThreadPool::enqueueTask(std::function<void()> task)
    {
        {
            std::lock_guard<std::mutex> lock(impl->m_mutex);
            impl->m_tasks.push(std::move(task));
        }
        impl->m_cv.notify_one();
    }

    std::size_t CThreadPool::threadCount() const
    {
        return impl->m_nThreadCount;
    }

    bool CThreadPool::isRunning() const
    {
        return impl->m_bRunning.load();
    }
}
