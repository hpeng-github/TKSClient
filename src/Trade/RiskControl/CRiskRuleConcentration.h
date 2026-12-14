#ifndef __TKC_TRADE_RISKCONTROL_CRISKRULECONCENTRATION_H__
#define __TKC_TRADE_RISKCONTROL_CRISKRULECONCENTRATION_H__

#include "IRiskRule.h"

namespace tkc
{
    class DLL_TRANS_RISKCONTROL CRiskRuleConcentration : public IRiskRule
    {
    public:
        CRiskRuleConcentration();
        ~CRiskRuleConcentration();

        QString name() const override { return "ConcentrationLimit"; }
        r_int32 priority() const override { return 15; }
        SRiskCheckResult checkOrder(
            const SRiskOrderCheck& sOrder,
            const SRiskContext& sContext) override;
        SRiskCheckResult checkPosition(
            const SRiskContext& sContext) override;
        void setEnabled(bool bEnabled) override;
        bool isEnabled() const override;

        void setMaxConcentration(r_float64 fRatio);

    private:
        bool            m_bEnabled;
        r_float64       m_fMaxRatio;
    };
}

#endif // __TKC_TRADE_RISKCONTROL_CRISKRULECONCENTRATION_H__
