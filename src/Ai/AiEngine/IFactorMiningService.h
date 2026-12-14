#ifndef __TKC_AI_AIENGINE_IFACTORMININGSERVICE_H__
#define __TKC_AI_AIENGINE_IFACTORMININGSERVICE_H__

#include "AiEngineDef.h"

namespace tkc
{
    struct SFactorResult
    {
        QString                   m_qsExpression;
        r_float64                 m_fIc;
        r_float64                 m_fIcIr;
        r_float64                 m_fSharpe;
        r_int32                   m_nRank;
    };

    class DLL_TRANS_AIENGINE IFactorMiningService
    {
    public:
        virtual ~IFactorMiningService() {}
        virtual bool initialize(const QString& qsDataPath) = 0;
        virtual void shutdown() = 0;
        virtual std::vector<SFactorResult> mine(
            r_int32 nTargetCount = 20,
            r_int32 nMaxIterations = 100) = 0;
        virtual SFactorResult evaluate(const QString& qsExpression) = 0;
    };
}

#endif // __TKC_AI_AIENGINE_IFACTORMININGSERVICE_H__
