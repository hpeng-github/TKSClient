#include "CAiPromptInput.h"
#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/BaseWidget/CFrame.h>
#include <QWidget/BaseWidget/CTextEdit.h>
#include <UiResource/CThemeManager.h>
#include <QtGui/qevent.h>
#include <QtWidgets/qapplication.h>

namespace tkb
{
    // Button IDs
    static constexpr r_int32 BTN_ID_QUICK_BASE = 9101;  // 9101-9106 quick action buttons
    static constexpr r_int32 BTN_ID_SEND       = 9107;
    static constexpr r_int32 BTN_ID_ABORT      = 9108;

    struct QuickActionInfo
    {
        r_int32     nActionID;
        const char* szLabel;
        const char* szParam;
    };

    static const QuickActionInfo kQuickActions[] = {
        { AI_QUICK_ACTION_MARKET_ANALYSIS,    "行情分析",   "market_analysis" },
        { AI_QUICK_ACTION_POSITION_DIAGNOSIS, "持仓诊断",   "position_diagnosis" },
        { AI_QUICK_ACTION_STRATEGY_GENERATE,  "策略生成",   "strategy_generate" },
        { AI_QUICK_ACTION_RISK_ALERT,         "风险预警",   "risk_alert" },
        { AI_QUICK_ACTION_BACKTEST_SUMMARY,   "回测总结",   "backtest_summary" },
        { AI_QUICK_ACTION_INDICATOR_EXPLAIN,  "指标解读",   "indicator_explain" },
        { AI_QUICK_ACTION_STOCK_SCREEN,       "智能选股",   "stock_screen" },
        { AI_QUICK_ACTION_SECTOR_ROTATION,    "板块轮动",   "sector_rotation" },
        { AI_QUICK_ACTION_ORDER_FLOW,         "资金流向",   "order_flow" },
        { AI_QUICK_ACTION_FUNDAMENTAL_ANALYSIS, "基本面",   "fundamental_analysis" },
    };

    class CAiPromptInputPrivate
    {
    public:
        CAiPromptInputPrivate(CAiPromptInput* _this)
            : impl(_this)
            , m_pMainFrame(nullptr)
            , m_pQuickLayout(nullptr)
            , m_pInputLayout(nullptr)
            , m_pTextEdit(nullptr)
            , m_pSendButton(nullptr)
            , m_pAbortButton(nullptr)
        {}

        CAiPromptInput*     impl;
        CFrame*             m_pMainFrame;
        QHBoxLayout*        m_pQuickLayout;
        QHBoxLayout*        m_pInputLayout;
        CTextEdit*          m_pTextEdit;
        CPushButton*        m_pSendButton;
        CPushButton*        m_pAbortButton;
        QList<CPushButton*> m_quickButtons;
    };

    CAiPromptInput::CAiPromptInput(QWidget* pParent)
        : CWidget("ai_prompt_input", pParent)
    {
        impl = boost::make_shared<CAiPromptInputPrivate>(this);

        QVBoxLayout* pOuterLayout = new QVBoxLayout(this);
        pOuterLayout->setContentsMargins(0, 0, 0, 0);
        pOuterLayout->setSpacing(0);

        impl->m_pMainFrame = new CFrame(this);
        impl->m_pMainFrame->setObjectName("ai_prompt_frame");
        QVBoxLayout* pFrameLayout = new QVBoxLayout(impl->m_pMainFrame);
        pFrameLayout->setContentsMargins(12, 8, 12, 10);
        pFrameLayout->setSpacing(6);

        // Quick action buttons row
        impl->m_pQuickLayout = new QHBoxLayout();
        impl->m_pQuickLayout->setSpacing(8);
        impl->m_pQuickLayout->setContentsMargins(0, 0, 0, 0);

        r_int32 nBtnID = BTN_ID_QUICK_BASE;
        for (r_int32 i = 0; i < r_int32(sizeof(kQuickActions)/sizeof(kQuickActions[0])); ++i)
        {
            const QuickActionInfo& action = kQuickActions[i];
            CPushButton* pBtn = new CPushButton(nBtnID++, impl->m_pMainFrame);
            pBtn->setText(QString::fromUtf8(action.szLabel));
            pBtn->setObjectName("ai_quick_btn");
            pBtn->setCursor(Qt::PointingHandCursor);
            impl->m_pQuickLayout->addWidget(pBtn);
            impl->m_quickButtons.append(pBtn);

            connect(pBtn, &QAbstractButton::clicked, this, [this, action]() {
                emit quickActionTriggered(action.nActionID, QString::fromUtf8(action.szParam));
            });
        }
        impl->m_pQuickLayout->addStretch();

        pFrameLayout->addLayout(impl->m_pQuickLayout);

        // Input row
        impl->m_pInputLayout = new QHBoxLayout();
        impl->m_pInputLayout->setSpacing(8);
        impl->m_pInputLayout->setContentsMargins(0, 0, 0, 0);

        impl->m_pTextEdit = new CTextEdit(impl->m_pMainFrame);
        impl->m_pTextEdit->setObjectName("ai_text_edit");
        impl->m_pTextEdit->setPlaceholderText(QStringLiteral("输入消息，Enter 发送，Shift+Enter 换行..."));
        impl->m_pTextEdit->setMaximumHeight(150);
        impl->m_pTextEdit->setMinimumHeight(80);
        impl->m_pTextEdit->installEventFilter(this);

        impl->m_pAbortButton = new CPushButton(BTN_ID_ABORT, impl->m_pMainFrame);
        impl->m_pAbortButton->setText(QStringLiteral("终止"));
        impl->m_pAbortButton->setObjectName("ai_abort_btn");
        impl->m_pAbortButton->setCursor(Qt::PointingHandCursor);
        {
            const QPixmap* pixAbort = TK_SVG_PIXMAP(
                QStringLiteral(":/ai_widget/image/svg/AiWidget/tk_img_ai_abort.svg"),
                CLR_StatusDanger);
            if (pixAbort) impl->m_pAbortButton->setIcon(QIcon(*pixAbort));
        }
        impl->m_pAbortButton->setIconSize(QSize(14, 14));
        impl->m_pAbortButton->setVisible(false);

        impl->m_pSendButton = new CPushButton(BTN_ID_SEND, impl->m_pMainFrame);
        impl->m_pSendButton->setText(QStringLiteral("发送"));
        impl->m_pSendButton->setObjectName("ai_send_btn");
        impl->m_pSendButton->setCursor(Qt::PointingHandCursor);
        {
            const QPixmap* pixSend = TK_SVG_PIXMAP(
                QStringLiteral(":/ai_widget/image/svg/AiWidget/tk_img_ai_send.svg"),
                CLR_TXT_InvertNormal);
            if (pixSend) impl->m_pSendButton->setIcon(QIcon(*pixSend));
        }
        impl->m_pSendButton->setIconSize(QSize(14, 14));

        impl->m_pInputLayout->addWidget(impl->m_pTextEdit, 1);
        impl->m_pInputLayout->addWidget(impl->m_pAbortButton);
        impl->m_pInputLayout->addWidget(impl->m_pSendButton);

        pFrameLayout->addLayout(impl->m_pInputLayout);

        pOuterLayout->addWidget(impl->m_pMainFrame);

        setStyleSheet(buildStyleSheet());

        connect(impl->m_pSendButton, &QAbstractButton::clicked, this, [this]() {
            emit sendRequested(impl->m_pTextEdit->toPlainText());
        });
        connect(impl->m_pAbortButton, &QAbstractButton::clicked, this, [this]() {
            emit abortRequested();
        });

        // 输入框动态高度：随内容行数增长，最小36px 最大120px
        connect(impl->m_pTextEdit, &QTextEdit::textChanged, this, [this]() {
            adjustInputHeight();
        });
    }

    CAiPromptInput::~CAiPromptInput()
    {
    }

    QString CAiPromptInput::text() const
    {
        if (!impl || !impl->m_pTextEdit)
            return {};
        return impl->m_pTextEdit->toPlainText();
    }

    void CAiPromptInput::clear()
    {
        if (!impl || !impl->m_pTextEdit)
            return;
        impl->m_pTextEdit->clear();
    }

    void CAiPromptInput::setStreaming(bool bStreaming)
    {
        if (!impl || !impl->m_pSendButton || !impl->m_pAbortButton)
            return;
        impl->m_pSendButton->setVisible(!bStreaming);
        impl->m_pAbortButton->setVisible(bStreaming);
        if (impl->m_pTextEdit)
            impl->m_pTextEdit->setReadOnly(bStreaming);
    }

    QString CAiPromptInput::buildStyleSheet()
    {
        return QString(
            "QFrame#ai_prompt_frame {"
            "  background-color: %1;"
            "  border-top: 1px solid %2;"
            "}"
            "QTextEdit#ai_text_edit {"
            "  background-color: %3;"
            "  border: 1px solid %4;"
            "  border-radius: 10px;"
            "  color: %5;"
            "  font-size: 14px;"
            "  padding: 8px 12px;"
            "  selection-background-color: %6;"
            "}"
            "QTextEdit#ai_text_edit:focus {"
            "  border: 1px solid %6;"
            "}"
            "QPushButton#ai_send_btn {"
            "  background-color: %6;"
            "  border: none;"
            "  border-radius: 8px;"
            "  color: #FFFFFF;"
            "  font-size: 13px;"
            "  font-weight: bold;"
            "  padding: 8px 20px;"
            "  min-width: 56px;"
            "}"
            "QPushButton#ai_send_btn:hover {"
            "  background-color: %7;"
            "}"
            "QPushButton#ai_send_btn:pressed {"
            "  background-color: %8;"
            "}"
            "QPushButton#ai_send_btn:disabled {"
            "  background-color: %9;"
            "  color: %10;"
            "}"
            "QPushButton#ai_abort_btn {"
            "  background-color: transparent;"
            "  border: 1px solid %11;"
            "  border-radius: 8px;"
            "  color: %11;"
            "  font-size: 13px;"
            "  padding: 7px 16px;"
            "}"
            "QPushButton#ai_abort_btn:hover {"
            "  background-color: %11;"
            "  color: #FFFFFF;"
            "}"
            "QPushButton#ai_quick_btn {"
            "  background-color: %12;"
            "  border: 1px solid %13;"
            "  border-radius: 14px;"
            "  color: %14;"
            "  font-size: 12px;"
            "  padding: 4px 12px;"
            "}"
            "QPushButton#ai_quick_btn:hover {"
            "  background-color: %15;"
            "  border-color: %6;"
            "  color: %5;"
            "}"
            "QPushButton#ai_quick_btn:pressed {"
            "  background-color: %6;"
            "  color: #FFFFFF;"
            "  border-color: %6;"
            "}"
        ).arg(
            TK_CLR(CLR_WIDGET_Normal).name(),        // %1  - frame background
            TK_CLR(CLR_LINE_SPILTTER).name(),        // %2  - frame top border
            TK_CLR(CLR_Search_Base).name(),          // %3  - text edit background
            TK_CLR(CLR_Search_Border).name(),        // %4  - text edit border
            TK_CLR(CLR_TXT_Normal).name(),           // %5  - text color
            TK_CLR(CLR_PrimaryNormal).name(),        // %6  - primary (selection/send/focus)
            TK_CLR(CLR_PrimaryHover).name(),         // %7  - send hover
            TK_CLR(CLR_PrimaryPress).name(),         // %8  - send pressed
            TK_CLR(CLR_BasicBase).name(),            // %9  - send disabled bg
            TK_CLR(CLR_TXT_DetailsNormal).name(),    // %10 - send disabled text
            TK_CLR(CLR_StatusDanger).name(),         // %11 - abort border
            TK_CLR(CLR_BasicBase).name(),            // %12 - quick btn bg
            TK_CLR(CLR_BasicBorder).name(),          // %13 - quick btn border
            TK_CLR(CLR_TXT_DetailsNormal).name(),    // %14 - quick btn text
            TK_CLR(CLR_BasicHover).name()            // %15 - quick btn hover bg
        );
    }

    void CAiPromptInput::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {
        setStyleSheet(buildStyleSheet());
    }

    void CAiPromptInput::adjustInputHeight()
    {
        if (!impl || !impl->m_pTextEdit)
            return;
        QTextDocument* pDoc = impl->m_pTextEdit->document();
        // 使用 viewport 宽度，若为 0 则用控件宽度减去边框和 padding
        int nViewportW = impl->m_pTextEdit->viewport()->width();
        if (nViewportW <= 0)
            nViewportW = impl->m_pTextEdit->width() - 26; // 减去 padding(24) + border(2)
        if (nViewportW > 0)
            pDoc->setTextWidth(nViewportW);
        // padding 8*2 + border 1*2 = 18
        int nDocHeight = static_cast<int>(pDoc->size().height()) + 18;
        int nHeight = qMax(80, qMin(150, nDocHeight));
        impl->m_pTextEdit->setFixedHeight(nHeight);
    }

    void CAiPromptInput::resizeEvent(QResizeEvent* pEvent)
    {
        CWidget::resizeEvent(pEvent);
        adjustInputHeight();
    }

    bool CAiPromptInput::eventFilter(QObject* pObj, QEvent* pEvent)
    {
        if (pObj == impl->m_pTextEdit && pEvent->type() == QEvent::KeyPress)
        {
            QKeyEvent* pKeyEvent = static_cast<QKeyEvent*>(pEvent);
            if (pKeyEvent->key() == Qt::Key_Return || pKeyEvent->key() == Qt::Key_Enter)
            {
                if (pKeyEvent->modifiers() & Qt::ShiftModifier)
                    return false; // Shift+Enter → newline (default behavior)
                // Enter → send
                QString qsText = impl->m_pTextEdit->toPlainText().trimmed();
                if (!qsText.isEmpty())
                {
                    emit sendRequested(impl->m_pTextEdit->toPlainText());
                    impl->m_pTextEdit->clear();
                }
                return true; // consume event
            }
        }
        return CWidget::eventFilter(pObj, pEvent);
    }

    void CAiPromptInput::paintEvent(QPaintEvent* pEvent)
    {
        CWidget::paintEvent(pEvent);
    }
}
