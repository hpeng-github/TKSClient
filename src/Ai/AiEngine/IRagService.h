#ifndef __TKC_AI_AIENGINE_IRAGSERVICE_H__
#define __TKC_AI_AIENGINE_IRAGSERVICE_H__

#include "AiEngineDef.h"

namespace tkc
{
    struct SRagDocument
    {
        QString                   m_qsTitle;
        QString                   m_qsContent;
        QString                   m_qsSource;
        r_int64                   m_nTimestamp;
        r_float64                 m_fRelevance;
    };

    class DLL_TRANS_AIENGINE IRagService
    {
    public:
        virtual ~IRagService() {}
        virtual bool initialize(const QString& qsIndexPath) = 0;
        virtual void shutdown() = 0;
        virtual std::vector<SRagDocument> search(
            const QString& qsQuery, r_int32 nTopK = 5) = 0;
        virtual bool addDocument(const SRagDocument& sDoc) = 0;
    };
}

#endif // __TKC_AI_AIENGINE_IRAGSERVICE_H__
