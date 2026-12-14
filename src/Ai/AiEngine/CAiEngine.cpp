#include "CAiEngine.h"
#include "CLlmService.h"
#include "CMlPredictService.h"
#include "CRagService.h"
#include "CFactorMiningService.h"
#include "CAiContextManager.h"
#include "CAiPromptBuilder.h"

#include <thread>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkRequest>
#include <QtNetwork/QNetworkReply>
#include <QtCore/QEventLoop>
#include <QtCore/QTimer>
#include <QtCore/QUrl>

namespace tkc
{
    CAiEngine::CAiEngine()
        : m_pLlmService(nullptr)
        , m_pMlService(nullptr)
        , m_pRagService(nullptr)
        , m_pFactorService(nullptr)
        , m_bAborted(false)
    {
    }

    CAiEngine::~CAiEngine()
    {
        shutdown();
    }

    bool CAiEngine::initialize()
    {
        // Create LLM service with default config
        m_pLlmService = new CLlmService();
        SLlmConfig sLlmConfig;
        sLlmConfig.m_nBackend = LLM_BACKEND_LOCAL_OLLAMA;
        sLlmConfig.m_qsEndpoint = QStringLiteral("http://localhost:11434/api/generate");
        sLlmConfig.m_qsModel = QStringLiteral("qwen2.5");
        sLlmConfig.m_qsApiKey = QStringLiteral("");
        sLlmConfig.m_nMaxTokens = 2048;
        sLlmConfig.m_fTemperature = 0.7;
        if (!m_pLlmService->initialize(sLlmConfig))
        {
            LOGE("[AI] LLM service init failed");
        }

        // Create ML predict service
        m_pMlService = new CMlPredictService();
        m_pMlService->initialize(QStringLiteral("./models/onnx"));

        // Create RAG service
        m_pRagService = new CRagService();
        m_pRagService->initialize(QStringLiteral("./data/rag_index"));

        // Create factor mining service
        m_pFactorService = new CFactorMiningService();
        m_pFactorService->initialize(QStringLiteral("./data/factor"));

        m_bAborted.store(false);

        LOGI("[AI] === AiEngine Init Complete ===");
        return true;
    }

    void CAiEngine::shutdown()
    {
        if (m_pLlmService)
        {
            m_pLlmService->shutdown();
            delete m_pLlmService;
            m_pLlmService = nullptr;
        }

        if (m_pMlService)
        {
            m_pMlService->shutdown();
            delete m_pMlService;
            m_pMlService = nullptr;
        }

        if (m_pRagService)
        {
            m_pRagService->shutdown();
            delete m_pRagService;
            m_pRagService = nullptr;
        }

        if (m_pFactorService)
        {
            m_pFactorService->shutdown();
            delete m_pFactorService;
            m_pFactorService = nullptr;
        }

        LOGI("[AI] === AiEngine Shutdown Complete ===");
    }

    SAiResponse CAiEngine::request(const SAiRequest& sReq)
    {
        SAiResponse sResp;
        m_bAborted.store(false);

        if (!m_pLlmService)
        {
            sResp.m_bSuccess = false;
            sResp.m_qsError = QStringLiteral("LLM service not initialized");
            return sResp;
        }

        CAiPromptBuilder promptBuilder;
        QString qsPrompt;

        // Route based on request type
        switch (sReq.m_nType)
        {
        case AI_REQ_CHAT:
            qsPrompt = promptBuilder.buildChatPrompt(
                sReq.m_qsUserInput, sReq.m_vHistory, sReq.m_qsMarketContext);
            break;

        case AI_REQ_STOCK_SCREEN:
            // Build a stock screening prompt using the chat builder with a screening prefix
            qsPrompt = promptBuilder.buildChatPrompt(
                QStringLiteral("Please screen stocks based on the following criteria: %1")
                    .arg(sReq.m_qsUserInput),
                sReq.m_vHistory, sReq.m_qsMarketContext);
            break;

        case AI_REQ_STRATEGY_GEN:
            qsPrompt = promptBuilder.buildStrategyPrompt(
                sReq.m_qsUserInput, sReq.m_qsMarketContext);
            break;

        case AI_REQ_MARKET_ANALYSIS:
            // Treat user input as the target symbol for analysis
            qsPrompt = promptBuilder.buildAnalysisPrompt(
                sReq.m_qsUserInput, sReq.m_qsMarketContext);
            break;

        case AI_REQ_RISK_ASSESS:
            // Build a risk assessment prompt using the chat builder with a risk focus
            qsPrompt = promptBuilder.buildChatPrompt(
                QStringLiteral("Please perform a risk assessment for the following: %1")
                    .arg(sReq.m_qsUserInput),
                sReq.m_vHistory, sReq.m_qsMarketContext);
            break;

        default:
            sResp.m_bSuccess = false;
            sResp.m_qsError = QStringLiteral("Unknown request type: %1").arg(sReq.m_nType);
            return sResp;
        }

        if (m_bAborted.load())
        {
            sResp.m_bSuccess = false;
            sResp.m_qsError = QStringLiteral("Request aborted");
            return sResp;
        }

        // Call LLM service
        QString qsResult = m_pLlmService->complete(qsPrompt, sReq.m_vHistory);

        if (m_bAborted.load())
        {
            sResp.m_bSuccess = false;
            sResp.m_qsError = QStringLiteral("Request aborted");
            return sResp;
        }

        if (qsResult.isEmpty())
        {
            sResp.m_bSuccess = false;
            sResp.m_qsError = QStringLiteral("LLM returned empty response");
            LOGW("[AI] LLM returned empty response for type={}", sReq.m_nType);
        }
        else
        {
            sResp.m_bSuccess = true;
            sResp.m_qsText = qsResult;
            sResp.m_fConfidence = 0.8;
            LOGI("[AI] request type={} completed successfully", sReq.m_nType);
        }

        return sResp;
    }

    void CAiEngine::requestAsync(const SAiRequest& sReq,
        boost::function<void(const SAiResponse&)> fnCallback)
    {
        // Launch async thread to execute request and invoke callback on completion
        std::thread([this, sReq, fnCallback]() {
            SAiResponse sResp = this->request(sReq);
            if (fnCallback)
            {
                fnCallback(sResp);
            }
        }).detach();
    }

    void CAiEngine::requestStream(const SAiRequest& sReq,
        boost::function<void(const QString&)> fnOnChunk,
        boost::function<void()> fnOnDone)
    {
        m_bAborted.store(false);

        if (!m_pLlmService)
        {
            LOGE("[AI] requestStream: LLM service not initialized");
            if (fnOnDone)
                fnOnDone();
            return;
        }

        CAiPromptBuilder promptBuilder;
        QString qsPrompt;

        switch (sReq.m_nType)
        {
        case AI_REQ_STRATEGY_GEN:
            qsPrompt = promptBuilder.buildStrategyPrompt(
                sReq.m_qsUserInput, sReq.m_qsMarketContext);
            break;

        case AI_REQ_MARKET_ANALYSIS:
            qsPrompt = promptBuilder.buildAnalysisPrompt(
                sReq.m_qsUserInput, sReq.m_qsMarketContext);
            break;

        case AI_REQ_CHAT:
        case AI_REQ_STOCK_SCREEN:
        case AI_REQ_RISK_ASSESS:
        default:
            qsPrompt = promptBuilder.buildChatPrompt(
                sReq.m_qsUserInput, sReq.m_vHistory, sReq.m_qsMarketContext);
            break;
        }

        // Stream via LLM service, forwarding chunk and done callbacks
        m_pLlmService->completeStream(qsPrompt, sReq.m_vHistory, fnOnChunk, fnOnDone);
    }

    void CAiEngine::abort()
    {
        m_bAborted.store(true);
        LOGI("[AI] abort requested");
    }

    void CAiEngine::setModel(r_int32 nModel)
    {
        if (!m_pLlmService)
        {
            LOGW("[AI] setModel: LLM service not initialized");
            return;
        }

        SLlmConfig sConfig = buildModelConfig(nModel);

        m_pLlmService->shutdown();
        m_pLlmService->initialize(sConfig);
        LOGI("[AI] model switched to: {}", sConfig.m_qsModel.toStdString());
    }

    SLlmConfig CAiEngine::buildModelConfig(r_int32 nModel) const
    {
        SLlmConfig sConfig;
        sConfig.m_nBackend = LLM_BACKEND_REMOTE_API;
        sConfig.m_nMaxTokens = 4096;
        sConfig.m_fTemperature = 0.7;
        sConfig.m_qsApiKey = m_qsApiKey;

        switch (nModel)
        {
        case 0: // AI_MODEL_AUTO
            return selectAutoModel();
        case 1: // AI_MODEL_GPT_4O
            sConfig.m_qsEndpoint = QStringLiteral("https://api.openai.com/v1/chat/completions");
            sConfig.m_qsModel = QStringLiteral("gpt-4o");
            break;
        case 2: // AI_MODEL_GPT_4O_MINI
            sConfig.m_qsEndpoint = QStringLiteral("https://api.openai.com/v1/chat/completions");
            sConfig.m_qsModel = QStringLiteral("gpt-4o-mini");
            break;
        case 3: // AI_MODEL_CLAUDE_35_SONNET
            sConfig.m_qsEndpoint = QStringLiteral("https://api.anthropic.com/v1/messages");
            sConfig.m_qsModel = QStringLiteral("claude-3-5-sonnet-20241022");
            break;
        case 4: // AI_MODEL_CLAUDE_3_HAIKU
            sConfig.m_qsEndpoint = QStringLiteral("https://api.anthropic.com/v1/messages");
            sConfig.m_qsModel = QStringLiteral("claude-3-haiku-20240307");
            break;
        case 5: // AI_MODEL_DEEPSEEK_CHAT
            sConfig.m_qsEndpoint = QStringLiteral("https://api.deepseek.com/v1/chat/completions");
            sConfig.m_qsModel = QStringLiteral("deepseek-chat");
            break;
        case 6: // AI_MODEL_DEEPSEEK_REASONER
            sConfig.m_qsEndpoint = QStringLiteral("https://api.deepseek.com/v1/chat/completions");
            sConfig.m_qsModel = QStringLiteral("deepseek-reasoner");
            break;
        case 7: // AI_MODEL_QWEN_MAX
            sConfig.m_qsEndpoint = QStringLiteral("https://dashscope.aliyuncs.com/compatible-mode/v1/chat/completions");
            sConfig.m_qsModel = QStringLiteral("qwen-max");
            break;
        case 8: // AI_MODEL_QWEN_PLUS
            sConfig.m_qsEndpoint = QStringLiteral("https://dashscope.aliyuncs.com/compatible-mode/v1/chat/completions");
            sConfig.m_qsModel = QStringLiteral("qwen-plus");
            break;
        case 9: // AI_MODEL_SILICONFLOW_QWEN (free tier)
            sConfig.m_qsEndpoint = QStringLiteral("https://api.siliconflow.cn/v1/chat/completions");
            sConfig.m_qsModel = QStringLiteral("Qwen/Qwen2.5-7B-Instruct");
            break;
        case 10: // AI_MODEL_SILICONFLOW_GLM (free tier)
            sConfig.m_qsEndpoint = QStringLiteral("https://api.siliconflow.cn/v1/chat/completions");
            sConfig.m_qsModel = QStringLiteral("THUDM/glm-4-9b-chat");
            break;
        default: // AI_MODEL_CUSTOM
            if (!m_qsCustomEndpoint.isEmpty() && !m_qsCustomModel.isEmpty())
            {
                sConfig.m_nBackend = LLM_BACKEND_REMOTE_API;
                sConfig.m_qsEndpoint = m_qsCustomEndpoint;
                sConfig.m_qsModel = m_qsCustomModel;
                sConfig.m_qsApiKey = m_qsApiKey;
            }
            else
            {
                sConfig.m_nBackend = LLM_BACKEND_LOCAL_OLLAMA;
                sConfig.m_qsEndpoint = QStringLiteral("http://localhost:11434/api/generate");
                sConfig.m_qsModel = QStringLiteral("qwen2.5");
                sConfig.m_qsApiKey = QStringLiteral("");
            }
            break;
        }
        return sConfig;
    }

    SLlmConfig CAiEngine::selectAutoModel() const
    {
        // Priority order: model level high to low
        // Numeric values match EAiModel enum in AiWidgetDef.h
        static const r_int32 nPriorityList[] = {
            1,  // AI_MODEL_GPT_4O - highest level
            3,  // AI_MODEL_CLAUDE_35_SONNET
            6,  // AI_MODEL_DEEPSEEK_REASONER
            7,  // AI_MODEL_QWEN_MAX
            2,  // AI_MODEL_GPT_4O_MINI
            4,  // AI_MODEL_CLAUDE_3_HAIKU
            5,  // AI_MODEL_DEEPSEEK_CHAT
            8,  // AI_MODEL_QWEN_PLUS
            10, // AI_MODEL_SILICONFLOW_GLM - free tier
            9,  // AI_MODEL_SILICONFLOW_QWEN - free tier
        };

        for (r_int32 nModel : nPriorityList)
        {
            SLlmConfig sConfig = buildModelConfig(nModel);
            if (isModelAvailable(sConfig))
            {
                LOGI("[AI] auto-selected model: {}", sConfig.m_qsModel.toStdString());
                return sConfig;
            }
        }

        // Fallback: local Ollama (always free, no login)
        SLlmConfig sConfig;
        sConfig.m_nBackend = LLM_BACKEND_LOCAL_OLLAMA;
        sConfig.m_qsEndpoint = QStringLiteral("http://localhost:11434/api/generate");
        sConfig.m_qsModel = QStringLiteral("qwen2.5");
        sConfig.m_qsApiKey = QStringLiteral("");
        sConfig.m_nMaxTokens = 4096;
        sConfig.m_fTemperature = 0.7;

        if (isModelAvailable(sConfig))
        {
            LOGI("[AI] auto-selected: local Ollama");
        }
        else
        {
            LOGW("[AI] auto: no available model found, Ollama not running. "
                 "Please install Ollama or configure API keys.");
        }
        return sConfig;
    }

    bool CAiEngine::isModelAvailable(const SLlmConfig& sConfig) const
    {
        if (sConfig.m_nBackend == LLM_BACKEND_LOCAL_OLLAMA)
        {
            // Check if Ollama is actually running on localhost
            QNetworkAccessManager nam;
            QUrl url(sConfig.m_qsEndpoint);
            QString qsTestUrl = url.scheme() + "://" + url.host() + ":" + QString::number(url.port());
            QNetworkRequest req((QUrl(qsTestUrl)));
            req.setTransferTimeout(2000);
            QNetworkReply* pReply = nam.get(req);
            QEventLoop loop;
            QTimer::singleShot(2000, &loop, &QEventLoop::quit);
            QObject::connect(pReply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
            loop.exec();
            bool bOk = (pReply->error() == QNetworkReply::NoError
                        || pReply->error() == QNetworkReply::ContentNotFoundError);
            pReply->deleteLater();
            return bOk;
        }

        // Remote API: available if API key is configured
        return !sConfig.m_qsApiKey.isEmpty();
    }

    void CAiEngine::setApiKey(const QString& qsApiKey)
    {
        m_qsApiKey = qsApiKey;
        LOGI("[AI] API key updated");
    }

    void CAiEngine::setCustomModel(const QString& qsEndpoint, const QString& qsModel, const QString& qsApiKey)
    {
        m_qsCustomEndpoint = qsEndpoint;
        m_qsCustomModel = qsModel;
        if (!qsApiKey.isEmpty())
            m_qsApiKey = qsApiKey;
        LOGI("[AI] custom model set: {} @ {}", qsModel.toStdString(), qsEndpoint.toStdString());
    }

    QString CAiEngine::autoStatusMessage() const
    {
        // Check local Ollama
        SLlmConfig sOllama;
        sOllama.m_nBackend = LLM_BACKEND_LOCAL_OLLAMA;
        sOllama.m_qsEndpoint = QStringLiteral("http://localhost:11434/api/generate");

        bool bOllamaOk = isModelAvailable(sOllama);
        bool bHasApiKey = !m_qsApiKey.isEmpty();

        if (bOllamaOk && bHasApiKey)
            return QStringLiteral("Auto: 本地Ollama可用，API Key已配置，将优先使用高级远程模型");
        else if (bOllamaOk)
            return QStringLiteral("Auto: 本地Ollama可用（免费免登录），远程模型未配置API Key");
        else if (bHasApiKey)
            return QStringLiteral("Auto: API Key已配置，本地Ollama未运行，将使用远程模型");
        else
            return QStringLiteral("Auto: 无可用模型。请安装Ollama(免费免登录)或在设置中配置API Key");
    }

    ILlmService* CAiEngine::getLlmService()
    {
        return m_pLlmService;
    }

    IMlPredictService* CAiEngine::getMlService()
    {
        return m_pMlService;
    }

    IRagService* CAiEngine::getRagService()
    {
        return m_pRagService;
    }

    IFactorMiningService* CAiEngine::getFactorService()
    {
        return m_pFactorService;
    }
}
