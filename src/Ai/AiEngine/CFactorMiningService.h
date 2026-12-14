#ifndef __TKC_AI_AIENGINE_CFACTORMININGSERVICE_H__
#define __TKC_AI_AIENGINE_CFACTORMININGSERVICE_H__

#include "IFactorMiningService.h"

namespace tkc
{
    class CFactorMiningService : public IFactorMiningService
    {
    public:
        CFactorMiningService();
        ~CFactorMiningService();

        bool initialize(const QString& qsDataPath) override;
        void shutdown() override;
        std::vector<SFactorResult> mine(
            r_int32 nTargetCount = 20,
            r_int32 nMaxIterations = 100) override;
        SFactorResult evaluate(const QString& qsExpression) override;

    private:
        QString         m_qsDataPath;
        bool            m_bInitialized;
    };
}

#endif // __TKC_AI_AIENGINE_CFACTORMININGSERVICE_H__
