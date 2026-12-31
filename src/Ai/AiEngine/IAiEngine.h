#ifndef __TKC_AI_AIENGINE_IAIENGINE_H__
#define __TKC_AI_AIENGINE_IAIENGINE_H__

#include "AiEngineDef.h"
#include "AiToolDef.h"
#include "ILlmService.h"
#include "IMlPredictService.h"
#include "IRagService.h"
#include "IFactorMiningService.h"

namespace tkc
{
    class CAiToolManager;

    class DLL_TRANS_AIENGINE IAiEngine
    {
    public:
        virtual ~IAiEngine() {}
        virtual bool initialize() = 0;
        virtual void shutdown() = 0;
        virtual SAiResponse request(const SAiRequest& sReq) = 0;
        virtual void requestAsync(const SAiRequest& sReq,
            boost::function<void(const SAiResponse&)> fnCallback) = 0;
        virtual void requestStream(const SAiRequest& sReq,
            boost::function<void(const QString&)> fnOnChunk,
            boost::function<void()> fnOnDone) = 0;
        virtual void abort() = 0;
        virtual void setModel(r_int32 nModel) = 0;
        virtual void setApiKey(const QString& qsApiKey) = 0;
        virtual void setCustomModel(const QString& qsEndpoint, const QString& qsModel, const QString& qsApiKey) = 0;
        virtual void setCustomModelEx(const QString& qsEndpoint, const QString& qsModel, const QString& qsApiKey, r_int32 nApiFormat) = 0;
        virtual QString autoStatusMessage() const = 0;
        virtual ILlmService* getLlmService() = 0;
        virtual IMlPredictService* getMlService() = 0;
        virtual IRagService* getRagService() = 0;
        virtual IFactorMiningService* getFactorService() = 0;

        // === Function Calling 扩展 ===

        // 获取 Tool Manager
        virtual CAiToolManager* getToolManager() = 0;

        // 带工具的请求 (支持工具调用循环)
        // fnOnToolEvent: 工具执行状态回调 (UI 反馈), 传空 boost::function 表示不监听
        virtual SAiResponse requestWithTools(
            const SAiRequest& sReq,
            boost::function<void(const SAiToolEvent&)> fnOnToolEvent) = 0;

        // 选股请求 (通过 function calling 强制结构化输出)
        // 异步执行, fnOnResult 在主线程回调
        virtual void requestStockScreenAsync(
            const SAiRequest& sReq,
            boost::function<void(const SAiStockScreenResult&)> fnOnResult) = 0;
    };
}

#endif // __TKC_AI_AIENGINE_IAIENGINE_H__
