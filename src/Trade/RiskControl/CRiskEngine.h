#ifndef __TKC_TRADE_RISKCONTROL_CRISKENGINE_H__
#define __TKC_TRADE_RISKCONTROL_CRISKENGINE_H__

#include "IRiskEngine.h"

namespace tkc
{
    class CRiskEvaluator;

    class DLL_TRANS_RISKCONTROL CRiskEngine : public IRiskEngine
    {
    public:
        CRiskEngine();
        ~CRiskEngine();

        bool initialize() override;
        void shutdown() override;
        SRiskCheckResult checkBeforeOrder(const SRiskOrderCheck& sOrder) override;
        std::vector<SRiskCheckResult> checkPositions() override;
        void updateContext(const SRiskContext& sContext) override;
        void addRule(IRiskRule* pRule) override;
        void removeRule(const QString& qsRuleName) override;
        std::vector<QString> getRuleNames() const override;
        void setRiskCallback(
            boost::function<void(const SRiskCheckResult&)> fnCallback) override;

    private:
        CRiskEvaluator*             m_pEvaluator;
        SRiskContext                m_sContext;
        mutable std::mutex          m_mtx;
    };
}

#endif // __TKC_TRADE_RISKCONTROL_CRISKENGINE_H__
