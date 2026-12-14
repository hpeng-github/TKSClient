#ifndef __TKC_TRADE_RISKCONTROL_CRISKRULELOSSSTOP_H__
#define __TKC_TRADE_RISKCONTROL_CRISKRULELOSSSTOP_H__

#include "IRiskRule.h"

namespace tkc
{
    class DLL_TRANS_RISKCONTROL CRiskRuleLossStop : public IRiskRule
    {
    public:
        CRiskRuleLossStop();
        ~CRiskRuleLossStop();

        QString name() const override { return "LossStop"; }
        r_int32 priority() const override { return 30; }
        SRiskCheckResult checkOrder(
            const SRiskOrderCheck& sOrder,
            const SRiskContext& sContext) override;
        SRiskCheckResult checkPosition(
            const SRiskContext& sContext) override;
        void setEnabled(bool bEnabled) override;
        bool isEnabled() const override;

        void setMaxLossRatio(r_float64 fRatio);

    private:
        bool            m_bEnabled;
        r_float64       m_fMaxLossRatio;
    };
}

#endif // __TKC_TRADE_RISKCONTROL_CRISKRULELOSSSTOP_H__
