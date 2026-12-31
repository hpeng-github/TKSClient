#ifndef __TKC_AI_AIENGINE_CAICONTEXTMANAGER_H__
#define __TKC_AI_AIENGINE_CAICONTEXTMANAGER_H__

#include "AiEngineDef.h"

namespace tkc
{
    class DLL_TRANS_AIENGINE CAiContextManager
    {
    public:
        CAiContextManager();
        ~CAiContextManager();

        void addMessage(r_int32 nRole, const QString& qsContent);
        std::vector<SAiMessage> getHistory(r_int32 nMaxCount = 20) const;
        void setMarketContext(const QString& qsContext);
        QString getMarketContext() const;
        void clear();

    private:
        std::vector<SAiMessage>     m_vHistory;
        QString                     m_qsMarketContext;
        mutable tku::RWMutex          m_mtx;
    };
}

#endif // __TKC_AI_AIENGINE_CAICONTEXTMANAGER_H__
