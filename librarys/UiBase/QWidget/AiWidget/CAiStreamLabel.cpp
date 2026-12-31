#include "CAiStreamLabel.h"
#include <QWidget/BaseWidget/CLabel.h>
#include "CAiMarkdownWidget.h"
#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/BaseWidget/CFrame.h>
#include <UiResource/CThemeManager.h>
#include <QtWidgets/QTextEdit>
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
            "CAiStreamLabel { background-color: %1; border: 1px solid %2; border-radius: 10px; }"
            "QLabel#ai_stream_text, QTextEdit#ai_stream_text { font-size: 13px; color: %3; background: transparent; border: none; }"
            "QLabel#ai_think_header { font-size: 12px; color: %4; background: transparent; border: none; font-weight: bold; }"
            "QTextEdit#ai_think_content { font-size: 12px; color: %4; background: transparent; border: none; }"
            "QFrame#ai_think_frame { background-color: rgba(0,0,0,8); border: 1px solid %2; border-radius: 6px; margin: 4px 0px; }"
            "QPushButton#ai_think_toggle { background: transparent; border: none; color: %4; font-size: 11px; padding: 2px 4px; }"
            "QPushButton#ai_think_toggle:hover { color: %5; }"
        ).arg(clrBase.name(), clrBorder.name(), clrText.name(), clrDetails.name(), clrPrimary.name());
    }

    // 过滤 [STOCK_SELECT]...[/STOCK_SELECT] 标记, 不在聊天中显示选股 JSON 原文
    static QString filterStockSelectMarkers(const QString& qsText)
    {
        int nStart = qsText.indexOf(QStringLiteral("[STOCK_SELECT]"));
        if (nStart < 0)
            return qsText;
        int nEnd = qsText.indexOf(QStringLiteral("[/STOCK_SELECT]"), nStart);
        if (nEnd >= 0)
            return qsText.left(nStart) + qsText.mid(nEnd + 15);
        return qsText.left(nStart);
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
            , m_pMarkdown(nullptr)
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
        CFrame*             m_pThinkFrame;
        QVBoxLayout*        m_pThinkLayout;
        CLabel*             m_pThinkHeader;
        CPushButton*        m_pThinkToggle;
        QTextEdit*          m_pThinkContent;
        CAiMarkdownWidget*  m_pMarkdown;
        QTimer*             m_pBlinkTimer;
        QTimer*             m_pThinkTimer;
        QTimer*             m_pFlushTimer;
        QString             m_qsPending;      // 待追加的增量文本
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
        impl->m_pMainLayout->setContentsMargins(12, 8, 12, 8);
        impl->m_pMainLayout->setSpacing(4);

        // Thinking section (collapsible)
        impl->m_pThinkFrame = new CFrame(this);
        impl->m_pThinkFrame->setObjectName("ai_think_frame");
        impl->m_pThinkLayout = new QVBoxLayout(impl->m_pThinkFrame);
        impl->m_pThinkLayout->setContentsMargins(10, 8, 10, 8);
        impl->m_pThinkLayout->setSpacing(8);

        QHBoxLayout* pThinkHeaderLayout = new QHBoxLayout();
        pThinkHeaderLayout->setSpacing(4);
        impl->m_pThinkHeader = new CLabel(QStringLiteral("思考中"), impl->m_pThinkFrame);
        impl->m_pThinkHeader->setObjectName("ai_think_header");
        impl->m_pThinkToggle = new CPushButton(0, impl->m_pThinkFrame);
        impl->m_pThinkToggle->setObjectName("ai_think_toggle");
        impl->m_pThinkToggle->setCursor(Qt::PointingHandCursor);
        impl->m_pThinkToggle->setFixedSize(16, 16);
        pThinkHeaderLayout->addWidget(impl->m_pThinkToggle);
        pThinkHeaderLayout->addWidget(impl->m_pThinkHeader);
        pThinkHeaderLayout->addStretch();

        impl->m_pThinkContent = new QTextEdit(impl->m_pThinkFrame);
        impl->m_pThinkContent->setObjectName("ai_think_content");
        impl->m_pThinkContent->setReadOnly(true);
        impl->m_pThinkContent->setFrameShape(QFrame::NoFrame);
        impl->m_pThinkContent->setMaximumHeight(200);

        impl->m_pThinkLayout->addLayout(pThinkHeaderLayout);
        impl->m_pThinkLayout->addWidget(impl->m_pThinkContent);

        impl->m_pThinkFrame->setVisible(false);
        impl->m_pMainLayout->addWidget(impl->m_pThinkFrame);

        // Response text (自绘 Markdown 控件)
        impl->m_pMarkdown = new CAiMarkdownWidget(this);
        impl->m_pMarkdown->setObjectName("ai_stream_text");
        impl->m_pMarkdown->setMinimumWidth(280);
        impl->m_pMainLayout->addWidget(impl->m_pMarkdown);

        // 股票代码点击信号转发
        connect(impl->m_pMarkdown, &CAiMarkdownWidget::stockCodeClicked,
            this, &CAiStreamLabel::stockCodeClicked);

        setStyleSheet(buildStreamLabelStyle());

        // 初始展开图标 (向下箭头)
        {
            static const QString SVG_DOWN = QStringLiteral(":/iconfont/image/svg/Common/tk_img_common_arrow_down.svg");
            const QPixmap* pix = TK_SVG_PIXMAP(SVG_DOWN, CLR_TXT_DetailsNormal);
            if (pix) impl->m_pThinkToggle->setIcon(QIcon(*pix));
        }

        // Cursor — 不使用流式光标 (与 Trae 一致)
        impl->m_pBlinkTimer = new QTimer(this);
        impl->m_pBlinkTimer->setInterval(500);
        impl->m_bStreaming = true;
        impl->m_bCursorVisible = false;
        impl->m_pMarkdown->setShowCursor(false);
        // 不启动闪烁定时器

        // 节流定时器：16ms（~60fps）批量渲染
        impl->m_pFlushTimer = new QTimer(this);
        impl->m_pFlushTimer->setInterval(16);
        impl->m_pFlushTimer->setSingleShot(true);
        connect(impl->m_pFlushTimer, &QTimer::timeout, this, [this]() {
            if (!impl || impl->m_qsPending.isEmpty()) return;
            impl->m_pMarkdown->setMarkdown(filterStockSelectMarkers(impl->m_qsText));
            impl->m_qsPending.clear();
            emit flushed();
        });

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
            {
                static const QString SVG_DOWN = QStringLiteral(":/iconfont/image/svg/Common/tk_img_common_arrow_down.svg");
                static const QString SVG_RIGHT = QStringLiteral(":/iconfont/image/svg/Common/tk_img_common_arrow_right.svg");
                const QPixmap* pix = TK_SVG_PIXMAP(impl->m_bThinkCollapsed ? SVG_RIGHT : SVG_DOWN, CLR_TXT_DetailsNormal);
                if (pix) impl->m_pThinkToggle->setIcon(QIcon(*pix));
            }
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
                    impl->m_pThinkContent->setPlainText(impl->m_qsThinking);
                    // Switch to response mode
                    impl->m_bInThinking = false;
                    impl->m_pThinkTimer->stop();
                    impl->m_pThinkHeader->setText(QStringLiteral("思考过程"));
                    // 响应内容开始输出, 自动收起思考区
                    impl->m_bThinkCollapsed = true;
                    impl->m_pThinkContent->setVisible(false);
                    {
                        static const QString SVG_RIGHT = QStringLiteral(":/iconfont/image/svg/Common/tk_img_common_arrow_right.svg");
                        const QPixmap* pix = TK_SVG_PIXMAP(SVG_RIGHT, CLR_TXT_DetailsNormal);
                        if (pix) impl->m_pThinkToggle->setIcon(QIcon(*pix));
                    }
                    qsRemaining = qsRemaining.mid(nEndIdx + 8); // skip "</think>"
                    // Skip leading newline after </think>
                    if (qsRemaining.startsWith(QStringLiteral("\n")))
                        qsRemaining = qsRemaining.mid(1);
                }
                else
                {
                    // All content is thinking
                    impl->m_qsThinking += qsRemaining;
                    impl->m_pThinkContent->setPlainText(impl->m_qsThinking);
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
                        impl->m_qsPending += qsBefore;
                    }
                    // Switch to thinking mode
                    impl->m_bInThinking = true;
                    impl->m_pThinkFrame->setVisible(true);
                    impl->m_bThinkCollapsed = false;
                    impl->m_pThinkContent->setVisible(true);
                    impl->m_pThinkTimer->start();
                    {
                        static const QString SVG_DOWN = QStringLiteral(":/iconfont/image/svg/Common/tk_img_common_arrow_down.svg");
                        const QPixmap* pix = TK_SVG_PIXMAP(SVG_DOWN, CLR_TXT_DetailsNormal);
                        if (pix) impl->m_pThinkToggle->setIcon(QIcon(*pix));
                    }
                    qsRemaining = qsRemaining.mid(nStartIdx + 7); // skip "<think>"
                    // Skip leading newline after <think>
                    if (qsRemaining.startsWith(QStringLiteral("\n")))
                        qsRemaining = qsRemaining.mid(1);
                }
                else
                {
                    // No tags, all content is response
                    impl->m_qsText += qsRemaining;
                    impl->m_qsPending += qsRemaining;
                    qsRemaining.clear();
                }
            }
        }

        // 触发节流刷新（16ms 后批量更新 UI, 60fps）
        if (!impl->m_pFlushTimer->isActive())
            impl->m_pFlushTimer->start();

        if (!impl->m_qsThinking.isEmpty() && !impl->m_bThinkCollapsed)
        {
            impl->m_pThinkContent->setPlainText(impl->m_qsThinking);
            QTextCursor cursor = impl->m_pThinkContent->textCursor();
            cursor.movePosition(QTextCursor::End);
            impl->m_pThinkContent->setTextCursor(cursor);
        }
    }

    void CAiStreamLabel::finish()
    {
        if (!impl)
            return;
        impl->m_bStreaming = false;
        impl->m_bInThinking = false;
        impl->m_pBlinkTimer->stop();
        impl->m_pThinkTimer->stop();
        impl->m_pFlushTimer->stop();
        // 隐藏流式光标
        impl->m_pMarkdown->setShowCursor(false);
        // 完成后做一次完整 Markdown 渲染
        impl->m_pMarkdown->setMarkdown(filterStockSelectMarkers(impl->m_qsText));
        impl->m_qsPending.clear();

        // 思考区收尾 (正常结束时 appendChunk 已自动收起, 此处处理异常未收起的情况)
        if (!impl->m_qsThinking.isEmpty())
        {
            impl->m_pThinkContent->setPlainText(impl->m_qsThinking);
            if (!impl->m_bThinkCollapsed)
            {
                impl->m_bThinkCollapsed = true;
                impl->m_pThinkContent->setVisible(false);
                impl->m_pThinkHeader->setText(QStringLiteral("已折叠 · 思考过程"));
                {
                    static const QString SVG_RIGHT = QStringLiteral(":/iconfont/image/svg/Common/tk_img_common_arrow_right.svg");
                    const QPixmap* pix = TK_SVG_PIXMAP(SVG_RIGHT, CLR_TXT_DetailsNormal);
                    if (pix) impl->m_pThinkToggle->setIcon(QIcon(*pix));
                }
            }
        }
    }

    void CAiStreamLabel::clear()
    {
        if (!impl)
            return;
        // Stop all timers
        impl->m_pBlinkTimer->stop();
        impl->m_pThinkTimer->stop();
        impl->m_pFlushTimer->stop();
        // Reset all text
        impl->m_qsText.clear();
        impl->m_qsThinking.clear();
        impl->m_qsPending.clear();
        // Reset all state flags
        impl->m_bInThinking = false;
        impl->m_bStreaming = false;
        impl->m_bCursorVisible = false;
        impl->m_bThinkCollapsed = false;
        impl->m_nThinkDots = 0;
        // Reset UI
        impl->m_pMarkdown->setMarkdown(QString());
        impl->m_pThinkContent->setPlainText(QString());
        impl->m_pThinkContent->setVisible(true);
        impl->m_pThinkFrame->setVisible(false);
        impl->m_pThinkHeader->setText(QStringLiteral("思考中"));
        // 使用与构造函数一致的图标, 而非文字字符
        impl->m_pThinkToggle->setIcon(QIcon(QStringLiteral(":/AiWidget/Resources/AiWidget/ic_arrow_down.svg")));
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
