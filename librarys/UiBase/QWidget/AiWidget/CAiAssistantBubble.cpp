#include "CAiAssistantBubble.h"
#include <QWidget/BaseWidget/CLabel.h>
#include "CAiMarkdownWidget.h"
#include <QWidget/BaseWidget/CFrame.h>
#include <QWidget/BaseWidget/CPushButton.h>
#include <UiResource/CThemeManager.h>
#include <QtWidgets/qframe.h>
#include <QtWidgets/qlayout.h>
#include <QtGui/qguiapplication.h>

namespace tkb
{
    class CAiAssistantBubblePrivate
    {
    public:
        CAiAssistantBubblePrivate(CAiAssistantBubble* _this)
            : impl(_this)
            , m_pMainLayout(nullptr)
            , m_pAvatarLabel(nullptr)
            , m_pContentFrame(nullptr)
            , m_pContentLayout(nullptr)
            , m_pThinkFrame(nullptr)
            , m_pThinkHeader(nullptr)
            , m_pThinkToggle(nullptr)
            , m_pThinkContent(nullptr)
            , m_pMarkdown(nullptr)
            , m_pCopyBtn(nullptr)
            , m_pRetryBtn(nullptr)
            , m_bThinkCollapsed(true)
        {}

        CAiAssistantBubble*  impl;
        QHBoxLayout*         m_pMainLayout;
        CLabel*              m_pAvatarLabel;
        CFrame*              m_pContentFrame;
        QVBoxLayout*         m_pContentLayout;
        CFrame*              m_pThinkFrame;
        CLabel*              m_pThinkHeader;
        CPushButton*         m_pThinkToggle;
        CLabel*              m_pThinkContent;
        CAiMarkdownWidget*   m_pMarkdown;
        CPushButton*         m_pCopyBtn;
        CPushButton*         m_pRetryBtn;
        QString              m_qsText;
        QString              m_qsThinking;
        bool                 m_bThinkCollapsed;
    };

    static const QString SVG_COPY    = QStringLiteral(":/iconfont/image/svg/Common/tk_img_common_copy.svg");
    static const QString SVG_REFRESH = QStringLiteral(":/iconfont/image/svg/Common/tk_img_common_refresh.svg");

    CAiAssistantBubble::CAiAssistantBubble(const QString& qsText, QWidget* pParent)
        : CWidget("ai_assistant_bubble", pParent)
    {
        impl = boost::make_shared<CAiAssistantBubblePrivate>(this);
        impl->m_qsText = qsText;

        impl->m_pMainLayout = new QHBoxLayout(this);
        impl->m_pMainLayout->setContentsMargins(10, 6, 10, 6);
        impl->m_pMainLayout->setSpacing(10);

        impl->m_pAvatarLabel = new CLabel(QStringLiteral("AI"), this);
        impl->m_pAvatarLabel->setFixedSize(28, 28);
        impl->m_pAvatarLabel->setAlignment(Qt::AlignCenter);

        // Content column: content frame + action buttons
        QWidget* pContentCol = new QWidget(this);
        QVBoxLayout* pContentColLayout = new QVBoxLayout(pContentCol);
        pContentColLayout->setContentsMargins(0, 0, 0, 0);
        pContentColLayout->setSpacing(4);

        impl->m_pContentFrame = new CFrame(pContentCol);
        impl->m_pContentFrame->setMinimumWidth(280);
        impl->m_pContentLayout = new QVBoxLayout(impl->m_pContentFrame);
        impl->m_pContentLayout->setContentsMargins(12, 8, 12, 9);
        impl->m_pContentLayout->setSpacing(4);

        // Thinking section (collapsible, initially hidden)
        impl->m_pThinkFrame = new CFrame(impl->m_pContentFrame);
        impl->m_pThinkFrame->setObjectName("ai_think_frame");
        QVBoxLayout* pThinkLayout = new QVBoxLayout(impl->m_pThinkFrame);
        pThinkLayout->setContentsMargins(10, 6, 10, 6);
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

        impl->m_pMarkdown = new CAiMarkdownWidget(impl->m_pContentFrame);
        impl->m_pMarkdown->setMarkdown(qsText);
        impl->m_qsText = qsText;

        // 股票代码点击信号转发
        connect(impl->m_pMarkdown, &CAiMarkdownWidget::stockCodeClicked,
            this, &CAiAssistantBubble::stockCodeClicked);

        impl->m_pContentLayout->addWidget(impl->m_pThinkFrame);
        impl->m_pContentLayout->addWidget(impl->m_pMarkdown);

        pContentColLayout->addWidget(impl->m_pContentFrame);

        // 操作按钮（复制 + 重试，左对齐）
        {
            QHBoxLayout* pActionLayout = new QHBoxLayout();
            pActionLayout->setContentsMargins(0, 0, 0, 0);
            pActionLayout->setSpacing(8);

            impl->m_pCopyBtn = new CPushButton(9401, pContentCol);
            impl->m_pCopyBtn->setObjectName("ai_copy_btn");
            impl->m_pCopyBtn->setText(QStringLiteral("复制"));
            impl->m_pCopyBtn->setCursor(Qt::PointingHandCursor);
            impl->m_pCopyBtn->setFixedHeight(24);
            {
                const QPixmap* pix = TK_SVG_PIXMAP(SVG_COPY, CLR_TXT_DetailsNormal);
                if (pix && !pix->isNull())
                {
                    impl->m_pCopyBtn->setIcon(QIcon(pix->scaled(14, 14, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
                    impl->m_pCopyBtn->setIconSize(QSize(14, 14));
                }
            }

            impl->m_pRetryBtn = new CPushButton(9402, pContentCol);
            impl->m_pRetryBtn->setObjectName("ai_retry_btn");
            impl->m_pRetryBtn->setText(QStringLiteral("重试"));
            impl->m_pRetryBtn->setCursor(Qt::PointingHandCursor);
            impl->m_pRetryBtn->setFixedHeight(24);
            {
                const QPixmap* pix = TK_SVG_PIXMAP(SVG_REFRESH, CLR_TXT_DetailsNormal);
                if (pix && !pix->isNull())
                {
                    impl->m_pRetryBtn->setIcon(QIcon(pix->scaled(14, 14, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
                    impl->m_pRetryBtn->setIconSize(QSize(14, 14));
                }
            }

            pActionLayout->addWidget(impl->m_pCopyBtn);
            pActionLayout->addWidget(impl->m_pRetryBtn);
            pActionLayout->addStretch();
            pContentColLayout->addLayout(pActionLayout);

            connect(impl->m_pCopyBtn, &QAbstractButton::clicked, this, [this]() {
                if (impl && impl->m_qsText.isEmpty() == false)
                    QGuiApplication::clipboard()->setText(impl->m_qsText);
            });

            connect(impl->m_pRetryBtn, &QAbstractButton::clicked, this, [this]() {
                if (impl)
                    emit retryRequested(impl->m_qsText);
            });
        }

        // Toggle thinking collapse
        connect(impl->m_pThinkToggle, &QAbstractButton::clicked, impl->m_pThinkFrame, [this]() {
            if (!impl) return;
            impl->m_bThinkCollapsed = !impl->m_bThinkCollapsed;
            impl->m_pThinkContent->setVisible(!impl->m_bThinkCollapsed);
            impl->m_pThinkToggle->setText(impl->m_bThinkCollapsed ? QStringLiteral("▸") : QStringLiteral("▾"));
        });

        // Avatar column (left-aligned layout: avatar + content + stretch)
        QVBoxLayout* pAvatarCol = new QVBoxLayout();
        pAvatarCol->setContentsMargins(0, 0, 0, 0);
        pAvatarCol->setSpacing(0);
        pAvatarCol->addSpacerItem(new QSpacerItem(0, 9, QSizePolicy::Fixed, QSizePolicy::Fixed));
        pAvatarCol->addWidget(impl->m_pAvatarLabel);
        pAvatarCol->addStretch();

        impl->m_pMainLayout->addLayout(pAvatarCol);
        impl->m_pMainLayout->addWidget(pContentCol, 100);
        impl->m_pMainLayout->addStretch(1);

        applyThemeStyle();
    }

    CAiAssistantBubble::~CAiAssistantBubble()
    {
    }

    void CAiAssistantBubble::applyThemeStyle()
    {
        if (!impl)
            return;

        // Avatar
        impl->m_pAvatarLabel->setStyleSheet(
            QString("background-color: %1; border-radius: 14px; font-size: 11px;"
                    "  font-weight: bold; color: %2; border: none;")
                .arg(TK_CLR(CLR_PrimaryNormal).name())
                .arg(TK_CLR(CLR_TXT_InvertNormal).name()));

        // Content frame: base background, 1px border
        impl->m_pContentFrame->setBackgroundColor(CLR_BasicBase);
        const QColor& clrBorder = TK_CLR(CLR_BasicBorder);
        impl->m_pContentFrame->setStyleSheet(
            QString("CFrame { border: 1px solid %1; border-radius: 10px; }")
                .arg(clrBorder.name()));

        // Thinking section styling
        QColor clrDetails = TK_CLR(CLR_TXT_DetailsNormal);
        QColor clrPrimary = TK_CLR(CLR_PrimaryNormal);
        impl->m_pThinkHeader->setStyleSheet(
            QString("font-size: 12px; font-weight: bold; color: %1; background: transparent; border: none;")
                .arg(clrDetails.name()));
        impl->m_pThinkContent->setStyleSheet(
            QString("font-size: 12px; color: %1; background: transparent; border: none;")
                .arg(clrDetails.name()));
        impl->m_pThinkFrame->setStyleSheet(
            QString("QFrame#ai_think_frame { background-color: rgba(128,128,128,12); border: 1px solid %1; border-radius: 6px; margin: 2px 0px; }")
                .arg(clrBorder.name()));
        impl->m_pThinkToggle->setStyleSheet(
            QString("QPushButton#ai_think_toggle { background: transparent; border: none; color: %1; font-size: 11px; }"
                    "QPushButton#ai_think_toggle:hover { color: %2; }")
                .arg(clrDetails.name(), clrPrimary.name()));

        // Copy/Retry button styling
        QColor clrHoverBg = TK_CLR(CLR_BasicHover);
        QString qsBtnStyle = QString(
            "QPushButton#ai_copy_btn, QPushButton#ai_retry_btn {"
            "  background: transparent; border: none; border-radius: 4px;"
            "  color: %1; font-size: 11px; padding: 2px 8px; }"
            "QPushButton#ai_copy_btn:hover, QPushButton#ai_retry_btn:hover {"
            "  background: %2; color: %3; }"
            "QPushButton#ai_copy_btn:pressed, QPushButton#ai_retry_btn:pressed {"
            "  background: %3; color: white; }")
            .arg(clrDetails.name(), clrHoverBg.name(), clrPrimary.name());

        impl->m_pCopyBtn->setStyleSheet(qsBtnStyle);
        impl->m_pRetryBtn->setStyleSheet(qsBtnStyle);
    }

    void CAiAssistantBubble::setText(const QString& qsText)
    {
        if (!impl || !impl->m_pMarkdown)
            return;
        impl->m_qsText = qsText;
        impl->m_pMarkdown->setMarkdown(qsText);
    }

    QString CAiAssistantBubble::text() const
    {
        if (!impl)
            return {};
        return impl->m_qsText;
    }

    void CAiAssistantBubble::setThinking(const QString& qsThinking)
    {
        if (!impl || qsThinking.isEmpty())
            return;
        impl->m_qsThinking = qsThinking;
        impl->m_pThinkContent->setText(qsThinking);
        impl->m_pThinkFrame->setVisible(true);
        impl->m_bThinkCollapsed = true;
        impl->m_pThinkContent->setVisible(false);
        impl->m_pThinkToggle->setText(QStringLiteral("▸"));
    }

    QString CAiAssistantBubble::thinking() const
    {
        if (!impl) return {};
        return impl->m_qsThinking;
    }

    void CAiAssistantBubble::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {
        applyThemeStyle();
        CWidget::themeChanged(omd, nmd);
    }

    void CAiAssistantBubble::paintEvent(QPaintEvent* pEvent)
    {
        CWidget::paintEvent(pEvent);
    }

    QSize CAiAssistantBubble::sizeHint() const
    {
        if (!impl || !impl->m_pMarkdown)
            return QSize(-1, -1);
        int nMdH = impl->m_pMarkdown->contentHeight();
        if (nMdH <= 0)
            return QSize(-1, -1);
        int nH = nMdH + 17 + 28 + 12;
        return QSize(-1, nH);
    }
}
