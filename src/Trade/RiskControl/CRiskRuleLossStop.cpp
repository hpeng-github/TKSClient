#include "CRiskRuleLossStop.h"
#include <utils/Log/CLogCenter.h>

namespace tkc
{
    CRiskRuleLossStop::CRiskRuleLossStop()
        : m_bEnabled(true)
        , m_fMaxLossRatio(0.1)
    {
    }

    CRiskRuleLossStop::~CRiskRuleLossStop()
    {
    }

    SRiskCheckResult CRiskRuleLossStop::checkOrder(
        const SRiskOrderCheck& sOrder,
        const SRiskContext& sContext)
    {
        SRiskCheckResult sResult;
        sResult.m_qsRuleName = name();
        sResult.m_bPassed = true;
        sResult.m_nAction = RISK_ACTION_ALLOW;
        sResult.m_nRiskLevel = RISK_LEVEL_LOW;

        // direction: 0 = buy, 1 = sell
        const r_int32 DIR_BUY = 0;

        // Only check buy orders that would add to an existing losing position.
        // Selling (reducing/closing) a losing position is not restricted.
        if (sOrder.m_nDirection != DIR_BUY)
            return sResult;

        // Find the existing position for this symbol.
        for (const SRiskContext::SPosition& sPos : sContext.m_vPositions)
        {
            if (sPos.m_qsSymbol != sOrder.m_qsSymbol)
                continue;

            // Skip positions with no cost basis (avoid division by zero).
            if (sPos.m_fCostPrice <= 0.0)
                break;

            // For a long position: loss when current price < cost price.
            r_float64 fLossRatio = (sPos.m_fCostPrice - sPos.m_fCurrentPrice) / sPos.m_fCostPrice;
            if (fLossRatio > m_fMaxLossRatio)
            {
                sResult.m_bPassed = false;
                sResult.m_nAction = RISK_ACTION_REJECT;
                sResult.m_nRiskLevel = RISK_LEVEL_HIGH;
                sResult.m_qsReason = QString("Adding to losing position %1 (loss ratio: %2%, max: %3%)")
                    .arg(sOrder.m_qsSymbol)
                    .arg(fLossRatio * 100.0, 0, 'f', 2)
                    .arg(m_fMaxLossRatio * 100.0, 0, 'f', 2);
                spdlog::warn("[RiskRule:{}] REJECT buy {} - position in loss ratio {:.2f}% > max {:.2f}%",
                    name().toStdString(), sOrder.m_qsSymbol.toStdString(),
                    fLossRatio * 100.0, m_fMaxLossRatio * 100.0);
            }
            break;
        }

        return sResult;
    }

    SRiskCheckResult CRiskRuleLossStop::checkPosition(
        const SRiskContext& sContext)
    {
        SRiskCheckResult sResult;
        sResult.m_qsRuleName = name();
        sResult.m_bPassed = true;
        sResult.m_nAction = RISK_ACTION_ALLOW;
        sResult.m_nRiskLevel = RISK_LEVEL_LOW;

        for (const SRiskContext::SPosition& sPos : sContext.m_vPositions)
        {
            if (sPos.m_fCostPrice <= 0.0 || sPos.m_nQuantity <= 0)
                continue;

            // Unrealized P&L for long positions: (current - cost) * quantity
            r_float64 fCostValue = sPos.m_fCostPrice * static_cast<r_float64>(sPos.m_nQuantity);
            r_float64 fUnrealizedPnL = (sPos.m_fCurrentPrice - sPos.m_fCostPrice)
                                     * static_cast<r_float64>(sPos.m_nQuantity);

            if (fUnrealizedPnL < 0.0)
            {
                r_float64 fLossRatio = (-fUnrealizedPnL) / fCostValue;
                if (fLossRatio > m_fMaxLossRatio)
                {
                    sResult.m_bPassed = false;
                    sResult.m_nAction = RISK_ACTION_LIQUIDATE;
                    sResult.m_nRiskLevel = RISK_LEVEL_EXTREME;
                    sResult.m_qsReason = QString("Position %1 (%2) loss ratio %3% exceeds stop-loss %4%, loss: %5")
                        .arg(sPos.m_qsSymbol)
                        .arg(sPos.m_qsName)
                        .arg(fLossRatio * 100.0, 0, 'f', 2)
                        .arg(m_fMaxLossRatio * 100.0, 0, 'f', 2)
                        .arg(-fUnrealizedPnL, 0, 'f', 2);
                    spdlog::error("[RiskRule:{}] LIQUIDATE {} - loss ratio {:.2f}% > max {:.2f}%, unrealized loss {:.2f}",
                        name().toStdString(), sPos.m_qsSymbol.toStdString(),
                        fLossRatio * 100.0, m_fMaxLossRatio * 100.0,
                        -fUnrealizedPnL);
                    return sResult;
                }
            }
        }

        return sResult;
    }

    void CRiskRuleLossStop::setEnabled(bool bEnabled)
    {
        m_bEnabled = bEnabled;
    }

    bool CRiskRuleLossStop::isEnabled() const
    {
        return m_bEnabled;
    }

    void CRiskRuleLossStop::setMaxLossRatio(r_float64 fRatio)
    {
        m_fMaxLossRatio = fRatio;
    }
}
