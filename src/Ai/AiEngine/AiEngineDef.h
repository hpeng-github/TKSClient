#ifndef __TKC_AI_AIENGINE_AIENGINEDEF_H__
#define __TKC_AI_AIENGINE_AIENGINEDEF_H__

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

    struct SAiMessage
    {
        r_int32                   m_nRole;
        QString                   m_qsContent;
        r_int64                   m_nTimestamp;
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
}

#endif // __TKC_AI_AIENGINE_AIENGINEDEF_H__
