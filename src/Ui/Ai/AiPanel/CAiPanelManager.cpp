#include "CAiPanelManager.h"

#include <QWidget/AiWidget/CAiChatView.h>
#include <QWidget/AiWidget/CAiInsightView.h>
#include <QWidget/AiWidget/CAiAddModelDialog.h>
#include <QWidget/AiWidget/AiWidgetDef.h>

#include <Ai/AiEngine/IAiEngine.h>
#include <Ai/AiEngine/CAiEngine.h>
#include <Ai/AiEngine/CAiContextManager.h>

#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <UiResource/CThemeManager.h>
#include <UiEvent/eventDef.h>

#include "declspec_3rd.hpp"
#include <utils/Log/CLogCenter.h>
#include <Env/CUserSettings.h>
#include <DataCenter/CInstrumentCenter.h>
#include <quoter/QuoteFunc.h>
#include <DataCenter/CWatchlistManager.h>
#include <Quote/tks_QuoteStructs.h>
#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/BaseWidget/CListWidget.h>
#include <QWidget/BaseWidget/CListWidgetItem.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <QWidget/BaseWidget/CFrame.h>
#include <QtCore/QRegularExpression>

using tku::safeDeletePtr;

namespace tkc
{
    // 引擎层角色常量（与 CLlmService/CAiPromptBuilder 一致）
    static constexpr r_int32 ENG_ROLE_USER      = 1;
    static constexpr r_int32 ENG_ROLE_ASSISTANT = 2;

    // ── 股票代码 → 市场推断 ────────────────────────────────────────
    static QString inferMarketFromCode(const QString& qsCode)
    {
        QString qsRaw = qsCode.trimmed();
        r_int32 nDot = qsRaw.indexOf('.');
        if (nDot > 0)
        {
            QString qsSuffix = qsRaw.mid(nDot + 1).trimmed().toUpper();
            if (qsSuffix == "SH" || qsSuffix == "SZ" || qsSuffix == "BJ")
                return qsSuffix;
            qsRaw = qsRaw.left(nDot);
        }
        if (qsRaw.startsWith("60") || qsRaw.startsWith("68") ||
            qsRaw.startsWith("51") || qsRaw.startsWith("52") ||
            qsRaw.startsWith("11") || qsRaw.startsWith("13") ||
            qsRaw.startsWith("50"))
            return QStringLiteral("SH");
        if (qsRaw.startsWith("00") || qsRaw.startsWith("30") ||
            qsRaw.startsWith("15") || qsRaw.startsWith("16") ||
            qsRaw.startsWith("12") || qsRaw.startsWith("10"))
            return QStringLiteral("SZ");
        if (qsRaw.startsWith("43") || qsRaw.startsWith("83") ||
            qsRaw.startsWith("87") || qsRaw.startsWith("88") ||
            qsRaw.startsWith("92"))
            return QStringLiteral("BJ");
        return QStringLiteral("SH");
    }

    // ── 股票代码 → uKey 转换 ──────────────────────────────────────
    static r_uint64 stockCodeToKey(const QString& qsCode, const QString& qsMarket = QString())
    {
        // 支持 "600000.SH" 格式：自动拆分代码和市场
        QString qsRawCode = qsCode;
        QString qsMkt = qsMarket;
        r_int32 nDotPos = qsRawCode.indexOf('.');
        if (nDotPos > 0)
        {
            if (qsMkt.isEmpty())
                qsMkt = qsRawCode.mid(nDotPos + 1).toUpper();
            qsRawCode = qsRawCode.left(nDotPos);
        }
        if (qsMkt.isEmpty())
            qsMkt = inferMarketFromCode(qsRawCode);

        // 用 stockHash 计算 uKey (与 CInstrumentCenter 内部 map 的 key 一致)
        // 注意: 不能用 pInst->getHashKey(), 它用 "market\x1fcode" 格式, 与 stockHash("market"+"code") 不同
        r_uint64 uKey = tkq::stockHash(qsMkt.toStdString(), qsRawCode.toStdString());

        // 验证合约存在
        tks::CStockInstrumentDetailPtr pInst =
            tkd::CInstrumentCenter::instance()->getInstrument(uKey);
        if (pInst)
            return uKey;

        LOGW("[AI] stockCodeToKey: instrument not found: {}.{}", qsMkt.toStdString(), qsRawCode.toStdString());
        return 0;
    }

    // ── 从 AI 回复中解析选股 JSON ─────────────────────────────────
    static const r_int32 LEN_STOCK_SELECT_MARKER = 14;  // strlen("[STOCK_SELECT]")

    static QList<tkb::SAiStockItem> parseStockSelectJson(const QString& qsResponse)
    {
        QList<tkb::SAiStockItem> vStocks;

        // 去掉 <think>...</think> 标签内容, 只在正文里查找 [STOCK_SELECT]
        QString qsCleaned = qsResponse;
        qsCleaned.remove(QRegularExpression("<think>.*?</think>", QRegularExpression::DotMatchesEverythingOption));

        // 提取 [STOCK_SELECT]...[/STOCK_SELECT] 之间的 JSON
        r_int32 nStart = qsCleaned.indexOf(QStringLiteral("[STOCK_SELECT]"));
        if (nStart < 0)
        {
            LOGD("[AI] parseStockSelectJson: no [STOCK_SELECT] marker (len={})", qsCleaned.length());
            return vStocks;
        }
        nStart += LEN_STOCK_SELECT_MARKER; // skip "[STOCK_SELECT]"
        r_int32 nEnd = qsCleaned.indexOf(QStringLiteral("[/STOCK_SELECT]"), nStart);
        if (nEnd < 0)
            nEnd = qsCleaned.length();

        QString qsJson = qsCleaned.mid(nStart, nEnd - nStart).trimmed();
        QJsonParseError err;
        QJsonDocument doc = QJsonDocument::fromJson(qsJson.toUtf8(), &err);
        if (err.error != QJsonParseError::NoError || !doc.isObject())
        {
            LOGW("[AI] parseStockSelectJson: JSON parse error: {}, raw='{}'",
                err.errorString().toStdString(), qsJson.left(200).toStdString());
            return vStocks;
        }

        QJsonObject obj = doc.object();
        QJsonArray arrStocks = obj.value("stocks").toArray();
        LOGI("[AI] stock select parsed: {} stocks", arrStocks.size());
        for (const QJsonValue& val : arrStocks)
        {
            QJsonObject stockObj = val.toObject();
            tkb::SAiStockItem item;
            item.m_qsCode = stockObj.value("code").toString();
            item.m_qsName = stockObj.value("name").toString();
            item.m_qsMarket = stockObj.value("market").toString();
            if (item.m_qsMarket.isEmpty())
                item.m_qsMarket = inferMarketFromCode(item.m_qsCode);
            item.m_uKey = stockCodeToKey(item.m_qsCode, item.m_qsMarket);
            if (!item.m_qsCode.isEmpty())
                vStocks.append(item);
        }

        return vStocks;
    }

    // ── 对话历史数据结构 ──────────────────────────────────────────
    struct SConversation
    {
        QString                     m_qsTitle;
        QDateTime                   m_createdTime;
        std::vector<SAiMessage>     m_vMessages;
    };

    class CAiPanelManagerPrivate
    {
    public:
        CAiPanelManagerPrivate(CAiPanelManager* _this)
            : impl(_this)
            , m_pInsightPanel(nullptr)
            , m_pContextManager(nullptr)
            , m_pHistoryList(nullptr)
            , m_nCurrentConvIndex(-1)
        {
        }

        ~CAiPanelManagerPrivate()
        {
            // AI 引擎是单例, 不在此释放
            if (m_pContextManager)
            {
                safeDeletePtr(m_pContextManager);
            }
        }

        CAiPanelManager*        impl;
        tkb::CAiInsightView*   m_pInsightPanel;
        CAiContextManager*      m_pContextManager;
        tkb::CListWidget*       m_pHistoryList;
        QList<SConversation>    m_vConversations;
        r_int32                     m_nCurrentConvIndex;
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
        // 中止进行中的 AI 请求, 防止回调访问已销毁的对象
        if (m_pAiEngine)
            m_pAiEngine->abort();
    }

    void CAiPanelManager::onAiUserMessage(const QString& qsMessage)
    {
        if (!m_pAiEngine)
        {
            LOGW("[AI] user message received but engine not initialized");
            return;
        }

        // 存入上下文历史
        if (impl->m_pContextManager)
            impl->m_pContextManager->addMessage(ENG_ROLE_USER, qsMessage);

        // 首条消息时创建对话条目
        if (impl->m_nCurrentConvIndex == -1)
        {
            SConversation conv;
            conv.m_qsTitle = qsMessage.left(20);
            if (qsMessage.length() > 20)
                conv.m_qsTitle += "...";
            conv.m_createdTime = QDateTime::currentDateTime();
            impl->m_vConversations.prepend(conv);
            impl->m_nCurrentConvIndex = 0;
            updateHistoryList();
        }

        SAiRequest sReq;
        sReq.m_nType = AI_REQ_CHAT;
        sReq.m_qsUserInput = qsMessage;
        if (impl->m_pContextManager)
            sReq.m_vHistory = impl->m_pContextManager->getHistory(20);

        // 积累完整回复用于存入历史
        boost::shared_ptr<QString> ptrResponseText = boost::make_shared<QString>();

        m_pAiEngine->requestStream(sReq,
            [this, ptrResponseText](const QString& qsChunk) {
                QMetaObject::invokeMethod(this,
                    [this, ptrResponseText, qsChunk]() {
                        *ptrResponseText += qsChunk;
                        if (m_pAiChat)
                            m_pAiChat->appendAiStreamChunk(qsChunk);
                    }, Qt::QueuedConnection);
            },
            [this, ptrResponseText]() {
                QMetaObject::invokeMethod(this,
                    [this, ptrResponseText]() {
                        // 选股结果在 finish 之前追加，此时 QML 侧仍处于流式消息上下文
                        QList<tkb::SAiStockItem> vStocks = parseStockSelectJson(*ptrResponseText);
                        if (m_pAiChat)
                        {
                            if (!vStocks.isEmpty())
                                m_pAiChat->appendStockSelectCard(vStocks);
                            m_pAiChat->finishAiStream();
                        }

                        if (impl->m_pContextManager && !ptrResponseText->isEmpty())
                        {
                            QString qsCtx = *ptrResponseText;
                            qsCtx.remove(QRegularExpression("\u003cthink\u003e.*?\u003c/think\u003e", QRegularExpression::DotMatchesEverythingOption));
                            impl->m_pContextManager->addMessage(ENG_ROLE_ASSISTANT, qsCtx.trimmed());
                        }
                    }, Qt::QueuedConnection);
            });
    }

    void CAiPanelManager::onAiCardAction(r_int32 nActionID, const QString& qsParam)
    {
        LOGI("[AI] card action: actionID={}, param='{}'",
            nActionID, qsParam.left(60).toStdString());

        switch (nActionID)
        {
        case tkb::AI_CARD_ACTION_VIEW_CHART:
        {
            // 股票代码 → uKey → 发送行情跳转事件
            r_uint64 uKey = stockCodeToKey(qsParam);
            if (uKey != 0)
            {
                QString qsMkt = inferMarketFromCode(qsParam);
                deliverEvent(tkb::EVT_QUOTE_SNAPSHOT_TRUN_DETAIL, -1, uKey, qsMkt);
            }
            else
            {
                LOGW("[AI] stock code not found: {}", qsParam.toStdString());
            }
            break;
        }
        case tkb::AI_CARD_ACTION_ADD_WATCHLIST:
        {
            // qsParam 是逗号分隔的股票代码列表
            QStringList vCodes = qsParam.split(',', Qt::SkipEmptyParts);
            tkd::CWatchlistManager* pWl = tkd::CWatchlistManager::instance();
            if (pWl)
            {
                for (const QString& qsCode : vCodes)
                {
                    QString qsTrimmed = qsCode.trimmed();
                    r_uint64 uKey = stockCodeToKey(qsTrimmed);
                    if (uKey != 0)
                        pWl->addStock(uKey);
                    else
                        LOGW("[AI] watchlist add: stock not found: {}", qsTrimmed.toStdString());
                }
            }
            break;
        }
        case tkb::AI_CARD_ACTION_STOCK_SCREEN:
            // 触发选股快速操作
            onAiQuickAction(tkb::AI_QUICK_ACTION_STOCK_SCREEN, QString());
            break;
        case tkb::AI_CARD_ACTION_BUY:
        case tkb::AI_CARD_ACTION_SELL:
            // TODO: 切换到交易面板并预填订单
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
        default:
            break;
        }
    }

    void CAiPanelManager::onAiModelChanged(r_int32 nModel)
    {
        LOGI("[AI] model changed to: {}", nModel);
        IAiPanel::onAiModelChanged(nModel);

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

    void CAiPanelManager::onAiCustomModelDeleted()
    {
        LOGI("[AI] custom model deleted, switching to Auto");
        IAiPanel::onAiCustomModelDeleted();

        if (impl->m_pInsightPanel)
        {
            impl->m_pInsightPanel->setTitle(QStringLiteral("模型状态"));
            impl->m_pInsightPanel->setContent(QStringLiteral(
                "<p style='color:%1;'><b>当前模型:</b> Auto</p>"
                "<p style='color:%2; font-size:11px;'>自动选择最佳可用模型</p>")
                .arg(TK_CLR(tkb::CLR_TXT_Normal).name(),
                     TK_CLR(tkb::CLR_TXT_DetailsNormal).name()));
        }
    }

    tkb::SAiWelcomeConfig CAiPanelManager::welcomeConfig() const
    {
        tkb::SAiWelcomeConfig cfg;
        cfg.qsTitle    = QStringLiteral("AI 助手");
        cfg.qsSubtitle = QStringLiteral("我可以帮你分析行情、诊断持仓、生成策略、筛选标的...");
        cfg.vCards = {
            { tkb::AI_QUICK_ACTION_MARKET_ANALYSIS,    QStringLiteral("行"), QStringLiteral("行情分析"),   QStringLiteral("今日大盘走势如何？哪些板块在领涨？") },
            { tkb::AI_QUICK_ACTION_POSITION_DIAGNOSIS, QStringLiteral("仓"), QStringLiteral("持仓诊断"),   QStringLiteral("我的持仓风险大吗？仓位合理吗？") },
            { tkb::AI_QUICK_ACTION_STRATEGY_GENERATE,  QStringLiteral("策"), QStringLiteral("策略生成"),   QStringLiteral("帮我生成一套短线交易策略") },
            { tkb::AI_QUICK_ACTION_STOCK_SCREEN,       QStringLiteral("选"), QStringLiteral("智能选股"),   QStringLiteral("帮我筛选放量突破、资金净流入的股票") },
            { tkb::AI_QUICK_ACTION_RISK_ALERT,         QStringLiteral("险"), QStringLiteral("风险预警"),   QStringLiteral("当前持仓有哪些潜在风险？") },
            { tkb::AI_QUICK_ACTION_ORDER_FLOW,         QStringLiteral("金"), QStringLiteral("资金流向"),   QStringLiteral("今天主力资金流向了哪些板块？") },
        };
        return cfg;
    }

    void CAiPanelManager::onAiQuickAction(r_int32 nActionID, const QString& qsParam)
    {
        LOGI("[AI] quick action: actionID={}, param='{}'",
            nActionID, qsParam.left(60).toStdString());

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
            qsPrompt = QStringLiteral("请根据放量突破、均线多头排列和资金净流入这三个条件，从A股市场中推荐符合的标的。");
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

        if (m_pAiChat)
            m_pAiChat->appendUserAndShowThinking(qsPrompt);

        // 存入上下文历史
        if (impl->m_pContextManager)
            impl->m_pContextManager->addMessage(ENG_ROLE_USER, qsPrompt);

        // 首条消息时创建对话条目
        if (impl->m_nCurrentConvIndex == -1)
        {
            SConversation conv;
            conv.m_qsTitle = qsPrompt.left(20);
            if (qsPrompt.length() > 20)
                conv.m_qsTitle += "...";
            conv.m_createdTime = QDateTime::currentDateTime();
            impl->m_vConversations.prepend(conv);
            impl->m_nCurrentConvIndex = 0;
            updateHistoryList();
        }

        if (m_pAiEngine)
        {
            SAiRequest sReq;
            sReq.m_nType = nReqType;
            sReq.m_qsUserInput = qsPrompt;
            if (impl->m_pContextManager)
                sReq.m_vHistory = impl->m_pContextManager->getHistory(20);

            // 选股请求: 和普通对话一样走流式, 完成后解析 [STOCK_SELECT]
            // (function calling 是同步非流式的, 无法实时输出思考过程)
            {
                boost::shared_ptr<QString> ptrResponseText = boost::make_shared<QString>();

                m_pAiEngine->requestStream(sReq,
                    [this, ptrResponseText](const QString& qsChunk) {
                        *ptrResponseText += qsChunk;
                        if (m_pAiChat)
                            m_pAiChat->appendAiStreamChunk(qsChunk);
                    },
                    [this, ptrResponseText]() {
                        QList<tkb::SAiStockItem> vStocks = parseStockSelectJson(*ptrResponseText);
                        if (m_pAiChat)
                        {
                            if (!vStocks.isEmpty())
                                m_pAiChat->appendStockSelectCard(vStocks);
                            m_pAiChat->finishAiStream();
                        }

                        if (impl->m_pContextManager && !ptrResponseText->isEmpty())
                        {
                            QString qsCtx = *ptrResponseText;
                            qsCtx.remove(QRegularExpression("\u003cthink\u003e.*?\u003c/think\u003e", QRegularExpression::DotMatchesEverythingOption));
                            impl->m_pContextManager->addMessage(ENG_ROLE_ASSISTANT, qsCtx.trimmed());
                        }
                    });
            }
        }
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

        // ── 左侧对话历史侧边栏 ──────────────────────────────────
        tkb::CWidget* pHistoryPanel = new tkb::CWidget(QString(), pMainLayout);
        pHistoryPanel->setFixedWidth(200);
        pHistoryPanel->setObjectName("ai_history_panel");
        pHistoryPanel->setStyleSheet(QStringLiteral(
            "QWidget#ai_history_panel {"
            "  background-color: #131316;"
            "  border-right: 2px solid %1;"
            "}")
            .arg(TK_CLR(tkb::CLR_PrimaryNormal).name()));

        QVBoxLayout* pHistoryLayout = new QVBoxLayout(pHistoryPanel);
        pHistoryLayout->setContentsMargins(8, 10, 8, 8);
        pHistoryLayout->setSpacing(6);

        // 标题
        tkb::CLabel* pHistoryTitle = new tkb::CLabel(QStringLiteral("对话历史"), pHistoryPanel);
        pHistoryTitle->setStyleSheet(QStringLiteral(
            "QLabel { color: %1; font-size: 11px; font-weight: bold;"
            "  background: transparent; border: none; padding-left: 4px; }")
            .arg(TK_CLR(tkb::CLR_TXT_DetailsNormal).name()));
        pHistoryLayout->addWidget(pHistoryTitle);

        // 新对话按钮
        tkb::CPushButton* pNewChatBtn = new tkb::CPushButton(9401, pHistoryPanel);
        pNewChatBtn->setText(QStringLiteral("+ 新对话"));
        pNewChatBtn->setObjectName("ai_new_chat_btn");
        pNewChatBtn->setCursor(Qt::PointingHandCursor);
        pNewChatBtn->setFixedHeight(32);
        pNewChatBtn->setStyleSheet(QStringLiteral(
            "QPushButton {"
            "  background-color: %1; border: 1px solid %2; border-radius: 6px;"
            "  color: %3; font-size: 13px; font-weight: bold; padding-left: 12px;"
            "  text-align: left;"
            "}"
            "QPushButton:hover {"
            "  background-color: %4; border: 1px solid %5; color: %5;"
            "}"
            "QPushButton:pressed {"
            "  background-color: %5; color: white;"
            "}")
            .arg(TK_CLR(tkb::CLR_BasicBase).name(),
                 TK_CLR(tkb::CLR_BasicBorder).name(),
                 TK_CLR(tkb::CLR_TXT_Normal).name(),
                 TK_CLR(tkb::CLR_BasicHover).name(),
                 TK_CLR(tkb::CLR_PrimaryNormal).name()));
        pHistoryLayout->addWidget(pNewChatBtn);

        // 分隔线
        tkb::CFrame* pHistDivider = new tkb::CFrame(pHistoryPanel);
        pHistDivider->setFixedHeight(1);
        pHistDivider->setStyleSheet(QStringLiteral(
            "QFrame { background-color: %1; border: none; }")
            .arg(TK_CLR(tkb::CLR_BasicBorder).name()));
        pHistoryLayout->addWidget(pHistDivider);

        // 历史列表
        impl->m_pHistoryList = new tkb::CListWidget(pHistoryPanel);
        impl->m_pHistoryList->setObjectName("ai_history_list");
        impl->m_pHistoryList->setStyleSheet(QStringLiteral(
            "QListWidget { background-color: %1; border: 1px solid %2; border-radius: 6px; outline: none; }"
            "QListWidget::item { padding: 8px 10px; border-radius: 4px; margin: 1px 0px;"
            "  color: %3; font-size: 12px; }"
            "QListWidget::item:selected { background-color: %4; color: %5; }"
            "QListWidget::item:hover { background-color: %6; }"
            "QScrollBar:vertical { background: transparent; width: 4px; }"
            "QScrollBar::handle:vertical { background: %7; border-radius: 2px; min-height: 30px; }")
            .arg(TK_CLR(tkb::CLR_BasicBase).name(),
                 TK_CLR(tkb::CLR_BasicBorder).name(),
                 TK_CLR(tkb::CLR_TXT_DetailsNormal).name(),
                 TK_CLR(tkb::CLR_PrimaryNormal).name(),
                 TK_CLR(tkb::CLR_TXT_InvertNormal).name(),
                 TK_CLR(tkb::CLR_BasicHover).name(),
                 TK_CLR(tkb::CLR_ScrollBarHandle).name()));
        pHistoryLayout->addWidget(impl->m_pHistoryList, 1);

        pMainLayout->addFixedWidget(pHistoryPanel, tkb::WAC_FILL);

        // ── 中间 AI 对话窗口 ────────────────────────────────────
        m_pAiChat = new tkb::CAiChatView(pMainLayout);
        pMainLayout->addStretchWidget(m_pAiChat, 1, tkb::WAC_FILL);

        // ── 右侧 AI 洞察面板 ────────────────────────────────────
        impl->m_pInsightPanel = new tkb::CAiInsightView(pMainLayout);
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

        // ── 连接信号 ────────────────────────────────────────────
        connect(pNewChatBtn, &tkb::CPushButton::clicked, this, [this]() {            newConversation();
        });

        connect(impl->m_pHistoryList, &tkb::CListWidget::itemClicked, this, [this](QListWidgetItem* item) {
            r_int32 nIndex = impl->m_pHistoryList->row(item);
            switchConversation(nIndex);
        });

        // 初始化 AiEngine
        impl->m_pContextManager = new CAiContextManager();
        setupAiChat(m_pAiChat, CAiEngine::instance());
        if (m_pAiEngine)
        {
            // 从 CUserSettings 加载自定义模型
            loadCustomModelFromSettings();

            // 恢复上次选择的模型
            {
                tksc::CUserSettings* pSettings = tksc::CUserSettings::instance();
                if (pSettings && m_pAiChat && m_pAiEngine)
                {
                    r_int32 nSavedModel = pSettings->getInt("ai", "current_model", tkb::AI_MODEL_AUTO);
                    m_pAiChat->setCurrentModel(nSavedModel);
                    m_pAiEngine->setModel(nSavedModel);
                }
            }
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

    void CAiPanelManager::newConversation()
    {
        // 保存当前对话到历史列表
        saveCurrentConversation();

        // 清空 UI 和上下文
        if (m_pAiChat)
            m_pAiChat->clearMessages();
        if (impl->m_pContextManager)
            impl->m_pContextManager->clear();

        impl->m_nCurrentConvIndex = -1;
        updateHistoryList();
        LOGI("[AI] new conversation started");
    }

    void CAiPanelManager::switchConversation(r_int32 nIndex)
    {
        if (nIndex < 0 || nIndex >= impl->m_vConversations.size())
            return;

        // 保存当前对话
        saveCurrentConversation();

        // 加载选中的对话
        const SConversation& conv = impl->m_vConversations[nIndex];

        if (m_pAiChat)
        {
            m_pAiChat->clearMessages();
            for (const SAiMessage& msg : conv.m_vMessages)
            {
                if (msg.m_nRole == ENG_ROLE_USER)
                    m_pAiChat->appendUserMessage(msg.m_qsContent);
                else if (msg.m_nRole == ENG_ROLE_ASSISTANT)
                    m_pAiChat->appendAssistantMessage(msg.m_qsContent);
            }
        }

        // 恢复上下文
        if (impl->m_pContextManager)
        {
            impl->m_pContextManager->clear();
            for (const SAiMessage& msg : conv.m_vMessages)
                impl->m_pContextManager->addMessage(msg.m_nRole, msg.m_qsContent);
        }

        impl->m_nCurrentConvIndex = nIndex;
        LOGI("[AI] switched to conversation: {}", conv.m_qsTitle.toStdString());
    }

    void CAiPanelManager::saveCurrentConversation()
    {
        if (!impl->m_pContextManager)
            return;

        std::vector<SAiMessage> vHistory = impl->m_pContextManager->getHistory(999);
        if (vHistory.empty())
            return;

        SConversation conv;
        conv.m_createdTime = QDateTime::currentDateTime();

        // 标题取第一条用户消息
        for (const SAiMessage& msg : vHistory)
        {
            if (msg.m_nRole == ENG_ROLE_USER)
            {
                conv.m_qsTitle = msg.m_qsContent;
                if (conv.m_qsTitle.length() > 20)
                    conv.m_qsTitle = conv.m_qsTitle.left(20) + "...";
                break;
            }
        }
        if (conv.m_qsTitle.isEmpty())
            conv.m_qsTitle = QStringLiteral("对话 ") + QString::number(impl->m_vConversations.size() + 1);

        conv.m_vMessages = std::move(vHistory);

        if (impl->m_nCurrentConvIndex >= 0 && impl->m_nCurrentConvIndex < impl->m_vConversations.size())
            impl->m_vConversations[impl->m_nCurrentConvIndex] = std::move(conv);
        else
        {
            impl->m_vConversations.prepend(std::move(conv));
            impl->m_nCurrentConvIndex = 0;
        }

        updateHistoryList();
    }

    void CAiPanelManager::updateHistoryList()
    {
        if (!impl->m_pHistoryList)
            return;

        impl->m_pHistoryList->clear();
        for (r_int32 i = 0; i < impl->m_vConversations.size(); ++i)
        {
            const SConversation& conv = impl->m_vConversations[i];
            QString qsDisplay = conv.m_qsTitle;
            if (qsDisplay.isEmpty())
                qsDisplay = QStringLiteral("对话 ") + QString::number(i + 1);

            tkb::CListWidgetItem* pItem = new tkb::CListWidgetItem(qsDisplay);
            if (i == impl->m_nCurrentConvIndex)
                pItem->setSelected(true);
            impl->m_pHistoryList->addItem(pItem);
        }
    }
}
