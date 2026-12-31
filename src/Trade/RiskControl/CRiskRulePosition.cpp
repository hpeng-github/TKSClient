#include "CRiskRulePosition.h"
#include <utils/Log/CLogCenter.h>

namespace tkc
{
    CRiskRulePosition::CRiskRulePosition()
        : m_bEnabled(true)
        , m_fMaxRatio(0.3)
    {
    }

    CRiskRulePosition::~CRiskRulePosition()
    {
    }

    SRiskCheckResult CRiskRulePosition::checkOrder(
        const SRiskOrderCheck& sOrder,
        const SRiskContext& sContext)
    {
        SRiskCheckResult sResult;
        sResult.m_qsRuleName = name();

        // Guard against invalid total asset
        if (sContext.m_fTotalAsset <= 0.0)
        {
            sResult.m_bPassed = true;
            sResult.m_nAction = RISK_ACTION_ALLOW;
            sResult.m_nRiskLevel = RISK_LEVEL_LOW;
            return sResult;
        }

        // direction: 0 = buy (adds to position value), 1 = sell (reduces)
        const r_int32 DIR_BUY = 0;
        r_float64 fOrderValue = static_cast<r_float64>(sOrder.m_nQuantity) * sOrder.m_fPrice;

        // --- Check total position value ratio ---
        // For buy orders, the resulting total position value increases.
        r_float64 fResultingPositionValue = sContext.m_fPositionValue;
        if (sOrder.m_nDirection == DIR_BUY)
            fResultingPositionValue += fOrderValue;

        r_float64 fMaxPositionValue = m_fMaxRatio * sContext.m_fTotalAsset;
        if (fResultingPositionValue > fMaxPositionValue)
        {
            sResult.m_bPassed = false;
            sResult.m_nAction = RISK_ACTION_REJECT;
            sResult.m_nRiskLevel = RISK_LEVEL_HIGH;
            sResult.m_qsReason = QString("Position value %1 exceeds max ratio %2 (limit: %3)")
                .arg(fResultingPositionValue, 0, 'f', 2)
                .arg(m_fMaxRatio, 0, 'f', 4)
                .arg(fMaxPositionValue, 0, 'f', 2);
            spdlog::warn("[RiskRule:{}] REJECT order {} qty={} price={} - total position value {:.2f} > limit {:.2f}",
                name().toStdString(), sOrder.m_qsSymbol.toStdString(),
                sOrder.m_nQuantity, sOrder.m_fPrice,
                fResultingPositionValue, fMaxPositionValue);
            return sResult;
        }

        // --- Check single-stock position ratio ---
        // Find existing position for this symbol and compute post-order market value.
        r_float64 fSymbolMarketValue = 0.0;
        for (const SRiskContext::SPosition& sPos : sContext.m_vPositions)
        {
            if (sPos.m_qsSymbol == sOrder.m_qsSymbol)
            {
                fSymbolMarketValue = sPos.m_fMarketValue;
                break;
            }
        }
        if (sOrder.m_nDirection == DIR_BUY)
            fSymbolMarketValue += fOrderValue;

        r_float64 fSymbolRatio = fSymbolMarketValue / sContext.m_fTotalAsset;
        if (fSymbolRatio > m_fMaxRatio)
        {
            sResult.m_bPassed = false;
            sResult.m_nAction = RISK_ACTION_REJECT;
            sResult.m_nRiskLevel = RISK_LEVEL_HIGH;
            sResult.m_qsReason = QString("Single stock %1 position ratio %2 exceeds max %3")
                .arg(sOrder.m_qsSymbol)
                .arg(fSymbolRatio, 0, 'f', 4)
                .arg(m_fMaxRatio, 0, 'f', 4);
            spdlog::warn("[RiskRule:{}] REJECT - symbol {} ratio {:.4f} > max {:.4f}",
                name().toStdString(), sOrder.m_qsSymbol.toStdString(),
                fSymbolRatio, m_fMaxRatio);
            return sResult;
        }

        sResult.m_bPassed = true;
        sResult.m_nAction = RISK_ACTION_ALLOW;
        sResult.m_nRiskLevel = RISK_LEVEL_LOW;
        return sResult;
    }

    SRiskCheckResult CRiskRulePosition::checkPosition(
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

        for (const SRiskContext::SPosition& sPos : sContext.m_vPositions)
        {
            r_float64 fRatio = sPos.m_fMarketValue / sContext.m_fTotalAsset;
            if (fRatio > m_fMaxRatio)
            {
                sResult.m_bPassed = false;
                sResult.m_nAction = RISK_ACTION_WARN;
                sResult.m_nRiskLevel = RISK_LEVEL_MEDIUM;
                sResult.m_qsReason = QString("Position %1 (%2) ratio %3 exceeds max %4")
                    .arg(sPos.m_qsSymbol)
                    .arg(sPos.m_qsName)
                    .arg(fRatio, 0, 'f', 4)
                    .arg(m_fMaxRatio, 0, 'f', 4);
                spdlog::warn("[RiskRule:{}] WARN - position {} ratio {:.4f} > max {:.4f}",
                    name().toStdString(), sPos.m_qsSymbol.toStdString(),
                    fRatio, m_fMaxRatio);
                return sResult;
            }
        }

        sResult.m_bPassed = true;
        sResult.m_nAction = RISK_ACTION_ALLOW;
        sResult.m_nRiskLevel = RISK_LEVEL_LOW;
        return sResult;
    }

    void CRiskRulePosition::setEnabled(bool bEnabled)
    {
        m_bEnabled = bEnabled;
    }

    bool CRiskRulePosition::isEnabled() const
    {
        return m_bEnabled;
    }

    void CRiskRulePosition::setMaxPositionRatio(r_float64 fRatio)
    {
        m_fMaxRatio = fRatio;
    }
}
