#ifndef __TKC_AI_AIENGINE_CAIPROMPTBUILDER_H__
#define __TKC_AI_AIENGINE_CAIPROMPTBUILDER_H__

#include "AiEngineDef.h"

namespace tkc
{
    class CAiPromptBuilder
    {
    public:
        CAiPromptBuilder();
        ~CAiPromptBuilder();

        QString buildChatPrompt(const QString& qsUserInput,
                                const std::vector<SAiMessage>& vHistory,
                                const QString& qsMarketContext) const;
        QString buildStrategyPrompt(const QString& qsUserInput,
                                    const QString& qsMarketContext) const;
        QString buildAnalysisPrompt(const QString& qsSymbol,
                                    const QString& qsMarketContext) const;

    private:
        QString formatHistory(const std::vector<SAiMessage>& vHistory) const;
    };
}

#endif // __TKC_AI_AIENGINE_CAIPROMPTBUILDER_H__
