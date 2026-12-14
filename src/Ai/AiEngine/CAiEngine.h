#ifndef __TKC_AI_AIENGINE_CAIENGINE_H__
#define __TKC_AI_AIENGINE_CAIENGINE_H__

#include "IAiEngine.h"

namespace tkc
{
    class DLL_TRANS_AIENGINE CAiEngine : public IAiEngine
    {
    public:
        CAiEngine();
        ~CAiEngine();

        bool initialize() override;
        void shutdown() override;
        SAiResponse request(const SAiRequest& sReq) override;
        void requestAsync(const SAiRequest& sReq,
            boost::function<void(const SAiResponse&)> fnCallback) override;
        void requestStream(const SAiRequest& sReq,
            boost::function<void(const QString&)> fnOnChunk,
            boost::function<void()> fnOnDone) override;
        void abort() override;
        void setModel(r_int32 nModel) override;
        void setApiKey(const QString& qsApiKey) override;
        void setCustomModel(const QString& qsEndpoint, const QString& qsModel, const QString& qsApiKey) override;
        QString autoStatusMessage() const override;
        ILlmService* getLlmService() override;
        IMlPredictService* getMlService() override;
        IRagService* getRagService() override;
        IFactorMiningService* getFactorService() override;

    private:
        SLlmConfig buildModelConfig(r_int32 nModel) const;
        SLlmConfig selectAutoModel() const;
        bool isModelAvailable(const SLlmConfig& sConfig) const;

        ILlmService*            m_pLlmService;
        IMlPredictService*      m_pMlService;
        IRagService*            m_pRagService;
        IFactorMiningService*   m_pFactorService;
        std::atomic<bool>       m_bAborted;
        QString                 m_qsApiKey;
        QString                 m_qsCustomEndpoint;
        QString                 m_qsCustomModel;
    };
}

#endif // __TKC_AI_AIENGINE_CAIENGINE_H__
