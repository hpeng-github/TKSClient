#ifndef __TKC_AI_AIENGINE_ILLMSERVICE_H__
#define __TKC_AI_AIENGINE_ILLMSERVICE_H__

#include "AiEngineDef.h"
#include "AiToolDef.h"

namespace tkc
{
    enum ELlmBackend
    {
        LLM_BACKEND_NONE = 0,
        LLM_BACKEND_LOCAL_OLLAMA = 1,
        LLM_BACKEND_REMOTE_API = 2
    };

    // API 请求格式
    enum ELlmApiFormat
    {
        LLM_API_FORMAT_OPENAI = 0,      // OpenAI 兼容 (/v1/chat/completions)
        LLM_API_FORMAT_ANTHROPIC = 1,   // Anthropic Claude (/v1/messages)
        LLM_API_FORMAT_OLLAMA = 2       // Ollama (/api/generate)
    };

    struct SLlmConfig
    {
        r_int32                   m_nBackend;
        r_int32                   m_nApiFormat;     // ELlmApiFormat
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

        // === Function Calling 扩展 ===

        // 获取当前 API 格式 (ELlmApiFormat)
        virtual r_int32 getApiFormat() const = 0;

        // 同步完成 (带工具定义)
        // vContext: 完整对话上下文 (含 system/user/assistant/tool 角色消息)
        // jaToolsJson: OpenAI 或 Anthropic 格式的 tools 数组 (由 CAiToolManager 序列化)
        // 返回: 包含文本或 tool_calls 的响应
        virtual SAiLlmResponse completeWithTools(
            const std::vector<SAiMessage>& vContext,
            const QJsonArray& jaToolsJson) = 0;

        // 中止当前流式请求
        virtual void abortStream() = 0;
    };
}

#endif // __TKC_AI_AIENGINE_ILLMSERVICE_H__
