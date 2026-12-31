#ifndef __TKC_AI_AIENGINE_CSTRATEGYTOOLPROVIDER_H__
#define __TKC_AI_AIENGINE_CSTRATEGYTOOLPROVIDER_H__

#include "IAiToolProvider.h"

namespace tkc
{
    class IStrategyEngine;

    // 策略工具 Provider — 提供 AI 策略编写/测试/保存能力
    // 工具列表:
    //   list_strategies   — 列出已有策略文件 (READONLY)
    //   get_strategy_code — 读取策略代码 (READONLY)
    //   save_strategy     — 保存策略代码到文件 (ANALYSIS)
    //   run_strategy_code — 执行 Python 策略代码 (ANALYSIS)
    //   stop_strategy     — 停止运行中的策略 (ANALYSIS)
    class CStrategyToolProvider : public IAiToolProvider
    {
    public:
        CStrategyToolProvider();
        ~CStrategyToolProvider();

        // === IAiToolProvider ===
        QString providerName() const override;
        std::vector<SAiToolDef> getToolDefinitions() const override;
        SAiToolResult executeTool(
            const QString& qsToolName,
            const QJsonObject& jsonArgs) override;
        bool initialize() override;
        void shutdown() override;

        // === 配置 ===
        // 设置策略引擎 (执行代码用), 不设置则 run/stop 返回错误
        void setStrategyEngine(IStrategyEngine* pEngine);

    private:
        // === 工具实现 ===
        SAiToolResult toolListStrategies();
        SAiToolResult toolGetStrategyCode(const QJsonObject& jsonArgs);
        SAiToolResult toolSaveStrategy(const QJsonObject& jsonArgs);
        SAiToolResult toolRunStrategyCode(const QJsonObject& jsonArgs);
        SAiToolResult toolStopStrategy();

        // 构建工具定义
        void buildToolDefinitions();

    private:
        IStrategyEngine*              m_pEngine;
        QString                       m_qsStrategyDir;
        std::vector<SAiToolDef>       m_vToolDefs;
    };
}

#endif // __TKC_AI_AIENGINE_CSTRATEGYTOOLPROVIDER_H__
