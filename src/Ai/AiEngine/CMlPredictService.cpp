#include "CMlPredictService.h"
#include <utils/Log/CLogCenter.h>

namespace tkc
{
    CMlPredictService::CMlPredictService()
        : m_bInitialized(false)
    {
    }

    CMlPredictService::~CMlPredictService()
    {
        shutdown();
    }

    bool CMlPredictService::initialize(const QString& qsModelDir)
    {
        m_qsModelDir = qsModelDir;

        // ONNX Runtime integration is pending library linkage.
        // Once onnxruntime is linked, intended flow:
        //   1. Load model files from m_qsModelDir (e.g. trend.onnx, volatility.onnx, sentiment.onnx)
        //   2. Create Ort::Session for each model via Ort::Env
        //   3. Cache input/output node names and shapes
        // For now, just log and set the initialized flag.
        LOGI("[AI] ML predict service initialized, model dir='{}', ONNX Runtime linkage pending",
                     qsModelDir.toStdString());

        m_bInitialized = true;
        return true;
    }

    void CMlPredictService::shutdown()
    {
        m_bInitialized = false;
        LOGI("[AI] ML predict service shutdown");
    }

    SPredictResult CMlPredictService::predict(const SPredictInput& sInput)
    {
        SPredictResult sResult;
        sResult.m_bSuccess = false;
        sResult.m_qsError = QStringLiteral("ONNX Runtime not linked");
        sResult.m_fProbability = 0.0;
        sResult.m_nDirection = 0;
        sResult.m_fConfidence = 0.0;

        // Intended ONNX inference flow (pending onnxruntime linkage):
        //   1. Select the appropriate Ort::Session based on sInput.m_nModelType
        //      (ML_MODEL_TREND / ML_MODEL_VOLATILITY / ML_MODEL_SENTIMENT)
        //   2. Build input tensor from sInput.m_vfFeatures (float32, shape [1, feature_count])
        //   3. Run session->Run() with input tensor
        //   4. Parse output tensor to obtain probability / direction / confidence
        //   5. Set sResult.m_bSuccess = true and populate fields
        LOGW("[AI] ML predict: symbol='{}', modelType={}, ONNX Runtime not linked",
                     sInput.m_qsSymbol.toStdString(), sInput.m_nModelType);

        return sResult;
    }

    std::vector<SPredictResult> CMlPredictService::predictBatch(
        const std::vector<SPredictInput>& vInputs)
    {
        std::vector<SPredictResult> vResults;
        vResults.reserve(vInputs.size());

        // Batch inference: loop over each input and call predict().
        // When ONNX Runtime is linked, this could be optimized with a single
        // batched Run() call using a tensor of shape [batch, feature_count].
        for (const SPredictInput& sInput : vInputs)
        {
            vResults.push_back(predict(sInput));
        }

        return vResults;
    }
}
