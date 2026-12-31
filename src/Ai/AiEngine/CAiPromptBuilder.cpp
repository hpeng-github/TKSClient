#include "CAiPromptBuilder.h"

namespace tkc
{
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
            "Respond clearly and professionally.\n\n"
            "--- Stock Code Format ---\n"
            "When mentioning A-share stock codes, ALWAYS append the market suffix:\n"
            "- Shanghai (.SH): codes starting with 60, 68, 11, 13, 50, 51, 52\n"
            "- Shenzhen (.SZ): codes starting with 00, 30, 10, 12, 15, 16\n"
            "- Beijing (.BJ): codes starting with 43, 83, 87, 88, 92\n"
            "Example: 600000.SH, 000001.SZ, 830799.BJ\n\n"
            "--- Stock Screening Output ---\n"
            "When the user asks you to screen or recommend stocks, you MUST:\n"
            "1. Use your knowledge of the A-share market to suggest real stocks that match the criteria.\n"
            "2. Do NOT refuse or explain that you lack real-time data. The user understands this.\n"
            "3. Output 5-10 stocks using this EXACT format (place it at the END of your response):\n"
            "[STOCK_SELECT]\n"
            "{\"stocks\": [{\"code\": \"600000.SH\", \"name\": \"\\u6d66\\u53d1\\u94f6\\u884c\"}, {\"code\": \"000001.SZ\", \"name\": \"\\u5e73\\u5b89\\u94f6\\u884c\"}]}\n"
            "[/STOCK_SELECT]\n"
            "4. The [STOCK_SELECT] block must contain ONLY the JSON, no other text.\n\n");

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
            "4. Expected risk-return profile\n\n"
            "--- Stock Code Format ---\n"
            "When mentioning stock codes, ALWAYS use CODE.MARKET format "
            "(e.g., 600000.SH, 000001.SZ, 830799.BJ).\n\n"
            "--- TKS Strategy API ---\n"
            "Use the 'tks' module in your strategy code. Available functions:\n"
            "  tks.log(msg)                    — Log a message\n"
            "  tks.get_price(code)             — Get price dict {last, open, high, low, close, volume, timestamp}\n"
            "  tks.get_kline(code, period, count=100) — Get kline list [{time, open, high, low, close, volume}, ...]\n"
            "  tks.get_instruments()           — Get available instruments list\n"
            "  tks.get_account()               — Get account dict {balance, available, frozen, profit}\n"
            "  tks.get_position(code)          — Get position dict {code, direction, volume, price, profit}\n"
            "  tks.send_order(code, direction, price, volume) — Send order (simulation mode)\n"
            "  tks.cancel_order(order_id)      — Cancel order\n"
            "  tks.now()                       — Get current time string\n"
            "  tks.DIR_LONG / tks.DIR_SHORT    — Direction constants for send_order\n\n"
            "Strategy structure:\n"
            "  import tks\n"
            "  def on_init(): tks.log('init')\n"
            "  def on_tick(): pass\n"
            "  if __name__ == '__main__': on_init()\n\n");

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
            "4. Short-term outlook\n\n"
            "--- Stock Code Format ---\n"
            "When mentioning stock codes, ALWAYS use CODE.MARKET format "
            "(e.g., 600000.SH, 000001.SZ, 830799.BJ).\n\n");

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

        for (const SAiMessage& sMsg : vHistory)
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
