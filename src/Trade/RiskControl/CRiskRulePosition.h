#ifndef __TKC_TRADE_RISKCONTROL_CRISKRULEPOSITION_H__
#define __TKC_TRADE_RISKCONTROL_CRISKRULEPOSITION_H__

#include "IRiskRule.h"

namespace tkc
{
    class DLL_TRANS_RISKCONTROL CRiskRulePosition : public IRiskRule
    {
    public:
        CRiskRulePosition();
        ~CRiskRulePosition();

        QString name() const override { return "PositionLimit"; }
        r_int32 priority() const override { return 10; }
        SRiskCheckResult checkOrder(
            const SRiskOrderCheck& sOrder,
            const SRiskContext& sContext) override;
        SRiskCheckResult checkPosition(
            const SRiskContext& sContext) override;
        void setEnabled(bool bEnabled) override;
        bool isEnabled() const override;

        void setMaxPositionRatio(r_float64 fRatio);

    private:
        bool            m_bEnabled;
        r_float64       m_fMaxRatio;
    };
}

#endif // __TKC_TRADE_RISKCONTROL_CRISKRULEPOSITION_H__
