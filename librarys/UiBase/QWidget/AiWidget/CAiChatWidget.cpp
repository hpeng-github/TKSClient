#include "CAiChatWidget.h"
#include <boost/function.hpp>
#include <utils/Func/commonFunc.h>
#include "CAiModelBar.h"
#include "CAiUserBubble.h"
#include "CAiAssistantBubble.h"
#include "CAiStreamLabel.h"
#include "CAiStockSelectDialog.h"
#include "CAiSuggestionCard.h"
#include "CAiPromptInput.h"
#include <UiResource/CThemeManager.h>
#include <QWidget/BaseWidget/CPushButton.h>
#include <QtWidgets/QDialog>
#include <QWidget/BaseWidget/CLabel.h>
#include <QWidget/BaseWidget/CFrame.h>
#include <QWidget/BaseWidget/CScrollArea.h>
#include <QtWidgets/qframe.h>
#include <QtGui/qevent.h>
#include <QtGui/qpainter.h>
#include <QtGui/qguiapplication.h>
#include <QtWidgets/qgridlayout.h>
#include <QtCore/qtimer.h>
#include <QtCore/qdatetime.h>
#include <QtWidgets/qscrollbar.h>

using tku::safeDeletePtr;

namespace tkb
{
    // ── 选股按钮配色常量 ──
    static const QString CLR_STOCK_BTN_TEXT  = QStringLiteral("#D4A017");
    static const QString CLR_STOCK_BTN_HOVER = QStringLiteral("#E6B023");

    // ── 欢迎页功能卡片（自带 hover 效果）──────────────────────────────────
    class CWelcomeCard : public QWidget
    {
    public:
        CWelcomeCard(const SAiWelcomeCard& card, QWidget* pParent)
            : QWidget(pParent)
            , m_nActionID(card.nActionID)
            , m_bHover(false)
        {
            setObjectName("welcome_card");
            setCursor(Qt::PointingHandCursor);
            setAttribute(Qt::WA_StyledBackground);

            QHBoxLayout* pLayout = new QHBoxLayout(this);
            pLayout->setContentsMargins(12, 12, 12, 12);
            pLayout->setSpacing(10);

            CLabel* pBadge = new CLabel(card.qsBadge, this);
            pBadge->setFixedSize(36, 36);
            pBadge->setAlignment(Qt::AlignCenter);
            pBadge->setStyleSheet(QStringLiteral(
                "font-size: 16px; font-weight: bold; color: %1;"
                "  background-color: %2; border-radius: 18px; border: none;")
                .arg(TK_CLR(CLR_TXT_InvertNormal).name())
                .arg(TK_CLR(CLR_PrimaryNormal).name()));

            QVBoxLayout* pTextLayout = new QVBoxLayout();
            pTextLayout->setSpacing(4);

            CLabel* pTitle = new CLabel(card.qsTitle, this);
            pTitle->setStyleSheet(QStringLiteral(
                "font-size: 14px; font-weight: bold; color: %1; background: transparent; border: none;")
                .arg(TK_CLR(CLR_PrimaryNormal).name()));

            CLabel* pDesc = new CLabel(card.qsDesc, this);
            pDesc->setWordWrap(false);
            pDesc->setStyleSheet(QStringLiteral(
                "font-size: 12px; color: %1; background: transparent; border: none;")
                .arg(TK_CLR(CLR_TXT_DetailsNormal).name()));

            pTextLayout->addWidget(pTitle);
            pTextLayout->addWidget(pDesc);

            pLayout->addWidget(pBadge, 0, Qt::AlignTop);
            pLayout->addLayout(pTextLayout);

            // 清除 CLabel 自动设置的 tooltip
            pBadge->setToolTip(QString());
            pTitle->setToolTip(QString());
            pDesc->setToolTip(QString());

            applyCardStyle(false);
        }

        boost::function<void(r_int32)> m_fnClicked;

    protected:
        void enterEvent(QEnterEvent*) override { m_bHover = true; applyCardStyle(true); }
        void leaveEvent(QEvent*) override { m_bHover = false; applyCardStyle(false); }
        void mousePressEvent(QMouseEvent*) override
        {
            if (m_fnClicked) m_fnClicked(m_nActionID);
        }

    private:
        void applyCardStyle(bool bHover)
        {
            if (bHover)
                setStyleSheet(QStringLiteral(
                    "QWidget#welcome_card { background-color: %1; border: 1px solid %2; border-radius: 10px; }")
                    .arg(TK_CLR(CLR_BasicHover).name(), TK_CLR(CLR_PrimaryNormal).name()));
            else
                setStyleSheet(QStringLiteral(
                    "QWidget#welcome_card { background-color: %1; border: 1px solid %2; border-radius: 10px; }")
                    .arg(TK_CLR(CLR_BasicBase).name(), TK_CLR(CLR_BasicBorder).name()));
        }

        r_int32 m_nActionID;
        bool    m_bHover;
    };

    // ── 回复按钮 ID ──────────────────────────────────────────────
    static constexpr r_int32 ID_BTN_STOCK_SELECT = 9401;
    static constexpr r_int32 ID_BTN_COPY          = 9402;
    static constexpr r_int32 ID_BTN_RETRY         = 9403;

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
            "QScrollArea#ai_scroll_area QScrollBar:vertical { background: %1; width: 8px; margin: 0; }"
            "QScrollArea#ai_scroll_area QScrollBar::handle:vertical { background: %2; border-radius: 4px; min-height: 30px; }"
            "QScrollArea#ai_scroll_area QScrollBar::handle:vertical:hover { background: %3; }"
            "QScrollArea#ai_scroll_area QScrollBar::add-line:vertical,"
            "QScrollArea#ai_scroll_area QScrollBar::sub-line:vertical { height: 0; }"
            "QWidget#ai_scroll_content { background-color: transparent; }"
        ).arg(qsWidget, qsScroll, clrBasicBd.darker(120).name());
    }

    // ── 左侧导航点（定位每条提问）──────────────────────────────────
    class CAiNavDots : public QWidget
    {
    public:
        CAiNavDots(QWidget* pParent)
            : QWidget(pParent), m_nDotCount(0), m_nActiveDot(-1)
        {
            setFixedWidth(16);
            setCursor(Qt::PointingHandCursor);
            setAttribute(Qt::WA_StyledBackground, false);
        }

        void setDotCount(int nCount) { m_nDotCount = nCount; update(); }
        void setActiveDot(int nIdx) { m_nActiveDot = nIdx; update(); }

        boost::function<void(r_int32)> m_fnDotClicked;

    protected:
        void paintEvent(QPaintEvent*) override
        {
            if (m_nDotCount <= 0) return;
            QPainter p(this);
            p.setRenderHint(QPainter::Antialiasing);
            int nY = 24;
            int nSpacing = qMax(24, (height() - 48) / qMax(1, m_nDotCount));
            QColor clrActive = TK_CLR(CLR_PrimaryNormal);
            QColor clrNormal = TK_CLR(CLR_BasicBorder);
            for (int i = 0; i < m_nDotCount; ++i)
            {
                bool bActive = (i == m_nActiveDot);
                p.setBrush(bActive ? clrActive : clrNormal);
                p.setPen(Qt::NoPen);
                int nR = bActive ? 4 : 3;
                p.drawEllipse(8 - nR, nY - nR, nR * 2, nR * 2);
                nY += nSpacing;
            }
        }

        void mousePressEvent(QMouseEvent* e) override
        {
            if (e->button() != Qt::LeftButton || m_nDotCount <= 0) return;
            int nSpacing = qMax(24, (height() - 48) / qMax(1, m_nDotCount));
            int nY = 24;
            for (int i = 0; i < m_nDotCount; ++i)
            {
                QRect dotRect(2, nY - 8, 12, 16);
                if (dotRect.contains(e->pos()))
                {
                    if (m_fnDotClicked) m_fnDotClicked(i);
                    return;
                }
                nY += nSpacing;
            }
        }

    private:
        int m_nDotCount;
        int m_nActiveDot;
    };

    // ── 消息模型 ──────────────────────────────────
    struct AiMessage
    {
        int         role = AI_ROLE_ASSISTANT;
        QString     text;
        QString     thinking;
        QDateTime   time;
        QWidget*    widget = nullptr;
    };

    // ── 错误消息常量 ──────────────────────────────────
    static const QString QS_AI_ERROR = QStringLiteral(
        "⚠ 连接失败，无法获取回复。\n\n"
        "可能原因：\n"
        "• Auto 模式下未配置 API Key，且本地 Ollama 未运行\n"
        "• 网络连接异常\n\n"
        "请点击「设置」配置 API Key，或安装运行 Ollama。");

    // ── 统一 AI 头像创建 ──────────────────────────────────
    static CLabel* createAiAvatar(QWidget* parent)
    {
        CLabel* pAvatar = new CLabel(QStringLiteral("AI"), parent);
        pAvatar->setFixedSize(28, 28);
        pAvatar->setAlignment(Qt::AlignCenter);
        pAvatar->setStyleSheet(QStringLiteral(
            "font-size: 11px; font-weight: bold; color: %1;"
            "  background-color: %2; border-radius: 14px; border: none;")
            .arg(TK_CLR(CLR_TXT_InvertNormal).name())
            .arg(TK_CLR(CLR_PrimaryNormal).name()));
        return pAvatar;
    }

    // ── SVG 图标路径 ──────────────────────────────────
    static const QString SVG_COPY    = QStringLiteral(":/iconfont/image/svg/Common/tk_img_common_copy.svg");
    static const QString SVG_REFRESH = QStringLiteral(":/iconfont/image/svg/Common/tk_img_common_refresh.svg");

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
            , m_pStreamWrapper(nullptr)
            , m_pStreamContentCol(nullptr)
            , m_pStreamButtonLayout(nullptr)
            , m_pWelcomeWidget(nullptr)
            , m_bWelcomeShown(false)
            , m_pThinkingWidget(nullptr)
            , m_pNavDots(nullptr)
        {}

        CAiChatWidget*          impl;
        IAiWidgetObserver*      m_pObserver;
        QVBoxLayout*            m_pMainLayout;
        CAiModelBar*            m_pModelBar;
        CScrollArea*            m_pScrollArea;
        QWidget*                m_pScrollContent;
        QVBoxLayout*            m_pMessagesLayout;
        CAiPromptInput*         m_pPromptInput;
        CAiStreamLabel*         m_pCurrentStreamLabel;
        QWidget*                m_pStreamWrapper;
        QWidget*                m_pStreamContentCol;
        QHBoxLayout*            m_pStreamButtonLayout;
        QWidget*                m_pWelcomeWidget;
        bool                    m_bWelcomeShown;
        QWidget*                m_pThinkingWidget;
        QList<AiMessage>        m_vMessages;
        CAiNavDots*             m_pNavDots;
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
        impl->m_pScrollArea = new CScrollArea(this);
        impl->m_pScrollArea->setObjectName("ai_scroll_area");
        impl->m_pScrollArea->setWidgetResizable(true);
        impl->m_pScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        impl->m_pScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        impl->m_pScrollArea->verticalScrollBar()->setSingleStep(30);
        impl->m_pScrollArea->setFrameShape(QFrame::NoFrame);

        impl->m_pScrollContent = new QWidget();
        impl->m_pScrollContent->setObjectName("ai_scroll_content");
        impl->m_pMessagesLayout = new QVBoxLayout(impl->m_pScrollContent);
        impl->m_pMessagesLayout->setContentsMargins(16, 16, 16, 40);
        impl->m_pMessagesLayout->setSpacing(12);
        impl->m_pMessagesLayout->addStretch(1);

        impl->m_pScrollArea->setWidget(impl->m_pScrollContent);

        // Navigation dots (left side)
        impl->m_pNavDots = new CAiNavDots(this);
        impl->m_pNavDots->m_fnDotClicked = [this](int nIdx) {
            if (!impl) return;
            int nUserIdx = 0;
            for (const AiMessage& msg : impl->m_vMessages)
            {
                if (msg.role == AI_ROLE_USER)
                {
                    if (nUserIdx == nIdx && msg.widget)
                    {
                        impl->m_pScrollArea->ensureWidgetVisible(msg.widget, 0, 50);
                        return;
                    }
                    nUserIdx++;
                }
            }
        };

        // Chat area: nav dots + scroll area side by side
        QHBoxLayout* pChatAreaLayout = new QHBoxLayout();
        pChatAreaLayout->setContentsMargins(0, 0, 0, 0);
        pChatAreaLayout->setSpacing(0);
        pChatAreaLayout->addWidget(impl->m_pNavDots);
        pChatAreaLayout->addWidget(impl->m_pScrollArea, 1);

        // Prompt input area
        impl->m_pPromptInput = new CAiPromptInput(this);

        impl->m_pMainLayout->addWidget(impl->m_pModelBar);
        impl->m_pMainLayout->addLayout(pChatAreaLayout, 1);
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
        connect(impl->m_pModelBar, &CAiModelBar::customModelDeleted,
                this, &CAiChatWidget::onCustomModelDeleted);
        connect(impl->m_pModelBar, &CAiModelBar::editCustomModel,
                this, &CAiChatWidget::onEditCustomModel);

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
        pWelcome->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
        QVBoxLayout* pLayout = new QVBoxLayout(pWelcome);
        pLayout->setContentsMargins(8, 36, 8, 24);
        pLayout->setSpacing(14);
        pLayout->setAlignment(Qt::AlignHCenter);

        // AI icon - larger with ring border
        CLabel* pIcon = new CLabel(QStringLiteral("AI"), pWelcome);
        pIcon->setAlignment(Qt::AlignCenter);
        pIcon->setFixedSize(56, 56);
        pIcon->setStyleSheet(QStringLiteral(
            "font-size: 20px; font-weight: bold; color: %1;"
            "  background-color: %2; border-radius: 28px; border: 2px solid %3;")
            .arg(TK_CLR(CLR_TXT_InvertNormal).name())
            .arg(TK_CLR(CLR_PrimaryNormal).name())
            .arg(TK_CLR(CLR_PrimaryHover).name()));
        pLayout->addWidget(pIcon, 0, Qt::AlignCenter);

        // 从 observer 获取欢迎页配置
        SAiWelcomeConfig sCfg;
        if (impl->m_pObserver)
            sCfg = impl->m_pObserver->welcomeConfig();

        // Title
        CLabel* pTitle = new CLabel(sCfg.qsTitle, pWelcome);
        pTitle->setAlignment(Qt::AlignCenter);
        pTitle->setStyleSheet(QStringLiteral(
            "font-size: 22px; font-weight: bold; color: %1; background: transparent; border: none;")
            .arg(TK_CLR(CLR_TXT_Normal).name()));
        pLayout->addWidget(pTitle);

        // Subtitle
        CLabel* pSub = new CLabel(sCfg.qsSubtitle, pWelcome);
        pSub->setAlignment(Qt::AlignCenter);
        pSub->setWordWrap(true);
        pSub->setStyleSheet(QStringLiteral(
            "font-size: 13px; color: %1; background: transparent; border: none;")
            .arg(TK_CLR(CLR_TXT_DetailsNormal).name()));
        pLayout->addWidget(pSub);

        pLayout->addSpacing(12);

        // Feature cards grid (3 columns)
        QGridLayout* pGrid = new QGridLayout();
        pGrid->setSpacing(8);
        int nCardCount = sCfg.vCards.size();
        for (int i = 0; i < nCardCount; ++i)
        {
            const SAiWelcomeCard& card = sCfg.vCards[i];
            CWelcomeCard* pCard = new CWelcomeCard(card, pWelcome);
            pGrid->addWidget(pCard, i / 3, i % 3);

            pCard->m_fnClicked = [this](r_int32 nActionID) {
                onWelcomeAction(nActionID);
            };
        }
        pLayout->addLayout(pGrid);

        // 清除欢迎页所有子控件的 tooltip（CLabel 构造函数会自动设置）
        for (QWidget* pChild : pWelcome->findChildren<QWidget*>())
            pChild->setToolTip(QString());

        impl->m_pWelcomeWidget = pWelcome;
        impl->m_pMessagesLayout->insertWidget(0, pWelcome);
        impl->m_bWelcomeShown = true;
        // 欢迎页滚到顶部
        if (impl->m_pScrollArea)
            impl->m_pScrollArea->verticalScrollBar()->setValue(0);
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

        CLabel* pAvatar = createAiAvatar(pThink);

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

        scrollToBottom();
    }

    void CAiChatWidget::hideThinking()
    {
        if (!impl || !impl->m_pThinkingWidget)
            return;
        impl->m_pMessagesLayout->removeWidget(impl->m_pThinkingWidget);
        delete impl->m_pThinkingWidget;
        impl->m_pThinkingWidget = nullptr;
    }

    void CAiChatWidget::scrollToBottom(bool bForce)
    {
        if (!impl || !impl->m_pScrollArea)
            return;
        QScrollBar* pVBar = impl->m_pScrollArea->verticalScrollBar();
        bool bNearBottom = bForce || pVBar->value() >= pVBar->maximum() - 50;
        if (!bNearBottom)
            return;
        // 延迟到下一轮事件循环：等布局完成后再滚动，否则 maximum 还是旧值
        QTimer::singleShot(0, this, [this]() {
            if (impl && impl->m_pScrollArea && impl->m_pScrollContent)
            {
                // 强制布局重算，确保 maximum 反映最新内容高度
                impl->m_pScrollContent->layout()->activate();
                QScrollBar* pVBar2 = impl->m_pScrollArea->verticalScrollBar();
                if (pVBar2->maximum() > 0)
                    pVBar2->setValue(pVBar2->maximum());
            }
        });
        // 二次延迟：markdown 高度变化可能在第一次 singleShot 之后才生效
        if (bForce)
        {
            QTimer::singleShot(50, this, [this]() {
                if (impl && impl->m_pScrollArea && impl->m_pScrollContent)
                {
                    impl->m_pScrollContent->layout()->activate();
                    QScrollBar* pVBar2 = impl->m_pScrollArea->verticalScrollBar();
                    if (pVBar2->maximum() > 0)
                        pVBar2->setValue(pVBar2->maximum());
                }
            });
        }
    }

    void CAiChatWidget::retryLastMessage()
    {
        if (!impl || !impl->m_pObserver)
            return;
        for (int i = impl->m_vMessages.size() - 1; i >= 0; --i)
        {
            if (impl->m_vMessages[i].role == AI_ROLE_USER)
            {
                QString qsLastUser = impl->m_vMessages[i].text;
                hideWelcome();
                hideThinking();
                CAiUserBubble* pRetry = new CAiUserBubble(qsLastUser, this);
                impl->m_pMessagesLayout->insertWidget(
                    impl->m_pMessagesLayout->count() - 1, pRetry);
                impl->m_vMessages.append({AI_ROLE_USER, qsLastUser, QString(),
                    QDateTime::currentDateTime(), pRetry});
                // 更新 nav dots: 统计用户消息数
                int nUserCount = 0;
                for (const AiMessage& m : impl->m_vMessages)
                    if (m.role == AI_ROLE_USER) nUserCount++;
                impl->m_pNavDots->setDotCount(nUserCount);
                scrollToBottom(true);
                showThinking();
                if (impl->m_pPromptInput)
                    impl->m_pPromptInput->setStreaming(true);
                impl->m_pObserver->onAiUserMessage(qsLastUser);
                return;
            }
        }
    }

    void CAiChatWidget::onWelcomeAction(r_int32 nActionID)
    {
        hideWelcome();
        onQuickAction(nActionID, QString());
        // 与 onSendClicked 保持一致：显示思考指示器 + 禁用输入框
        hideThinking();
        showThinking();
        if (impl && impl->m_pPromptInput)
            impl->m_pPromptInput->setStreaming(true);
    }

    void CAiChatWidget::setObserver(IAiWidgetObserver* pObserver)
    {
        if (!impl)
            return;
        impl->m_pObserver = pObserver;

        // observer 设置后刷新欢迎页（构造函数里的 showWelcome 此时 observer 还没就绪）
        if (pObserver && impl->m_bWelcomeShown)
        {
            hideWelcome();
            showWelcome();
        }
    }

    void CAiChatWidget::appendUserMessage(const QString& qsText)
    {
        if (!impl)
            return;
        hideWelcome();
        CAiUserBubble* pBubble = new CAiUserBubble(qsText, this);
        impl->m_pMessagesLayout->insertWidget(
            impl->m_pMessagesLayout->count() - 1, pBubble);
        impl->m_vMessages.append({AI_ROLE_USER, qsText, QString(),
            QDateTime::currentDateTime(), pBubble});
        // 更新 nav dots: 统计用户消息数
        int nUserCount = 0;
        for (const AiMessage& m : impl->m_vMessages)
            if (m.role == AI_ROLE_USER) nUserCount++;
        impl->m_pNavDots->setDotCount(nUserCount);
        scrollToBottom(true);
    }

    void CAiChatWidget::appendAssistantMessage(const QString& qsText)
    {
        if (!impl)
            return;
        hideWelcome();
        hideThinking();
        CAiAssistantBubble* pBubble = new CAiAssistantBubble(qsText, this);
        connect(pBubble, &CAiAssistantBubble::retryRequested, this, [this](const QString&) {
            retryLastMessage();
        });
        connect(pBubble, &CAiAssistantBubble::stockCodeClicked, this, [this](const QString& qsCode) {
            if (impl && impl->m_pObserver)
                impl->m_pObserver->onAiCardAction(tkb::AI_CARD_ACTION_VIEW_CHART, qsCode);
        });
        impl->m_pMessagesLayout->insertWidget(
            impl->m_pMessagesLayout->count() - 1, pBubble);
        impl->m_vMessages.append({AI_ROLE_ASSISTANT, qsText, QString(),
            QDateTime::currentDateTime(), pBubble});
        scrollToBottom();
    }

    void CAiChatWidget::appendStockSelectCard(const QList<SAiStockItem>& vStocks)
    {
        if (!impl || vStocks.isEmpty())
            return;

        // 选股结果入口按钮 — 添加到当前回复的按钮行 (不创建新消息)
        if (!impl->m_pStreamWrapper)
            return;  // 流式 wrapper 已销毁, 不创建孤儿按钮
        CPushButton* pBtn = new CPushButton(ID_BTN_STOCK_SELECT, impl->m_pStreamWrapper);
        pBtn->setObjectName("ai_stock_btn");
        pBtn->setText(QStringLiteral("📊 查看选股结果（%1只）").arg(vStocks.size()));
        pBtn->setCursor(Qt::PointingHandCursor);
        pBtn->setFixedHeight(24);

        pBtn->setStyleSheet(QStringLiteral(
            "QPushButton#ai_stock_btn { background: transparent; border: none; border-radius: 4px;"
            "  color: %1; font-size: 11px; font-weight: bold; padding: 2px 0; }"
            "QPushButton#ai_stock_btn:hover { color: %2; }")
            .arg(CLR_STOCK_BTN_TEXT, CLR_STOCK_BTN_HOVER));

        connect(pBtn, &CPushButton::clicked, this, [this, vStocks]() {
            CAiStockSelectDialog* pDlg = new CAiStockSelectDialog(this);
            pDlg->setAttribute(Qt::WA_DeleteOnClose);
            pDlg->setStocks(vStocks);

            connect(pDlg, &CAiStockSelectDialog::stockDoubleClicked, this, [this, pDlg](const QString& qsCode) {
                if (impl && impl->m_pObserver)
                    impl->m_pObserver->onAiCardAction(tkb::AI_CARD_ACTION_VIEW_CHART, qsCode);
                pDlg->close();
            });

            pDlg->show();
        });

        // 放到按钮行的上一行 (独立一行, 在复制/重试之上)
        if (impl->m_pStreamContentCol)
        {
            QVBoxLayout* pColLayout = qobject_cast<QVBoxLayout*>(impl->m_pStreamContentCol->layout());
            if (pColLayout)
            {
                // 按钮行在 index 1, 插入到 index 1 使选股按钮在按钮行之上
                pColLayout->insertWidget(1, pBtn, 0, Qt::AlignLeft);
                // 加一点间距
                pColLayout->insertSpacing(2, 2);
            }
        }
        scrollToBottom();
    }

    void CAiChatWidget::appendAiStreamChunk(const QString& qsChunk)
    {
        if (!impl)
            return;

        if (!impl->m_pCurrentStreamLabel)
        {
            // 首次收到 chunk：隐藏欢迎页和思考指示器
            hideWelcome();
            hideThinking();

            // 创建带 AI 头像的流式输出容器
            impl->m_pStreamWrapper = new QWidget(this);
            QHBoxLayout* pStreamLayout = new QHBoxLayout(impl->m_pStreamWrapper);
            pStreamLayout->setContentsMargins(10, 6, 10, 6);
            pStreamLayout->setSpacing(10);

            CLabel* pAvatar = createAiAvatar(impl->m_pStreamWrapper);

            impl->m_pCurrentStreamLabel = new CAiStreamLabel(impl->m_pStreamWrapper);

            // 股票代码点击 → 转发给 observer
            connect(impl->m_pCurrentStreamLabel, &CAiStreamLabel::stockCodeClicked,
                this, [this](const QString& qsCode) {
                if (impl && impl->m_pObserver)
                    impl->m_pObserver->onAiCardAction(tkb::AI_CARD_ACTION_VIEW_CHART, qsCode);
            });

            // flush 时批量滚动到底部 (替代每 chunk 滚动)
            connect(impl->m_pCurrentStreamLabel, &CAiStreamLabel::flushed,
                this, [this]() { scrollToBottom(true); });

            // 内容列：stream label + 按钮行（按钮在 finishAiStream 时填充）
            impl->m_pStreamContentCol = new QWidget(impl->m_pStreamWrapper);
            QVBoxLayout* pContentColLayout = new QVBoxLayout(impl->m_pStreamContentCol);
            pContentColLayout->setContentsMargins(0, 0, 0, 0);
            pContentColLayout->setSpacing(4);
            pContentColLayout->addWidget(impl->m_pCurrentStreamLabel);

            // 预留按钮行（空布局，finishAiStream 时添加按钮）
            impl->m_pStreamButtonLayout = new QHBoxLayout();
            impl->m_pStreamButtonLayout->setContentsMargins(0, 0, 0, 0);
            impl->m_pStreamButtonLayout->setSpacing(8);
            pContentColLayout->addLayout(impl->m_pStreamButtonLayout);

            // Avatar with top offset to align with first line
            QVBoxLayout* pAvatarCol = new QVBoxLayout();
            pAvatarCol->setContentsMargins(0, 0, 0, 0);
            pAvatarCol->setSpacing(0);
            pAvatarCol->addSpacerItem(new QSpacerItem(0, 14, QSizePolicy::Fixed, QSizePolicy::Fixed));
            pAvatarCol->addWidget(pAvatar);
            pAvatarCol->addStretch();

            pStreamLayout->addLayout(pAvatarCol);
            pStreamLayout->addWidget(impl->m_pStreamContentCol, 100);
            pStreamLayout->addStretch();

            impl->m_pMessagesLayout->insertWidget(
                impl->m_pMessagesLayout->count() - 1, impl->m_pStreamWrapper);
            if (impl->m_pPromptInput)
                impl->m_pPromptInput->setStreaming(true);
        }

        impl->m_pCurrentStreamLabel->appendChunk(qsChunk);
    }

    void CAiChatWidget::finishAiStream()
    {
        if (!impl)
            return;
        hideThinking();

        if (impl->m_pCurrentStreamLabel)
        {
            impl->m_pCurrentStreamLabel->finish();

            QString qsResponse = impl->m_pCurrentStreamLabel->responseText();
            QString qsThinking = impl->m_pCurrentStreamLabel->thinkingText();

            if (!qsResponse.isEmpty() || !qsThinking.isEmpty())
            {
                // 正常完成：在 stream wrapper 上添加按钮，不销毁重建
                // 添加复制 + 重试按钮到预留的按钮行
                CPushButton* pCopyBtn = new CPushButton(ID_BTN_COPY, impl->m_pStreamWrapper);
                pCopyBtn->setObjectName("ai_copy_btn");
                pCopyBtn->setText(QStringLiteral("复制"));
                pCopyBtn->setCursor(Qt::PointingHandCursor);
                pCopyBtn->setFixedHeight(24);
                {
                    const QPixmap* pix = TK_SVG_PIXMAP(SVG_COPY, CLR_TXT_DetailsNormal);
                    if (pix && !pix->isNull())
                    {
                        pCopyBtn->setIcon(QIcon(pix->scaled(14, 14, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
                        pCopyBtn->setIconSize(QSize(14, 14));
                    }
                }

                CPushButton* pRetryBtn = new CPushButton(ID_BTN_RETRY, impl->m_pStreamWrapper);
                pRetryBtn->setObjectName("ai_retry_btn");
                pRetryBtn->setText(QStringLiteral("重试"));
                pRetryBtn->setCursor(Qt::PointingHandCursor);
                pRetryBtn->setFixedHeight(24);
                {
                    const QPixmap* pix = TK_SVG_PIXMAP(SVG_REFRESH, CLR_TXT_DetailsNormal);
                    if (pix && !pix->isNull())
                    {
                        pRetryBtn->setIcon(QIcon(pix->scaled(14, 14, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
                        pRetryBtn->setIconSize(QSize(14, 14));
                    }
                }

                impl->m_pStreamButtonLayout->addWidget(pCopyBtn);
                impl->m_pStreamButtonLayout->addWidget(pRetryBtn);
                impl->m_pStreamButtonLayout->addStretch();

                // 按钮样式（与 CAiAssistantBubble 一致）
                QColor clrDetails = TK_CLR(CLR_TXT_DetailsNormal);
                QColor clrHoverBg = TK_CLR(CLR_BasicHover);
                QColor clrPrimary = TK_CLR(CLR_PrimaryNormal);
                QString qsBtnStyle = QString(
                    "QPushButton#ai_copy_btn, QPushButton#ai_retry_btn {"
                    "  background: transparent; border: none; border-radius: 4px;"
                    "  color: %1; font-size: 11px; padding: 2px 8px; }"
                    "QPushButton#ai_copy_btn:hover, QPushButton#ai_retry_btn:hover {"
                    "  background: %2; color: %3; }"
                    "QPushButton#ai_copy_btn:pressed, QPushButton#ai_retry_btn:pressed {"
                    "  background: %3; color: white; }")
                    .arg(clrDetails.name(), clrHoverBg.name(), clrPrimary.name());
                pCopyBtn->setStyleSheet(qsBtnStyle);
                pRetryBtn->setStyleSheet(qsBtnStyle);

                // 连接按钮信号
                QString qsResponseCopy = qsResponse;
                connect(pCopyBtn, &QAbstractButton::clicked, impl->m_pStreamWrapper, [qsResponseCopy]() {
                    QGuiApplication::clipboard()->setText(qsResponseCopy);
                });
                connect(pRetryBtn, &QAbstractButton::clicked, impl->m_pStreamWrapper, [this]() {
                    retryLastMessage();
                });

                // 记录到消息模型
                impl->m_vMessages.append({AI_ROLE_ASSISTANT, qsResponse, qsThinking,
                    QDateTime::currentDateTime(), impl->m_pStreamWrapper});
            }
            else
            {
                // 流式请求完成但无内容 — 销毁 stream wrapper，显示错误
                impl->m_pMessagesLayout->removeWidget(impl->m_pStreamWrapper);
                impl->m_pStreamWrapper->deleteLater();
                impl->m_pStreamWrapper = nullptr;
                impl->m_pStreamContentCol = nullptr;
                impl->m_pStreamButtonLayout = nullptr;

                CAiAssistantBubble* pBubble = new CAiAssistantBubble(QS_AI_ERROR, this);
                connect(pBubble, &CAiAssistantBubble::retryRequested, this, [this](const QString&) {
                    retryLastMessage();
                });
                connect(pBubble, &CAiAssistantBubble::stockCodeClicked, this, [this](const QString& qsCode) {
                    if (impl && impl->m_pObserver)
                        impl->m_pObserver->onAiCardAction(tkb::AI_CARD_ACTION_VIEW_CHART, qsCode);
                });
                impl->m_pMessagesLayout->insertWidget(
                    impl->m_pMessagesLayout->count() - 1, pBubble);
                impl->m_vMessages.append({AI_ROLE_ASSISTANT, QS_AI_ERROR, QString(),
                    QDateTime::currentDateTime(), pBubble});
            }

            // 清除流式状态 (widget 保留在布局中, 指针保留供 appendStockSelectCard 使用)
            // 下次 appendAiStreamChunk 时会重建全部指针
            impl->m_pCurrentStreamLabel = nullptr;
        }
        else
        {
            // 没有收到任何 chunk — 连接完全失败
            CAiAssistantBubble* pBubble = new CAiAssistantBubble(QS_AI_ERROR, this);
            connect(pBubble, &CAiAssistantBubble::retryRequested, this, [this](const QString&) {
                retryLastMessage();
            });
            connect(pBubble, &CAiAssistantBubble::stockCodeClicked, this, [this](const QString& qsCode) {
                if (impl && impl->m_pObserver)
                    impl->m_pObserver->onAiCardAction(tkb::AI_CARD_ACTION_VIEW_CHART, qsCode);
            });
            impl->m_pMessagesLayout->insertWidget(
                impl->m_pMessagesLayout->count() - 1, pBubble);
            impl->m_vMessages.append({AI_ROLE_ASSISTANT, QS_AI_ERROR, QString(),
                QDateTime::currentDateTime(), pBubble});
        }

        if (impl->m_pPromptInput)
            impl->m_pPromptInput->setStreaming(false);

        scrollToBottom(true);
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

        scrollToBottom();
    }

    void CAiChatWidget::clearMessages()
    {
        if (!impl)
            return;

        while (impl->m_pMessagesLayout->count() > 1)
        {
            QLayoutItem* pItem = impl->m_pMessagesLayout->takeAt(0);
            if (pItem->widget())
            {
                QWidget* pWidget = pItem->widget();
                safeDeletePtr(pWidget);
            }
            safeDeletePtr(pItem);
        }

        impl->m_pCurrentStreamLabel = nullptr;
        impl->m_pStreamWrapper = nullptr;
        impl->m_pStreamContentCol = nullptr;
        impl->m_pStreamButtonLayout = nullptr;
        impl->m_bWelcomeShown = false;
        impl->m_pWelcomeWidget = nullptr;
        impl->m_pThinkingWidget = nullptr;
        impl->m_vMessages.clear();
        impl->m_pNavDots->setDotCount(0);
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

    void CAiChatWidget::setCustomModelDisplayName(const QString& qsName)
    {
        if (!impl || !impl->m_pModelBar)
            return;
        impl->m_pModelBar->setCustomModelDisplayName(qsName);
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

        // 1. 清空输入框
        impl->m_pPromptInput->clear();

        // 2. 同步创建用户气泡 + 思考指示器（都是轻量操作，立即显示）
        appendUserMessage(qsText);
        hideThinking();
        showThinking();

        // 3. 启动引擎（内部异步发起 HTTP 请求，立即返回）
        impl->m_pPromptInput->setStreaming(true);
        impl->m_pObserver->onAiUserMessage(qsText);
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

    void CAiChatWidget::onCustomModelDeleted()
    {
        if (!impl || !impl->m_pObserver)
            return;
        impl->m_pObserver->onAiCustomModelDeleted();
    }

    void CAiChatWidget::onEditCustomModel()
    {
        if (!impl || !impl->m_pObserver)
            return;
        impl->m_pObserver->onAiEditCustomModel();
    }

    void CAiChatWidget::onQuickAction(r_int32 nActionID, const QString& qsParam)
    {
        if (!impl || !impl->m_pObserver)
            return;
        impl->m_pObserver->onAiQuickAction(nActionID, qsParam);
    }
}
