#ifndef __TKC_AI_AIENGINE_CAITOOLMANAGER_H__
#define __TKC_AI_AIENGINE_CAITOOLMANAGER_H__

#include "AiToolDef.h"
#include "IAiToolProvider.h"
#include <boost/thread.hpp>

namespace tkc
{
    class IRiskEngine;

    // Tool 注册中心 + 派发器
    // 职责: Provider 注册/注销, 工具查询, JSON Schema 序列化,
    //       工具执行 (含安全检查/参数验证/结果截断), 事件通知
    class DLL_TRANS_AIENGINE CAiToolManager
    {
    public:
        CAiToolManager();
        ~CAiToolManager();

        // === 注册管理 ===
        void registerProvider(IAiToolProvider* pProvider);
        void unregisterProvider(IAiToolProvider* pProvider);
        void clearProviders();

        // === 工具查询 ===
        // 获取所有已注册工具定义
        std::vector<SAiToolDef> getAllToolDefinitions() const;

        // 按分类获取工具定义
        std::vector<SAiToolDef> getToolDefinitionsByCategory(
            const QString& qsCategory) const;

        // 按名称查找工具定义
        bool findToolDef(const QString& qsName, SAiToolDef& sOut) const;

        // 获取已注册工具数量
        r_int32 getToolCount() const;

        // === JSON Schema 序列化 (发送给 LLM) ===
        // 转为 OpenAI tools 格式 JSON 数组
        QJsonArray toOpenAiToolsJson() const;

        // 转为 Anthropic tools 格式 JSON 数组
        QJsonArray toAnthropicToolsJson() const;

        // === 工具执行 ===
        // 执行单个工具调用 (同步, 含安全检查)
        SAiToolResult executeToolCall(const SAiToolCall& sCall);

        // 批量执行工具调用 (顺序执行)
        std::vector<SAiToolResult> executeToolCalls(
            const std::vector<SAiToolCall>& vCalls);

        // === 事件回调 ===
        // 设置工具状态变更回调 (UI 订阅)
        void setStatusCallback(boost::function<void(const SAiToolEvent&)> fnCallback);

        // === 安全控制 ===
        // 设置风控引擎 (交易类工具执行前检查)
        void setRiskEngine(IRiskEngine* pRiskEngine);

        // 设置用户确认回调 (交易/系统类工具需用户确认)
        // 回调返回 true 表示用户同意执行
        void setConfirmCallback(
            boost::function<bool(const SAiToolDef&, const SAiToolCall&)> fnCallback);

        // === 配置 ===
        // 单个工具执行超时 (毫秒), 默认 30000
        void setExecutionTimeout(r_int64 nTimeoutMs);

        // 最大并发执行数 (预留, 当前顺序执行)
        void setMaxConcurrency(r_int32 nMax);

    private:
        // 内部执行 (不含安全检查, 含参数验证/超时/结果截断)
        SAiToolResult executeInternal(
            const SAiToolCall& sCall,
            const SAiToolDef& sDef);

        // 安全检查: 返回 true 表示允许执行
        bool checkSafety(const SAiToolDef& sDef, const SAiToolCall& sCall);

        // 参数验证: 校验 required 字段和类型
        bool validateArgs(const SAiToolDef& sDef, const QJsonObject& jsonArgs,
                          QString& qsError);

        // 推送事件给 UI
        void notifyStatus(const SAiToolEvent& sEvent);

        // 构建 JSON Schema parameters 对象
        QJsonObject buildParametersJson(const std::vector<SAiToolParam>& vParams) const;

        // 参数类型转 JSON Schema type 字符串
        QString paramTypeToString(r_int32 nType) const;

        // 结果大小截断 (超过 MAX_RESULT_SIZE 自动截断)
        void truncateResult(QString& qsResult) const;

    private:
        r_int64                   m_nExecutionTimeoutMs;
        r_int32                   m_nMaxConcurrency;
        IRiskEngine*              m_pRiskEngine;
        boost::function<void(const SAiToolEvent&)>            m_fnStatusCallback;
        boost::function<bool(const SAiToolDef&, const SAiToolCall&)>  m_fnConfirmCallback;
        std::vector<IAiToolProvider*>                         m_vProviders;
        std::map<QString, std::pair<IAiToolProvider*, SAiToolDef> >  m_mapToolIndex;
        mutable tku::RWMutex         m_oMutex;
    };
}

#endif // __TKC_AI_AIENGINE_CAITOOLMANAGER_H__
