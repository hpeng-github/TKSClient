#include "CRiskRuleManager.h"
#include "CRiskRulePosition.h"
#include "CRiskRuleOrderSize.h"
#include "CRiskRuleLossStop.h"
#include "CRiskRuleConcentration.h"
#include <utils/Log/CLogCenter.h>
#include "CRiskRuleVolatility.h"

namespace tkc
{
    CRiskRuleManager::CRiskRuleManager()
    {
    }

    CRiskRuleManager::~CRiskRuleManager()
    {
        for (IRiskRule* pRule : m_vOwnedRules)
            delete pRule;
    }

    void CRiskRuleManager::registerBuiltinRules()
    {
        m_vOwnedRules.push_back(new CRiskRulePosition());
        m_vOwnedRules.push_back(new CRiskRuleOrderSize());
        m_vOwnedRules.push_back(new CRiskRuleLossStop());
        m_vOwnedRules.push_back(new CRiskRuleConcentration());
        m_vOwnedRules.push_back(new CRiskRuleVolatility());
    }

    IRiskRule* CRiskRuleManager::createRule(const QString& qsType)
    {
        if (qsType == "PositionLimit")
            return new CRiskRulePosition();
        if (qsType == "OrderSizeLimit")
            return new CRiskRuleOrderSize();
        if (qsType == "LossStop")
            return new CRiskRuleLossStop();
        if (qsType == "ConcentrationLimit")
            return new CRiskRuleConcentration();
        if (qsType == "VolatilityAlert")
            return new CRiskRuleVolatility();

        spdlog::warn("[RiskRuleManager] Unknown rule type: {}", qsType.toStdString());
        return nullptr;
    }

    void CRiskRuleManager::destroyRule(IRiskRule* pRule)
    {
        if (!pRule)
            return;

        std::vector<IRiskRule*>::iterator it = std::find(m_vOwnedRules.begin(), m_vOwnedRules.end(), pRule);
        if (it != m_vOwnedRules.end())
            m_vOwnedRules.erase(it);

        delete pRule;
    }
}
