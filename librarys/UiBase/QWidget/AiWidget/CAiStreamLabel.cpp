#include "CAiStreamLabel.h"
#include <QWidget/BaseWidget/CLabel.h>
#include <QWidget/BaseWidget/CPushButton.h>
#include <UiResource/CThemeManager.h>
#include <QtWidgets/qlayout.h>
#include <QtCore/qtimer.h>

namespace tkb
{
    static QString buildStreamLabelStyle()
    {
        QColor clrBase   = TK_CLR(CLR_BasicBase);
        QColor clrBorder = TK_CLR(CLR_BasicBorder);
        QColor clrText   = TK_CLR(CLR_TXT_Normal);
        QColor clrDetails = TK_CLR(CLR_TXT_DetailsNormal);
        QColor clrPrimary = TK_CLR(CLR_PrimaryNormal);

        return QStringLiteral(
            "CAiStreamLabel { background-color: %1; border: 1px solid %2; border-radius: 12px; }"
            "QLabel#ai_stream_text { font-size: 13px; color: %3; background: transparent; border: none; }"
            "QLabel#ai_think_header { font-size: 12px; color: %4; background: transparent; border: none; font-weight: bold; }"
            "QLabel#ai_think_content { font-size: 12px; color: %4; background: transparent; border: none; }"
            "QFrame#ai_think_frame { background-color: rgba(0,0,0,8); border: 1px solid %2; border-radius: 8px; margin: 4px 0px; }"
            "QPushButton#ai_think_toggle { background: transparent; border: none; color: %4; font-size: 11px; padding: 2px 4px; }"
            "QPushButton#ai_think_toggle:hover { color: %5; }"
        ).arg(clrBase.name(), clrBorder.name(), clrText.name(), clrDetails.name(), clrPrimary.name());
    }

    class CAiStreamLabelPrivate
    {
    public:
        CAiStreamLabelPrivate(CAiStreamLabel* _this)
            : impl(_this)
            , m_pMainLayout(nullptr)
            , m_pThinkFrame(nullptr)
            , m_pThinkLayout(nullptr)
            , m_pThinkHeader(nullptr)
            , m_pThinkToggle(nullptr)
            , m_pThinkContent(nullptr)
            , m_pLabel(nullptr)
            , m_pBlinkTimer(nullptr)
            , m_pThinkTimer(nullptr)
            , m_bCursorVisible(false)
            , m_bStreaming(false)
            , m_bInThinking(false)
            , m_bThinkCollapsed(false)
            , m_nThinkDots(0)
        {}

        CAiStreamLabel*     impl;
        QVBoxLayout*        m_pMainLayout;
        QFrame*             m_pThinkFrame;
        QVBoxLayout*        m_pThinkLayout;
        CLabel*             m_pThinkHeader;
        CPushButton*        m_pThinkToggle;
        CLabel*             m_pThinkContent;
        CLabel*             m_pLabel;
        QTimer*             m_pBlinkTimer;
        QTimer*             m_pThinkTimer;
        bool                m_bCursorVisible;
        bool                m_bStreaming;
        bool                m_bInThinking;
        bool                m_bThinkCollapsed;
        int                 m_nThinkDots;
        QString             m_qsText;
        QString             m_qsThinking;
    };

    CAiStreamLabel::CAiStreamLabel(QWidget* pParent)
        : CWidget("ai_stream_label", pParent)
    {
        impl = boost::make_shared<CAiStreamLabelPrivate>(this);

        impl->m_pMainLayout = new QVBoxLayout(this);
        impl->m_pMainLayout->setContentsMargins(8, 6, 8, 6);
        impl->m_pMainLayout->setSpacing(4);

        // Thinking section (collapsible)
        impl->m_pThinkFrame = new QFrame(this);
        impl->m_pThinkFrame->setObjectName("ai_think_frame");
        impl->m_pThinkLayout = new QVBoxLayout(impl->m_pThinkFrame);
        impl->m_pThinkLayout->setContentsMargins(8, 6, 8, 6);
        impl->m_pThinkLayout->setSpacing(2);

        QHBoxLayout* pThinkHeaderLayout = new QHBoxLayout();
        pThinkHeaderLayout->setSpacing(4);
        impl->m_pThinkHeader = new CLabel(QStringLiteral("思考中"), impl->m_pThinkFrame);
        impl->m_pThinkHeader->setObjectName("ai_think_header");
        impl->m_pThinkToggle = new CPushButton(0, impl->m_pThinkFrame);
        impl->m_pThinkToggle->setObjectName("ai_think_toggle");
        impl->m_pThinkToggle->setText(QStringLiteral("▾"));
        impl->m_pThinkToggle->setCursor(Qt::PointingHandCursor);
        impl->m_pThinkToggle->setFixedSize(20, 20);
        pThinkHeaderLayout->addWidget(impl->m_pThinkHeader);
        pThinkHeaderLayout->addStretch();
        pThinkHeaderLayout->addWidget(impl->m_pThinkToggle);

        impl->m_pThinkContent = new CLabel(QString(), impl->m_pThinkFrame);
        impl->m_pThinkContent->setObjectName("ai_think_content");
        impl->m_pThinkContent->setWordWrap(true);

        impl->m_pThinkLayout->addLayout(pThinkHeaderLayout);
        impl->m_pThinkLayout->addWidget(impl->m_pThinkContent);

        impl->m_pThinkFrame->setVisible(false);
        impl->m_pMainLayout->addWidget(impl->m_pThinkFrame);

        // Response text
        impl->m_pLabel = new CLabel(this);
        impl->m_pLabel->setObjectName("ai_stream_text");
        impl->m_pLabel->setWordWrap(true);
        impl->m_pLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        impl->m_pMainLayout->addWidget(impl->m_pLabel);

        setStyleSheet(buildStreamLabelStyle());

        // Cursor blink timer
        impl->m_pBlinkTimer = new QTimer(this);
        impl->m_pBlinkTimer->setInterval(500);
        impl->m_bStreaming = true;
        connect(impl->m_pBlinkTimer, &QTimer::timeout, this, [this]() {
            impl->m_bCursorVisible = !impl->m_bCursorVisible;
            QString qsDisplay = impl->m_qsText;
            if (impl->m_bStreaming && impl->m_bCursorVisible)
                qsDisplay += QStringLiteral("▋");
            impl->m_pLabel->setText(qsDisplay);
        });
        impl->m_pBlinkTimer->start();

        // Thinking animation timer (rotating dots)
        impl->m_pThinkTimer = new QTimer(this);
        impl->m_pThinkTimer->setInterval(400);
        connect(impl->m_pThinkTimer, &QTimer::timeout, this, [this]() {
            if (!impl->m_bInThinking)
                return;
            impl->m_nThinkDots = (impl->m_nThinkDots + 1) % 4;
            QString qsDots = QStringLiteral(".").repeated(impl->m_nThinkDots);
            QString qsHeader = impl->m_bThinkCollapsed
                ? QStringLiteral("已折叠 · 思考过程")
                : QStringLiteral("思考中") + qsDots;
            impl->m_pThinkHeader->setText(qsHeader);
        });

        // Toggle thinking section collapse
        connect(impl->m_pThinkToggle, &QAbstractButton::clicked, this, [this]() {
            impl->m_bThinkCollapsed = !impl->m_bThinkCollapsed;
            impl->m_pThinkContent->setVisible(!impl->m_bThinkCollapsed);
            impl->m_pThinkToggle->setText(impl->m_bThinkCollapsed ? QStringLiteral("▸") : QStringLiteral("▾"));
            if (impl->m_bThinkCollapsed)
            {
                impl->m_pThinkTimer->stop();
                impl->m_pThinkHeader->setText(QStringLiteral("已折叠 · 思考过程"));
            }
            else if (impl->m_bInThinking)
            {
                impl->m_pThinkTimer->start();
            }
            else
            {
                impl->m_pThinkHeader->setText(QStringLiteral("思考过程"));
            }
        });
    }

    CAiStreamLabel::~CAiStreamLabel()
    {
    }

    void CAiStreamLabel::appendChunk(const QString& qsChunk)
    {
        if (!impl)
            return;

        // Parse <think> and </think> tags
        // Also handle raw text before/after tags
        QString qsRemaining = qsChunk;

        while (!qsRemaining.isEmpty())
        {
            if (impl->m_bInThinking)
            {
                int nEndIdx = qsRemaining.indexOf(QStringLiteral("</think>"));
                if (nEndIdx >= 0)
                {
                    // Content before </think> goes to thinking
                    impl->m_qsThinking += qsRemaining.left(nEndIdx);
                    // Switch to response mode
                    impl->m_bInThinking = false;
                    impl->m_pThinkTimer->stop();
                    impl->m_pThinkHeader->setText(QStringLiteral("思考过程"));
                    qsRemaining = qsRemaining.mid(nEndIdx + 8); // skip "</think>"
                    // Skip leading newline after </think>
                    if (qsRemaining.startsWith(QStringLiteral("\n")))
                        qsRemaining = qsRemaining.mid(1);
                }
                else
                {
                    // All content is thinking
                    impl->m_qsThinking += qsRemaining;
                    qsRemaining.clear();
                }
            }
            else
            {
                int nStartIdx = qsRemaining.indexOf(QStringLiteral("<think>"));
                if (nStartIdx >= 0)
                {
                    // Content before <think> goes to response
                    QString qsBefore = qsRemaining.left(nStartIdx);
                    if (!qsBefore.isEmpty())
                    {
                        impl->m_qsText += qsBefore;
                    }
                    // Switch to thinking mode
                    impl->m_bInThinking = true;
                    impl->m_pThinkFrame->setVisible(true);
                    impl->m_pThinkTimer->start();
                    qsRemaining = qsRemaining.mid(nStartIdx + 7); // skip "<think>"
                    // Skip leading newline after <think>
                    if (qsRemaining.startsWith(QStringLiteral("\n")))
                        qsRemaining = qsRemaining.mid(1);
                }
                else
                {
                    // No tags, all content is response
                    impl->m_qsText += qsRemaining;
                    qsRemaining.clear();
                }
            }
        }

        // Update UI
        QString qsDisplay = impl->m_qsText;
        if (impl->m_bStreaming && impl->m_bCursorVisible)
            qsDisplay += QStringLiteral("▋");
        impl->m_pLabel->setText(qsDisplay);

        if (!impl->m_qsThinking.isEmpty() && !impl->m_bThinkCollapsed)
            impl->m_pThinkContent->setText(impl->m_qsThinking);
    }

    void CAiStreamLabel::finish()
    {
        if (!impl)
            return;
        impl->m_bStreaming = false;
        impl->m_bInThinking = false;
        impl->m_pBlinkTimer->stop();
        impl->m_pThinkTimer->stop();
        impl->m_pLabel->setText(impl->m_qsText);

        // Auto-collapse thinking when done
        if (!impl->m_qsThinking.isEmpty())
        {
            impl->m_bThinkCollapsed = true;
            impl->m_pThinkContent->setVisible(false);
            impl->m_pThinkToggle->setText(QStringLiteral("▸"));
            impl->m_pThinkHeader->setText(QStringLiteral("已折叠 · 思考过程"));
        }
    }

    void CAiStreamLabel::clear()
    {
        if (!impl)
            return;
        impl->m_qsText.clear();
        impl->m_qsThinking.clear();
        impl->m_bInThinking = false;
        impl->m_pLabel->setText(QString());
        impl->m_pThinkContent->setText(QString());
        impl->m_pThinkFrame->setVisible(false);
    }

    QString CAiStreamLabel::thinkingText() const
    {
        if (!impl) return {};
        return impl->m_qsThinking;
    }

    QString CAiStreamLabel::responseText() const
    {
        if (!impl) return {};
        return impl->m_qsText;
    }

    bool CAiStreamLabel::hasThinking() const
    {
        if (!impl) return false;
        return !impl->m_qsThinking.isEmpty();
    }

    void CAiStreamLabel::paintEvent(QPaintEvent* pEvent)
    {
        CWidget::paintEvent(pEvent);
    }

    void CAiStreamLabel::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {
        CWidget::themeChanged(omd, nmd);
        setStyleSheet(buildStreamLabelStyle());
    }
}
