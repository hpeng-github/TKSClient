#ifndef __TKC_AI_AIENGINE_AITOOLDEF_H__
#define __TKC_AI_AIENGINE_AITOOLDEF_H__

#include "AiEngineCommon.h"

namespace tkc
{
    // Tool 参数类型 (对应 JSON Schema type)
    enum EAiToolParamType
    {
        AI_PARAM_STRING  = 0,    // string
        AI_PARAM_INTEGER = 1,    // integer
        AI_PARAM_NUMBER  = 2,    // number (float)
        AI_PARAM_BOOLEAN = 3,    // boolean
        AI_PARAM_ARRAY   = 4,    // array
        AI_PARAM_ENUM    = 5     // string with enum constraint
    };

    // Tool 安全级别
    enum EAiToolSafety
    {
        AI_SAFETY_READONLY    = 0,    // 只读查询，自动执行
        AI_SAFETY_ANALYSIS    = 1,    // 分析计算，自动执行
        AI_SAFETY_TRADE       = 2,    // 交易操作，需风控+用户确认
        AI_SAFETY_SYSTEM      = 3     // 系统操作，需用户确认
    };

    // Tool 执行状态 (UI 展示用)
    enum EAiToolStatus
    {
        AI_TOOL_STATUS_PENDING    = 0,   // 待执行
        AI_TOOL_STATUS_EXECUTING  = 1,   // 执行中
        AI_TOOL_STATUS_SUCCESS    = 2,   // 成功
        AI_TOOL_STATUS_FAILED     = 3,   // 失败
        AI_TOOL_STATUS_RISK_BLOCK = 4,   // 被风控拦截
        AI_TOOL_STATUS_USER_DENY  = 5    // 用户拒绝
    };

    // Tool 参数 schema
    struct SAiToolParam
    {
        r_int32                   m_nType;          // EAiToolParamType
        bool                      m_bRequired;
        QString                   m_qsName;
        QString                   m_qsDescription;
        std::vector<QString>      m_vEnumValues;    // 仅 AI_PARAM_ENUM 时有效

        SAiToolParam()
            : m_nType(AI_PARAM_STRING)
            , m_bRequired(false)
        {

        }
    };

    // Tool 定义
    struct SAiToolDef
    {
        r_int32                          m_nSafety;        // EAiToolSafety
        QString                          m_qsName;         // 唯一名称 (如 "get_realtime_price")
        QString                          m_qsDescription;  // LLM 可读描述
        QString                          m_qsCategory;     // 分组 (quote/trade/strategy/ai/risk)
        std::vector<SAiToolParam>        m_vParams;        // 参数列表

        SAiToolDef()
            : m_nSafety(AI_SAFETY_READONLY)
        {

        }
    };

    // Tool 调用请求 (LLM 发起)
    struct SAiToolCall
    {
        QString                   m_qsId;          // 调用 ID (LLM 生成或自生成)
        QString                   m_qsName;        // 工具名称
        QString                   m_qsArgsJson;    // 参数 JSON 字符串

        SAiToolCall()
        {

        }
    };

    // Tool 执行结果 (返回给 LLM)
    struct SAiToolResult
    {
        bool                      m_bSuccess;      // 是否成功
        r_int64                   m_nDurationMs;   // 执行耗时
        QString                   m_qsCallId;      // 对应 SAiToolCall.m_qsId
        QString                   m_qsResultJson;  // 结果 JSON 字符串
        QString                   m_qsError;       // 失败时的错误信息

        SAiToolResult()
            : m_bSuccess(false)
            , m_nDurationMs(0)
        {

        }
    };

    // LLM 响应 (扩展，支持 tool_calls)
    struct SAiLlmResponse
    {
        bool                      m_bSuccess;
        bool                      m_bHasToolCalls;   // 是否包含工具调用
        QString                   m_qsText;          // 文本内容
        QString                   m_qsFinishReason;  // "stop" | "tool_calls"
        QString                   m_qsError;
        std::vector<SAiToolCall>  m_vToolCalls;      // 工具调用列表

        SAiLlmResponse()
            : m_bSuccess(false)
            , m_bHasToolCalls(false)
        {

        }
    };

    // Tool 执行事件 (推送给 UI)
    struct SAiToolEvent
    {
        r_int32                   m_nStatus;        // EAiToolStatus
        QString                   m_qsToolName;
        QString                   m_qsCallId;
        QString                   m_qsDisplayText;  // 用户可读描述
        SAiToolResult             m_sResult;        // 完成时填充

        SAiToolEvent()
            : m_nStatus(AI_TOOL_STATUS_PENDING)
        {

        }
    };
}

#endif // __TKC_AI_AIENGINE_AITOOLDEF_H__
