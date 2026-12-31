#include "CExecutorHub.h"
#include "CThreadPool.h"
#include "CStrand.h"
#include <utils/Template/CAutoSingletonT.hpp>

IMPL_AUTOSINGLETONT(tku::CExecutorHub);

namespace tku
{
    /************************************************************************/
    /* CExecutorHubPrivate                                                  */
    /************************************************************************/
    class CExecutorHubPrivate
    {
    public:
        CExecutorHubPrivate(CExecutorHub* _this) : impl(_this) {}

        CExecutorHub*                                     impl;
        std::map<EThreadPoolType, boost::shared_ptr<CThreadPool> >  m_pools;
    };

    /************************************************************************/
    /* CExecutorHub                                                         */
    /************************************************************************/
    CExecutorHub::CExecutorHub()
    {
        impl = boost::make_shared<CExecutorHubPrivate>(this);
    }

    CExecutorHub::~CExecutorHub()
    {
        shutdown();
    }

    void CExecutorHub::init(const std::map<EThreadPoolType, PoolConfig>& configs)
    {
        for (const std::pair<const EThreadPoolType, PoolConfig>& item : configs)
        {
            boost::shared_ptr<CThreadPool> pPool = boost::make_shared<CThreadPool>();
            pPool->start(item.second.nThreadCount);
            impl->m_pools[item.first] = pPool;
        }
    }

    void CExecutorHub::init(const std::map<std::string, PoolConfig>& configs)
    {
        static const std::map<std::string, EThreadPoolType> s_nameMap = {
            {"quote",   POOL_QUOTE},
            {"trade",   POOL_TRADE},
            {"data",    POOL_DATA},
            {"net",     POOL_NET},
            {"general", POOL_GENERAL},
            {"ai",      POOL_AI},
        };

        for (const std::pair<const std::string, PoolConfig>& item : configs)
        {
            std::map<std::string, EThreadPoolType>::const_iterator it = s_nameMap.find(item.first);
            if (it == s_nameMap.end())
                continue;
            boost::shared_ptr<CThreadPool> pPool = boost::make_shared<CThreadPool>();
            pPool->start(item.second.nThreadCount);
            impl->m_pools[it->second] = pPool;
        }
    }

    void CExecutorHub::shutdown()
    {
        for (std::pair<const EThreadPoolType, boost::shared_ptr<CThreadPool> >& item : impl->m_pools)
        {
            if (item.second)
                item.second->stop();
        }
        impl->m_pools.clear();
    }

    CThreadPool* CExecutorHub::pool(EThreadPoolType eType)
    {
        std::map<EThreadPoolType, boost::shared_ptr<CThreadPool> >::iterator it = impl->m_pools.find(eType);
        if (it != impl->m_pools.end() && it->second)
            return it->second.get();
        return nullptr;
    }

    std::shared_ptr<CStrand> CExecutorHub::createStrand(EThreadPoolType eType)
    {
        CThreadPool* pPool = pool(eType);
        if (!pPool)
            return nullptr;
        return std::make_shared<CStrand>(pPool);
    }
}
