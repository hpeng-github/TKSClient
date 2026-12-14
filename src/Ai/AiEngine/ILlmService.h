#ifndef __TKC_AI_AIENGINE_ILLMSERVICE_H__
#define __TKC_AI_AIENGINE_ILLMSERVICE_H__

#include "AiEngineDef.h"

namespace tkc
{
    enum ELlmBackend
    {
        LLM_BACKEND_NONE = 0,
        LLM_BACKEND_LOCAL_OLLAMA = 1,
        LLM_BACKEND_REMOTE_API = 2
    };

    struct SLlmConfig
    {
        r_int32                   m_nBackend;
        QString                   m_qsEndpoint;
        QString                   m_qsModel;
        QString                   m_qsApiKey;
        r_int32                   m_nMaxTokens;
        r_float64                 m_fTemperature;
    };

    class DLL_TRANS_AIENGINE ILlmService
    {
    public:
        virtual ~ILlmService() {}
        virtual bool initialize(const SLlmConfig& sConfig) = 0;
        virtual void shutdown() = 0;
        virtual QString complete(const QString& qsPrompt,
                                 const std::vector<SAiMessage>& vHistory) = 0;
        virtual void completeStream(const QString& qsPrompt,
            const std::vector<SAiMessage>& vHistory,
            boost::function<void(const QString&)> fnOnToken,
            boost::function<void()> fnOnDone) = 0;
    };
}

#endif // __TKC_AI_AIENGINE_ILLMSERVICE_H__
