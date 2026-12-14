#include "CAiPromptBuilder.h"

namespace tkc
{
    // Message role constants (matching SAiMessage.m_nRole)
    namespace
    {
        const r_int32 AI_ROLE_SYSTEM    = 0;
        const r_int32 AI_ROLE_USER      = 1;
        const r_int32 AI_ROLE_ASSISTANT = 2;
    }

    CAiPromptBuilder::CAiPromptBuilder()
    {
    }

    CAiPromptBuilder::~CAiPromptBuilder()
    {
    }

    QString CAiPromptBuilder::buildChatPrompt(const QString& qsUserInput,
                                              const std::vector<SAiMessage>& vHistory,
                                              const QString& qsMarketContext) const
    {
        // System prompt describing the AI trading assistant role
        QString qsPrompt = QStringLiteral(
            "You are a professional AI trading assistant for the A-share market. "
            "You provide analysis on stocks, market trends, and trading strategies. "
            "Always consider risk management and remind users of market risks. "
            "Respond clearly and professionally.\n\n");

        // Append formatted conversation history
        QString qsHistory = formatHistory(vHistory);
        if (!qsHistory.isEmpty())
        {
            qsPrompt += QStringLiteral("--- Conversation History ---\n");
            qsPrompt += qsHistory;
            qsPrompt += QStringLiteral("\n");
        }

        // Append market context if available
        if (!qsMarketContext.isEmpty())
        {
            qsPrompt += QStringLiteral("--- Current Market Context ---\n");
            qsPrompt += qsMarketContext;
            qsPrompt += QStringLiteral("\n\n");
        }

        // Append user input
        qsPrompt += QStringLiteral("--- User Request ---\n");
        qsPrompt += qsUserInput;

        return qsPrompt;
    }

    QString CAiPromptBuilder::buildStrategyPrompt(const QString& qsUserInput,
                                                  const QString& qsMarketContext) const
    {
        QString qsPrompt = QStringLiteral(
            "You are an expert quantitative strategy designer for the A-share market. "
            "Based on the user's requirements and current market conditions, "
            "generate a complete trading strategy including:\n"
            "1. Strategy logic and entry/exit rules\n"
            "2. Position sizing and risk controls\n"
            "3. Applicable market conditions\n"
            "4. Expected risk-return profile\n\n");

        // Append market context if available
        if (!qsMarketContext.isEmpty())
        {
            qsPrompt += QStringLiteral("--- Current Market Context ---\n");
            qsPrompt += qsMarketContext;
            qsPrompt += QStringLiteral("\n\n");
        }

        // Append user requirements
        qsPrompt += QStringLiteral("--- Strategy Requirements ---\n");
        qsPrompt += qsUserInput;

        return qsPrompt;
    }

    QString CAiPromptBuilder::buildAnalysisPrompt(const QString& qsSymbol,
                                                  const QString& qsMarketContext) const
    {
        QString qsPrompt = QStringLiteral(
            "You are a professional stock analyst for the A-share market. "
            "Provide a comprehensive analysis of the given stock including:\n"
            "1. Technical analysis (trend, support/resistance, indicators)\n"
            "2. Fundamental overview\n"
            "3. Risk assessment\n"
            "4. Short-term outlook\n\n");

        // Append market context if available
        if (!qsMarketContext.isEmpty())
        {
            qsPrompt += QStringLiteral("--- Market Context ---\n");
            qsPrompt += qsMarketContext;
            qsPrompt += QStringLiteral("\n\n");
        }

        // Append the target symbol
        qsPrompt += QStringLiteral("--- Target Symbol ---\n");
        qsPrompt += qsSymbol;
        qsPrompt += QStringLiteral("\n");

        return qsPrompt;
    }

    QString CAiPromptBuilder::formatHistory(const std::vector<SAiMessage>& vHistory) const
    {
        QString qsHistory;

        for (const auto& sMsg : vHistory)
        {
            QString qsRole;
            switch (sMsg.m_nRole)
            {
            case AI_ROLE_SYSTEM:
                qsRole = QStringLiteral("System");
                break;
            case AI_ROLE_ASSISTANT:
                qsRole = QStringLiteral("Assistant");
                break;
            case AI_ROLE_USER:
            default:
                qsRole = QStringLiteral("User");
                break;
            }

            qsHistory += QStringLiteral("[%1]: %2\n").arg(qsRole, sMsg.m_qsContent);
        }

        return qsHistory;
    }
}
