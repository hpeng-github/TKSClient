#ifndef __TKC_TRADE_RISKCONTROL_CRISKEVALUATOR_H__
#define __TKC_TRADE_RISKCONTROL_CRISKEVALUATOR_H__

#include "IRiskRule.h"

namespace tkc
{
    class CRiskEvaluator
    {
    public:
        CRiskEvaluator();
        ~CRiskEvaluator();

        void addRule(IRiskRule* pRule);
        void removeRule(const QString& qsRuleName);
        std::vector<QString> getRuleNames() const;

        SRiskCheckResult evaluateOrder(
            const SRiskOrderCheck& sOrder,
            const SRiskContext& sContext);
        std::vector<SRiskCheckResult> evaluatePositions(
            const SRiskContext& sContext);

    private:
        std::vector<IRiskRule*>     m_vRules;
        mutable std::mutex          m_mtx;
    };
}

#endif // __TKC_TRADE_RISKCONTROL_CRISKEVALUATOR_H__
