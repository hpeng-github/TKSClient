#ifndef __TKC_TRADE_RISKCONTROL_IRISKENGINE_H__
#define __TKC_TRADE_RISKCONTROL_IRISKENGINE_H__

#include "RiskControlDef.h"
#include "IRiskRule.h"

namespace tkc
{
    class DLL_TRANS_RISKCONTROL IRiskEngine
    {
    public:
        virtual ~IRiskEngine() {}
        virtual bool initialize() = 0;
        virtual void shutdown() = 0;
        virtual SRiskCheckResult checkBeforeOrder(
            const SRiskOrderCheck& sOrder) = 0;
        virtual std::vector<SRiskCheckResult> checkPositions() = 0;
        virtual void updateContext(const SRiskContext& sContext) = 0;
        virtual void addRule(IRiskRule* pRule) = 0;
        virtual void removeRule(const QString& qsRuleName) = 0;
        virtual std::vector<QString> getRuleNames() const = 0;
        virtual void setRiskCallback(
            boost::function<void(const SRiskCheckResult&)> fnCallback) = 0;
    };
}

#endif // __TKC_TRADE_RISKCONTROL_IRISKENGINE_H__
