#include "CAiSuggestionCard.h"
#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <UiResource/CThemeManager.h>

namespace tkb
{
    class CAiSuggestionCardPrivate
    {
    public:
        CAiSuggestionCardPrivate(CAiSuggestionCard* _this)
            : impl(_this)
            , m_pMainLayout(nullptr)
            , m_pHeaderLayout(nullptr)
            , m_pIconLabel(nullptr)
            , m_pTitleLabel(nullptr)
            , m_pDescLabel(nullptr)
            , m_pActionButton(nullptr)
            , m_nActionID(AI_CARD_ACTION_NONE)
        {}

        CAiSuggestionCard*     impl;
        QVBoxLayout*           m_pMainLayout;
        QHBoxLayout*           m_pHeaderLayout;
        CLabel*                m_pIconLabel;
        CLabel*                m_pTitleLabel;
        CLabel*                m_pDescLabel;
        CPushButton*           m_pActionButton;
        r_int32                m_nActionID;
        QString                m_qsParam;
    };

    static QString actionIcon(r_int32 nActionID)
    {
        switch (nActionID)
        {
        case AI_CARD_ACTION_BUY:               return QStringLiteral("买");
        case AI_CARD_ACTION_SELL:              return QStringLiteral("卖");
        case AI_CARD_ACTION_VIEW_CHART:        return QStringLiteral("图");
        case AI_CARD_ACTION_VIEW_NEWS:         return QStringLiteral("闻");
        case AI_CARD_ACTION_GENERATE_STRATEGY: return QStringLiteral("策");
        case AI_CARD_ACTION_SET_ALERT:         return QStringLiteral("警");
        case AI_CARD_ACTION_BACKTEST:          return QStringLiteral("测");
        case AI_CARD_ACTION_VIEW_POSITION:     return QStringLiteral("仓");
        case AI_CARD_ACTION_STOCK_SCREEN:      return QStringLiteral("选");
        default:                               return QStringLiteral("议");
        }
    }

    static QString actionButtonText(r_int32 nActionID)
    {
        switch (nActionID)
        {
        case AI_CARD_ACTION_BUY:               return QStringLiteral("买入");
        case AI_CARD_ACTION_SELL:              return QStringLiteral("卖出");
        case AI_CARD_ACTION_VIEW_CHART:        return QStringLiteral("查看图表");
        case AI_CARD_ACTION_VIEW_NEWS:         return QStringLiteral("查看资讯");
        case AI_CARD_ACTION_GENERATE_STRATEGY: return QStringLiteral("生成策略");
        case AI_CARD_ACTION_SET_ALERT:         return QStringLiteral("设置预警");
        case AI_CARD_ACTION_BACKTEST:          return QStringLiteral("开始回测");
        case AI_CARD_ACTION_VIEW_POSITION:     return QStringLiteral("查看持仓");
        case AI_CARD_ACTION_STOCK_SCREEN:      return QStringLiteral("筛选标的");
        default:                               return QStringLiteral("执行");
        }
    }

    CAiSuggestionCard::CAiSuggestionCard(const QString& qsTitle,
                                         const QString& qsDesc,
                                         r_int32 nActionID,
                                         const QString& qsParam,
                                         QWidget* pParent)
        : CWidget("ai_suggestion_card", pParent)
    {
        impl = boost::make_shared<CAiSuggestionCardPrivate>(this);
        impl->m_nActionID = nActionID;
        impl->m_qsParam = qsParam;

        impl->m_pMainLayout = new QVBoxLayout(this);
        impl->m_pMainLayout->setContentsMargins(16, 14, 16, 14);
        impl->m_pMainLayout->setSpacing(8);

        // Header row: icon + title
        impl->m_pHeaderLayout = new QHBoxLayout();
        impl->m_pHeaderLayout->setSpacing(10);
        impl->m_pHeaderLayout->setContentsMargins(0, 0, 0, 0);

        impl->m_pIconLabel = new CLabel(actionIcon(nActionID), this);
        impl->m_pIconLabel->setFixedSize(32, 32);
        impl->m_pIconLabel->setAlignment(Qt::AlignCenter);

        impl->m_pTitleLabel = new CLabel(qsTitle, this);

        impl->m_pHeaderLayout->addWidget(impl->m_pIconLabel);
        impl->m_pHeaderLayout->addWidget(impl->m_pTitleLabel);
        impl->m_pHeaderLayout->addStretch();

        impl->m_pDescLabel = new CLabel(qsDesc, this);
        impl->m_pDescLabel->setWordWrap(true);

        impl->m_pActionButton = new CPushButton(nActionID, this);
        impl->m_pActionButton->setText(actionButtonText(nActionID));
        impl->m_pActionButton->setObjectName("ai_action_btn");
        impl->m_pActionButton->setCursor(Qt::PointingHandCursor);

        impl->m_pMainLayout->addLayout(impl->m_pHeaderLayout);
        impl->m_pMainLayout->addWidget(impl->m_pDescLabel);
        impl->m_pMainLayout->addWidget(impl->m_pActionButton, 0, Qt::AlignRight);

        applyThemeStyle();

        connect(impl->m_pActionButton, &QPushButton::clicked, this, [this]() {
            emit actionTriggered(impl->m_nActionID, impl->m_qsParam);
        });
    }

    CAiSuggestionCard::~CAiSuggestionCard()
    {
    }

    void CAiSuggestionCard::applyThemeStyle()
    {
        // Determine card border color based on action type
        QColor borderColor;
        switch (impl->m_nActionID)
        {
        case AI_CARD_ACTION_BUY:
            borderColor = TK_CLR(CLR_Price_Up);
            break;
        case AI_CARD_ACTION_SELL:
            borderColor = TK_CLR(CLR_Price_Down);
            break;
        case AI_CARD_ACTION_SET_ALERT:
        case AI_CARD_ACTION_BACKTEST:
            borderColor = TK_CLR(CLR_PrimaryNormal);
            break;
        case AI_CARD_ACTION_STOCK_SCREEN:
        case AI_CARD_ACTION_VIEW_POSITION:
            borderColor = TK_CLR(CLR_BasicBorderDeep);
            break;
        default:
            borderColor = TK_CLR(CLR_BasicBorder);
            break;
        }

        // Card frame style
        QString cardStyle = QString(
            "#ai_suggestion_card {"
            "  background-color: %1;"
            "  border: 1px solid %2;"
            "  border-radius: 10px;"
            "}"
        ).arg(TK_CLR(CLR_BasicBase).name(), borderColor.name());
        setStyleSheet(cardStyle);

        // Title label style - use action color for title
        impl->m_pTitleLabel->setStyleSheet(QString(
            "font-weight: bold; font-size: 14px; color: %1; background: transparent; border: none;"
        ).arg(borderColor.name()));

        // Description label style
        impl->m_pDescLabel->setStyleSheet(QString(
            "font-size: 12px; color: %1; background: transparent; border: none;"
        ).arg(TK_CLR(CLR_TXT_DetailsNormal).name()));

        // Icon label style - colored circular badge
        impl->m_pIconLabel->setStyleSheet(QString(
            "background-color: %1; border-radius: 16px; border: none;"
            "  color: #FFFFFF; font-size: 14px; font-weight: bold;"
        ).arg(borderColor.name()));

        // Action button style
        QColor btnNormal, btnHover, btnPress;
        switch (impl->m_nActionID)
        {
        case AI_CARD_ACTION_BUY:
            btnNormal = TK_CLR(CLR_Price_Up);
            btnHover  = TK_CLR(CLR_Price_Up);
            btnPress  = TK_CLR(CLR_Price_Up);
            break;
        case AI_CARD_ACTION_SELL:
            btnNormal = TK_CLR(CLR_Price_Down);
            btnHover  = TK_CLR(CLR_Price_Down);
            btnPress  = TK_CLR(CLR_Price_Down);
            break;
        case AI_CARD_ACTION_SET_ALERT:
        case AI_CARD_ACTION_BACKTEST:
            btnNormal = TK_CLR(CLR_PrimaryNormal);
            btnHover  = TK_CLR(CLR_PrimaryHover);
            btnPress  = TK_CLR(CLR_PrimaryPress);
            break;
        default:
            btnNormal = TK_CLR(CLR_PrimaryNormal);
            btnHover  = TK_CLR(CLR_PrimaryHover);
            btnPress  = TK_CLR(CLR_PrimaryPress);
            break;
        }

        QString btnStyle = QString(
            "#ai_action_btn {"
            "  background-color: %1;"
            "  border: none;"
            "  border-radius: 8px;"
            "  color: #FFFFFF;"
            "  font-size: 12px;"
            "  font-weight: bold;"
            "  padding: 6px 18px;"
            "}"
            "#ai_action_btn:hover { background-color: %2; }"
            "#ai_action_btn:pressed { background-color: %3; }"
        ).arg(btnNormal.name(), btnHover.name(), btnPress.name());
        impl->m_pActionButton->setStyleSheet(btnStyle);
    }

    void CAiSuggestionCard::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {
        applyThemeStyle();
    }

    void CAiSuggestionCard::paintEvent(QPaintEvent* pEvent)
    {
        CWidget::paintEvent(pEvent);
    }
}
