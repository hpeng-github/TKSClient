#include "CRiskRuleOrderSize.h"
#include <utils/Log/CLogCenter.h>

namespace tkc
{
    CRiskRuleOrderSize::CRiskRuleOrderSize()
        : m_bEnabled(true)
        , m_fMaxValue(100000.0)
    {
    }

    CRiskRuleOrderSize::~CRiskRuleOrderSize()
    {
    }

    SRiskCheckResult CRiskRuleOrderSize::checkOrder(
        const SRiskOrderCheck& sOrder,
        const SRiskContext& sContext)
    {
        SRiskCheckResult sResult;
        sResult.m_qsRuleName = name();

        r_float64 fOrderValue = static_cast<r_float64>(sOrder.m_nQuantity) * sOrder.m_fPrice;
        if (fOrderValue > m_fMaxValue)
        {
            sResult.m_bPassed = false;
            sResult.m_nAction = RISK_ACTION_REJECT;
            sResult.m_nRiskLevel = RISK_LEVEL_HIGH;
            sResult.m_qsReason = QString("Order value %1 exceeds limit %2 (symbol: %3, qty: %4, price: %5)")
                .arg(fOrderValue, 0, 'f', 2)
                .arg(m_fMaxValue, 0, 'f', 2)
                .arg(sOrder.m_qsSymbol)
                .arg(sOrder.m_nQuantity)
                .arg(sOrder.m_fPrice, 0, 'f', 4);
            spdlog::warn("[RiskRule:{}] REJECT order {} qty={} price={} value={:.2f} > limit {:.2f}",
                name().toStdString(), sOrder.m_qsSymbol.toStdString(),
                sOrder.m_nQuantity, sOrder.m_fPrice,
                fOrderValue, m_fMaxValue);
        }
        else
        {
            sResult.m_bPassed = true;
            sResult.m_nAction = RISK_ACTION_ALLOW;
            sResult.m_nRiskLevel = RISK_LEVEL_LOW;
        }
        return sResult;
    }

    SRiskCheckResult CRiskRuleOrderSize::checkPosition(
        const SRiskContext& sContext)
    {
        SRiskCheckResult sResult;
        sResult.m_qsRuleName = name();
        sResult.m_bPassed = true;
        sResult.m_nAction = RISK_ACTION_ALLOW;
        return sResult;
    }

    void CRiskRuleOrderSize::setEnabled(bool bEnabled)
    {
        m_bEnabled = bEnabled;
    }

    bool CRiskRuleOrderSize::isEnabled() const
    {
        return m_bEnabled;
    }

    void CRiskRuleOrderSize::setMaxOrderValue(r_float64 fMaxValue)
    {
        m_fMaxValue = fMaxValue;
    }
}
