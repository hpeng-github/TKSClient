#include "CLlmService.h"
#include <utils/Log/CLogCenter.h>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkRequest>
#include <QtNetwork/QNetworkReply>

namespace tkc
{
    // Message role helpers (using EAiMessageRole from AiEngineDef.h)
    namespace
    {
        QString roleToString(r_int32 nRole)
        {
            switch (nRole)
            {
            case AI_ROLE_SYSTEM:    return QStringLiteral("system");
            case AI_ROLE_ASSISTANT: return QStringLiteral("assistant");
            case AI_ROLE_TOOL:      return QStringLiteral("tool");
            case AI_ROLE_USER:
            default:                return QStringLiteral("user");
            }
        }
    }

    CLlmService::CLlmService()
        : m_bInitialized(false)
        , m_pStreamReply(nullptr)
    {
    }

    CLlmService::~CLlmService()
    {
        shutdown();
    }

    bool CLlmService::initialize(const SLlmConfig& sConfig)
    {
        m_sConfig = sConfig;

        // Validate endpoint URL
        if (m_sConfig.m_qsEndpoint.isEmpty())
        {
            LOGE("[AI] LLM init failed: endpoint URL is empty");
            m_bInitialized = false;
            return false;
        }

        QUrl urlEndpoint(m_sConfig.m_qsEndpoint);
        if (!urlEndpoint.isValid())
        {
            LOGE("[AI] LLM init failed: invalid endpoint URL: '{}'",
                         m_sConfig.m_qsEndpoint.toStdString());
            m_bInitialized = false;
            return false;
        }

        if (m_sConfig.m_qsModel.isEmpty())
        {
            LOGW("[AI] model name is empty, using default");
        }

        m_bInitialized = true;
        LOGI("[AI] LLM service initialized, backend={}, endpoint='{}', model='{}'",
                     m_sConfig.m_nBackend,
                     m_sConfig.m_qsEndpoint.toStdString(),
                     m_sConfig.m_qsModel.toStdString());
        return true;
    }

    void CLlmService::shutdown()
    {
        if (m_bInitialized)
            LOGI("[AI] LLM service shutdown");
        m_bInitialized = false;
    }

    QString CLlmService::complete(const QString& qsPrompt,
                                  const std::vector<SAiMessage>& vHistory)
    {
        if (!m_bInitialized)
        {
            LOGE("[AI] LLM complete: service not initialized");
            return {};
        }

        QNetworkAccessManager networkMgr;
        QNetworkRequest request((QUrl(m_sConfig.m_qsEndpoint)));
        request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

        // Auth header based on API format
        if (m_sConfig.m_nApiFormat == LLM_API_FORMAT_ANTHROPIC && !m_sConfig.m_qsApiKey.isEmpty())
        {
            request.setRawHeader("x-api-key", m_sConfig.m_qsApiKey.toUtf8());
            request.setRawHeader("anthropic-version", "2023-06-01");
        }
        else if (m_sConfig.m_nBackend == LLM_BACKEND_REMOTE_API && !m_sConfig.m_qsApiKey.isEmpty())
        {
            QString qsAuth = QStringLiteral("Bearer %1").arg(m_sConfig.m_qsApiKey);
            request.setRawHeader("Authorization", qsAuth.toUtf8());
        }

        // Build JSON payload based on API format
        QJsonDocument jsonDoc;
        if (m_sConfig.m_nApiFormat == LLM_API_FORMAT_OLLAMA)
        {
            // Ollama /api/generate format
            QJsonObject jsonBody;
            jsonBody["model"] = m_sConfig.m_qsModel;
            jsonBody["prompt"] = qsPrompt;
            jsonBody["stream"] = false;
            if (m_sConfig.m_nMaxTokens > 0)
            {
                QJsonObject jsonOptions;
                jsonOptions["num_predict"] = m_sConfig.m_nMaxTokens;
                jsonBody["options"] = jsonOptions;
            }
            jsonDoc.setObject(jsonBody);
        }
        else if (m_sConfig.m_nApiFormat == LLM_API_FORMAT_ANTHROPIC)
        {
            // Anthropic Claude /v1/messages format
            QJsonArray jaMessages;
            for (const SAiMessage& sMsg : vHistory)
            {
                QJsonObject jsonMsg;
                jsonMsg["role"] = roleToString(sMsg.m_nRole);
                jsonMsg["content"] = sMsg.m_qsContent;
                jaMessages.append(jsonMsg);
            }
            QJsonObject jsonUser;
            jsonUser["role"] = QStringLiteral("user");
            jsonUser["content"] = qsPrompt;
            jaMessages.append(jsonUser);

            QJsonObject jsonBody;
            jsonBody["model"] = m_sConfig.m_qsModel;
            jsonBody["system"] = QStringLiteral(
                "You are a professional AI trading assistant for the A-share market.");
            jsonBody["messages"] = jaMessages;
            jsonBody["max_tokens"] = m_sConfig.m_nMaxTokens > 0 ? m_sConfig.m_nMaxTokens : 4096;
            jsonBody["stream"] = false;
            jsonDoc.setObject(jsonBody);
        }
        else
        {
            // OpenAI-compatible chat completions format
            QJsonArray jaMessages;

            // System message
            QJsonObject jsonSystem;
            jsonSystem["role"] = QStringLiteral("system");
            jsonSystem["content"] = QStringLiteral(
                "You are a professional AI trading assistant for the A-share market.");
            jaMessages.append(jsonSystem);

            // History messages
            for (const SAiMessage& sMsg : vHistory)
            {
                QJsonObject jsonMsg;
                jsonMsg["role"] = roleToString(sMsg.m_nRole);
                jsonMsg["content"] = sMsg.m_qsContent;
                jaMessages.append(jsonMsg);
            }

            // Current user prompt
            QJsonObject jsonUser;
            jsonUser["role"] = QStringLiteral("user");
            jsonUser["content"] = qsPrompt;
            jaMessages.append(jsonUser);

            QJsonObject jsonBody;
            jsonBody["model"] = m_sConfig.m_qsModel;
            jsonBody["messages"] = jaMessages;
            jsonBody["temperature"] = m_sConfig.m_fTemperature;
            if (m_sConfig.m_nMaxTokens > 0)
                jsonBody["max_tokens"] = m_sConfig.m_nMaxTokens;
            jsonBody["stream"] = false;
            jsonDoc.setObject(jsonBody);
        }

        QByteArray baPayload = jsonDoc.toJson(QJsonDocument::Compact);

        LOGI("[AI] LLM sending POST to '{}', payload size={} bytes",
                     m_sConfig.m_qsEndpoint.toStdString(), baPayload.size());

        // Send POST request
        QNetworkReply* pReply = networkMgr.post(request, baPayload);

        // Synchronous wait via QEventLoop
        QEventLoop loop;
        QObject::connect(pReply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
        QTimer::singleShot(60000, &loop, &QEventLoop::quit); // 60s timeout
        loop.exec();

        if (pReply->error() != QNetworkReply::NoError)
        {
            LOGE("[AI] LLM network error: '{}'",
                         pReply->errorString().toStdString());
            pReply->deleteLater();
            return {};
        }

        QByteArray baResponse = pReply->readAll();
        pReply->deleteLater();

        // Parse JSON response
        QJsonParseError parseError;
        QJsonDocument jsonResp = QJsonDocument::fromJson(baResponse, &parseError);
        if (parseError.error != QJsonParseError::NoError)
        {
            LOGE("[AI] LLM JSON parse error: '{}'",
                         parseError.errorString().toStdString());
            return {};
        }

        QJsonObject jsonObj = jsonResp.object();

        QString qsContent;

        if (m_sConfig.m_nApiFormat == LLM_API_FORMAT_OLLAMA)
        {
            // Ollama response: {"response": "...", "done": true}
            qsContent = jsonObj["response"].toString();
        }
        else if (m_sConfig.m_nApiFormat == LLM_API_FORMAT_ANTHROPIC)
        {
            // Claude response: {"content": [{"type":"text", "text":"..."}]}
            QJsonArray jaContent = jsonObj["content"].toArray();
            if (!jaContent.isEmpty())
            {
                QJsonObject jsonBlock = jaContent[0].toObject();
                qsContent = jsonBlock["text"].toString();
            }
        }
        else
        {
            // OpenAI-compatible response: {"choices": [{"message": {"content": "..."}}]}
            QJsonArray jaChoices = jsonObj["choices"].toArray();
            if (!jaChoices.isEmpty())
            {
                QJsonObject jsonChoice = jaChoices[0].toObject();
                QJsonObject jsonMessage = jsonChoice["message"].toObject();
                qsContent = jsonMessage["content"].toString();
            }
        }

        LOGI("[AI] LLM response received, content length={}",
                     qsContent.length());

        return qsContent;
    }

    void CLlmService::completeStream(const QString& qsPrompt,
        const std::vector<SAiMessage>& vHistory,
        boost::function<void(const QString&)> fnOnToken,
        boost::function<void()> fnOnDone)
    {
        if (!m_bInitialized)
        {
            LOGE("[AI] LLM completeStream: service not initialized");
            if (fnOnDone)
                fnOnDone();
            return;
        }

        QNetworkAccessManager* pNetworkMgr = new QNetworkAccessManager();
        QNetworkRequest request((QUrl(m_sConfig.m_qsEndpoint)));
        request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

        // Auth header based on API format
        if (m_sConfig.m_nApiFormat == LLM_API_FORMAT_ANTHROPIC && !m_sConfig.m_qsApiKey.isEmpty())
        {
            request.setRawHeader("x-api-key", m_sConfig.m_qsApiKey.toUtf8());
            request.setRawHeader("anthropic-version", "2023-06-01");
        }
        else if (m_sConfig.m_nBackend == LLM_BACKEND_REMOTE_API && !m_sConfig.m_qsApiKey.isEmpty())
        {
            QString qsAuth = QStringLiteral("Bearer %1").arg(m_sConfig.m_qsApiKey);
            request.setRawHeader("Authorization", qsAuth.toUtf8());
        }

        // Build JSON payload with stream=true
        QJsonDocument jsonDoc;
        if (m_sConfig.m_nApiFormat == LLM_API_FORMAT_OLLAMA)
        {
            // Ollama streaming format
            QJsonObject jsonBody;
            jsonBody["model"] = m_sConfig.m_qsModel;
            jsonBody["prompt"] = qsPrompt;
            jsonBody["stream"] = true;
            if (m_sConfig.m_nMaxTokens > 0)
            {
                QJsonObject jsonOptions;
                jsonOptions["num_predict"] = m_sConfig.m_nMaxTokens;
                jsonBody["options"] = jsonOptions;
            }
            jsonDoc.setObject(jsonBody);
        }
        else if (m_sConfig.m_nApiFormat == LLM_API_FORMAT_ANTHROPIC)
        {
            // Anthropic Claude streaming format
            QJsonArray jaMessages;
            for (const SAiMessage& sMsg : vHistory)
            {
                QJsonObject jsonMsg;
                jsonMsg["role"] = roleToString(sMsg.m_nRole);
                jsonMsg["content"] = sMsg.m_qsContent;
                jaMessages.append(jsonMsg);
            }
            QJsonObject jsonUser;
            jsonUser["role"] = QStringLiteral("user");
            jsonUser["content"] = qsPrompt;
            jaMessages.append(jsonUser);

            QJsonObject jsonBody;
            jsonBody["model"] = m_sConfig.m_qsModel;
            jsonBody["system"] = QStringLiteral(
                "You are a professional AI trading assistant for the A-share market.");
            jsonBody["messages"] = jaMessages;
            jsonBody["max_tokens"] = m_sConfig.m_nMaxTokens > 0 ? m_sConfig.m_nMaxTokens : 4096;
            jsonBody["stream"] = true;
            jsonDoc.setObject(jsonBody);
        }
        else
        {
            // OpenAI-compatible streaming format
            QJsonArray jaMessages;

            QJsonObject jsonSystem;
            jsonSystem["role"] = QStringLiteral("system");
            jsonSystem["content"] = QStringLiteral(
                "You are a professional AI trading assistant for the A-share market.");
            jaMessages.append(jsonSystem);

            for (const SAiMessage& sMsg : vHistory)
            {
                QJsonObject jsonMsg;
                jsonMsg["role"] = roleToString(sMsg.m_nRole);
                jsonMsg["content"] = sMsg.m_qsContent;
                jaMessages.append(jsonMsg);
            }

            QJsonObject jsonUser;
            jsonUser["role"] = QStringLiteral("user");
            jsonUser["content"] = qsPrompt;
            jaMessages.append(jsonUser);

            QJsonObject jsonBody;
            jsonBody["model"] = m_sConfig.m_qsModel;
            jsonBody["messages"] = jaMessages;
            jsonBody["temperature"] = m_sConfig.m_fTemperature;
            if (m_sConfig.m_nMaxTokens > 0)
                jsonBody["max_tokens"] = m_sConfig.m_nMaxTokens;
            jsonBody["stream"] = true;
            jsonDoc.setObject(jsonBody);
        }

        QByteArray baPayload = jsonDoc.toJson(QJsonDocument::Compact);

        LOGI("[AI] LLM sending streaming POST to '{}'",
                     m_sConfig.m_qsEndpoint.toStdString());

        QNetworkReply* pReply = pNetworkMgr->post(request, baPayload);
        m_pStreamReply = pReply;

        // Heap-allocated buffer for incomplete SSE/chunk data.
        // This outlives the function call since the stream is asynchronous.
        QByteArray* pBuffer = new QByteArray();
        bool* pInThinking = new bool(false);
        r_int32 nApiFormat = m_sConfig.m_nApiFormat;

        // Process readyRead: parse each chunk and emit tokens
        QObject::connect(pReply, &QIODevice::readyRead, [pReply, pBuffer, pInThinking, nApiFormat, fnOnToken, this]() {
            // abort 后不再处理接收到的数据
            if (m_pStreamReply != pReply)
                return;
            QByteArray baChunk = pReply->readAll();
            pBuffer->append(baChunk);

            while (true)
            {
                r_int32 nIdx = pBuffer->indexOf('\n');
                if (nIdx < 0)
                    break;

                QByteArray baLine = pBuffer->left(nIdx).trimmed();
                *pBuffer = pBuffer->mid(nIdx + 1);

                if (baLine.isEmpty())
                    continue;

                QString qsToken;

                if (nApiFormat == LLM_API_FORMAT_OLLAMA)
                {
                    // Ollama: each line is JSON {"response": "token", "done": false}
                    QJsonParseError parseError;
                    QJsonDocument jsonChunk = QJsonDocument::fromJson(baLine, &parseError);
                    if (parseError.error == QJsonParseError::NoError)
                    {
                        QJsonObject jsonObj = jsonChunk.object();
                        if (jsonObj.contains("response"))
                            qsToken = jsonObj["response"].toString();
                    }
                }
                else if (nApiFormat == LLM_API_FORMAT_ANTHROPIC)
                {
                    // Claude SSE: "event: content_block_delta" + "data: {json}"
                    QString qsLine = QString::fromUtf8(baLine);
                    if (qsLine.startsWith(QStringLiteral("data: ")))
                    {
                        QString qsData = qsLine.mid(6);
                        QJsonParseError parseError;
                        QJsonDocument jsonChunk = QJsonDocument::fromJson(qsData.toUtf8(), &parseError);
                        if (parseError.error == QJsonParseError::NoError)
                        {
                            QJsonObject jsonObj = jsonChunk.object();
                            QString qsType = jsonObj["type"].toString();
                            if (qsType == QStringLiteral("content_block_delta"))
                            {
                                QJsonObject jsonDelta = jsonObj["delta"].toObject();
                                if (jsonDelta.contains("text"))
                                    qsToken = jsonDelta["text"].toString();
                            }
                        }
                    }
                }
                else
                {
                    // OpenAI SSE: "data: {json}" or "data: [DONE]"
                    QString qsLine = QString::fromUtf8(baLine);
                    if (qsLine.startsWith(QStringLiteral("data: ")))
                    {
                        QString qsData = qsLine.mid(6);
                        if (qsData == QStringLiteral("[DONE]"))
                            break;

                        QJsonParseError parseError;
                        QJsonDocument jsonChunk = QJsonDocument::fromJson(qsData.toUtf8(), &parseError);
                        if (parseError.error == QJsonParseError::NoError)
                        {
                            QJsonObject jsonObj = jsonChunk.object();
                            QJsonArray jaChoices = jsonObj["choices"].toArray();
                            if (!jaChoices.isEmpty())
                            {
                                QJsonObject jsonChoice = jaChoices[0].toObject();
                                QJsonObject jsonDelta = jsonChoice["delta"].toObject();
                                if (jsonDelta.contains("reasoning_content"))
                                {
                                    QString qsReasoning = jsonDelta["reasoning_content"].toString();
                                    if (!qsReasoning.isEmpty())
                                    {
                                        if (!(*pInThinking))
                                        {
                                            *pInThinking = true;
                                            qsToken += QStringLiteral("\u003cthink\u003e") + qsReasoning;
                                        }
                                        else
                                        {
                                            qsToken += qsReasoning;
                                        }
                                    }
                                }
                                if (jsonDelta.contains("content"))
                                {
                                    QString qsContent = jsonDelta["content"].toString();
                                    if (!qsContent.isEmpty())
                                    {
                                        if (*pInThinking)
                                        {
                                            *pInThinking = false;
                                            qsToken += QStringLiteral("\u003c/think\u003e") + qsContent;
                                        }
                                        else
                                        {
                                            qsToken += qsContent;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                if (!qsToken.isEmpty() && fnOnToken)
                {
                    fnOnToken(qsToken);
                }
            }
        });

        // On finish: clean up resources and call fnOnDone
        QObject::connect(pReply, &QNetworkReply::finished, [pReply, pNetworkMgr, pBuffer, pInThinking, fnOnToken, fnOnDone, this]() {
            if (m_pStreamReply == pReply)
                m_pStreamReply = nullptr;

            if (pReply->error() != QNetworkReply::NoError &&
                pReply->error() != QNetworkReply::OperationCanceledError)
            {
                QString qsErr = pReply->errorString();
                LOGE("[AI] LLM stream network error: '{}'", qsErr.toStdString());
                // 将错误信息推送给用户, 避免静默吞没
                if (fnOnToken)
                    fnOnToken(QStringLiteral("\n\n⚠️ 网络错误: ") + qsErr);
            }

            delete pBuffer;
            delete pInThinking;
            pReply->deleteLater();
            pNetworkMgr->deleteLater();

            LOGI("[AI] LLM stream finished");

            if (fnOnDone)
                fnOnDone();
        });
    }

    void CLlmService::abortStream()
    {
        if (m_pStreamReply)
        {
            LOGI("[AI] LLM aborting stream reply");
            m_pStreamReply->abort();  // 触发 QNetworkReply::finished, error=OperationCanceledError
            m_pStreamReply = nullptr;
        }
    }

    // === Function Calling 扩展实现 ===

    r_int32 CLlmService::getApiFormat() const
    {
        return m_sConfig.m_nApiFormat;
    }

    SAiLlmResponse CLlmService::completeWithTools(
        const std::vector<SAiMessage>& vContext,
        const QJsonArray& jaToolsJson)
    {
        SAiLlmResponse sResp;

        if (!m_bInitialized)
        {
            LOGE("[AI] LLM completeWithTools: service not initialized");
            sResp.m_qsError = QStringLiteral("LLM service not initialized");
            return sResp;
        }

        // Ollama 不支持 function calling
        if (m_sConfig.m_nApiFormat == LLM_API_FORMAT_OLLAMA)
        {
            sResp.m_qsError = QStringLiteral("Ollama does not support function calling");
            LOGW("[AI] completeWithTools: Ollama does not support function calling");
            return sResp;
        }

        if (jaToolsJson.isEmpty())
        {
            sResp.m_qsError = QStringLiteral("No tools provided");
            LOGW("[AI] completeWithTools: empty tools array");
            return sResp;
        }

        // 构建 HTTP 请求
        QNetworkAccessManager networkMgr;
        QNetworkRequest request((QUrl(m_sConfig.m_qsEndpoint)));
        request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

        // 认证头
        if (m_sConfig.m_nApiFormat == LLM_API_FORMAT_ANTHROPIC && !m_sConfig.m_qsApiKey.isEmpty())
        {
            request.setRawHeader("x-api-key", m_sConfig.m_qsApiKey.toUtf8());
            request.setRawHeader("anthropic-version", "2023-06-01");
        }
        else if (m_sConfig.m_nBackend == LLM_BACKEND_REMOTE_API && !m_sConfig.m_qsApiKey.isEmpty())
        {
            QString qsAuth = QStringLiteral("Bearer %1").arg(m_sConfig.m_qsApiKey);
            request.setRawHeader("Authorization", qsAuth.toUtf8());
        }

        // 构建 JSON 请求体
        QJsonObject jsonBody;
        if (m_sConfig.m_nApiFormat == LLM_API_FORMAT_ANTHROPIC)
        {
            jsonBody = buildAnthropicWithToolsBody(vContext, jaToolsJson);
        }
        else
        {
            jsonBody = buildOpenAiWithToolsBody(vContext, jaToolsJson);
        }

        QJsonDocument jsonDoc;
        jsonDoc.setObject(jsonBody);
        QByteArray baPayload = jsonDoc.toJson(QJsonDocument::Compact);

        LOGI("[AI] LLM completeWithTools POST to '{}', payload={} bytes",
             m_sConfig.m_qsEndpoint.toStdString(), baPayload.size());

        // 发送请求 (同步等待)
        QNetworkReply* pReply = networkMgr.post(request, baPayload);

        QEventLoop loop;
        QObject::connect(pReply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
        QTimer::singleShot(60000, &loop, &QEventLoop::quit);
        loop.exec();

        // 超时检查: 若 reply 尚未完成, 则为超时
        if (!pReply->isFinished())
        {
            LOGE("[AI] LLM completeWithTools timed out (60s)");
            sResp.m_qsError = QStringLiteral("Request timed out (60s)");
            pReply->abort();
            pReply->deleteLater();
            return sResp;
        }

        if (pReply->error() != QNetworkReply::NoError)
        {
            LOGE("[AI] LLM completeWithTools network error: '{}'",
                 pReply->errorString().toStdString());
            sResp.m_qsError = QStringLiteral("Network error: %1").arg(pReply->errorString());
            pReply->deleteLater();
            return sResp;
        }

        QByteArray baResponse = pReply->readAll();
        pReply->deleteLater();

        // 解析响应
        QJsonParseError parseError;
        QJsonDocument jsonResp = QJsonDocument::fromJson(baResponse, &parseError);
        if (parseError.error != QJsonParseError::NoError)
        {
            LOGE("[AI] LLM completeWithTools JSON parse error: '{}'",
                 parseError.errorString().toStdString());
            sResp.m_qsError = QStringLiteral("JSON parse error: %1")
                .arg(parseError.errorString());
            return sResp;
        }

        QJsonObject jsonObj = jsonResp.object();

        if (m_sConfig.m_nApiFormat == LLM_API_FORMAT_ANTHROPIC)
        {
            sResp = parseAnthropicWithToolsResponse(jsonObj);
        }
        else
        {
            sResp = parseOpenAiWithToolsResponse(jsonObj);
        }

        return sResp;
    }

    // === OpenAI 格式构建 ===

    QJsonObject CLlmService::buildOpenAiWithToolsBody(
        const std::vector<SAiMessage>& vContext,
        const QJsonArray& jaToolsJson) const
    {
        QJsonArray jaMessages;

        for (size_t i = 0; i < vContext.size(); ++i)
        {
            const SAiMessage& sMsg = vContext[i];
            QJsonObject jsonMsg;
            jsonMsg["role"] = roleToString(sMsg.m_nRole);

            if (sMsg.m_nRole == AI_ROLE_TOOL)
            {
                // 工具结果消息
                jsonMsg["tool_call_id"] = sMsg.m_qsToolCallId;
                jsonMsg["content"] = sMsg.m_qsContent;
            }
            else if (sMsg.m_nRole == AI_ROLE_ASSISTANT && !sMsg.m_vToolCalls.empty())
            {
                // Assistant 携带 tool_calls
                if (sMsg.m_qsContent.isEmpty())
                {
                    jsonMsg["content"] = QJsonValue();
                }
                else
                {
                    jsonMsg["content"] = sMsg.m_qsContent;
                }

                QJsonArray jaToolCalls;
                for (size_t j = 0; j < sMsg.m_vToolCalls.size(); ++j)
                {
                    const SAiToolCall& sCall = sMsg.m_vToolCalls[j];

                    QJsonObject jsonFunction;
                    jsonFunction["name"] = sCall.m_qsName;
                    jsonFunction["arguments"] = sCall.m_qsArgsJson;

                    QJsonObject jsonToolCall;
                    jsonToolCall["id"] = sCall.m_qsId;
                    jsonToolCall["type"] = QStringLiteral("function");
                    jsonToolCall["function"] = jsonFunction;

                    jaToolCalls.append(jsonToolCall);
                }
                jsonMsg["tool_calls"] = jaToolCalls;
            }
            else
            {
                // 常规消息
                jsonMsg["content"] = sMsg.m_qsContent;
            }

            jaMessages.append(jsonMsg);
        }

        QJsonObject jsonBody;
        jsonBody["model"] = m_sConfig.m_qsModel;
        jsonBody["messages"] = jaMessages;
        jsonBody["temperature"] = m_sConfig.m_fTemperature;
        if (m_sConfig.m_nMaxTokens > 0)
        {
            jsonBody["max_tokens"] = m_sConfig.m_nMaxTokens;
        }
        jsonBody["stream"] = false;
        if (!jaToolsJson.isEmpty())
        {
            jsonBody["tools"] = jaToolsJson;
            jsonBody["tool_choice"] = QStringLiteral("auto");
        }

        return jsonBody;
    }

    // === Anthropic 格式构建 ===

    QJsonObject CLlmService::buildAnthropicWithToolsBody(
        const std::vector<SAiMessage>& vContext,
        const QJsonArray& jaToolsJson) const
    {
        QString qsSystemPrompt;
        QJsonArray jaMessages;

        size_t i = 0;
        while (i < vContext.size())
        {
            const SAiMessage& sMsg = vContext[i];

            if (sMsg.m_nRole == AI_ROLE_SYSTEM)
            {
                // 提取 system 为顶层字段
                qsSystemPrompt = sMsg.m_qsContent;
                ++i;
                continue;
            }

            if (sMsg.m_nRole == AI_ROLE_TOOL)
            {
                // 连续 tool 结果合并为一条 user 消息
                QJsonArray jaToolResults;
                while (i < vContext.size() && vContext[i].m_nRole == AI_ROLE_TOOL)
                {
                    const SAiMessage& sToolMsg = vContext[i];
                    QJsonObject jsonToolResult;
                    jsonToolResult["type"] = QStringLiteral("tool_result");
                    jsonToolResult["tool_use_id"] = sToolMsg.m_qsToolCallId;
                    jsonToolResult["content"] = sToolMsg.m_qsContent;
                    jaToolResults.append(jsonToolResult);
                    ++i;
                }

                QJsonObject jsonMsg;
                jsonMsg["role"] = QStringLiteral("user");
                jsonMsg["content"] = jaToolResults;
                jaMessages.append(jsonMsg);
                continue;
            }

            if (sMsg.m_nRole == AI_ROLE_ASSISTANT && !sMsg.m_vToolCalls.empty())
            {
                // Assistant 携带 tool_use
                QJsonArray jaContent;

                if (!sMsg.m_qsContent.isEmpty())
                {
                    QJsonObject jsonText;
                    jsonText["type"] = QStringLiteral("text");
                    jsonText["text"] = sMsg.m_qsContent;
                    jaContent.append(jsonText);
                }

                for (size_t j = 0; j < sMsg.m_vToolCalls.size(); ++j)
                {
                    const SAiToolCall& sCall = sMsg.m_vToolCalls[j];

                    QJsonObject jsonToolUse;
                    jsonToolUse["type"] = QStringLiteral("tool_use");
                    jsonToolUse["id"] = sCall.m_qsId;
                    jsonToolUse["name"] = sCall.m_qsName;

                    // 解析参数 JSON 字符串为对象
                    QJsonParseError parseError;
                    QJsonDocument jsonArgsDoc = QJsonDocument::fromJson(
                        sCall.m_qsArgsJson.toUtf8(), &parseError);
                    if (parseError.error == QJsonParseError::NoError)
                    {
                        jsonToolUse["input"] = jsonArgsDoc.object();
                    }
                    else
                    {
                        jsonToolUse["input"] = QJsonObject();
                    }

                    jaContent.append(jsonToolUse);
                }

                QJsonObject jsonMsg;
                jsonMsg["role"] = QStringLiteral("assistant");
                jsonMsg["content"] = jaContent;
                jaMessages.append(jsonMsg);
                ++i;
                continue;
            }

            // 常规 user/assistant 消息
            QJsonObject jsonMsg;
            jsonMsg["role"] = roleToString(sMsg.m_nRole);
            jsonMsg["content"] = sMsg.m_qsContent;
            jaMessages.append(jsonMsg);
            ++i;
        }

        QJsonObject jsonBody;
        jsonBody["model"] = m_sConfig.m_qsModel;
        if (!qsSystemPrompt.isEmpty())
        {
            jsonBody["system"] = qsSystemPrompt;
        }
        else
        {
            jsonBody["system"] = QStringLiteral(
                "You are a professional AI trading assistant for the A-share market.");
        }
        jsonBody["messages"] = jaMessages;
        jsonBody["max_tokens"] = m_sConfig.m_nMaxTokens > 0 ? m_sConfig.m_nMaxTokens : 4096;
        jsonBody["stream"] = false;
        jsonBody["tools"] = jaToolsJson;

        return jsonBody;
    }

    // === OpenAI 响应解析 ===

    SAiLlmResponse CLlmService::parseOpenAiWithToolsResponse(const QJsonObject& jsonObj) const
    {
        SAiLlmResponse sResp;

        QJsonArray jaChoices = jsonObj["choices"].toArray();
        if (jaChoices.isEmpty())
        {
            sResp.m_bSuccess = false;
            sResp.m_qsError = QStringLiteral("No choices in OpenAI response");
            return sResp;
        }

        QJsonObject jsonChoice = jaChoices[0].toObject();
        QJsonObject jsonMessage = jsonChoice["message"].toObject();

        sResp.m_bSuccess = true;
        sResp.m_qsFinishReason = jsonChoice["finish_reason"].toString();

        // 提取 reasoning_content (DeepSeek 等模型的思考过程)
        QString qsReasoning = jsonMessage["reasoning_content"].toString();
        QString qsContent = jsonMessage["content"].toString();

        if (!qsReasoning.isEmpty())
            sResp.m_qsText = QStringLiteral("<think>") + qsReasoning +
                             QStringLiteral("</think>") + qsContent;
        else
            sResp.m_qsText = qsContent;

        // 解析 tool_calls
        QJsonArray jaToolCalls = jsonMessage["tool_calls"].toArray();
        r_int32 nToolCallCount = static_cast<r_int32>(jaToolCalls.size());
        if (nToolCallCount > 0)
        {
            sResp.m_bHasToolCalls = true;

            for (r_int32 j = 0; j < nToolCallCount; ++j)
            {
                QJsonObject jsonToolCall = jaToolCalls[j].toObject();
                QJsonObject jsonFunction = jsonToolCall["function"].toObject();

                SAiToolCall sCall;
                sCall.m_qsId = jsonToolCall["id"].toString();
                sCall.m_qsName = jsonFunction["name"].toString();
                sCall.m_qsArgsJson = jsonFunction["arguments"].toString();

                sResp.m_vToolCalls.push_back(sCall);
            }

            LOGI("[AI] OpenAI returned {} tool calls", nToolCallCount);
        }
        else
        {
            sResp.m_bHasToolCalls = false;
            LOGI("[AI] OpenAI returned text, length={}", sResp.m_qsText.length());
        }

        return sResp;
    }

    // === Anthropic 响应解析 ===

    SAiLlmResponse CLlmService::parseAnthropicWithToolsResponse(const QJsonObject& jsonObj) const
    {
        SAiLlmResponse sResp;

        sResp.m_bSuccess = true;
        sResp.m_qsFinishReason = jsonObj["stop_reason"].toString();

        QJsonArray jaContent = jsonObj["content"].toArray();
        if (jaContent.isEmpty())
        {
            sResp.m_bSuccess = false;
            sResp.m_qsError = QStringLiteral("No content in Anthropic response");
            return sResp;
        }

        QString qsText;
        std::vector<SAiToolCall> vToolCalls;

        r_int32 nBlockCount = static_cast<r_int32>(jaContent.size());
        for (r_int32 i = 0; i < nBlockCount; ++i)
        {
            QJsonObject jsonBlock = jaContent[i].toObject();
            QString qsType = jsonBlock["type"].toString();

            if (qsType == QStringLiteral("text"))
            {
                qsText += jsonBlock["text"].toString();
            }
            else if (qsType == QStringLiteral("tool_use"))
            {
                SAiToolCall sCall;
                sCall.m_qsId = jsonBlock["id"].toString();
                sCall.m_qsName = jsonBlock["name"].toString();

                // input 对象转 JSON 字符串
                QJsonObject jsonInput = jsonBlock["input"].toObject();
                QJsonDocument jsonInputDoc(jsonInput);
                sCall.m_qsArgsJson = QString::fromUtf8(
                    jsonInputDoc.toJson(QJsonDocument::Compact));

                vToolCalls.push_back(sCall);
            }
        }

        sResp.m_qsText = qsText;

        if (!vToolCalls.empty())
        {
            sResp.m_bHasToolCalls = true;
            sResp.m_vToolCalls = vToolCalls;
            LOGI("[AI] Anthropic returned {} tool calls",
                 static_cast<r_int32>(vToolCalls.size()));
        }
        else
        {
            sResp.m_bHasToolCalls = false;
            LOGI("[AI] Anthropic returned text, length={}", qsText.length());
        }

        return sResp;
    }
}
