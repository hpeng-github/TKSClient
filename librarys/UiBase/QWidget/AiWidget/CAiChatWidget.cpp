#include "CAiChatWidget.h"
#include "CAiModelBar.h"
#include "CAiMessageBubble.h"
#include "CAiStreamLabel.h"
#include "CAiSuggestionCard.h"
#include "CAiPromptInput.h"
#include <UiResource/CThemeManager.h>
#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <QWidget/BaseWidget/CFrame.h>

namespace tkb
{
    struct WelcomeCardInfo
    {
        r_int32     nActionID;
        const char* szBadge;
        const char* szTitle;
        const char* szDesc;
    };

    static const WelcomeCardInfo kWelcomeCards[] = {
        { AI_QUICK_ACTION_MARKET_ANALYSIS,    "行", "行情分析",   "市场概况 · 板块轮动 · 资金流向" },
        { AI_QUICK_ACTION_POSITION_DIAGNOSIS, "仓", "持仓诊断",   "风险敞口 · 盈亏比 · 仓位评估" },
        { AI_QUICK_ACTION_STRATEGY_GENERATE,  "策", "策略生成",   "智能交易策略方案生成" },
        { AI_QUICK_ACTION_STOCK_SCREEN,      "选", "智能选股",   "多维度条件筛选标的" },
        { AI_QUICK_ACTION_RISK_ALERT,         "险", "风险预警",   "持仓风险实时监控预警" },
        { AI_QUICK_ACTION_ORDER_FLOW,         "金", "资金流向",   "主力动向 · 委托单分析" },
    };
    static QString buildChatStyleSheet()
    {
        QColor clrWidget   = TK_CLR(CLR_WIDGET_Normal);
        QColor clrScroll   = TK_CLR(CLR_ScrollBarHandle);
        QColor clrBasicBd  = TK_CLR(CLR_BasicBorder);
        QString qsScroll   = clrScroll.name();
        QString qsWidget   = clrWidget.name();
        QString qsBorder   = clrBasicBd.name();

        return QStringLiteral(
            "QScrollArea#ai_scroll_area { background-color: %1; border: none; }"
            "QScrollArea#ai_scroll_area QScrollBar:vertical { background: %1; width: 6px; margin: 0; }"
            "QScrollArea#ai_scroll_area QScrollBar::handle:vertical { background: %2; border-radius: 3px; min-height: 30px; }"
            "QScrollArea#ai_scroll_area QScrollBar::handle:vertical:hover { background: %3; }"
            "QScrollArea#ai_scroll_area QScrollBar::add-line:vertical,"
            "QScrollArea#ai_scroll_area QScrollBar::sub-line:vertical { height: 0; }"
            "QWidget#ai_scroll_content { background-color: transparent; }"
        ).arg(qsWidget, qsScroll, clrBasicBd.darker(120).name());
    }

    class CAiChatWidgetPrivate
    {
    public:
        CAiChatWidgetPrivate(CAiChatWidget* _this)
            : impl(_this)
            , m_pObserver(nullptr)
            , m_pMainLayout(nullptr)
            , m_pModelBar(nullptr)
            , m_pScrollArea(nullptr)
            , m_pScrollContent(nullptr)
            , m_pMessagesLayout(nullptr)
            , m_pPromptInput(nullptr)
            , m_pCurrentStreamLabel(nullptr)
            , m_pWelcomeWidget(nullptr)
            , m_bWelcomeShown(false)
            , m_pThinkingWidget(nullptr)
        {}

        CAiChatWidget*          impl;
        IAiWidgetObserver*      m_pObserver;
        QVBoxLayout*            m_pMainLayout;
        CAiModelBar*            m_pModelBar;
        QScrollArea*            m_pScrollArea;
        QWidget*                m_pScrollContent;
        QVBoxLayout*            m_pMessagesLayout;
        CAiPromptInput*         m_pPromptInput;
        CAiStreamLabel*         m_pCurrentStreamLabel;
        QWidget*                m_pWelcomeWidget;
        bool                    m_bWelcomeShown;
        QWidget*                m_pThinkingWidget;
    };

    CAiChatWidget::CAiChatWidget(QWidget* pParent)
        : CWidget("ai_chat_widget", pParent)
    {
        impl = boost::make_shared<CAiChatWidgetPrivate>(this);

        setBackgroundColor(CLR_WIDGET_Normal);

        impl->m_pMainLayout = new QVBoxLayout(this);
        impl->m_pMainLayout->setContentsMargins(0, 0, 0, 0);
        impl->m_pMainLayout->setSpacing(0);

        // Model bar (header)
        impl->m_pModelBar = new CAiModelBar(this);

        // Message list area
        impl->m_pScrollArea = new QScrollArea(this);
        impl->m_pScrollArea->setObjectName("ai_scroll_area");
        impl->m_pScrollArea->setWidgetResizable(true);
        impl->m_pScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        impl->m_pScrollArea->setFrameShape(QFrame::NoFrame);

        impl->m_pScrollContent = new QWidget();
        impl->m_pScrollContent->setObjectName("ai_scroll_content");
        impl->m_pMessagesLayout = new QVBoxLayout(impl->m_pScrollContent);
        impl->m_pMessagesLayout->setContentsMargins(12, 12, 12, 12);
        impl->m_pMessagesLayout->setSpacing(10);
        impl->m_pMessagesLayout->addStretch();

        impl->m_pScrollArea->setWidget(impl->m_pScrollContent);

        // Prompt input area
        impl->m_pPromptInput = new CAiPromptInput(this);

        impl->m_pMainLayout->addWidget(impl->m_pModelBar);
        impl->m_pMainLayout->addWidget(impl->m_pScrollArea, 1);
        impl->m_pMainLayout->addWidget(impl->m_pPromptInput);

        setStyleSheet(buildChatStyleSheet());

        // Connect prompt input signals
        connect(impl->m_pPromptInput, &CAiPromptInput::sendRequested,
                this, &CAiChatWidget::onSendClicked);
        connect(impl->m_pPromptInput, &CAiPromptInput::abortRequested,
                this, &CAiChatWidget::onAbortClicked);
        connect(impl->m_pPromptInput, &CAiPromptInput::quickActionTriggered,
                this, &CAiChatWidget::onQuickAction);

        // Connect model bar signals
        connect(impl->m_pModelBar, &CAiModelBar::modelChanged,
                this, &CAiChatWidget::onModelChanged);
        connect(impl->m_pModelBar, &CAiModelBar::settingsClicked,
                this, &CAiChatWidget::onSettingsClicked);
        connect(impl->m_pModelBar, &CAiModelBar::clearChatClicked,
                this, &CAiChatWidget::onClearChatClicked);
        connect(impl->m_pModelBar, &CAiModelBar::closeRequested,
                this, &CAiChatWidget::onCloseClicked);

        showWelcome();
    }

    CAiChatWidget::~CAiChatWidget()
    {
    }

    void CAiChatWidget::showWelcome()
    {
        if (!impl || impl->m_bWelcomeShown)
            return;

        hideWelcome();

        QWidget* pWelcome = new QWidget();
        pWelcome->setObjectName("ai_welcome");
        QVBoxLayout* pLayout = new QVBoxLayout(pWelcome);
        pLayout->setContentsMargins(20, 30, 20, 20);
        pLayout->setSpacing(12);
        pLayout->setAlignment(Qt::AlignCenter);

        // Greeting badge - circular "AI" label with themed background
        CLabel* pIcon = new CLabel(QStringLiteral("AI"), pWelcome);
        pIcon->setAlignment(Qt::AlignCenter);
        pIcon->setFixedSize(56, 56);
        pIcon->setStyleSheet(QStringLiteral(
            "font-size: 18px; font-weight: bold; color: %1;"
            "  background-color: %2; border-radius: 28px; border: none;")
            .arg(TK_CLR(CLR_TXT_InvertNormal).name())
            .arg(TK_CLR(CLR_PrimaryNormal).name()));
        pLayout->addWidget(pIcon, 0, Qt::AlignCenter);

        // Greeting title
        CLabel* pTitle = new CLabel(QStringLiteral("AI 助手"), pWelcome);
        pTitle->setAlignment(Qt::AlignCenter);
        pTitle->setStyleSheet(QStringLiteral(
            "font-size: 20px; font-weight: bold; color: %1; background: transparent; border: none;")
            .arg(TK_CLR(CLR_TXT_Normal).name()));
        pLayout->addWidget(pTitle);

        // Subtitle
        CLabel* pSub = new CLabel(
            QStringLiteral("我可以帮你分析行情、诊断持仓、生成策略、筛选标的..."), pWelcome);
        pSub->setAlignment(Qt::AlignCenter);
        pSub->setWordWrap(true);
        pSub->setStyleSheet(QStringLiteral(
            "font-size: 13px; color: %1; background: transparent; border: none;")
            .arg(TK_CLR(CLR_TXT_DetailsNormal).name()));
        pLayout->addWidget(pSub);

        pLayout->addSpacing(8);

        // Feature cards grid (3 columns)
        QGridLayout* pGrid = new QGridLayout();
        pGrid->setSpacing(8);
        for (int i = 0; i < 6; ++i)
        {
            const auto& card = kWelcomeCards[i];
            CPushButton* pBtn = new CPushButton(static_cast<r_int32>(9201 + i), pWelcome);
            pBtn->setCursor(Qt::PointingHandCursor);
            pBtn->setText(QStringLiteral("%1\n%2")
                .arg(QString::fromUtf8(card.szTitle),
                     QString::fromUtf8(card.szDesc)));
            pBtn->setStyleSheet(QStringLiteral(
                "QPushButton {"
                "  text-align: left; padding: 14px 16px;"
                "  background-color: %1; border: 1px solid %2; border-radius: 10px;"
                "  color: %3; font-size: 13px; font-weight: bold;"
                "}"
                "QPushButton:hover {"
                "  background-color: %4; border: 1px solid %5; color: %6;"
                "}"
                "QPushButton:pressed {"
                "  background-color: %5; color: #FFFFFF;"
                "}")
                .arg(TK_CLR(CLR_BasicBase).name(),
                     TK_CLR(CLR_BasicBorder).name(),
                     TK_CLR(CLR_TXT_Normal).name(),
                     TK_CLR(CLR_BasicHover).name(),
                     TK_CLR(CLR_PrimaryNormal).name(),
                     TK_CLR(CLR_TXT_Normal).name()));
            pGrid->addWidget(pBtn, i / 3, i % 3);

            connect(pBtn, &QAbstractButton::clicked, this, [this, card]() {
                onWelcomeAction(card.nActionID);
            });
        }
        pLayout->addLayout(pGrid);

        impl->m_pWelcomeWidget = pWelcome;
        impl->m_pMessagesLayout->insertWidget(0, pWelcome);
        impl->m_bWelcomeShown = true;
    }

    void CAiChatWidget::hideWelcome()
    {
        if (!impl || !impl->m_bWelcomeShown)
            return;

        if (impl->m_pWelcomeWidget)
        {
            impl->m_pMessagesLayout->removeWidget(impl->m_pWelcomeWidget);
            delete impl->m_pWelcomeWidget;
            impl->m_pWelcomeWidget = nullptr;
        }
        impl->m_bWelcomeShown = false;
    }

    void CAiChatWidget::showThinking()
    {
        if (!impl || impl->m_pThinkingWidget)
            return;

        QWidget* pThink = new QWidget();
        pThink->setObjectName("ai_thinking");
        QHBoxLayout* pLayout = new QHBoxLayout(pThink);
        pLayout->setContentsMargins(12, 8, 12, 8);
        pLayout->setSpacing(8);

        CLabel* pAvatar = new CLabel(QStringLiteral("AI"), pThink);
        pAvatar->setStyleSheet(QStringLiteral(
            "font-size: 10px; font-weight: bold; color: %1;"
            "  background-color: %2; border-radius: 14px; border: none;")
            .arg(TK_CLR(CLR_TXT_InvertNormal).name())
            .arg(TK_CLR(CLR_PrimaryNormal).name()));
        pAvatar->setFixedSize(28, 28);
        pAvatar->setAlignment(Qt::AlignCenter);

        CLabel* pDots = new CLabel(QStringLiteral("思考中"), pThink);
        pDots->setObjectName("ai_thinking_dots");
        pDots->setStyleSheet(QStringLiteral(
            "font-size: 13px; color: %1; background: transparent; border: none;")
            .arg(TK_CLR(CLR_TXT_DetailsNormal).name()));

        // Animated dots timer
        QTimer* pAnimTimer = new QTimer(pThink);
        pAnimTimer->setInterval(400);
        connect(pAnimTimer, &QTimer::timeout, pThink, [pDots, pThink]() {
            int nDots = pThink->property("dot_count").toInt();
            nDots = (nDots + 1) % 4;
            pThink->setProperty("dot_count", nDots);
            pDots->setText(QStringLiteral("思考中") + QStringLiteral(".").repeated(nDots));
        });
        pAnimTimer->start();

        pLayout->addWidget(pAvatar);
        pLayout->addWidget(pDots);
        pLayout->addStretch();

        pThink->setStyleSheet(QStringLiteral(
            "QWidget#ai_thinking { background-color: %1; border: 1px solid %2; border-radius: 10px; }")
            .arg(TK_CLR(CLR_BasicBase).name(),
                 TK_CLR(CLR_BasicBorder).name()));

        impl->m_pThinkingWidget = pThink;
        impl->m_pMessagesLayout->insertWidget(
            impl->m_pMessagesLayout->count() - 1, pThink);

        QScrollBar* pVBar = impl->m_pScrollArea->verticalScrollBar();
        pVBar->setValue(pVBar->maximum());
    }

    void CAiChatWidget::hideThinking()
    {
        if (!impl || !impl->m_pThinkingWidget)
            return;
        impl->m_pMessagesLayout->removeWidget(impl->m_pThinkingWidget);
        delete impl->m_pThinkingWidget;
        impl->m_pThinkingWidget = nullptr;
    }

    void CAiChatWidget::onWelcomeAction(r_int32 nActionID)
    {
        hideWelcome();
        onQuickAction(nActionID, QString());
    }

    void CAiChatWidget::setObserver(IAiWidgetObserver* pObserver)
    {
        if (!impl)
            return;
        impl->m_pObserver = pObserver;
    }

    void CAiChatWidget::appendUserMessage(const QString& qsText)
    {
        if (!impl)
            return;
        hideWelcome();
        hideThinking();
        CAiMessageBubble* pBubble = new CAiMessageBubble(AI_ROLE_USER, qsText, this);
        impl->m_pMessagesLayout->insertWidget(
            impl->m_pMessagesLayout->count() - 1, pBubble);
        showThinking();

        QScrollBar* pVBar = impl->m_pScrollArea->verticalScrollBar();
        pVBar->setValue(pVBar->maximum());
    }

    void CAiChatWidget::appendAssistantMessage(const QString& qsText)
    {
        if (!impl)
            return;
        hideWelcome();
        hideThinking();
        CAiMessageBubble* pBubble = new CAiMessageBubble(AI_ROLE_ASSISTANT, qsText, this);
        impl->m_pMessagesLayout->insertWidget(
            impl->m_pMessagesLayout->count() - 1, pBubble);

        QScrollBar* pVBar = impl->m_pScrollArea->verticalScrollBar();
        pVBar->setValue(pVBar->maximum());
    }

    void CAiChatWidget::appendAiStreamChunk(const QString& qsChunk)
    {
        if (!impl)
            return;
        hideWelcome();
        hideThinking();

        if (!impl->m_pCurrentStreamLabel)
        {
            impl->m_pCurrentStreamLabel = new CAiStreamLabel(this);
            impl->m_pMessagesLayout->insertWidget(
                impl->m_pMessagesLayout->count() - 1, impl->m_pCurrentStreamLabel);
        }

        impl->m_pCurrentStreamLabel->appendChunk(qsChunk);

        QScrollBar* pVBar = impl->m_pScrollArea->verticalScrollBar();
        pVBar->setValue(pVBar->maximum());
    }

    void CAiChatWidget::finishAiStream()
    {
        if (!impl)
            return;
        hideThinking();

        if (impl->m_pCurrentStreamLabel)
        {
            impl->m_pCurrentStreamLabel->finish();

            // Convert stream label to message bubble, preserving thinking content
            QString qsResponse = impl->m_pCurrentStreamLabel->responseText();
            QString qsThinking = impl->m_pCurrentStreamLabel->thinkingText();

            if (!qsResponse.isEmpty() || !qsThinking.isEmpty())
            {
                CAiMessageBubble* pBubble = new CAiMessageBubble(AI_ROLE_ASSISTANT, qsResponse, this);
                if (!qsThinking.isEmpty())
                    pBubble->setThinking(qsThinking);
                impl->m_pMessagesLayout->insertWidget(
                    impl->m_pMessagesLayout->count() - 1, pBubble);
            }
            else
            {
                // 流式请求完成但无内容 — 连接失败
                CAiMessageBubble* pBubble = new CAiMessageBubble(AI_ROLE_ASSISTANT,
                    QStringLiteral("⚠ 连接失败，无法获取回复。\n\n"
                                   "可能原因：\n"
                                   "• Auto 模式下未配置 API Key，且本地 Ollama 未运行\n"
                                   "• 网络连接异常\n\n"
                                   "请点击「设置」配置 API Key，或安装运行 Ollama。"), this);
                impl->m_pMessagesLayout->insertWidget(
                    impl->m_pMessagesLayout->count() - 1, pBubble);
            }

            // Remove the stream label from layout and delete
            impl->m_pMessagesLayout->removeWidget(impl->m_pCurrentStreamLabel);
            impl->m_pCurrentStreamLabel->deleteLater();
            impl->m_pCurrentStreamLabel = nullptr;
        }
        else
        {
            // 没有收到任何 chunk — 连接完全失败
            CAiMessageBubble* pBubble = new CAiMessageBubble(AI_ROLE_ASSISTANT,
                QStringLiteral("⚠ 连接失败，无法获取回复。\n\n"
                               "可能原因：\n"
                               "• Auto 模式下未配置 API Key，且本地 Ollama 未运行\n"
                               "• 网络连接异常\n\n"
                               "请点击「设置」配置 API Key，或安装运行 Ollama。"), this);
            impl->m_pMessagesLayout->insertWidget(
                impl->m_pMessagesLayout->count() - 1, pBubble);

            QScrollBar* pVBar = impl->m_pScrollArea->verticalScrollBar();
            pVBar->setValue(pVBar->maximum());
        }
    }

    void CAiChatWidget::appendSuggestionCard(const QString& qsTitle,
                                             const QString& qsDesc,
                                             r_int32 nActionID,
                                             const QString& qsParam)
    {
        if (!impl)
            return;
        hideWelcome();

        CAiSuggestionCard* pCard = new CAiSuggestionCard(qsTitle, qsDesc, nActionID, qsParam, this);
        impl->m_pMessagesLayout->insertWidget(
            impl->m_pMessagesLayout->count() - 1, pCard);

        connect(pCard, &CAiSuggestionCard::actionTriggered,
                this, [this](r_int32 nActionID, const QString& qsParam) {
            if (impl && impl->m_pObserver)
                impl->m_pObserver->onAiCardAction(nActionID, qsParam);
        });

        QScrollBar* pVBar = impl->m_pScrollArea->verticalScrollBar();
        pVBar->setValue(pVBar->maximum());
    }

    void CAiChatWidget::clearMessages()
    {
        if (!impl)
            return;

        while (impl->m_pMessagesLayout->count() > 1)
        {
            QLayoutItem* pItem = impl->m_pMessagesLayout->takeAt(0);
            if (pItem->widget())
                delete pItem->widget();
            delete pItem;
        }

        impl->m_pCurrentStreamLabel = nullptr;
        impl->m_bWelcomeShown = false;
        impl->m_pWelcomeWidget = nullptr;
        impl->m_pThinkingWidget = nullptr;
        showWelcome();
    }

    r_int32 CAiChatWidget::currentModel() const
    {
        if (!impl || !impl->m_pModelBar)
            return AI_MODEL_AUTO;
        return impl->m_pModelBar->currentModel();
    }

    void CAiChatWidget::setCurrentModel(r_int32 nModel)
    {
        if (!impl || !impl->m_pModelBar)
            return;
        impl->m_pModelBar->setCurrentModel(nModel);
    }

    void CAiChatWidget::paintEvent(QPaintEvent* pEvent)
    {
        CWidget::paintEvent(pEvent);
    }

    void CAiChatWidget::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {
        CWidget::themeChanged(omd, nmd);
        setBackgroundColor(CLR_WIDGET_Normal);
        setStyleSheet(buildChatStyleSheet());
    }

    void CAiChatWidget::onSendClicked()
    {
        if (!impl || !impl->m_pPromptInput || !impl->m_pObserver)
            return;

        QString qsText = impl->m_pPromptInput->text().trimmed();
        if (qsText.isEmpty())
            return;

        appendUserMessage(qsText);
        impl->m_pObserver->onAiUserMessage(qsText);
        impl->m_pPromptInput->clear();
    }

    void CAiChatWidget::onAbortClicked()
    {
        if (!impl || !impl->m_pObserver)
            return;
        impl->m_pObserver->onAiAbortRequest();
    }

    void CAiChatWidget::onModelChanged(r_int32 nModel)
    {
        if (!impl || !impl->m_pObserver)
            return;
        impl->m_pObserver->onAiModelChanged(nModel);
    }

    void CAiChatWidget::onSettingsClicked()
    {
        if (!impl || !impl->m_pObserver)
            return;
        impl->m_pObserver->onAiSettingsRequested();
    }

    void CAiChatWidget::onClearChatClicked()
    {
        if (!impl || !impl->m_pObserver)
            return;
        impl->m_pObserver->onAiClearChatRequested();
    }

    void CAiChatWidget::onCloseClicked()
    {
        emit closeRequested();
    }

    void CAiChatWidget::onQuickAction(r_int32 nActionID, const QString& qsParam)
    {
        if (!impl || !impl->m_pObserver)
            return;
        impl->m_pObserver->onAiQuickAction(nActionID, qsParam);
    }
}
