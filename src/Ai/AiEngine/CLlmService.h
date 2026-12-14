#ifndef __TKC_AI_AIENGINE_CLLMSERVICE_H__
#define __TKC_AI_AIENGINE_CLLMSERVICE_H__

#include "ILlmService.h"

namespace tkc
{
    class CLlmService : public ILlmService
    {
    public:
        CLlmService();
        ~CLlmService();

        bool initialize(const SLlmConfig& sConfig) override;
        void shutdown() override;
        QString complete(const QString& qsPrompt,
                         const std::vector<SAiMessage>& vHistory) override;
        void completeStream(const QString& qsPrompt,
            const std::vector<SAiMessage>& vHistory,
            boost::function<void(const QString&)> fnOnToken,
            boost::function<void()> fnOnDone) override;

    private:
        SLlmConfig      m_sConfig;
        bool            m_bInitialized;
    };
}

#endif // __TKC_AI_AIENGINE_CLLMSERVICE_H__
