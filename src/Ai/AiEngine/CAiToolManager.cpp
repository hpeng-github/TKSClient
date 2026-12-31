#include "CAiToolManager.h"
#include <utils/Log/CLogCenter.h>

#include <algorithm>

namespace tkc
{
    // === 工具结果大小限制 ===
    static const r_int64 MAX_RESULT_SIZE = 4096;

    // === 默认工具调用超时 ===
    static const r_int64 DEFAULT_TIMEOUT_MS = 30000;

    CAiToolManager::CAiToolManager()
        : m_nExecutionTimeoutMs(DEFAULT_TIMEOUT_MS)
        , m_nMaxConcurrency(1)
        , m_pRiskEngine(nullptr)
    {

    }

    CAiToolManager::~CAiToolManager()
    {
        clearProviders();
    }

    // === 注册管理 ===

    void CAiToolManager::registerProvider(IAiToolProvider* pProvider)
    {
        if (!pProvider)
        {
            LOGW("[AI Tool] registerProvider: null provider");
            return;
        }

        // 重复 provider 检查 (在锁外调用 initialize 避免死锁)
        {
            tku::ReadLock rLock(m_oMutex);
            for (size_t i = 0; i < m_vProviders.size(); ++i)
            {
                if (m_vProviders[i] == pProvider)
                {
                    LOGW("[AI Tool] provider '{}' already registered, skipping",
                         pProvider->providerName().toStdString());
                    return;
                }
            }
        }

        if (!pProvider->initialize())
        {
            LOGE("[AI Tool] provider '{}' initialize failed",
                 pProvider->providerName().toStdString());
            return;
        }

        tku::WriteLock wLock(m_oMutex);

        // 双检锁: 在 WriteLock 内重新检查是否已注册
        for (size_t i = 0; i < m_vProviders.size(); ++i)
        {
            if (m_vProviders[i] == pProvider)
            {
                LOGW("[AI Tool] provider '{}' already registered (race), skipping",
                     pProvider->providerName().toStdString());
                return;
            }
        }

        std::vector<SAiToolDef> vDefs = pProvider->getToolDefinitions();
        for (size_t i = 0; i < vDefs.size(); ++i)
        {
            const SAiToolDef& sDef = vDefs[i];
            if (m_mapToolIndex.find(sDef.m_qsName) != m_mapToolIndex.end())
            {
                LOGW("[AI Tool] duplicate tool name '{}', skipping",
                     sDef.m_qsName.toStdString());
                continue;
            }
            m_mapToolIndex[sDef.m_qsName] = std::make_pair(pProvider, sDef);
            LOGI("[AI Tool] registered tool '{}' from provider '{}'",
                 sDef.m_qsName.toStdString(), pProvider->providerName().toStdString());
        }

        m_vProviders.push_back(pProvider);
        LOGI("[AI Tool] provider '{}' registered with {} tools",
             pProvider->providerName().toStdString(), vDefs.size());
    }

    void CAiToolManager::unregisterProvider(IAiToolProvider* pProvider)
    {
        if (!pProvider)
        {
            return;
        }

        tku::WriteLock wLock(m_oMutex);

        // 从工具索引中移除该 Provider 的所有工具
        std::map<QString, std::pair<IAiToolProvider*, SAiToolDef> >::iterator it =
            m_mapToolIndex.begin();
        while (it != m_mapToolIndex.end())
        {
            if (it->second.first == pProvider)
            {
                LOGI("[AI Tool] unregistered tool '{}'", it->first.toStdString());
                it = m_mapToolIndex.erase(it);
            }
            else
            {
                ++it;
            }
        }

        // 从 Provider 列表中移除
        std::vector<IAiToolProvider*>::iterator itProv =
            std::find(m_vProviders.begin(), m_vProviders.end(), pProvider);
        if (itProv != m_vProviders.end())
        {
            m_vProviders.erase(itProv);
        }

        // 在锁外调用 shutdown 避免死锁
        wLock.unlock();
        pProvider->shutdown();
        LOGI("[AI Tool] provider '{}' unregistered", pProvider->providerName().toStdString());
    }

    void CAiToolManager::clearProviders()
    {
        tku::WriteLock wLock(m_oMutex);

        for (size_t i = 0; i < m_vProviders.size(); ++i)
        {
            m_vProviders[i]->shutdown();
        }

        m_vProviders.clear();
        m_mapToolIndex.clear();

        LOGI("[AI Tool] all providers cleared");
    }

    // === 工具查询 ===

    std::vector<SAiToolDef> CAiToolManager::getAllToolDefinitions() const
    {
        tku::ReadLock rLock(m_oMutex);

        std::vector<SAiToolDef> vDefs;

        std::map<QString, std::pair<IAiToolProvider*, SAiToolDef> >::const_iterator it =
            m_mapToolIndex.begin();
        for (; it != m_mapToolIndex.end(); ++it)
        {
            vDefs.push_back(it->second.second);
        }

        return vDefs;
    }

    std::vector<SAiToolDef> CAiToolManager::getToolDefinitionsByCategory(
        const QString& qsCategory) const
    {
        tku::ReadLock rLock(m_oMutex);

        std::vector<SAiToolDef> vDefs;

        std::map<QString, std::pair<IAiToolProvider*, SAiToolDef> >::const_iterator it =
            m_mapToolIndex.begin();
        for (; it != m_mapToolIndex.end(); ++it)
        {
            if (it->second.second.m_qsCategory == qsCategory)
            {
                vDefs.push_back(it->second.second);
            }
        }

        return vDefs;
    }

    bool CAiToolManager::findToolDef(const QString& qsName, SAiToolDef& sOut) const
    {
        tku::ReadLock rLock(m_oMutex);

        std::map<QString, std::pair<IAiToolProvider*, SAiToolDef> >::const_iterator it =
            m_mapToolIndex.find(qsName);
        if (it == m_mapToolIndex.end())
        {
            return false;
        }
        sOut = it->second.second;
        return true;
    }

    r_int32 CAiToolManager::getToolCount() const
    {
        tku::ReadLock rLock(m_oMutex);
        return static_cast<r_int32>(m_mapToolIndex.size());
    }

    // === JSON Schema 序列化 ===

    QJsonArray CAiToolManager::toOpenAiToolsJson() const
    {
        tku::ReadLock rLock(m_oMutex);

        QJsonArray jaTools;

        std::map<QString, std::pair<IAiToolProvider*, SAiToolDef> >::const_iterator it =
            m_mapToolIndex.begin();
        for (; it != m_mapToolIndex.end(); ++it)
        {
            const SAiToolDef& sDef = it->second.second;

            QJsonObject jsonFunction;
            jsonFunction["name"] = sDef.m_qsName;
            jsonFunction["description"] = sDef.m_qsDescription;
            jsonFunction["parameters"] = buildParametersJson(sDef.m_vParams);

            QJsonObject jsonTool;
            jsonTool["type"] = QStringLiteral("function");
            jsonTool["function"] = jsonFunction;

            jaTools.append(jsonTool);
        }

        return jaTools;
    }

    QJsonArray CAiToolManager::toAnthropicToolsJson() const
    {
        tku::ReadLock rLock(m_oMutex);

        QJsonArray jaTools;

        std::map<QString, std::pair<IAiToolProvider*, SAiToolDef> >::const_iterator it =
            m_mapToolIndex.begin();
        for (; it != m_mapToolIndex.end(); ++it)
        {
            const SAiToolDef& sDef = it->second.second;

            QJsonObject jsonTool;
            jsonTool["name"] = sDef.m_qsName;
            jsonTool["description"] = sDef.m_qsDescription;
            jsonTool["input_schema"] = buildParametersJson(sDef.m_vParams);

            jaTools.append(jsonTool);
        }

        return jaTools;
    }

    // === 工具执行 ===

    SAiToolResult CAiToolManager::executeToolCall(const SAiToolCall& sCall)
    {
        SAiToolResult sResult;
        sResult.m_qsCallId = sCall.m_qsId;

        // 查找工具定义
        SAiToolDef sDef;
        if (!findToolDef(sCall.m_qsName, sDef))
        {
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral("Tool not found: %1").arg(sCall.m_qsName);
            LOGE("[AI Tool] tool not found: '{}'", sCall.m_qsName.toStdString());
            return sResult;
        }

        // 通知: 待执行
        {
            SAiToolEvent sEvent;
            sEvent.m_nStatus = AI_TOOL_STATUS_PENDING;
            sEvent.m_qsToolName = sCall.m_qsName;
            sEvent.m_qsCallId = sCall.m_qsId;
            sEvent.m_qsDisplayText = QStringLiteral("准备执行: %1").arg(sCall.m_qsName);
            notifyStatus(sEvent);
        }

        // 安全检查
        if (!checkSafety(sDef, sCall))
        {
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral("Safety check blocked: %1").arg(sCall.m_qsName);

            SAiToolEvent sEvent;
            sEvent.m_nStatus = AI_TOOL_STATUS_RISK_BLOCK;
            sEvent.m_qsToolName = sCall.m_qsName;
            sEvent.m_qsCallId = sCall.m_qsId;
            sEvent.m_qsDisplayText = QStringLiteral("安全检查未通过: %1").arg(sCall.m_qsName);
            sEvent.m_sResult = sResult;
            notifyStatus(sEvent);

            LOGW("[AI Tool] safety check blocked tool '{}'", sCall.m_qsName.toStdString());
            return sResult;
        }

        // 解析参数 JSON
        QJsonParseError parseError;
        QJsonDocument jsonDoc = QJsonDocument::fromJson(sCall.m_qsArgsJson.toUtf8(), &parseError);
        if (parseError.error != QJsonParseError::NoError)
        {
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral("Args JSON parse error: %1")
                .arg(parseError.errorString());

            SAiToolEvent sEvent;
            sEvent.m_nStatus = AI_TOOL_STATUS_FAILED;
            sEvent.m_qsToolName = sCall.m_qsName;
            sEvent.m_qsCallId = sCall.m_qsId;
            sEvent.m_qsDisplayText = QStringLiteral("参数解析失败");
            sEvent.m_sResult = sResult;
            notifyStatus(sEvent);

            LOGE("[AI Tool] args JSON parse error for '{}': '{}'",
                 sCall.m_qsName.toStdString(), parseError.errorString().toStdString());
            return sResult;
        }

        QJsonObject jsonArgs = jsonDoc.object();

        // 参数验证
        QString qsValidationError;
        if (!validateArgs(sDef, jsonArgs, qsValidationError))
        {
            sResult.m_bSuccess = false;
            sResult.m_qsError = qsValidationError;

            SAiToolEvent sEvent;
            sEvent.m_nStatus = AI_TOOL_STATUS_FAILED;
            sEvent.m_qsToolName = sCall.m_qsName;
            sEvent.m_qsCallId = sCall.m_qsId;
            sEvent.m_qsDisplayText = QStringLiteral("参数验证失败: %1").arg(qsValidationError);
            sEvent.m_sResult = sResult;
            notifyStatus(sEvent);

            LOGW("[AI Tool] args validation failed for '{}': '{}'",
                 sCall.m_qsName.toStdString(), qsValidationError.toStdString());
            return sResult;
        }

        // 通知: 执行中
        {
            SAiToolEvent sEvent;
            sEvent.m_nStatus = AI_TOOL_STATUS_EXECUTING;
            sEvent.m_qsToolName = sCall.m_qsName;
            sEvent.m_qsCallId = sCall.m_qsId;
            sEvent.m_qsDisplayText = QStringLiteral("正在执行: %1").arg(sCall.m_qsName);
            notifyStatus(sEvent);
        }

        // 执行
        sResult = executeInternal(sCall, sDef);

        // 结果截断
        truncateResult(sResult.m_qsResultJson);

        // 通知: 完成
        {
            SAiToolEvent sEvent;
            sEvent.m_qsToolName = sCall.m_qsName;
            sEvent.m_qsCallId = sCall.m_qsId;
            sEvent.m_sResult = sResult;

            if (sResult.m_bSuccess)
            {
                sEvent.m_nStatus = AI_TOOL_STATUS_SUCCESS;
                sEvent.m_qsDisplayText = QStringLiteral("执行完成: %1 (耗时 %2ms)")
                    .arg(sCall.m_qsName).arg(sResult.m_nDurationMs);
            }
            else
            {
                sEvent.m_nStatus = AI_TOOL_STATUS_FAILED;
                sEvent.m_qsDisplayText = QStringLiteral("执行失败: %1 (%2)")
                    .arg(sCall.m_qsName).arg(sResult.m_qsError);
            }
            notifyStatus(sEvent);
        }

        return sResult;
    }

    std::vector<SAiToolResult> CAiToolManager::executeToolCalls(
        const std::vector<SAiToolCall>& vCalls)
    {
        std::vector<SAiToolResult> vResults;
        vResults.reserve(vCalls.size());

        for (size_t i = 0; i < vCalls.size(); ++i)
        {
            vResults.push_back(executeToolCall(vCalls[i]));
        }

        return vResults;
    }

    // === 事件回调 ===

    void CAiToolManager::setStatusCallback(
        boost::function<void(const SAiToolEvent&)> fnCallback)
    {
        tku::WriteLock wLock(m_oMutex);
        m_fnStatusCallback = fnCallback;
    }

    // === 安全控制 ===

    void CAiToolManager::setRiskEngine(IRiskEngine* pRiskEngine)
    {
        tku::WriteLock wLock(m_oMutex);
        m_pRiskEngine = pRiskEngine;
    }

    void CAiToolManager::setConfirmCallback(
        boost::function<bool(const SAiToolDef&, const SAiToolCall&)> fnCallback)
    {
        tku::WriteLock wLock(m_oMutex);
        m_fnConfirmCallback = fnCallback;
    }

    // === 配置 ===

    void CAiToolManager::setExecutionTimeout(r_int64 nTimeoutMs)
    {
        tku::WriteLock wLock(m_oMutex);
        m_nExecutionTimeoutMs = nTimeoutMs;
    }

    void CAiToolManager::setMaxConcurrency(r_int32 nMax)
    {
        tku::WriteLock wLock(m_oMutex);
        m_nMaxConcurrency = nMax;
    }

    // === 私有方法 ===

    SAiToolResult CAiToolManager::executeInternal(
        const SAiToolCall& sCall,
        const SAiToolDef& sDef)
    {
        SAiToolResult sResult;
        sResult.m_qsCallId = sCall.m_qsId;

        // 查找 Provider
        IAiToolProvider* pProvider = nullptr;
        {
            tku::ReadLock rLock(m_oMutex);
            std::map<QString, std::pair<IAiToolProvider*, SAiToolDef> >::const_iterator it =
                m_mapToolIndex.find(sCall.m_qsName);
            if (it != m_mapToolIndex.end())
            {
                pProvider = it->second.first;
            }
        }

        if (!pProvider)
        {
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral("Provider not found for tool: %1")
                .arg(sCall.m_qsName);
            LOGE("[AI Tool] provider not found for '{}'", sCall.m_qsName.toStdString());
            return sResult;
        }

        // 解析参数 JSON
        QJsonParseError parseError;
        QJsonDocument jsonDoc = QJsonDocument::fromJson(sCall.m_qsArgsJson.toUtf8(), &parseError);
        if (parseError.error != QJsonParseError::NoError)
        {
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral("Args JSON parse error");
            return sResult;
        }
        QJsonObject jsonArgs = jsonDoc.object();

        // 执行并计时
        r_int64 nStartTime = QDateTime::currentMSecsSinceEpoch();

        sResult = pProvider->executeTool(sCall.m_qsName, jsonArgs);
        sResult.m_qsCallId = sCall.m_qsId;

        r_int64 nEndTime = QDateTime::currentMSecsSinceEpoch();
        sResult.m_nDurationMs = nEndTime - nStartTime;

        if (sResult.m_bSuccess)
        {
            LOGI("[AI Tool] '{}' executed successfully in {}ms",
                 sCall.m_qsName.toStdString(), sResult.m_nDurationMs);
        }
        else
        {
            LOGW("[AI Tool] '{}' execution failed: '{}'",
                 sCall.m_qsName.toStdString(), sResult.m_qsError.toStdString());
        }

        return sResult;
    }

    bool CAiToolManager::checkSafety(const SAiToolDef& sDef, const SAiToolCall& sCall)
    {
        // 只读和分析工具: 自动执行
        if (sDef.m_nSafety == AI_SAFETY_READONLY || sDef.m_nSafety == AI_SAFETY_ANALYSIS)
        {
            return true;
        }

        // 交易和系统工具: 需用户确认
        boost::function<bool(const SAiToolDef&, const SAiToolCall&)> fnConfirm;
        {
            tku::ReadLock rLock(m_oMutex);
            fnConfirm = m_fnConfirmCallback;
        }

        if (fnConfirm.empty())
        {
            LOGW("[AI Tool] no confirm callback for trade/system tool '{}'",
                 sCall.m_qsName.toStdString());
            return false;
        }

        bool bConfirmed = fnConfirm(sDef, sCall);
        if (!bConfirmed)
        {
            LOGI("[AI Tool] user denied execution of '{}'", sCall.m_qsName.toStdString());
        }
        return bConfirmed;
    }

    bool CAiToolManager::validateArgs(const SAiToolDef& sDef,
                                      const QJsonObject& jsonArgs,
                                      QString& qsError)
    {
        for (size_t i = 0; i < sDef.m_vParams.size(); ++i)
        {
            const SAiToolParam& sParam = sDef.m_vParams[i];
            if (sParam.m_bRequired && !jsonArgs.contains(sParam.m_qsName))
            {
                qsError = QStringLiteral("Missing required parameter: %1").arg(sParam.m_qsName);
                return false;
            }
        }
        return true;
    }

    void CAiToolManager::notifyStatus(const SAiToolEvent& sEvent)
    {
        boost::function<void(const SAiToolEvent&)> fnCallback;
        {
            tku::ReadLock rLock(m_oMutex);
            fnCallback = m_fnStatusCallback;
        }

        if (!fnCallback.empty())
        {
            fnCallback(sEvent);
        }
    }

    QJsonObject CAiToolManager::buildParametersJson(
        const std::vector<SAiToolParam>& vParams) const
    {
        QJsonObject jsonProperties;
        QJsonArray jaRequired;

        for (size_t i = 0; i < vParams.size(); ++i)
        {
            const SAiToolParam& sParam = vParams[i];

            QJsonObject jsonParam;
            jsonParam["type"] = paramTypeToString(sParam.m_nType);
            jsonParam["description"] = sParam.m_qsDescription;

            if (sParam.m_nType == AI_PARAM_ENUM && !sParam.m_vEnumValues.empty())
            {
                QJsonArray jaEnum;
                for (size_t j = 0; j < sParam.m_vEnumValues.size(); ++j)
                {
                    jaEnum.append(sParam.m_vEnumValues[j]);
                }
                jsonParam["enum"] = jaEnum;
            }

            jsonProperties[sParam.m_qsName] = jsonParam;

            if (sParam.m_bRequired)
            {
                jaRequired.append(sParam.m_qsName);
            }
        }

        QJsonObject jsonSchema;
        jsonSchema["type"] = QStringLiteral("object");
        jsonSchema["properties"] = jsonProperties;
        jsonSchema["required"] = jaRequired;

        return jsonSchema;
    }

    QString CAiToolManager::paramTypeToString(r_int32 nType) const
    {
        switch (nType)
        {
        case AI_PARAM_INTEGER:
            return QStringLiteral("integer");

        case AI_PARAM_NUMBER:
            return QStringLiteral("number");

        case AI_PARAM_BOOLEAN:
            return QStringLiteral("boolean");

        case AI_PARAM_ARRAY:
            return QStringLiteral("array");

        case AI_PARAM_ENUM:
        case AI_PARAM_STRING:
        default:
            return QStringLiteral("string");
        }
    }

    void CAiToolManager::truncateResult(QString& qsResult) const
    {
        if (qsResult.length() > MAX_RESULT_SIZE)
        {
            qsResult = qsResult.left(MAX_RESULT_SIZE);
            qsResult += QStringLiteral("\n...(数据已截断)");
            LOGW("[AI Tool] result truncated to 4KB");
        }
    }
}
