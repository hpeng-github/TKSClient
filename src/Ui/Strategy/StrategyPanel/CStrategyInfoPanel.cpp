#include "CStrategyInfoPanel.h"

#include <UiResource/CThemeDef.h>
#include <UiResource/CThemeManager.h>

namespace tkc
{
    CStrategyInfoPanel::CStrategyInfoPanel(QWidget* parent)
        : tkb::CWidget("strategy_info_panel", parent, true)  // bOpaquePaint=true
        , m_pLblNameValue(nullptr)
        , m_pLblStatusValue(nullptr)
        , m_pLblLastRunValue(nullptr)
        , m_pLblDescValue(nullptr)
    {
        QHBoxLayout* pLayout = new QHBoxLayout(this);
        pLayout->setSpacing(24);
        pLayout->setContentsMargins(16, 6, 16, 6);

        // 名称 — 加粗显示
        tkb::CLabel* pNameTitle = new tkb::CLabel(QStringLiteral("策略"), this);
        pNameTitle->setStyleSheet(QString("color: %1; font-size: 12px;")
            .arg(TK_CLR(tkb::CLR_TXT_DetailsNormal).name()));
        pLayout->addWidget(pNameTitle);

        m_pLblNameValue = new tkb::CLabel(QStringLiteral("--"), this);
        m_pLblNameValue->setStyleSheet(QString("color: %1; font-size: 13px; font-weight: bold;")
            .arg(TK_CLR(tkb::CLR_TXT_Normal).name()));
        pLayout->addWidget(m_pLblNameValue);

        // 分隔竖线
        tkb::CLabel* pSep1 = new tkb::CLabel(this);
        pSep1->setFixedWidth(1);
        pSep1->setStyleSheet(QString("background: %1;").arg(TK_CLR(tkb::CLR_BasicBorder).name()));
        pLayout->addWidget(pSep1);

        // 状态
        tkb::CLabel* pStatusTitle = new tkb::CLabel(QStringLiteral("状态"), this);
        pStatusTitle->setStyleSheet(QString("color: %1; font-size: 12px;")
            .arg(TK_CLR(tkb::CLR_TXT_DetailsNormal).name()));
        pLayout->addWidget(pStatusTitle);

        m_pLblStatusValue = new tkb::CLabel(QStringLiteral("--"), this);
        m_pLblStatusValue->setStyleSheet(QString("color: %1; font-size: 13px;")
            .arg(TK_CLR(tkb::CLR_TXT_Normal).name()));
        pLayout->addWidget(m_pLblStatusValue);

        // 分隔竖线
        tkb::CLabel* pSep2 = new tkb::CLabel(this);
        pSep2->setFixedWidth(1);
        pSep2->setStyleSheet(QString("background: %1;").arg(TK_CLR(tkb::CLR_BasicBorder).name()));
        pLayout->addWidget(pSep2);

        // 最后运行
        tkb::CLabel* pRunTitle = new tkb::CLabel(QStringLiteral("最后运行"), this);
        pRunTitle->setStyleSheet(QString("color: %1; font-size: 12px;")
            .arg(TK_CLR(tkb::CLR_TXT_DetailsNormal).name()));
        pLayout->addWidget(pRunTitle);

        m_pLblLastRunValue = new tkb::CLabel(QStringLiteral("--"), this);
        m_pLblLastRunValue->setStyleSheet(QString("color: %1; font-size: 13px;")
            .arg(TK_CLR(tkb::CLR_TXT_Normal).name()));
        pLayout->addWidget(m_pLblLastRunValue);

        // 分隔竖线
        tkb::CLabel* pSep3 = new tkb::CLabel(this);
        pSep3->setFixedWidth(1);
        pSep3->setStyleSheet(QString("background: %1;").arg(TK_CLR(tkb::CLR_BasicBorder).name()));
        pLayout->addWidget(pSep3);

        // 描述
        tkb::CLabel* pDescTitle = new tkb::CLabel(QStringLiteral("描述"), this);
        pDescTitle->setStyleSheet(QString("color: %1; font-size: 12px;")
            .arg(TK_CLR(tkb::CLR_TXT_DetailsNormal).name()));
        pLayout->addWidget(pDescTitle);

        m_pLblDescValue = new tkb::CLabel(QStringLiteral("--"), this);
        m_pLblDescValue->setStyleSheet(QString("color: %1; font-size: 13px;")
            .arg(TK_CLR(tkb::CLR_TXT_Normal).name()));
        pLayout->addWidget(m_pLblDescValue);

        pLayout->addStretch();
    }

    CStrategyInfoPanel::~CStrategyInfoPanel()
    {
    }

    void CStrategyInfoPanel::setStrategyMeta(const tkc::SStrategyMeta& meta)
    {
        m_pLblNameValue->setText(meta.m_qsName);

        QString qsStatusText;
        QColor clrStatus;
        switch (meta.m_eStatus)
        {
        case STRATEGY_RUNNING:
            qsStatusText = QStringLiteral("运行中");
            clrStatus = TK_CLR(tkb::CLR_Price_Up);
            break;
        case STRATEGY_ERROR:
            qsStatusText = QStringLiteral("错误");
            clrStatus = TK_CLR(tkb::CLR_Price_Down);
            break;
        case STRATEGY_STOPPED:
        default:
            qsStatusText = QStringLiteral("已停止");
            clrStatus = TK_CLR(tkb::CLR_TXT_Normal);
            break;
        }
        m_pLblStatusValue->setText(qsStatusText);
        m_pLblStatusValue->setStyleSheet(
            QString("color: %1; font-size: 13px;").arg(clrStatus.name()));

        if (meta.m_dtLastRun.isValid())
            m_pLblLastRunValue->setText(meta.m_dtLastRun.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
        else
            m_pLblLastRunValue->setText(QStringLiteral("--"));

        m_pLblDescValue->setText(meta.m_qsDescription.isEmpty()
            ? QStringLiteral("--") : meta.m_qsDescription);
    }
}
