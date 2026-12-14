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
        std::lock_guard<std::mutex> lk(m_mtx);
        SAiMessage sMsg;
        sMsg.m_nRole = nRole;
        sMsg.m_qsContent = qsContent;
        sMsg.m_nTimestamp = QDateTime::currentMSecsSinceEpoch();
        m_vHistory.push_back(sMsg);
    }

    std::vector<SAiMessage> CAiContextManager::getHistory(r_int32 nMaxCount) const
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        if (m_vHistory.size() <= static_cast<size_t>(nMaxCount))
            return m_vHistory;
        return std::vector<SAiMessage>(m_vHistory.end() - nMaxCount, m_vHistory.end());
    }

    void CAiContextManager::setMarketContext(const QString& qsContext)
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        m_qsMarketContext = qsContext;
    }

    QString CAiContextManager::getMarketContext() const
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        return m_qsMarketContext;
    }

    void CAiContextManager::clear()
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        m_vHistory.clear();
        m_qsMarketContext.clear();
    }
}
