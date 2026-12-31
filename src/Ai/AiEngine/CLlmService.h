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

        r_int32 getApiFormat() const override;
        SAiLlmResponse completeWithTools(
            const std::vector<SAiMessage>& vContext,
            const QJsonArray& jaToolsJson) override;

        void abortStream() override;

    private:
        // === completeWithTools 内部实现 ===
        QJsonObject buildOpenAiWithToolsBody(
            const std::vector<SAiMessage>& vContext,
            const QJsonArray& jaToolsJson) const;

        QJsonObject buildAnthropicWithToolsBody(
            const std::vector<SAiMessage>& vContext,
            const QJsonArray& jaToolsJson) const;

        SAiLlmResponse parseOpenAiWithToolsResponse(const QJsonObject& jsonObj) const;
        SAiLlmResponse parseAnthropicWithToolsResponse(const QJsonObject& jsonObj) const;

        SLlmConfig      m_sConfig;
        bool            m_bInitialized;
        QNetworkReply*  m_pStreamReply;  // 当前流式请求的 reply, 用于 abort
    };
}

#endif // __TKC_AI_AIENGINE_CLLMSERVICE_H__
