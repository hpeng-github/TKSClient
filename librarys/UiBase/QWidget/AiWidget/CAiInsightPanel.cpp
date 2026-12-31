#include "CAiInsightPanel.h"
#include <QWidget/BaseWidget/CLabel.h>
#include <QWidget/BaseWidget/CTextEdit.h>
#include <UiResource/CThemeManager.h>

namespace tkb
{
    static QString buildInsightStyle()
    {
        QColor clrWidget  = TK_CLR(CLR_WIDGET_Normal);
        QColor clrBase    = TK_CLR(CLR_BasicBase);
        QColor clrBorder  = TK_CLR(CLR_BasicBorder);
        QColor clrTitle   = TK_CLR(CLR_TXT_Normal);
        QColor clrText    = TK_CLR(CLR_TXT_DetailsNormal);
        QColor clrSplit   = TK_CLR(CLR_LINE_SPILTTER);

        return QStringLiteral(
            "CAiInsightPanel { background-color: %1; border: none; border-right: 1px solid %2; }"
            "QLabel#ai_insight_title { font-weight: bold; font-size: 14px; color: %3; background: transparent; border: none; }"
            "QTextEdit#ai_insight_content { background-color: %4; border: 1px solid %5; border-radius: 8px; "
            "color: %6; font-size: 13px; padding: 8px; selection-background-color: %7; }"
        ).arg(clrWidget.name(), clrSplit.name(), clrTitle.name(),
              clrBase.name(), clrBorder.name(), clrText.name(),
              TK_CLR(CLR_PrimaryNormal).name());
    }

    class CAiInsightPanelPrivate
    {
    public:
        CAiInsightPanelPrivate(CAiInsightPanel* _this)
            : impl(_this)
            , m_pTitleLabel(nullptr)
            , m_pContentEdit(nullptr)
        {}

        CAiInsightPanel*    impl;
        CLabel*             m_pTitleLabel;
        CTextEdit*          m_pContentEdit;
    };

    CAiInsightPanel::CAiInsightPanel(QWidget* pParent)
        : CWidget("ai_insight_panel", pParent)
    {
        impl = boost::make_shared<CAiInsightPanelPrivate>(this);

        setBackgroundColor(CLR_WIDGET_Normal);

        QVBoxLayout* pLayout = new QVBoxLayout(this);
        pLayout->setContentsMargins(12, 10, 12, 10);
        pLayout->setSpacing(8);

        impl->m_pTitleLabel = new CLabel(QString(), this);
        impl->m_pTitleLabel->setObjectName("ai_insight_title");

        impl->m_pContentEdit = new CTextEdit(this);
        impl->m_pContentEdit->setObjectName("ai_insight_content");
        impl->m_pContentEdit->setReadOnly(true);

        pLayout->addWidget(impl->m_pTitleLabel);
        pLayout->addWidget(impl->m_pContentEdit);

        setStyleSheet(buildInsightStyle());
    }

    CAiInsightPanel::~CAiInsightPanel()
    {
    }

    void CAiInsightPanel::setTitle(const QString& qsTitle)
    {
        if (!impl || !impl->m_pTitleLabel)
            return;
        impl->m_pTitleLabel->setText(qsTitle);
    }

    void CAiInsightPanel::setContent(const QString& qsContent)
    {
        if (!impl || !impl->m_pContentEdit)
            return;
        impl->m_pContentEdit->setHtml(qsContent);
    }

    void CAiInsightPanel::clear()
    {
        if (!impl)
            return;
        if (impl->m_pTitleLabel)
            impl->m_pTitleLabel->setText(QString());
        if (impl->m_pContentEdit)
            impl->m_pContentEdit->clear();
    }

    void CAiInsightPanel::paintEvent(QPaintEvent* pEvent)
    {
        CWidget::paintEvent(pEvent);
    }

    void CAiInsightPanel::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {
        CWidget::themeChanged(omd, nmd);
        setBackgroundColor(CLR_WIDGET_Normal);
        setStyleSheet(buildInsightStyle());
    }
}
