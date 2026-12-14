#ifndef __TKC_TRADE_RISKCONTROL_IRISKRULE_H__
#define __TKC_TRADE_RISKCONTROL_IRISKRULE_H__

#include "RiskControlDef.h"

namespace tkc
{
    class DLL_TRANS_RISKCONTROL IRiskRule
    {
    public:
        virtual ~IRiskRule() {}
        virtual QString name() const = 0;
        virtual r_int32 priority() const = 0;
        virtual SRiskCheckResult checkOrder(
            const SRiskOrderCheck& sOrder,
            const SRiskContext& sContext) = 0;
        virtual SRiskCheckResult checkPosition(
            const SRiskContext& sContext) = 0;
        virtual void setEnabled(bool bEnabled) = 0;
        virtual bool isEnabled() const = 0;
    };
}

#endif // __TKC_TRADE_RISKCONTROL_IRISKRULE_H__
