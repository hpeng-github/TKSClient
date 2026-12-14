#ifndef __TKC_AI_AIENGINE_CRAGSERVICE_H__
#define __TKC_AI_AIENGINE_CRAGSERVICE_H__

#include "IRagService.h"

namespace tkc
{
    class CRagService : public IRagService
    {
    public:
        CRagService();
        ~CRagService();

        bool initialize(const QString& qsIndexPath) override;
        void shutdown() override;
        std::vector<SRagDocument> search(
            const QString& qsQuery, r_int32 nTopK = 5) override;
        bool addDocument(const SRagDocument& sDoc) override;

    private:
        QString         m_qsIndexPath;
        bool            m_bInitialized;
    };
}

#endif // __TKC_AI_AIENGINE_CRAGSERVICE_H__
