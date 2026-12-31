#include "CRiskEvaluator.h"

namespace tkc
{
    CRiskEvaluator::CRiskEvaluator()
    {
    }

    CRiskEvaluator::~CRiskEvaluator()
    {
    }

    void CRiskEvaluator::addRule(IRiskRule* pRule)
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        if (!pRule)
            return;
        m_vRules.push_back(pRule);
        // sort by priority descending
        std::sort(m_vRules.begin(), m_vRules.end(),
            [](IRiskRule* a, IRiskRule* b) { return a->priority() > b->priority(); });
    }

    void CRiskEvaluator::removeRule(const QString& qsRuleName)
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        m_vRules.erase(
            std::remove_if(m_vRules.begin(), m_vRules.end(),
                [&qsRuleName](IRiskRule* p) { return p && p->name() == qsRuleName; }),
            m_vRules.end());
    }

    std::vector<QString> CRiskEvaluator::getRuleNames() const
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        std::vector<QString> vNames;
        for (IRiskRule* pRule : m_vRules)
        {
            if (pRule)
                vNames.push_back(pRule->name());
        }
        return vNames;
    }

    SRiskCheckResult CRiskEvaluator::evaluateOrder(
        const SRiskOrderCheck& sOrder,
        const SRiskContext& sContext)
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        SRiskCheckResult sFinal;
        sFinal.m_bPassed = true;
        sFinal.m_nAction = RISK_ACTION_ALLOW;
        sFinal.m_nRiskLevel = RISK_LEVEL_LOW;

        for (IRiskRule* pRule : m_vRules)
        {
            if (!pRule || !pRule->isEnabled())
                continue;
            SRiskCheckResult sResult = pRule->checkOrder(sOrder, sContext);
            if (!sResult.m_bPassed)
                return sResult;
            if (sResult.m_nRiskLevel > sFinal.m_nRiskLevel)
                sFinal = sResult;
        }
        return sFinal;
    }

    std::vector<SRiskCheckResult> CRiskEvaluator::evaluatePositions(
        const SRiskContext& sContext)
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        std::vector<SRiskCheckResult> vResults;
        for (IRiskRule* pRule : m_vRules)
        {
            if (!pRule || !pRule->isEnabled())
                continue;
            SRiskCheckResult sResult = pRule->checkPosition(sContext);
            if (!sResult.m_bPassed)
                vResults.push_back(sResult);
        }
        return vResults;
    }
}
