#ifndef __TKC_AI_AIENGINE_IAITOOLPROVIDER_H__
#define __TKC_AI_AIENGINE_IAITOOLPROVIDER_H__

#include "AiToolDef.h"

namespace tkc
{
    // 工具提供者接口 — 每个 Provider 封装一组相关工具
    class DLL_TRANS_AIENGINE IAiToolProvider
    {
    public:
        virtual ~IAiToolProvider() {}

        // 获取 Provider 名称 (日志/调试用)
        virtual QString providerName() const = 0;

        // 获取此 Provider 提供的所有工具定义
        virtual std::vector<SAiToolDef> getToolDefinitions() const = 0;

        // 执行工具调用
        // qsToolName: 工具名称 (必须在 getToolDefinitions 返回的列表中)
        // jsonArgs: 参数 QJsonObject (已从 JSON 字符串解析)
        // 返回: 执行结果
        virtual SAiToolResult executeTool(
            const QString& qsToolName,
            const QJsonObject& jsonArgs) = 0;

        // 初始化 Provider (注册时调用)
        virtual bool initialize() { return true; }

        // 关闭 Provider
        virtual void shutdown() {}
    };
}

#endif // __TKC_AI_AIENGINE_IAITOOLPROVIDER_H__
