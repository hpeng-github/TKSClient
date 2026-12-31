#ifndef __TKC_AI_AIENGINE_CAIENGINE_H__
#define __TKC_AI_AIENGINE_CAIENGINE_H__

#include "IAiEngine.h"
#include <utils/Template/CAutoSingletonT.h>

namespace tkc
{
    class CStrategyToolProvider;
    class IStrategyEngine;

    class DLL_TRANS_AIENGINE CAiEngine : public IAiEngine, public tku::CAutoSingletonT<CAiEngine>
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
        void setCustomModelEx(const QString& qsEndpoint, const QString& qsModel, const QString& qsApiKey, r_int32 nApiFormat);
        QString autoStatusMessage() const override;
        ILlmService* getLlmService() override;
        IMlPredictService* getMlService() override;
        IRagService* getRagService() override;
        IFactorMiningService* getFactorService() override;
        CAiToolManager* getToolManager() override;
        SAiResponse requestWithTools(
            const SAiRequest& sReq,
            boost::function<void(const SAiToolEvent&)> fnOnToolEvent) override;
        void requestStockScreenAsync(
            const SAiRequest& sReq,
            boost::function<void(const SAiStockScreenResult&)> fnOnResult) override;

        // 设置策略引擎 (非接口方法, 供应用层注入)
        void setStrategyEngine(IStrategyEngine* pEngine);

    private:
        SLlmConfig buildModelConfig(r_int32 nModel) const;
        SLlmConfig selectAutoModel() const;
        bool isModelAvailable(const SLlmConfig& sConfig) const;

        ILlmService*            m_pLlmService;
        IMlPredictService*      m_pMlService;
        IRagService*            m_pRagService;
        IFactorMiningService*   m_pFactorService;
        CAiToolManager*         m_pToolManager;
        CStrategyToolProvider*  m_pStrategyToolProvider;
        std::atomic<bool>       m_bAborted;
        QString                 m_qsApiKey;
        QString                 m_qsCustomEndpoint;
        QString                 m_qsCustomModel;
        r_int32                 m_nCustomApiFormat;
        SLlmConfig              m_sActiveConfig;      // 当前已生效的 LLM 配置，避免重复 shutdown/initialize
        bool                    m_bHasActiveConfig;
    };
}

#endif // __TKC_AI_AIENGINE_CAIENGINE_H__
