#ifndef __TKC_AI_AIENGINE_IMLPREDICTSERVICE_H__
#define __TKC_AI_AIENGINE_IMLPREDICTSERVICE_H__

#include "AiEngineDef.h"

namespace tkc
{
    enum EMlModelType
    {
        ML_MODEL_TREND = 0,
        ML_MODEL_VOLATILITY = 1,
        ML_MODEL_SENTIMENT = 2
    };

    struct SPredictInput
    {
        QString                   m_qsSymbol;
        r_int32                   m_nModelType;
        std::vector<r_float64>    m_vfFeatures;
    };

    struct SPredictResult
    {
        bool                      m_bSuccess;
        r_float64                 m_fProbability;
        r_int32                   m_nDirection;
        r_float64                 m_fConfidence;
        QString                   m_qsError;
    };

    class DLL_TRANS_AIENGINE IMlPredictService
    {
    public:
        virtual ~IMlPredictService() {}
        virtual bool initialize(const QString& qsModelDir) = 0;
        virtual void shutdown() = 0;
        virtual SPredictResult predict(const SPredictInput& sInput) = 0;
        virtual std::vector<SPredictResult> predictBatch(
            const std::vector<SPredictInput>& vInputs) = 0;
    };
}

#endif // __TKC_AI_AIENGINE_IMLPREDICTSERVICE_H__
