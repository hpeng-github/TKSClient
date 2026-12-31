#include "CAiUserBubble.h"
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
    class CAiUserBubblePrivate
    {
    public:
        CAiUserBubblePrivate(CAiUserBubble* _this)
            : impl(_this)
            , m_pMainLayout(nullptr)
            , m_pAvatarLabel(nullptr)
            , m_pContentFrame(nullptr)
            , m_pContentLayout(nullptr)
            , m_pMarkdown(nullptr)
            , m_pCopyBtn(nullptr)
        {}

        CAiUserBubble*      impl;
        QHBoxLayout*        m_pMainLayout;
        CLabel*             m_pAvatarLabel;
        CFrame*             m_pContentFrame;
        QVBoxLayout*        m_pContentLayout;
        CAiMarkdownWidget*  m_pMarkdown;
        CPushButton*        m_pCopyBtn;
        QString             m_qsText;
    };

    static const QString SVG_COPY = QStringLiteral(":/iconfont/image/svg/Common/tk_img_common_copy.svg");

    CAiUserBubble::CAiUserBubble(const QString& qsText, QWidget* pParent)
        : CWidget("ai_user_bubble", pParent)
    {
        impl = boost::make_shared<CAiUserBubblePrivate>(this);
        impl->m_qsText = qsText;

        impl->m_pMainLayout = new QHBoxLayout(this);
        impl->m_pMainLayout->setContentsMargins(10, 6, 10, 6);
        impl->m_pMainLayout->setSpacing(10);

        impl->m_pAvatarLabel = new CLabel(QStringLiteral("U"), this);
        impl->m_pAvatarLabel->setFixedSize(28, 28);
        impl->m_pAvatarLabel->setAlignment(Qt::AlignCenter);

        // Content column: content frame + action buttons
        QWidget* pContentCol = new QWidget(this);
        pContentCol->setMaximumWidth(480);
        QVBoxLayout* pContentColLayout = new QVBoxLayout(pContentCol);
        pContentColLayout->setContentsMargins(0, 0, 0, 0);
        pContentColLayout->setSpacing(4);

        impl->m_pContentFrame = new CFrame(pContentCol);
        impl->m_pContentFrame->setMinimumWidth(280);
        impl->m_pContentLayout = new QVBoxLayout(impl->m_pContentFrame);
        impl->m_pContentLayout->setContentsMargins(12, 8, 12, 9);
        impl->m_pContentLayout->setSpacing(4);

        impl->m_pMarkdown = new CAiMarkdownWidget(impl->m_pContentFrame);
        // 用户消息文本已知，用预期宽度 440 计算高度
        // (content column max=480, frame margins=12*2=24, markdown padding=16*2=32 → 440)
        impl->m_pMarkdown->setMarkdown(qsText, 440);
        impl->m_pContentLayout->addWidget(impl->m_pMarkdown);

        pContentColLayout->addWidget(impl->m_pContentFrame);

        // 锁定 frame/column 高度，防止布局系统首次分配 200px
        int nMdH = impl->m_pMarkdown->contentHeight();
        if (nMdH > 0)
        {
            impl->m_pContentFrame->setFixedHeight(nMdH + 17);
            pContentCol->setFixedHeight(nMdH + 17 + 4 + 24);
        }

        // 操作按钮（仅复制，右对齐）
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

            pActionLayout->addStretch();
            pActionLayout->addWidget(impl->m_pCopyBtn);
            pContentColLayout->addLayout(pActionLayout);

            connect(impl->m_pCopyBtn, &QAbstractButton::clicked, this, [this]() {
                if (impl && impl->m_qsText.isEmpty() == false)
                    QGuiApplication::clipboard()->setText(impl->m_qsText);
            });
        }

        // Avatar column (right-aligned layout: stretch + content + avatar)
        QVBoxLayout* pAvatarCol = new QVBoxLayout();
        pAvatarCol->setContentsMargins(0, 0, 0, 0);
        pAvatarCol->setSpacing(0);
        pAvatarCol->addSpacerItem(new QSpacerItem(0, 12, QSizePolicy::Fixed, QSizePolicy::Fixed));
        pAvatarCol->addWidget(impl->m_pAvatarLabel);
        pAvatarCol->addStretch();

        impl->m_pMainLayout->addStretch(1);
        impl->m_pMainLayout->addWidget(pContentCol, 100);
        impl->m_pMainLayout->addLayout(pAvatarCol);

        applyThemeStyle();
    }

    CAiUserBubble::~CAiUserBubble()
    {
    }

    void CAiUserBubble::applyThemeStyle()
    {
        if (!impl)
            return;

        // Avatar
        impl->m_pAvatarLabel->setStyleSheet(
            QString("background-color: %1; border-radius: 14px; font-size: 11px;"
                    "  font-weight: bold; color: %2; border: none;")
                .arg(TK_CLR(CLR_PrimaryNormal).name())
                .arg(TK_CLR(CLR_TXT_InvertNormal).name()));

        // Content frame: user bubble background, no border
        impl->m_pContentFrame->setBackgroundColor(CLR_AI_UserBubble);
        impl->m_pContentFrame->setStyleSheet(
            QStringLiteral("CFrame { border: none; border-radius: 10px; }"));

        // Copy button styling
        QColor clrDetails = TK_CLR(CLR_TXT_DetailsNormal);
        QColor clrHoverBg = TK_CLR(CLR_BasicHover);
        QColor clrPrimary = TK_CLR(CLR_PrimaryNormal);
        impl->m_pCopyBtn->setStyleSheet(QString(
            "QPushButton#ai_copy_btn {"
            "  background: transparent; border: none; border-radius: 4px;"
            "  color: %1; font-size: 11px; padding: 2px 8px; }"
            "QPushButton#ai_copy_btn:hover {"
            "  background: %2; color: %3; }"
            "QPushButton#ai_copy_btn:pressed {"
            "  background: %3; color: white; }")
            .arg(clrDetails.name(), clrHoverBg.name(), clrPrimary.name()));
    }

    void CAiUserBubble::setText(const QString& qsText)
    {
        if (!impl || !impl->m_pMarkdown)
            return;
        impl->m_qsText = qsText;
        impl->m_pMarkdown->setMarkdown(qsText, 440);
    }

    QString CAiUserBubble::text() const
    {
        if (!impl)
            return {};
        return impl->m_qsText;
    }

    void CAiUserBubble::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {
        applyThemeStyle();
        CWidget::themeChanged(omd, nmd);
    }

    void CAiUserBubble::paintEvent(QPaintEvent* pEvent)
    {
        CWidget::paintEvent(pEvent);
    }

    QSize CAiUserBubble::sizeHint() const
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
