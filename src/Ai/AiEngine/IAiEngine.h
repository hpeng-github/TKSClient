#ifndef __TKC_AI_AIENGINE_IAIENGINE_H__
#define __TKC_AI_AIENGINE_IAIENGINE_H__

#include "AiEngineDef.h"
#include "ILlmService.h"
#include "IMlPredictService.h"
#include "IRagService.h"
#include "IFactorMiningService.h"

namespace tkc
{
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
        virtual QString autoStatusMessage() const = 0;
        virtual ILlmService* getLlmService() = 0;
        virtual IMlPredictService* getMlService() = 0;
        virtual IRagService* getRagService() = 0;
        virtual IFactorMiningService* getFactorService() = 0;
    };
}

#endif // __TKC_AI_AIENGINE_IAIENGINE_H__
