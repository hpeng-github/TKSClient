#include "CAiMessageBubble.h"
#include <QWidget/BaseWidget/CLabel.h>
#include <QWidget/BaseWidget/CFrame.h>
#include <QWidget/BaseWidget/CPushButton.h>
#include <UiResource/CThemeManager.h>
#include <QtWidgets/qframe.h>
#include <QtWidgets/qlayout.h>

namespace tkb
{
    class CAiMessageBubblePrivate
    {
    public:
        CAiMessageBubblePrivate(CAiMessageBubble* _this)
            : impl(_this)
            , m_pMainLayout(nullptr)
            , m_pAvatarLabel(nullptr)
            , m_pContentFrame(nullptr)
            , m_pContentLayout(nullptr)
            , m_pThinkFrame(nullptr)
            , m_pThinkHeader(nullptr)
            , m_pThinkToggle(nullptr)
            , m_pThinkContent(nullptr)
            , m_pLabel(nullptr)
            , m_nRole(AI_ROLE_ASSISTANT)
            , m_bThinkCollapsed(true)
        {}

        CAiMessageBubble*   impl;
        QHBoxLayout*        m_pMainLayout;
        CLabel*             m_pAvatarLabel;
        CFrame*             m_pContentFrame;
        QVBoxLayout*        m_pContentLayout;
        QFrame*             m_pThinkFrame;
        CLabel*             m_pThinkHeader;
        CPushButton*        m_pThinkToggle;
        CLabel*             m_pThinkContent;
        CLabel*             m_pLabel;
        r_int32             m_nRole;
        QString             m_qsText;
        QString             m_qsThinking;
        bool                m_bThinkCollapsed;
    };

    static QString roleAvatar(r_int32 nRole)
    {
        switch (nRole)
        {
        case AI_ROLE_USER:      return QStringLiteral("U");
        case AI_ROLE_ASSISTANT: return QStringLiteral("AI");
        case AI_ROLE_SYSTEM:
        default:                return QStringLiteral("S");
        }
    }

    CAiMessageBubble::CAiMessageBubble(r_int32 nRole, const QString& qsText, QWidget* pParent)
        : CWidget("ai_msg_bubble", pParent)
    {
        impl = boost::make_shared<CAiMessageBubblePrivate>(this);
        impl->m_nRole = nRole;
        impl->m_qsText = qsText;

        impl->m_pMainLayout = new QHBoxLayout(this);
        impl->m_pMainLayout->setContentsMargins(8, 6, 8, 6);
        impl->m_pMainLayout->setSpacing(8);

        impl->m_pAvatarLabel = new CLabel(roleAvatar(nRole), this);
        impl->m_pAvatarLabel->setFixedSize(28, 28);
        impl->m_pAvatarLabel->setAlignment(Qt::AlignCenter);

        impl->m_pContentFrame = new CFrame(this);
        impl->m_pContentFrame->setMaximumWidth(440);
        impl->m_pContentLayout = new QVBoxLayout(impl->m_pContentFrame);
        impl->m_pContentLayout->setContentsMargins(12, 8, 12, 10);
        impl->m_pContentLayout->setSpacing(4);

        // Thinking section (collapsible, initially hidden)
        impl->m_pThinkFrame = new QFrame(impl->m_pContentFrame);
        impl->m_pThinkFrame->setObjectName("ai_think_frame");
        QVBoxLayout* pThinkLayout = new QVBoxLayout(impl->m_pThinkFrame);
        pThinkLayout->setContentsMargins(8, 4, 8, 4);
        pThinkLayout->setSpacing(2);

        QHBoxLayout* pThinkHeaderLayout = new QHBoxLayout();
        pThinkHeaderLayout->setSpacing(4);
        impl->m_pThinkHeader = new CLabel(QStringLiteral("思考过程"), impl->m_pThinkFrame);
        impl->m_pThinkHeader->setObjectName("ai_think_header");
        impl->m_pThinkToggle = new CPushButton(0, impl->m_pThinkFrame);
        impl->m_pThinkToggle->setObjectName("ai_think_toggle");
        impl->m_pThinkToggle->setText(QStringLiteral("▸"));
        impl->m_pThinkToggle->setCursor(Qt::PointingHandCursor);
        impl->m_pThinkToggle->setFixedSize(20, 20);
        pThinkHeaderLayout->addWidget(impl->m_pThinkHeader);
        pThinkHeaderLayout->addStretch();
        pThinkHeaderLayout->addWidget(impl->m_pThinkToggle);

        impl->m_pThinkContent = new CLabel(QString(), impl->m_pThinkFrame);
        impl->m_pThinkContent->setObjectName("ai_think_content");
        impl->m_pThinkContent->setWordWrap(true);
        impl->m_pThinkContent->setVisible(false);

        pThinkLayout->addLayout(pThinkHeaderLayout);
        pThinkLayout->addWidget(impl->m_pThinkContent);
        impl->m_pThinkFrame->setVisible(false);

        impl->m_pLabel = new CLabel(qsText, impl->m_pContentFrame);
        impl->m_pLabel->setWordWrap(true);
        impl->m_pLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

        impl->m_pContentLayout->addWidget(impl->m_pThinkFrame);
        impl->m_pContentLayout->addWidget(impl->m_pLabel);

        // Toggle thinking collapse
        connect(impl->m_pThinkToggle, &QAbstractButton::clicked, impl->m_pThinkFrame, [this]() {
            if (!impl) return;
            impl->m_bThinkCollapsed = !impl->m_bThinkCollapsed;
            impl->m_pThinkContent->setVisible(!impl->m_bThinkCollapsed);
            impl->m_pThinkToggle->setText(impl->m_bThinkCollapsed ? QStringLiteral("▸") : QStringLiteral("▾"));
        });

        Qt::Alignment eAlign;
        switch (nRole)
        {
        case AI_ROLE_USER:      eAlign = Qt::AlignRight;  break;
        case AI_ROLE_ASSISTANT: eAlign = Qt::AlignLeft;   break;
        case AI_ROLE_SYSTEM:
        default:                eAlign = Qt::AlignCenter; break;
        }

        if (nRole == AI_ROLE_USER)
        {
            impl->m_pMainLayout->addStretch();
            impl->m_pMainLayout->addWidget(impl->m_pContentFrame, 0, eAlign);
            impl->m_pMainLayout->addWidget(impl->m_pAvatarLabel, 0, Qt::AlignTop);
        }
        else
        {
            impl->m_pMainLayout->addWidget(impl->m_pAvatarLabel, 0, Qt::AlignTop);
            impl->m_pMainLayout->addWidget(impl->m_pContentFrame, 0, eAlign);
            impl->m_pMainLayout->addStretch();
        }

        applyThemeStyle();
    }

    CAiMessageBubble::~CAiMessageBubble()
    {
    }

    void CAiMessageBubble::applyThemeStyle()
    {
        if (!impl)
            return;

        const r_int32 nRole = impl->m_nRole;

        // Avatar: role-specific background with initials
        QColor clrAvatarBg, clrAvatarText;
        switch (nRole)
        {
        case AI_ROLE_USER:
            clrAvatarBg = TK_CLR(CLR_PrimaryNormal);
            clrAvatarText = TK_CLR(CLR_TXT_InvertNormal);
            break;
        case AI_ROLE_ASSISTANT:
            clrAvatarBg = TK_CLR(CLR_PrimaryNormal).lighter(130);
            clrAvatarText = TK_CLR(CLR_TXT_InvertNormal);
            break;
        case AI_ROLE_SYSTEM:
        default:
            clrAvatarBg = TK_CLR(CLR_BasicHover);
            clrAvatarText = TK_CLR(CLR_TXT_DetailsNormal);
            break;
        }
        impl->m_pAvatarLabel->setStyleSheet(
            QString("background-color: %1; border-radius: 14px; font-size: 11px;"
                    "  font-weight: bold; color: %2; border: none;")
                .arg(clrAvatarBg.name())
                .arg(clrAvatarText.name()));

        // Role-specific content frame background and label text styles
        QString qsTextLabelStyle;
        QString qsFrameStyle;

        switch (nRole)
        {
        case AI_ROLE_USER:
            {
                impl->m_pContentFrame->setBackgroundColor(CLR_PrimaryNormal);
                const QColor& clrInvert = TK_CLR(CLR_TXT_InvertNormal);
                qsTextLabelStyle = QString(
                    "color: %1; font-size: 13px; background: transparent; border: none;")
                    .arg(clrInvert.name());
                qsFrameStyle = QStringLiteral(
                    "CFrame { border: none; border-radius: 12px; }");
            }
            break;
        case AI_ROLE_ASSISTANT:
            {
                impl->m_pContentFrame->setBackgroundColor(CLR_BasicBase);
                const QColor& clrText = TK_CLR(CLR_TXT_Normal);
                const QColor& clrBorder = TK_CLR(CLR_BasicBorder);
                qsTextLabelStyle = QString(
                    "color: %1; font-size: 13px; background: transparent; border: none;")
                    .arg(clrText.name());
                qsFrameStyle = QString(
                    "CFrame { border: 1px solid %1; border-radius: 12px; }")
                    .arg(clrBorder.name());
            }
            break;
        case AI_ROLE_SYSTEM:
        default:
            {
                impl->m_pContentFrame->setBackgroundColor(CLR_BasicBase);
                const QColor& clrDetails = TK_CLR(CLR_TXT_DetailsNormal);
                const QColor& clrBorder = TK_CLR(CLR_BasicBorder);
                qsTextLabelStyle = QString(
                    "color: %1; font-size: 12px; background: transparent; border: none;")
                    .arg(clrDetails.name());
                qsFrameStyle = QString(
                    "CFrame { border: 1px solid %1; border-radius: 12px; }")
                    .arg(clrBorder.name());
            }
            break;
        }

        impl->m_pContentFrame->setStyleSheet(qsFrameStyle);
        impl->m_pLabel->setStyleSheet(qsTextLabelStyle);

        // Thinking section styling
        QColor clrDetails = TK_CLR(CLR_TXT_DetailsNormal);
        QColor clrBorder = TK_CLR(CLR_BasicBorder);
        QColor clrPrimary = TK_CLR(CLR_PrimaryNormal);
        impl->m_pThinkHeader->setStyleSheet(
            QString("font-size: 12px; font-weight: bold; color: %1; background: transparent; border: none;")
                .arg(clrDetails.name()));
        impl->m_pThinkContent->setStyleSheet(
            QString("font-size: 12px; color: %1; background: transparent; border: none;")
                .arg(clrDetails.name()));
        impl->m_pThinkFrame->setStyleSheet(
            QString("QFrame#ai_think_frame { background-color: rgba(128,128,128,12); border: 1px solid %1; border-radius: 8px; margin: 2px 0px; }")
                .arg(clrBorder.name()));
        impl->m_pThinkToggle->setStyleSheet(
            QString("QPushButton#ai_think_toggle { background: transparent; border: none; color: %1; font-size: 11px; }"
                    "QPushButton#ai_think_toggle:hover { color: %2; }")
                .arg(clrDetails.name(), clrPrimary.name()));
    }

    void CAiMessageBubble::setText(const QString& qsText)
    {
        if (!impl || !impl->m_pLabel)
            return;
        impl->m_qsText = qsText;
        impl->m_pLabel->setText(qsText);
    }

    QString CAiMessageBubble::text() const
    {
        if (!impl)
            return {};
        return impl->m_qsText;
    }

    void CAiMessageBubble::setThinking(const QString& qsThinking)
    {
        if (!impl || qsThinking.isEmpty())
            return;
        impl->m_qsThinking = qsThinking;
        impl->m_pThinkContent->setText(qsThinking);
        impl->m_pThinkFrame->setVisible(true);
        // Start collapsed
        impl->m_bThinkCollapsed = true;
        impl->m_pThinkContent->setVisible(false);
        impl->m_pThinkToggle->setText(QStringLiteral("▸"));
    }

    QString CAiMessageBubble::thinking() const
    {
        if (!impl) return {};
        return impl->m_qsThinking;
    }

    void CAiMessageBubble::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {
        applyThemeStyle();
        CWidget::themeChanged(omd, nmd);
    }

    void CAiMessageBubble::paintEvent(QPaintEvent* pEvent)
    {
        CWidget::paintEvent(pEvent);
    }
}
