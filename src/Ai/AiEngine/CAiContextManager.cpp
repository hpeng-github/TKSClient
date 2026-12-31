#include "CAiContextManager.h"

namespace tkc
{
    CAiContextManager::CAiContextManager()
    {
    }

    CAiContextManager::~CAiContextManager()
    {
    }

    void CAiContextManager::addMessage(r_int32 nRole, const QString& qsContent)
    {
        tku::WriteLock wl(m_mtx);
        SAiMessage sMsg;
        sMsg.m_nRole = nRole;
        sMsg.m_qsContent = qsContent;
        sMsg.m_nTimestamp = QDateTime::currentMSecsSinceEpoch();
        m_vHistory.push_back(sMsg);

        // 限制历史长度, 防止长时间运行后内存无限增长
        if (m_vHistory.size() > 200)
        {
            m_vHistory.erase(m_vHistory.begin(),
                m_vHistory.begin() + (m_vHistory.size() - 200));
        }
    }

    std::vector<SAiMessage> CAiContextManager::getHistory(r_int32 nMaxCount) const
    {
        tku::ReadLock rl(m_mtx);
        if (m_vHistory.size() <= static_cast<size_t>(nMaxCount))
            return m_vHistory;
        return std::vector<SAiMessage>(m_vHistory.end() - nMaxCount, m_vHistory.end());
    }

    void CAiContextManager::setMarketContext(const QString& qsContext)
    {
        tku::WriteLock wl(m_mtx);
        m_qsMarketContext = qsContext;
    }

    QString CAiContextManager::getMarketContext() const
    {
        tku::ReadLock rl(m_mtx);
        return m_qsMarketContext;
    }

    void CAiContextManager::clear()
    {
        tku::WriteLock wl(m_mtx);
        m_vHistory.clear();
        m_qsMarketContext.clear();
    }
}
