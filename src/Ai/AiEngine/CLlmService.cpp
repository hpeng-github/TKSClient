#include "CLlmService.h"

#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkRequest>
#include <QtNetwork/QNetworkReply>
#include <QtCore/QEventLoop>
#include <QtCore/QTimer>
#include <QtCore/QUrl>

namespace tkc
{
    // Message role constants (matching SAiMessage.m_nRole)
    namespace
    {
        const r_int32 AI_ROLE_SYSTEM    = 0;
        const r_int32 AI_ROLE_USER      = 1;
        const r_int32 AI_ROLE_ASSISTANT = 2;

        QString roleToString(r_int32 nRole)
        {
            switch (nRole)
            {
            case AI_ROLE_SYSTEM:    return QStringLiteral("system");
            case AI_ROLE_ASSISTANT: return QStringLiteral("assistant");
            case AI_ROLE_USER:
            default:                return QStringLiteral("user");
            }
        }
    }

    CLlmService::CLlmService()
        : m_bInitialized(false)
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
        m_bInitialized = false;
        LOGI("[AI] LLM service shutdown");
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

        // Set authorization header for remote API backends
        if (m_sConfig.m_nBackend == LLM_BACKEND_REMOTE_API && !m_sConfig.m_qsApiKey.isEmpty())
        {
            QString qsAuth = QStringLiteral("Bearer %1").arg(m_sConfig.m_qsApiKey);
            request.setRawHeader("Authorization", qsAuth.toUtf8());
        }

        // Build JSON payload based on backend type
        QJsonDocument jsonDoc;
        if (m_sConfig.m_nBackend == LLM_BACKEND_LOCAL_OLLAMA)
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
        else
        {
            // Remote API (OpenAI-compatible chat completions format)
            QJsonArray jaMessages;

            // System message
            QJsonObject jsonSystem;
            jsonSystem["role"] = QStringLiteral("system");
            jsonSystem["content"] = QStringLiteral(
                "You are a professional AI trading assistant for the A-share market.");
            jaMessages.append(jsonSystem);

            // History messages
            for (const auto& sMsg : vHistory)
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

        if (m_sConfig.m_nBackend == LLM_BACKEND_LOCAL_OLLAMA)
        {
            // Ollama response: {"response": "...", "done": true}
            qsContent = jsonObj["response"].toString();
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

        // Set authorization header for remote API backends
        if (m_sConfig.m_nBackend == LLM_BACKEND_REMOTE_API && !m_sConfig.m_qsApiKey.isEmpty())
        {
            QString qsAuth = QStringLiteral("Bearer %1").arg(m_sConfig.m_qsApiKey);
            request.setRawHeader("Authorization", qsAuth.toUtf8());
        }

        // Build JSON payload with stream=true
        QJsonDocument jsonDoc;
        if (m_sConfig.m_nBackend == LLM_BACKEND_LOCAL_OLLAMA)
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
        else
        {
            // Remote API streaming format (OpenAI-compatible)
            QJsonArray jaMessages;

            QJsonObject jsonSystem;
            jsonSystem["role"] = QStringLiteral("system");
            jsonSystem["content"] = QStringLiteral(
                "You are a professional AI trading assistant for the A-share market.");
            jaMessages.append(jsonSystem);

            for (const auto& sMsg : vHistory)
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

        // Heap-allocated buffer for incomplete SSE/chunk data.
        // This outlives the function call since the stream is asynchronous.
        QByteArray* pBuffer = new QByteArray();
        r_int32 nBackend = m_sConfig.m_nBackend;

        // Process readyRead: parse each chunk and emit tokens
        QObject::connect(pReply, &QIODevice::readyRead, [pReply, pBuffer, nBackend, fnOnToken]() {
            QByteArray baChunk = pReply->readAll();
            pBuffer->append(baChunk);

            // Split by newlines - both Ollama (newline-delimited JSON) and
            // OpenAI SSE (data: lines) use newline as delimiter
            while (true)
            {
                int nIdx = pBuffer->indexOf('\n');
                if (nIdx < 0)
                    break;

                QByteArray baLine = pBuffer->left(nIdx).trimmed();
                *pBuffer = pBuffer->mid(nIdx + 1);

                if (baLine.isEmpty())
                    continue;

                QString qsToken;

                if (nBackend == LLM_BACKEND_LOCAL_OLLAMA)
                {
                    // Ollama: each line is a JSON object {"response": "token", "done": false}
                    QJsonParseError parseError;
                    QJsonDocument jsonChunk = QJsonDocument::fromJson(baLine, &parseError);
                    if (parseError.error == QJsonParseError::NoError)
                    {
                        QJsonObject jsonObj = jsonChunk.object();
                        if (jsonObj.contains("response"))
                            qsToken = jsonObj["response"].toString();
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
                                if (jsonDelta.contains("content"))
                                    qsToken = jsonDelta["content"].toString();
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
        QObject::connect(pReply, &QNetworkReply::finished, [pReply, pNetworkMgr, pBuffer, fnOnDone]() {
            if (pReply->error() != QNetworkReply::NoError)
            {
                LOGE("[AI] LLM stream network error: '{}'",
                             pReply->errorString().toStdString());
            }

            delete pBuffer;
            pReply->deleteLater();
            pNetworkMgr->deleteLater();

            LOGI("[AI] LLM stream finished");

            if (fnOnDone)
                fnOnDone();
        });
    }
}
