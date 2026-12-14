#include "CAiPanelManager.h"

#include <QWidget/AiWidget/CAiChatWidget.h>
#include <QWidget/AiWidget/CAiInsightPanel.h>
#include <QWidget/AiWidget/AiWidgetDef.h>

#include <Ai/AiEngine/IAiEngine.h>
#include <Ai/AiEngine/CAiEngine.h>
#include <Ai/AiEngine/AiEngineDef.h>

#include <QWidget/BaseWidget/CWidgetList.h>
#include <UiResource/CThemeManager.h>
#include <UiEvent/eventDef.h>

#include "declspec_3rd.hpp"
#include <utils/Log/CLogCenter.h>

namespace tkc
{
    class CAiPanelManagerPrivate
    {
    public:
        CAiPanelManagerPrivate(CAiPanelManager* _this)
            : impl(_this)
            , m_pChatWidget(nullptr)
            , m_pInsightPanel(nullptr)
            , m_pAiEngine(nullptr)
        {
        }

        ~CAiPanelManagerPrivate()
        {
            if (m_pAiEngine)
            {
                m_pAiEngine->shutdown();
                delete m_pAiEngine;
                m_pAiEngine = nullptr;
            }
        }

        CAiPanelManager*        impl;
        tkb::CAiChatWidget*     m_pChatWidget;
        tkb::CAiInsightPanel*   m_pInsightPanel;
        IAiEngine*              m_pAiEngine;
    };

    /************************************************************************/
    /* class CAiPanelManager                                                */
    /************************************************************************/
    CAiPanelManager::CAiPanelManager(QWidget* parent /*= nullptr*/)
        : tkc::IBasePanelManager(parent)
    {
        impl = boost::make_shared<CAiPanelManagerPrivate>(this);
        createUi();
    }

    CAiPanelManager::~CAiPanelManager()
    {
    }

    void CAiPanelManager::onAiUserMessage(const QString& qsMessage)
    {
        if (!impl->m_pAiEngine)
        {
            LOGW("[AI] user message received but engine not initialized");
            return;
        }

        SAiRequest sReq;
        sReq.m_nType = AI_REQ_CHAT;
        sReq.m_qsUserInput = qsMessage;

        impl->m_pAiEngine->requestStream(sReq,
            [this](const QString& qsChunk) {
                if (impl->m_pChatWidget)
                    impl->m_pChatWidget->appendAiStreamChunk(qsChunk);
            },
            [this]() {
                if (impl->m_pChatWidget)
                    impl->m_pChatWidget->finishAiStream();
            });
    }

    void CAiPanelManager::onAiCardAction(r_int32 nActionID, const QString& qsParam)
    {
        LOGI("[AI] card action: actionID={}, param={}",
            nActionID, qsParam.toStdString());

        switch (nActionID)
        {
        case tkb::AI_CARD_ACTION_BUY:
        case tkb::AI_CARD_ACTION_SELL:
            // TODO: 切换到交易面板并预填订单
            break;
        case tkb::AI_CARD_ACTION_VIEW_CHART:
            // TODO: 切换到行情面板并显示标的
            break;
        case tkb::AI_CARD_ACTION_VIEW_NEWS:
            // TODO: 切换到首页新闻页
            break;
        case tkb::AI_CARD_ACTION_GENERATE_STRATEGY:
            // TODO: 切换到策略面板
            break;
        case tkb::AI_CARD_ACTION_SET_ALERT:
            // TODO: 在预警面板中添加价格/指标预警
            break;
        case tkb::AI_CARD_ACTION_BACKTEST:
            // TODO: 切换到策略回测面板
            break;
        case tkb::AI_CARD_ACTION_VIEW_POSITION:
            // TODO: 切换到持仓面板
            break;
        case tkb::AI_CARD_ACTION_STOCK_SCREEN:
            // TODO: 切换到选股面板并应用筛选条件
            break;
        default:
            break;
        }
    }

    void CAiPanelManager::onAiAbortRequest()
    {
        if (impl->m_pAiEngine)
            impl->m_pAiEngine->abort();
    }

    void CAiPanelManager::onAiModelChanged(r_int32 nModel)
    {
        LOGI("[AI] model changed to: {}", nModel);
        if (impl->m_pAiEngine)
            impl->m_pAiEngine->setModel(nModel);
        if (impl->m_pInsightPanel)
        {
            impl->m_pInsightPanel->setTitle(QStringLiteral("模型状态"));
            impl->m_pInsightPanel->setContent(QStringLiteral(
                "<p style='color:%1;'><b>当前模型:</b> %2</p>"
                "<p style='color:%3; font-size:11px;'>连接正常 · 支持流式输出</p>")
                .arg(TK_CLR(tkb::CLR_TXT_Normal).name(),
                     tkb::aiModelDisplayName(nModel),
                     TK_CLR(tkb::CLR_TXT_DetailsNormal).name()));
        }
    }

    void CAiPanelManager::onAiQuickAction(r_int32 nActionID, const QString& qsParam)
    {
        LOGI("[AI] quick action: actionID={}, param={}",
            nActionID, qsParam.toStdString());

        QString qsPrompt;
        r_int32 nReqType = AI_REQ_CHAT;

        switch (nActionID)
        {
        case tkb::AI_QUICK_ACTION_MARKET_ANALYSIS:
            qsPrompt = QStringLiteral("请分析当前市场行情概况，包括主要指数涨跌、板块轮动和资金流向。");
            nReqType = AI_REQ_MARKET_ANALYSIS;
            break;
        case tkb::AI_QUICK_ACTION_POSITION_DIAGNOSIS:
            qsPrompt = QStringLiteral("请诊断我的当前持仓，分析风险敞口、盈亏比和仓位合理性。");
            nReqType = AI_REQ_RISK_ASSESS;
            break;
        case tkb::AI_QUICK_ACTION_STRATEGY_GENERATE:
            qsPrompt = QStringLiteral("请根据当前市场环境，生成一套适合短线交易的策略方案。");
            nReqType = AI_REQ_STRATEGY_GEN;
            break;
        case tkb::AI_QUICK_ACTION_RISK_ALERT:
            qsPrompt = QStringLiteral("请检查当前持仓和市场的风险因素，给出风险预警提示。");
            nReqType = AI_REQ_RISK_ASSESS;
            break;
        case tkb::AI_QUICK_ACTION_BACKTEST_SUMMARY:
            qsPrompt = QStringLiteral("请总结最近的策略回测结果，分析胜率、最大回撤和夏普比率。");
            nReqType = AI_REQ_CHAT;
            break;
        case tkb::AI_QUICK_ACTION_INDICATOR_EXPLAIN:
            qsPrompt = QStringLiteral("请解读当前常用技术指标（MACD、KDJ、RSI）的状态含义。");
            nReqType = AI_REQ_CHAT;
            break;
        case tkb::AI_QUICK_ACTION_STOCK_SCREEN:
            qsPrompt = QStringLiteral("请根据当前市场条件筛选股票，关注放量突破、均线多头排列和资金净流入的标的。");
            nReqType = AI_REQ_STOCK_SCREEN;
            break;
        case tkb::AI_QUICK_ACTION_SECTOR_ROTATION:
            qsPrompt = QStringLiteral("请分析当前板块轮动情况，指出资金正在流入和流出的板块，以及轮动方向。");
            nReqType = AI_REQ_MARKET_ANALYSIS;
            break;
        case tkb::AI_QUICK_ACTION_ORDER_FLOW:
            qsPrompt = QStringLiteral("请分析当前大盘和个股的资金流向、主力动向和委托单不平衡情况。");
            nReqType = AI_REQ_CHAT;
            break;
        case tkb::AI_QUICK_ACTION_FUNDAMENTAL_ANALYSIS:
            qsPrompt = QStringLiteral("请对当前关注标的进行基本面分析，包括财务指标、行业地位和估值水平。");
            nReqType = AI_REQ_CHAT;
            break;
        default:
            return;
        }

        if (impl->m_pChatWidget)
            impl->m_pChatWidget->appendUserMessage(qsPrompt);

        if (impl->m_pAiEngine)
        {
            SAiRequest sReq;
            sReq.m_nType = nReqType;
            sReq.m_qsUserInput = qsPrompt;
            impl->m_pAiEngine->requestStream(sReq,
                [this](const QString& qsChunk) {
                    if (impl->m_pChatWidget)
                        impl->m_pChatWidget->appendAiStreamChunk(qsChunk);
                },
                [this]() {
                    if (impl->m_pChatWidget)
                        impl->m_pChatWidget->finishAiStream();
                });
        }
    }

    void CAiPanelManager::onAiSettingsRequested()
    {
        LOGI("[AI] settings requested");
        // TODO: 弹出 AI 设置对话框（API Key、温度、System Prompt 等）
    }

    void CAiPanelManager::onAiClearChatRequested()
    {
        LOGI("[AI] clear chat requested");
        if (impl->m_pChatWidget)
            impl->m_pChatWidget->clearMessages();
    }

    bool CAiPanelManager::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        return tkc::IBasePanelManager::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CAiPanelManager::createUi()
    {
        tkb::CWidgetList* pMainLayout = new tkb::CWidgetList(Qt::Horizontal, this);
        pMainLayout->setSpacing(0);
        pMainLayout->setMargin(0, 0, 0, 0);

        // 左侧 AI 对话窗口
        impl->m_pChatWidget = new tkb::CAiChatWidget(pMainLayout);
        impl->m_pChatWidget->setObserver(this);
        pMainLayout->addStretchWidget(impl->m_pChatWidget, 1, tkb::WAC_FILL);

        // 右侧 AI 洞察面板（固定宽度）
        impl->m_pInsightPanel = new tkb::CAiInsightPanel(pMainLayout);
        impl->m_pInsightPanel->setTitle(QStringLiteral("AI 交易洞察"));
        impl->m_pInsightPanel->setContent(QStringLiteral(
            "<p style='color:%1; font-size:13px;'><b>AI 引擎初始化中...</b></p>"
            "<hr style='border:none; border-top:1px solid %2;'/>"
            "<p style='color:%1; font-size:12px;'><b>可用功能</b></p>"
            "<ul style='color:%3; font-size:11px; line-height:22px;'>"
            "<li>📊 行情分析 — 市场概况与板块轮动</li>"
            "<li>💼 持仓诊断 — 风险敞口与仓位评估</li>"
            "<li>⚡ 策略生成 — 智能交易策略方案</li>"
            "<li>⚠ 风险预警 — 持仓风险实时监控</li>"
            "<li>🎯 智能选股 — 多维度条件筛选</li>"
            "<li>💰 资金流向 — 主力资金动向分析</li>"
            "<li>🔄 板块轮动 — 资金流入流出</li>"
            "<li>📋 基本面 — 财务指标与估值</li>"
            "</ul>"
            "<hr style='border:none; border-top:1px solid %2;'/>"
            "<p style='color:%3; font-size:11px;'>点击下方快捷按钮开始对话</p>")
            .arg(TK_CLR(tkb::CLR_TXT_Normal).name(),
                 TK_CLR(tkb::CLR_BasicBorder).name(),
                 TK_CLR(tkb::CLR_TXT_DetailsNormal).name()));
        impl->m_pInsightPanel->setFixedWidth(300);
        pMainLayout->addFixedWidget(impl->m_pInsightPanel, tkb::WAC_FILL);

        setInnerStretchWidget(pMainLayout);

        // 初始化 AiEngine
        impl->m_pAiEngine = new CAiEngine();
        if (impl->m_pAiEngine->initialize())
        {
            LOGI("[AI] === AiEngine Init Complete ===");
            impl->m_pInsightPanel->setContent(QStringLiteral(
                "<p style='color:%1; font-size:13px;'><b>✅ AI 引擎已就绪</b></p>"
                "<hr style='border:none; border-top:1px solid %2;'/>"
                "<p style='color:%1; font-size:12px;'><b>快捷功能</b></p>"
                "<ul style='color:%3; font-size:11px; line-height:22px;'>"
                "<li>📊 行情分析 — 市场概况与板块轮动</li>"
                "<li>💼 持仓诊断 — 风险敞口与仓位评估</li>"
                "<li>⚡ 策略生成 — 智能交易策略方案</li>"
                "<li>⚠ 风险预警 — 持仓风险实时监控</li>"
                "<li>🎯 智能选股 — 多维度条件筛选</li>"
                "<li>💰 资金流向 — 主力资金动向分析</li>"
                "<li>🔄 板块轮动 — 资金流入流出</li>"
                "<li>📋 基本面 — 财务指标与估值</li>"
                "</ul>"
                "<hr style='border:none; border-top:1px solid %2;'/>"
                "<p style='color:%3; font-size:11px;'>点击下方快捷按钮开始对话</p>")
                .arg(TK_CLR(tkb::CLR_TXT_Normal).name(),
                     TK_CLR(tkb::CLR_BasicBorder).name(),
                     TK_CLR(tkb::CLR_TXT_DetailsNormal).name()));
            impl->m_pInsightPanel->setTitle(QStringLiteral("AI 交易洞察"));
        }
        else
        {
            LOGE("[AI] === AiEngine Init Failed ===");
            impl->m_pInsightPanel->setContent(QStringLiteral(
                "<p style='color:%1; font-size:13px;'><b>❌ AI 引擎初始化失败</b></p>"
                "<p style='color:%2; font-size:11px;'>请检查 AI 引擎配置和网络连接</p>")
                .arg(TK_CLR(tkb::CLR_Price_Down).name(),
                     TK_CLR(tkb::CLR_TXT_DetailsNormal).name()));
        }
    }
}
