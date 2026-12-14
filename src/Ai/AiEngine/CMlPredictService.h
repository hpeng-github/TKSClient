#ifndef __TKC_AI_AIENGINE_CMLPREDICTSERVICE_H__
#define __TKC_AI_AIENGINE_CMLPREDICTSERVICE_H__

#include "IMlPredictService.h"

namespace tkc
{
    class CMlPredictService : public IMlPredictService
    {
    public:
        CMlPredictService();
        ~CMlPredictService();

        bool initialize(const QString& qsModelDir) override;
        void shutdown() override;
        SPredictResult predict(const SPredictInput& sInput) override;
        std::vector<SPredictResult> predictBatch(
            const std::vector<SPredictInput>& vInputs) override;

    private:
        QString         m_qsModelDir;
        bool            m_bInitialized;
    };
}

#endif // __TKC_AI_AIENGINE_CMLPREDICTSERVICE_H__
