#include "CRiskRuleConcentration.h"
#include <utils/Log/CLogCenter.h>

namespace tkc
{
    CRiskRuleConcentration::CRiskRuleConcentration()
        : m_bEnabled(true)
        , m_fMaxRatio(0.5)
    {
    }

    CRiskRuleConcentration::~CRiskRuleConcentration()
    {
    }

    SRiskCheckResult CRiskRuleConcentration::checkOrder(
        const SRiskOrderCheck& sOrder,
        const SRiskContext& sContext)
    {
        SRiskCheckResult sResult;
        sResult.m_qsRuleName = name();

        if (sContext.m_fTotalAsset <= 0.0)
        {
            sResult.m_bPassed = true;
            sResult.m_nAction = RISK_ACTION_ALLOW;
            sResult.m_nRiskLevel = RISK_LEVEL_LOW;
            return sResult;
        }

        // direction: 0 = buy, 1 = sell
        const r_int32 DIR_BUY = 0;
        r_float64 fOrderValue = static_cast<r_float64>(sOrder.m_nQuantity) * sOrder.m_fPrice;

        // Find existing position for this symbol.
        r_float64 fExistingValue = 0.0;
        for (const SRiskContext::SPosition& sPos : sContext.m_vPositions)
        {
            if (sPos.m_qsSymbol == sOrder.m_qsSymbol)
            {
                fExistingValue = sPos.m_fMarketValue;
                break;
            }
        }

        // Compute post-order concentration for this symbol.
        r_float64 fNewValue = fExistingValue;
        if (sOrder.m_nDirection == DIR_BUY)
            fNewValue += fOrderValue;

        r_float64 fNewRatio = fNewValue / sContext.m_fTotalAsset;
        if (fNewRatio > m_fMaxRatio)
        {
            sResult.m_bPassed = false;
            sResult.m_nAction = RISK_ACTION_REJECT;
            sResult.m_nRiskLevel = RISK_LEVEL_HIGH;
            sResult.m_qsReason = QString("Concentration for %1 would be %2, exceeds max %3")
                .arg(sOrder.m_qsSymbol)
                .arg(fNewRatio, 0, 'f', 4)
                .arg(m_fMaxRatio, 0, 'f', 4);
            spdlog::warn("[RiskRule:{}] REJECT order {} - concentration {:.4f} > max {:.4f}",
                name().toStdString(), sOrder.m_qsSymbol.toStdString(),
                fNewRatio, m_fMaxRatio);
            return sResult;
        }

        sResult.m_bPassed = true;
        sResult.m_nAction = RISK_ACTION_ALLOW;
        sResult.m_nRiskLevel = RISK_LEVEL_LOW;
        return sResult;
    }

    SRiskCheckResult CRiskRuleConcentration::checkPosition(
        const SRiskContext& sContext)
    {
        SRiskCheckResult sResult;
        sResult.m_qsRuleName = name();

        if (sContext.m_fTotalAsset <= 0.0)
        {
            sResult.m_bPassed = true;
            sResult.m_nAction = RISK_ACTION_ALLOW;
            sResult.m_nRiskLevel = RISK_LEVEL_LOW;
            return sResult;
        }

        // Find the largest single position by market value.
        r_float64 fMaxMarketValue = 0.0;
        QString qsMaxSymbol;
        QString qsMaxName;
        for (const SRiskContext::SPosition& sPos : sContext.m_vPositions)
        {
            if (sPos.m_fMarketValue > fMaxMarketValue)
            {
                fMaxMarketValue = sPos.m_fMarketValue;
                qsMaxSymbol = sPos.m_qsSymbol;
                qsMaxName = sPos.m_qsName;
            }
        }

        if (fMaxMarketValue > 0.0)
        {
            r_float64 fRatio = fMaxMarketValue / sContext.m_fTotalAsset;
            if (fRatio > m_fMaxRatio)
            {
                sResult.m_bPassed = false;
                sResult.m_nAction = RISK_ACTION_WARN;
                sResult.m_nRiskLevel = RISK_LEVEL_MEDIUM;
                sResult.m_qsReason = QString("Largest position %1 (%2) concentration %3 exceeds max %4")
                    .arg(qsMaxSymbol)
                    .arg(qsMaxName)
                    .arg(fRatio, 0, 'f', 4)
                    .arg(m_fMaxRatio, 0, 'f', 4);
                spdlog::warn("[RiskRule:{}] WARN - largest position {} ratio {:.4f} > max {:.4f}",
                    name().toStdString(), qsMaxSymbol.toStdString(),
                    fRatio, m_fMaxRatio);
                return sResult;
            }
        }

        sResult.m_bPassed = true;
        sResult.m_nAction = RISK_ACTION_ALLOW;
        sResult.m_nRiskLevel = RISK_LEVEL_LOW;
        return sResult;
    }

    void CRiskRuleConcentration::setEnabled(bool bEnabled)
    {
        m_bEnabled = bEnabled;
    }

    bool CRiskRuleConcentration::isEnabled() const
    {
        return m_bEnabled;
    }

    void CRiskRuleConcentration::setMaxConcentration(r_float64 fRatio)
    {
        m_fMaxRatio = fRatio;
    }
}
