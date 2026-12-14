#ifndef __TKC_TRADE_RISKCONTROL_RISKCONTROLDEF_H__
#define __TKC_TRADE_RISKCONTROL_RISKCONTROLDEF_H__

namespace tkc
{
    enum ERiskLevel
    {
        RISK_LEVEL_LOW = 0,
        RISK_LEVEL_MEDIUM = 1,
        RISK_LEVEL_HIGH = 2,
        RISK_LEVEL_EXTREME = 3
    };

    enum ERiskAction
    {
        RISK_ACTION_ALLOW = 0,
        RISK_ACTION_WARN = 1,
        RISK_ACTION_REJECT = 2,
        RISK_ACTION_REDUCE = 3,
        RISK_ACTION_LIQUIDATE = 4
    };

    struct SRiskContext
    {
        r_float64                 m_fTotalAsset;
        r_float64                 m_fAvailableCash;
        r_float64                 m_fPositionValue;

        struct SPosition
        {
            QString               m_qsSymbol;
            QString               m_qsName;
            r_int32               m_nQuantity;
            r_float64             m_fCostPrice;
            r_float64             m_fCurrentPrice;
            r_float64             m_fMarketValue;
        };
        std::vector<SPosition>    m_vPositions;
    };

    struct SRiskCheckResult
    {
        bool                      m_bPassed;
        r_int32                   m_nAction;
        r_int32                   m_nRiskLevel;
        QString                   m_qsRuleName;
        QString                   m_qsReason;
    };

    struct SRiskOrderCheck
    {
        QString                   m_qsSymbol;
        r_int32                   m_nDirection;
        r_int32                   m_nQuantity;
        r_float64                 m_fPrice;
    };
}

#endif // __TKC_TRADE_RISKCONTROL_RISKCONTROLDEF_H__
