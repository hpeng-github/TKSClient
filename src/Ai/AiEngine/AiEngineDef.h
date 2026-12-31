#ifndef __TKC_AI_AIENGINE_AIENGINEDEF_H__
#define __TKC_AI_AIENGINE_AIENGINEDEF_H__

#include "AiToolDef.h"

namespace tkc
{
    enum EAiRequestType
    {
        AI_REQ_CHAT = 0,
        AI_REQ_STOCK_SCREEN = 1,
        AI_REQ_STRATEGY_GEN = 2,
        AI_REQ_MARKET_ANALYSIS = 3,
        AI_REQ_RISK_ASSESS = 4
    };

    // 消息角色
    enum EAiMessageRole
    {
        AI_ROLE_SYSTEM    = 0,
        AI_ROLE_USER      = 1,
        AI_ROLE_ASSISTANT = 2,
        AI_ROLE_TOOL      = 3   // 工具结果消息
    };

    struct SAiMessage
    {
        r_int32                   m_nRole;
        r_int64                   m_nTimestamp;
        QString                   m_qsContent;
        QString                   m_qsToolCallId;
        QString                   m_qsToolName;
        std::vector<SAiToolCall>  m_vToolCalls;

        SAiMessage()
            : m_nRole(AI_ROLE_USER)
            , m_nTimestamp(0)
        {

        }
    };

    struct SAiRequest
    {
        r_int32                   m_nType;
        QString                   m_qsUserInput;
        std::vector<SAiMessage>   m_vHistory;
        QString                   m_qsMarketContext;
    };

    struct SAiResponse
    {
        bool                      m_bSuccess;
        QString                   m_qsText;
        QString                   m_qsActionCode;
        r_float64                 m_fConfidence;
        QString                   m_qsError;
    };

    // 选股结果 (function calling 返回)
    struct SAiStockResult
    {
        QString                   m_qsCode;     // 股票代码 (如 600000.SH)
        QString                   m_qsName;     // 股票名称
    };

    // 选股完整结果
    struct SAiStockScreenResult
    {
        bool                              m_bSuccess;
        QString                           m_qsText;      // 分析文本
        std::vector<SAiStockResult>       m_vStocks;     // 股票列表
        QString                           m_qsError;
    };
}

#endif // __TKC_AI_AIENGINE_AIENGINEDEF_H__
