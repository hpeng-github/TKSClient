#include "CAiEngine.h"
#include "CLlmService.h"
#include "CMlPredictService.h"
#include "CRagService.h"
#include "CFactorMiningService.h"
#include <utils/Log/CLogCenter.h>
#include "CAiContextManager.h"
#include "CAiPromptBuilder.h"
#include "CAiToolManager.h"
#include "CStrategyToolProvider.h"
#include "Strategy/StrategyEngine/IStrategyEngine.h"
#include <utils/Concurrency/CExecutorHub.h>
#include <utils/Template/CAutoSingletonT.hpp>
#include <utils/Func/commonFunc.h>

using tku::safeDeletePtr;

IMPL_AUTOSINGLETONT(tkc::CAiEngine);

#include <thread>

#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkRequest>
#include <QtNetwork/QNetworkReply>

namespace tkc
{
    CAiEngine::CAiEngine()
        : m_pLlmService(nullptr)
        , m_pMlService(nullptr)
        , m_pRagService(nullptr)
        , m_pFactorService(nullptr)
        , m_pToolManager(nullptr)
        , m_pStrategyToolProvider(nullptr)
        , m_bAborted(false)
        , m_nCustomApiFormat(LLM_API_FORMAT_OPENAI)
        , m_bHasActiveConfig(false)
    {

    }

    namespace
    {
        bool sameLlmConfig(const SLlmConfig& a, const SLlmConfig& b)
        {
            return a.m_nBackend == b.m_nBackend &&
                   a.m_nApiFormat == b.m_nApiFormat &&
                   a.m_qsEndpoint == b.m_qsEndpoint &&
                   a.m_qsModel == b.m_qsModel &&
                   a.m_qsApiKey == b.m_qsApiKey &&
                   a.m_nMaxTokens == b.m_nMaxTokens &&
                   a.m_fTemperature == b.m_fTemperature;
        }

        // 清理设置里可能夹带的空白/反引号/引号/逗号
        QString normalizeEndpointInput(const QString& qsRaw)
        {
            QString qs = qsRaw.trimmed();
            while (!qs.isEmpty())
            {
                const QChar chF = qs.front();
                const QChar chB = qs.back();
                if (chF == QLatin1Char('`') || chF == QLatin1Char('"') || chF == QLatin1Char('\''))
                    qs.remove(0, 1);
                else if (chB == QLatin1Char('`') || chB == QLatin1Char('"') ||
                         chB == QLatin1Char('\'') || chB == QLatin1Char(','))
                    qs.chop(1);
                else
                    break;
                qs = qs.trimmed();
            }
            return qs;
        }
    }

    CAiEngine::~CAiEngine()
    {
        shutdown();
    }

    bool CAiEngine::initialize()
    {
        // 单例防重入: 已初始化则跳过
        if (m_pLlmService)
            return true;

        // Create LLM service with default config
        m_pLlmService = new CLlmService();
        SLlmConfig sLlmConfig;
        sLlmConfig.m_nBackend = LLM_BACKEND_LOCAL_OLLAMA;
        sLlmConfig.m_nApiFormat = LLM_API_FORMAT_OLLAMA;
        sLlmConfig.m_qsEndpoint = QStringLiteral("http://localhost:11434/api/generate");
        sLlmConfig.m_qsModel = QStringLiteral("qwen2.5");
        sLlmConfig.m_qsApiKey = QStringLiteral("");
        sLlmConfig.m_nMaxTokens = 2048;
        sLlmConfig.m_fTemperature = 0.7;
        if (!m_pLlmService->initialize(sLlmConfig))
        {
            LOGE("[AI] LLM service init failed");
        }
        else
        {
            m_sActiveConfig = sLlmConfig;
            m_bHasActiveConfig = true;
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

        // Create tool manager
        m_pToolManager = new CAiToolManager();

        // Create and register strategy tool provider
        // (registerProvider 内部会调 initialize(), 无需提前调用)
        m_pStrategyToolProvider = new CStrategyToolProvider();
        m_pToolManager->registerProvider(m_pStrategyToolProvider);

        LOGI("[AI] === AiEngine Init Complete ===");
        return true;
    }

    void CAiEngine::shutdown()
    {
        m_bHasActiveConfig = false;
        if (m_pLlmService)
        {
            m_pLlmService->shutdown();
            safeDeletePtr(m_pLlmService);
        }

        if (m_pMlService)
        {
            m_pMlService->shutdown();
            safeDeletePtr(m_pMlService);
        }

        if (m_pRagService)
        {
            m_pRagService->shutdown();
            safeDeletePtr(m_pRagService);
        }

        if (m_pFactorService)
        {
            m_pFactorService->shutdown();
            safeDeletePtr(m_pFactorService);
        }

        if (m_pToolManager)
        {
            m_pToolManager->clearProviders();
            safeDeletePtr(m_pToolManager);
        }

        if (m_pStrategyToolProvider)
        {
            m_pStrategyToolProvider->shutdown();
            safeDeletePtr(m_pStrategyToolProvider);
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
            // 有工具时走 function calling 路径, 无工具时走原始 prompt 路径
            if (m_pToolManager && m_pToolManager->getToolCount() > 0)
            {
                LOGI("[AI] STRATEGY_GEN routing to requestWithTools ({} tools)",
                     m_pToolManager->getToolCount());
                return requestWithTools(sReq,
                    boost::function<void(const SAiToolEvent&)>());
            }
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
        // Submit to AI thread pool instead of creating detached thread
        tku::CExecutorHub::instance()->submit(tku::POOL_AI, [this, sReq, fnCallback]() {
            SAiResponse sResp = this->request(sReq);
            if (fnCallback)
            {
                fnCallback(sResp);
            }
        });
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
            // 有工具时走 function calling 路径 (在 AI 线程池中执行, 完成后流式回调)
            if (m_pToolManager && m_pToolManager->getToolCount() > 0)
            {
                LOGI("[AI] STRATEGY_GEN streaming with tools ({} tools)",
                     m_pToolManager->getToolCount());
                tku::CExecutorHub::instance()->submit(tku::POOL_AI,
                    [this, sReq, fnOnChunk, fnOnDone]() {
                        SAiResponse sResp = requestWithTools(sReq,
                            boost::function<void(const SAiToolEvent&)>());
                        if (sResp.m_bSuccess && fnOnChunk)
                        {
                            fnOnChunk(sResp.m_qsText);
                        }
                        if (fnOnDone)
                        {
                            fnOnDone();
                        }
                    });
                return;
            }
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
        if (m_pLlmService)
            m_pLlmService->abortStream();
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

        // 同一配置重复设置时跳过重启 LLM 服务，避免日志刷屏与连接抖动
        if (m_bHasActiveConfig && sameLlmConfig(sConfig, m_sActiveConfig))
            return;

        m_pLlmService->shutdown();
        if (!m_pLlmService->initialize(sConfig))
        {
            LOGW("[AI] setModel: LLM init failed for '{}'", sConfig.m_qsModel.toStdString());
            return;
        }
        m_sActiveConfig = sConfig;
        m_bHasActiveConfig = true;
        LOGI("[AI] model switched to: {}", sConfig.m_qsModel.toStdString());
    }

    SLlmConfig CAiEngine::buildModelConfig(r_int32 nModel) const
    {
        SLlmConfig sConfig;
        sConfig.m_nBackend = LLM_BACKEND_REMOTE_API;
        sConfig.m_nApiFormat = LLM_API_FORMAT_OPENAI;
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
            sConfig.m_nApiFormat = LLM_API_FORMAT_ANTHROPIC;
            break;
        case 4: // AI_MODEL_CLAUDE_3_HAIKU
            sConfig.m_qsEndpoint = QStringLiteral("https://api.anthropic.com/v1/messages");
            sConfig.m_qsModel = QStringLiteral("claude-3-haiku-20240307");
            sConfig.m_nApiFormat = LLM_API_FORMAT_ANTHROPIC;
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
                sConfig.m_nApiFormat = m_nCustomApiFormat;
                sConfig.m_qsEndpoint = m_qsCustomEndpoint;
                sConfig.m_qsModel = m_qsCustomModel;
                sConfig.m_qsApiKey = m_qsApiKey;
            }
            else
            {
                sConfig.m_nBackend = LLM_BACKEND_LOCAL_OLLAMA;
                sConfig.m_nApiFormat = LLM_API_FORMAT_OLLAMA;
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
        const QString qsCleanEndpoint = normalizeEndpointInput(qsEndpoint);
        const QString qsCleanModel = qsModel.trimmed();
        const bool bSame = (m_qsCustomEndpoint == qsCleanEndpoint &&
                            m_qsCustomModel == qsCleanModel &&
                            m_nCustomApiFormat == LLM_API_FORMAT_OPENAI &&
                            (qsApiKey.isEmpty() || m_qsApiKey == qsApiKey));
        m_qsCustomEndpoint = qsCleanEndpoint;
        m_qsCustomModel = qsCleanModel;
        if (!qsApiKey.isEmpty())
            m_qsApiKey = qsApiKey;
        m_nCustomApiFormat = LLM_API_FORMAT_OPENAI;
        if (!bSame)
            LOGI("[AI] custom model set: {} @ {}", qsCleanModel.toStdString(), qsCleanEndpoint.toStdString());
    }

    void CAiEngine::setCustomModelEx(const QString& qsEndpoint, const QString& qsModel, const QString& qsApiKey, r_int32 nApiFormat)
    {
        QString qsCleanEndpoint = normalizeEndpointInput(qsEndpoint);
        const QString qsCleanModel = qsModel.trimmed();

        // OpenAI 格式：endpoint 缺少 /chat/completions 时自动补全
        if (nApiFormat == LLM_API_FORMAT_OPENAI && !qsCleanEndpoint.contains("chat/completions"))
        {
            if (qsCleanEndpoint.endsWith("/"))
                qsCleanEndpoint += "chat/completions";
            else if (qsCleanEndpoint.endsWith("/v1") || qsCleanEndpoint.endsWith("/v1/"))
                qsCleanEndpoint += "/chat/completions";
            else
                qsCleanEndpoint += "/v1/chat/completions";
        }

        const bool bSame = (m_qsCustomEndpoint == qsCleanEndpoint &&
                            m_qsCustomModel == qsCleanModel &&
                            m_nCustomApiFormat == nApiFormat &&
                            (qsApiKey.isEmpty() || m_qsApiKey == qsApiKey));

        m_qsCustomEndpoint = qsCleanEndpoint;
        m_qsCustomModel = qsCleanModel;
        if (!qsApiKey.isEmpty())
            m_qsApiKey = qsApiKey;
        m_nCustomApiFormat = nApiFormat;

        if (!bSame)
            LOGI("[AI] custom model set: {} @ {} (format={})",
                 qsCleanModel.toStdString(), qsCleanEndpoint.toStdString(), nApiFormat);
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

    CAiToolManager* CAiEngine::getToolManager()
    {
        return m_pToolManager;
    }

    SAiResponse CAiEngine::requestWithTools(
        const SAiRequest& sReq,
        boost::function<void(const SAiToolEvent&)> fnOnToolEvent)
    {
        SAiResponse sResp;
        m_bAborted.store(false);

        if (!m_pLlmService)
        {
            sResp.m_bSuccess = false;
            sResp.m_qsError = QStringLiteral("LLM service not initialized");
            return sResp;
        }

        if (!m_pToolManager)
        {
            sResp.m_bSuccess = false;
            sResp.m_qsError = QStringLiteral("Tool manager not initialized");
            return sResp;
        }

        // 无工具注册时降级为普通请求
        std::vector<SAiToolDef> vTools = m_pToolManager->getAllToolDefinitions();
        if (vTools.empty())
        {
            LOGI("[AI] requestWithTools: no tools registered, fallback to regular request");
            return request(sReq);
        }

        // Ollama 不支持 function calling，降级为普通请求
        r_int32 nApiFormat = m_pLlmService->getApiFormat();
        if (nApiFormat == LLM_API_FORMAT_OLLAMA)
        {
            LOGI("[AI] requestWithTools: Ollama has no tool support, fallback to regular request");
            return request(sReq);
        }

        // 设置工具事件回调
        m_pToolManager->setStatusCallback(fnOnToolEvent);

        // 根据 API 格式序列化 tools JSON
        QJsonArray jaTools;
        if (nApiFormat == LLM_API_FORMAT_ANTHROPIC)
        {
            jaTools = m_pToolManager->toAnthropicToolsJson();
        }
        else
        {
            jaTools = m_pToolManager->toOpenAiToolsJson();
        }

        // 构建对话上下文
        std::vector<SAiMessage> vContext;

        // 系统消息 (根据请求类型使用不同提示词)
        SAiMessage sSys;
        sSys.m_nRole = AI_ROLE_SYSTEM;
        if (sReq.m_nType == AI_REQ_STRATEGY_GEN)
        {
            sSys.m_qsContent = QStringLiteral(
                "You are an expert quantitative strategy developer for the A-share market.\n"
                "You write Python trading strategies using the TKS framework.\n\n"
                "TKS Strategy Framework:\n"
                "- import tks\n"
                "- on_init(): called once at strategy start\n"
                "- on_tick(): called on each market tick\n"
                "- tks.log(msg): log a message\n"
                "- tks.get_price(code): get real-time price\n\n"
                "Available tools:\n"
                "- list_strategies: list existing strategy files\n"
                "- get_strategy_code: read code of an existing strategy\n"
                "- save_strategy: save your code to a .py file\n"
                "- run_strategy_code: test Python code execution\n"
                "- stop_strategy: stop a running strategy\n\n"
                "Workflow:\n"
                "1. Understand the user's strategy requirements\n"
                "2. Write complete Python strategy code using the TKS framework\n"
                "3. Test with run_strategy_code if possible\n"
                "4. Save the final strategy using save_strategy\n"
                "5. Provide a summary of the strategy logic\n\n"
                "Always include risk management and proper error handling.");
        }
        else
        {
            sSys.m_qsContent = QStringLiteral(
                "You are a professional AI trading assistant for the A-share market. "
                "You have access to tools for querying market data, stock information, "
                "and performing analysis. Use tools when the user asks about specific "
                "stocks, prices, K-line data, or market data. Always call the appropriate "
                "tool to get real-time data before providing analysis.");
        }
        vContext.push_back(sSys);

        // 历史消息
        for (size_t i = 0; i < sReq.m_vHistory.size(); ++i)
        {
            vContext.push_back(sReq.m_vHistory[i]);
        }

        // 当前用户输入 (含市场上下文)
        SAiMessage sUser;
        sUser.m_nRole = AI_ROLE_USER;
        if (!sReq.m_qsMarketContext.isEmpty())
        {
            sUser.m_qsContent = QStringLiteral("--- Market Context ---\n%1\n\n--- Request ---\n%2")
                .arg(sReq.m_qsMarketContext).arg(sReq.m_qsUserInput);
        }
        else
        {
            sUser.m_qsContent = sReq.m_qsUserInput;
        }
        vContext.push_back(sUser);

        // Tool call 循环 (最大 10 次迭代)
        static const r_int32 MAX_TOOL_ITERATIONS = 10;

        for (r_int32 nIter = 0; nIter < MAX_TOOL_ITERATIONS; ++nIter)
        {
            if (m_bAborted.load())
            {
                sResp.m_bSuccess = false;
                sResp.m_qsError = QStringLiteral("Request aborted");
                LOGI("[AI] requestWithTools aborted at iteration {}", nIter);
                return sResp;
            }

            // 调用 LLM (携带 tools)
            SAiLlmResponse sLlmResp = m_pLlmService->completeWithTools(vContext, jaTools);

            if (!sLlmResp.m_bSuccess)
            {
                sResp.m_bSuccess = false;
                sResp.m_qsError = sLlmResp.m_qsError;
                LOGE("[AI] requestWithTools: LLM call failed: '{}'",
                     sLlmResp.m_qsError.toStdString());
                return sResp;
            }

            // 无工具调用: 返回最终文本
            if (!sLlmResp.m_bHasToolCalls || sLlmResp.m_vToolCalls.empty())
            {
                sResp.m_bSuccess = true;
                sResp.m_qsText = sLlmResp.m_qsText;
                sResp.m_fConfidence = 0.8;
                LOGI("[AI] requestWithTools completed at iteration {}, text length={}",
                     nIter, sResp.m_qsText.length());
                return sResp;
            }

            // 有工具调用: 执行工具并将结果加入上下文
            SAiMessage sAssistant;
            sAssistant.m_nRole = AI_ROLE_ASSISTANT;
            sAssistant.m_qsContent = sLlmResp.m_qsText;
            sAssistant.m_vToolCalls = sLlmResp.m_vToolCalls;
            vContext.push_back(sAssistant);

            // 执行每个工具调用
            for (size_t j = 0; j < sLlmResp.m_vToolCalls.size(); ++j)
            {
                const SAiToolCall& sCall = sLlmResp.m_vToolCalls[j];

                SAiToolResult sResult = m_pToolManager->executeToolCall(sCall);

                // 工具结果加入上下文
                SAiMessage sToolMsg;
                sToolMsg.m_nRole = AI_ROLE_TOOL;
                sToolMsg.m_qsToolCallId = sResult.m_qsCallId;
                sToolMsg.m_qsToolName = sCall.m_qsName;
                sToolMsg.m_qsContent = sResult.m_bSuccess ?
                    sResult.m_qsResultJson : sResult.m_qsError;
                vContext.push_back(sToolMsg);
            }

            LOGI("[AI] requestWithTools iteration {}: executed {} tool calls",
                 nIter, static_cast<r_int32>(sLlmResp.m_vToolCalls.size()));
        }

        // 达到最大迭代次数
        sResp.m_bSuccess = false;
        sResp.m_qsError = QStringLiteral("Max tool call iterations reached");
        LOGW("[AI] requestWithTools: max iterations ({}) reached", MAX_TOOL_ITERATIONS);

        return sResp;
    }

    void CAiEngine::setStrategyEngine(IStrategyEngine* pEngine)
    {
        if (m_pStrategyToolProvider)
        {
            m_pStrategyToolProvider->setStrategyEngine(pEngine);
            LOGI("[AI] strategy engine injected into tool provider");
        }
    }

    /**************************************************************************/
    /* requestStockScreenAsync — 通过 function calling 强制结构化选股结果     */
    /**************************************************************************/

    static QJsonArray buildStockScreenToolsJson()
    {
        // 构建 submit_stock_screening_result 函数定义 (带嵌套对象 schema)
        QJsonObject jsonCode, jsonName;
        jsonCode["type"] = QStringLiteral("string");
        jsonCode["description"] = QStringLiteral("Stock code with market suffix, e.g. 600000.SH, 000001.SZ");

        jsonName["type"] = QStringLiteral("string");
        jsonName["description"] = QStringLiteral("Stock name in Chinese");

        QJsonObject jsonItemProps;
        jsonItemProps["code"] = jsonCode;
        jsonItemProps["name"] = jsonName;

        QJsonObject jsonItems;
        jsonItems["type"] = QStringLiteral("object");
        jsonItems["properties"] = jsonItemProps;
        QJsonArray jaItemRequired;
        jaItemRequired.append(QStringLiteral("code"));
        jaItemRequired.append(QStringLiteral("name"));
        jsonItems["required"] = jaItemRequired;

        QJsonObject jsonStocks;
        jsonStocks["type"] = QStringLiteral("array");
        jsonStocks["description"] = QStringLiteral("Recommended stocks matching the screening criteria");
        jsonStocks["items"] = jsonItems;

        QJsonObject jsonParams;
        jsonParams["type"] = QStringLiteral("object");
        QJsonObject jsonProps;
        jsonProps["stocks"] = jsonStocks;
        jsonParams["properties"] = jsonProps;
        QJsonArray jaRequired;
        jaRequired.append(QStringLiteral("stocks"));
        jsonParams["required"] = jaRequired;

        QJsonObject jsonFunc;
        jsonFunc["name"] = QStringLiteral("submit_stock_screening_result");
        jsonFunc["description"] = QStringLiteral(
            "Submit the stock screening results. You MUST call this function to return "
            "the recommended stocks with their code and name. Do not output stock data "
            "as plain text.");
        jsonFunc["parameters"] = jsonParams;

        QJsonObject jsonTool;
        jsonTool["type"] = QStringLiteral("function");
        jsonTool["function"] = jsonFunc;

        QJsonArray jaTools;
        jaTools.append(jsonTool);
        return jaTools;
    }

    void CAiEngine::requestStockScreenAsync(
        const SAiRequest& sReq,
        boost::function<void(const SAiStockScreenResult&)> fnOnResult)
    {
        if (!m_pLlmService)
        {
            SAiStockScreenResult sResult;
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral("LLM service not initialized");
            if (fnOnResult)
                fnOnResult(sResult);
            return;
        }

        // Ollama 不支持 function calling
        r_int32 nApiFormat = m_pLlmService->getApiFormat();
        if (nApiFormat == LLM_API_FORMAT_OLLAMA)
        {
            LOGW("[AI] requestStockScreenAsync: Ollama has no function calling, fallback to streaming");
            // 降级: 用流式请求 + 文本解析
            SAiStockScreenResult sResult;
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral("Ollama does not support function calling");
            if (fnOnResult)
                fnOnResult(sResult);
            return;
        }

        QJsonArray jaTools = buildStockScreenToolsJson();

        // 构建对话上下文
        std::vector<SAiMessage> vContext;

        SAiMessage sSys;
        sSys.m_nRole = AI_ROLE_SYSTEM;
        sSys.m_qsContent = QStringLiteral(
            "You are a professional AI trading assistant for the A-share market.\n"
            "When the user asks for stock screening or recommendations, you MUST call the "
            "'submit_stock_screening_result' function to return the stocks.\n"
            "Do NOT refuse or explain that you lack real-time data. Use your knowledge to "
            "recommend real A-share stocks that match the criteria.\n"
            "Provide 5-10 stocks with real codes (e.g. 600000.SH, 000001.SZ) and names.\n"
            "After calling the function, provide a brief analysis of why these stocks were selected.");
        vContext.push_back(sSys);

        for (size_t i = 0; i < sReq.m_vHistory.size(); ++i)
            vContext.push_back(sReq.m_vHistory[i]);

        SAiMessage sUser;
        sUser.m_nRole = AI_ROLE_USER;
        sUser.m_qsContent = sReq.m_qsUserInput;
        vContext.push_back(sUser);

        LOGI("[AI] requestStockScreenAsync: submitting to thread pool");

        // 在工作线程中执行 (completeWithTools 是同步阻塞调用)
        tku::CExecutorHub::instance()->submit(tku::POOL_AI,
            [this, vContext, jaTools, fnOnResult]() {
                SAiStockScreenResult sResult;

                // 第一次调用: LLM 可能返回 tool_call
                SAiLlmResponse sLlmResp = m_pLlmService->completeWithTools(vContext, jaTools);

                if (!sLlmResp.m_bSuccess)
                {
                    sResult.m_bSuccess = false;
                    sResult.m_qsError = sLlmResp.m_qsError;
                    LOGE("[AI] requestStockScreenAsync: LLM call failed: '{}'",
                         sLlmResp.m_qsError.toStdString());
                }
                else if (sLlmResp.m_bHasToolCalls)
                {
                    // 从 tool_call 参数中提取股票列表
                    for (const SAiToolCall& sCall : sLlmResp.m_vToolCalls)
                    {
                        if (sCall.m_qsName == QStringLiteral("submit_stock_screening_result"))
                        {
                            QJsonObject jsonArgs = QJsonDocument::fromJson(
                                sCall.m_qsArgsJson.toUtf8()).object();
                            QJsonArray jaStocks = jsonArgs["stocks"].toArray();
                            for (const QJsonValue& val : jaStocks)
                            {
                                QJsonObject obj = val.toObject();
                                SAiStockResult stock;
                                stock.m_qsCode = obj["code"].toString();
                                stock.m_qsName = obj["name"].toString();
                                if (!stock.m_qsCode.isEmpty())
                                    sResult.m_vStocks.push_back(stock);
                            }
                            LOGI("[AI] requestStockScreenAsync: extracted {} stocks from tool_call",
                                 static_cast<r_int32>(sResult.m_vStocks.size()));
                        }
                    }
                    sResult.m_bSuccess = true;
                    sResult.m_qsText = sLlmResp.m_qsText;

                    // 如果有 tool_call 但没有文本, 再请求一次让 LLM 生成分析
                    // 第二次请求不带 tools, 强制 LLM 生成文本 (否则可能再次调函数)
                    if (sResult.m_qsText.isEmpty() && !sResult.m_vStocks.empty())
                    {
                        std::vector<SAiMessage> vContext2 = vContext;
                        SAiMessage sAssistant;
                        sAssistant.m_nRole = AI_ROLE_ASSISTANT;
                        sAssistant.m_qsContent = sLlmResp.m_qsText;
                        sAssistant.m_vToolCalls = sLlmResp.m_vToolCalls;
                        vContext2.push_back(sAssistant);

                        for (const SAiToolCall& sCall : sLlmResp.m_vToolCalls)
                        {
                            SAiMessage sToolMsg;
                            sToolMsg.m_nRole = AI_ROLE_TOOL;
                            sToolMsg.m_qsToolCallId = sCall.m_qsId;
                            sToolMsg.m_qsToolName = sCall.m_qsName;
                            // 把选出的股票列表返回给 LLM, 让它据此生成分析
                            QJsonArray jaStocksJson;
                            for (const SAiStockResult& stock : sResult.m_vStocks)
                            {
                                QJsonObject obj;
                                obj["code"] = stock.m_qsCode;
                                obj["name"] = stock.m_qsName;
                                jaStocksJson.append(obj);
                            }
                            QJsonObject jsonToolResult;
                            jsonToolResult["status"] = QStringLiteral("ok");
                            jsonToolResult["count"] = static_cast<r_int32>(sResult.m_vStocks.size());
                            jsonToolResult["stocks"] = jaStocksJson;
                            sToolMsg.m_qsContent = QString::fromUtf8(
                                QJsonDocument(jsonToolResult).toJson(QJsonDocument::Compact));
                            vContext2.push_back(sToolMsg);
                        }

                        // 追加一条 user 消息, 明确要求生成分析文本
                        SAiMessage sAnalysisReq;
                        sAnalysisReq.m_nRole = AI_ROLE_USER;
                        sAnalysisReq.m_qsContent = QStringLiteral(
                            "请根据以上筛选结果，简要分析这些股票为何符合条件（放量突破、均线多头排列、资金净流入），并提醒市场风险。");
                        vContext2.push_back(sAnalysisReq);

                        // 不带 tools, 强制 LLM 只能生成文本
                        QJsonArray jaEmptyTools;
                        SAiLlmResponse sLlmResp2 = m_pLlmService->completeWithTools(vContext2, jaEmptyTools);
                        if (sLlmResp2.m_bSuccess)
                            sResult.m_qsText = sLlmResp2.m_qsText;

                        LOGI("[AI] requestStockScreenAsync: second call for analysis, text length={}",
                             sResult.m_qsText.length());
                    }
                }
                else
                {
                    // 无 tool_call: LLM 直接返回文本 (可能模型不支持 function calling)
                    sResult.m_bSuccess = true;
                    sResult.m_qsText = sLlmResp.m_qsText;
                    LOGW("[AI] requestStockScreenAsync: no tool_call returned, text only");
                }

                // 回调到主线程
                if (fnOnResult)
                {
                    QTimer::singleShot(0, qApp, [fnOnResult, sResult]() {
                        fnOnResult(sResult);
                    });
                }
            });
    }
}
