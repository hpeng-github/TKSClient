#ifndef __TKC_TRADE_RISKCONTROL_CRISKRULEVOLATILITY_H__
#define __TKC_TRADE_RISKCONTROL_CRISKRULEVOLATILITY_H__

#include "IRiskRule.h"

namespace tkc
{
    class DLL_TRANS_RISKCONTROL CRiskRuleVolatility : public IRiskRule
    {
    public:
        CRiskRuleVolatility();
        ~CRiskRuleVolatility();

        QString name() const override { return "VolatilityAlert"; }
        r_int32 priority() const override { return 5; }
        SRiskCheckResult checkOrder(
            const SRiskOrderCheck& sOrder,
            const SRiskContext& sContext) override;
        SRiskCheckResult checkPosition(
            const SRiskContext& sContext) override;
        void setEnabled(bool bEnabled) override;
        bool isEnabled() const override;

        void setMaxVolatility(r_float64 fMaxVol);

    private:
        bool            m_bEnabled;
        r_float64       m_fMaxVolatility;
    };
}

#endif // __TKC_TRADE_RISKCONTROL_CRISKRULEVOLATILITY_H__
