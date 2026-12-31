#ifndef __TKB_UIBASE_AIWIDGET_AIWIDGETDEF_H__
#define __TKB_UIBASE_AIWIDGET_AIWIDGETDEF_H__

#include <QtCore/qlist.h>
#include <QtCore/qstring.h>

namespace tkb
{
    enum EAiMessageRole
    {
        AI_ROLE_USER = 0,
        AI_ROLE_ASSISTANT = 1,
        AI_ROLE_SYSTEM = 2
    };

    enum EAiCardAction
    {
        AI_CARD_ACTION_NONE = 0,
        AI_CARD_ACTION_BUY = 1,
        AI_CARD_ACTION_SELL = 2,
        AI_CARD_ACTION_VIEW_CHART = 3,
        AI_CARD_ACTION_VIEW_NEWS = 4,
        AI_CARD_ACTION_GENERATE_STRATEGY = 5,
        AI_CARD_ACTION_SET_ALERT = 6,
        AI_CARD_ACTION_BACKTEST = 7,
        AI_CARD_ACTION_VIEW_POSITION = 8,
        AI_CARD_ACTION_STOCK_SCREEN = 9,
        AI_CARD_ACTION_ADD_WATCHLIST = 10
    };

    enum EAiModel
    {
        AI_MODEL_AUTO = 0,
        AI_MODEL_GPT_4O = 1,
        AI_MODEL_GPT_4O_MINI = 2,
        AI_MODEL_CLAUDE_35_SONNET = 3,
        AI_MODEL_CLAUDE_3_HAIKU = 4,
        AI_MODEL_DEEPSEEK_CHAT = 5,
        AI_MODEL_DEEPSEEK_REASONER = 6,
        AI_MODEL_QWEN_MAX = 7,
        AI_MODEL_QWEN_PLUS = 8,
        AI_MODEL_SILICONFLOW_QWEN = 9,
        AI_MODEL_SILICONFLOW_GLM = 10,
        AI_MODEL_CUSTOM = 11
    };

    enum EAiQuickAction
    {
        AI_QUICK_ACTION_NONE = 0,
        AI_QUICK_ACTION_MARKET_ANALYSIS = 1,
        AI_QUICK_ACTION_POSITION_DIAGNOSIS = 2,
        AI_QUICK_ACTION_STRATEGY_GENERATE = 3,
        AI_QUICK_ACTION_RISK_ALERT = 4,
        AI_QUICK_ACTION_BACKTEST_SUMMARY = 5,
        AI_QUICK_ACTION_INDICATOR_EXPLAIN = 6,
        AI_QUICK_ACTION_STOCK_SCREEN = 7,
        AI_QUICK_ACTION_SECTOR_ROTATION = 8,
        AI_QUICK_ACTION_ORDER_FLOW = 9,
        AI_QUICK_ACTION_FUNDAMENTAL_ANALYSIS = 10,
        // 策略编辑器专用
        AI_QUICK_ACTION_EXPLAIN_CODE = 11,
        AI_QUICK_ACTION_OPTIMIZE_STRATEGY = 12,
        AI_QUICK_ACTION_DEBUG_ERROR = 13
    };

    struct SAiStockItem
    {
        QString                 m_qsCode;
        QString                 m_qsName;
        QString                 m_qsMarket;
        r_uint64                m_uKey;
    };

    inline QString aiModelDisplayName(r_int32 nModel)
    {
        switch (nModel)
        {
        case AI_MODEL_AUTO:               return QStringLiteral("自动选择");
        case AI_MODEL_GPT_4O:             return QStringLiteral("GPT-4o");
        case AI_MODEL_GPT_4O_MINI:        return QStringLiteral("GPT-4o mini");
        case AI_MODEL_CLAUDE_35_SONNET:   return QStringLiteral("Claude 3.5 Sonnet");
        case AI_MODEL_CLAUDE_3_HAIKU:     return QStringLiteral("Claude 3 Haiku");
        case AI_MODEL_DEEPSEEK_CHAT:      return QStringLiteral("DeepSeek Chat");
        case AI_MODEL_DEEPSEEK_REASONER:  return QStringLiteral("DeepSeek R1");
        case AI_MODEL_QWEN_MAX:           return QStringLiteral("Qwen Max");
        case AI_MODEL_QWEN_PLUS:          return QStringLiteral("Qwen Plus");
        case AI_MODEL_SILICONFLOW_QWEN:   return QStringLiteral("硅基流动 Qwen2.5-7B");
        case AI_MODEL_SILICONFLOW_GLM:    return QStringLiteral("硅基流动 GLM-4-9B");
        case AI_MODEL_CUSTOM:             return QStringLiteral("自定义模型");
        default:                          return QStringLiteral("自动选择");
        }
    }

    // ── 欢迎页可配置卡片 ──────────────────────────────────────
    struct SAiWelcomeCard
    {
        r_int32     nActionID;
        QString     qsBadge;
        QString     qsTitle;
        QString     qsDesc;
    };

    struct SAiWelcomeConfig
    {
        QString                 qsTitle;        // 欢迎页标题
        QString                 qsSubtitle;     // 欢迎页副标题
        QList<SAiWelcomeCard>   vCards;         // 功能卡片列表
    };
}

#endif // __TKB_UIBASE_AIWIDGET_AIWIDGETDEF_H__
