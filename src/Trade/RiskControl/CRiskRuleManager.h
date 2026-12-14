#ifndef __TKC_TRADE_RISKCONTROL_CRISKRULEMANAGER_H__
#define __TKC_TRADE_RISKCONTROL_CRISKRULEMANAGER_H__

#include "IRiskRule.h"

namespace tkc
{
    class CRiskRuleManager
    {
    public:
        CRiskRuleManager();
        ~CRiskRuleManager();

        void registerBuiltinRules();
        IRiskRule* createRule(const QString& qsType);
        void destroyRule(IRiskRule* pRule);

    private:
        std::vector<IRiskRule*>     m_vOwnedRules;
    };
}

#endif // __TKC_TRADE_RISKCONTROL_CRISKRULEMANAGER_H__
