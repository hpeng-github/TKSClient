#include "CRiskRuleVolatility.h"

namespace tkc
{
    CRiskRuleVolatility::CRiskRuleVolatility()
        : m_bEnabled(true)
        , m_fMaxVolatility(0.05)
    {
    }

    CRiskRuleVolatility::~CRiskRuleVolatility()
    {
    }

    SRiskCheckResult CRiskRuleVolatility::checkOrder(
        const SRiskOrderCheck& sOrder,
        const SRiskContext& sContext)
    {
        SRiskCheckResult sResult;
        sResult.m_qsRuleName = name();
        // TODO: Integrate with DataCenter to fetch real-time/historical volatility
        // for sOrder.m_qsSymbol, then compare against m_fMaxVolatility.
        // Currently always allows — volatility data feed not yet connected.
        sResult.m_bPassed = true;
        sResult.m_nAction = RISK_ACTION_ALLOW;
        sResult.m_nRiskLevel = RISK_LEVEL_LOW;
        return sResult;
    }

    SRiskCheckResult CRiskRuleVolatility::checkPosition(
        const SRiskContext& sContext)
    {
        SRiskCheckResult sResult;
        sResult.m_qsRuleName = name();
        // TODO: Query historical price data from DataCenter for each holding,
        // compute portfolio-weighted volatility, and alert if it exceeds
        // m_fMaxVolatility. Currently always passes.
        sResult.m_bPassed = true;
        sResult.m_nAction = RISK_ACTION_ALLOW;
        sResult.m_nRiskLevel = RISK_LEVEL_LOW;
        return sResult;
    }

    void CRiskRuleVolatility::setEnabled(bool bEnabled)
    {
        m_bEnabled = bEnabled;
    }

    bool CRiskRuleVolatility::isEnabled() const
    {
        return m_bEnabled;
    }

    void CRiskRuleVolatility::setMaxVolatility(r_float64 fMaxVol)
    {
        m_fMaxVolatility = fMaxVol;
    }
}
