#ifndef __TKC_TRADE_RISKCONTROL_CRISKRULEORDERSIZE_H__
#define __TKC_TRADE_RISKCONTROL_CRISKRULEORDERSIZE_H__

#include "IRiskRule.h"

namespace tkc
{
    class DLL_TRANS_RISKCONTROL CRiskRuleOrderSize : public IRiskRule
    {
    public:
        CRiskRuleOrderSize();
        ~CRiskRuleOrderSize();

        QString name() const override { return "OrderSizeLimit"; }
        r_int32 priority() const override { return 20; }
        SRiskCheckResult checkOrder(
            const SRiskOrderCheck& sOrder,
            const SRiskContext& sContext) override;
        SRiskCheckResult checkPosition(
            const SRiskContext& sContext) override;
        void setEnabled(bool bEnabled) override;
        bool isEnabled() const override;

        void setMaxOrderValue(r_float64 fMaxValue);

    private:
        bool            m_bEnabled;
        r_float64       m_fMaxValue;
    };
}

#endif // __TKC_TRADE_RISKCONTROL_CRISKRULEORDERSIZE_H__
