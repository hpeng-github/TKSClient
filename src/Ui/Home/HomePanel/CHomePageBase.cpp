#include "CHomePageBase.h"
#include <QWidget/BaseWidget/CLabel.h>
#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <UiResource/CQtAwesomeHelper.h>
#include <UiResource/CThemeManager.h>
namespace tkc
{
    CHomePageBase::CHomePageBase(const QString& name, const QString& title, QWidget* parent)
        : tkb::CWidget(name, parent), m_pLayout(nullptr)
    {
        setBackgroundColor(tkb::CLR_WIDGET_Normal);
        m_pLayout = new tkb::CWidgetList(Qt::Vertical, this);
        m_pLayout->setSpacing(0);
        m_pLayout->setMargin(32, 24, 32, 24);

        tkb::CLabel* pTitle = new tkb::CLabel(title, m_pLayout);
        QFont f = pTitle->font();
        f.setPointSize(16); f.setBold(true);
        pTitle->setFont(f);
        pTitle->resize(300, 30);
        m_pLayout->addFixedWidget(pTitle, tkb::WAC_MIDDLE);
        m_pLayout->addFixedSpace(20);
        setInnerStretchWidget(m_pLayout);
    }
    CHomePageBase::~CHomePageBase() {}

    void CHomePageBase::addCard(const QString& title, const QString& value, const QColor& color)
    {
        tkb::CWidget* pCard = new tkb::CWidget("home_card", m_pLayout);
        pCard->setBackgroundColor(tkb::CLR_BasicBase);
        pCard->setRadius(8);
        pCard->setFixedHeight(80);
        pCard->resize(100, 80);

        tkb::CWidgetList* pCardLayout = new tkb::CWidgetList(Qt::Vertical, pCard);
        pCardLayout->setSpacing(4);
        pCardLayout->setMargin(20, 16, 20, 16);

        tkb::CLabel* pTitle = new tkb::CLabel(title, pCardLayout);
        QFont tf = pTitle->font(); tf.setPointSize(9);
        pTitle->setFont(tf); pTitle->resize(200, 18);
        pCardLayout->addFixedWidget(pTitle, tkb::WAC_MIDDLE);

        tkb::CLabel* pValue = new tkb::CLabel(value, pCardLayout);
        QFont vf = pValue->font(); vf.setPointSize(16); vf.setBold(true);
        pValue->setFont(vf); pValue->resize(200, 28);
        pValue->setStyleSheet(QString("color: %1;").arg(color.name()));
        pCardLayout->addFixedWidget(pValue, tkb::WAC_MIDDLE);

        pCard->setInnerStretchWidget(pCardLayout);
        m_pLayout->addFixedWidget(pCard, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(8);
    }

    void CHomePageBase::addHeaderRow(const QStringList& columns)
    {
        tkb::CWidget* pRow = new tkb::CWidget("home_header", m_pLayout);
        pRow->setBackgroundColor(tkb::CLR_BasicBaseDeep);
        pRow->setRadius(6);
        pRow->setFixedHeight(36);
        pRow->resize(100, 36);

        tkb::CWidgetList* pH = new tkb::CWidgetList(Qt::Horizontal, pRow);
        pH->setSpacing(0); pH->setMargin(12, 0, 12, 0);
        for (r_int32 i = 0; i < columns.size(); ++i)
        {
            tkb::CLabel* pL = new tkb::CLabel(columns[i], pH);
            QFont f = pL->font(); f.setPointSize(9); f.setBold(true);
            pL->setFont(f); pL->resize(100, 36);
            pH->addFixedWidget(pL, tkb::WAC_MIDDLE);
        }
        pRow->setInnerStretchWidget(pH);
        m_pLayout->addFixedWidget(pRow, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(2);
    }

    void CHomePageBase::addDataRow(const QStringList& columns)
    {
        tkb::CWidget* pCard = new tkb::CWidget("home_data_row", m_pLayout);
        pCard->setBackgroundColor(tkb::CLR_BasicBase);
        pCard->setRadius(6);
        pCard->setFixedHeight(40);
        pCard->resize(100, 40);

        tkb::CWidgetList* pR = new tkb::CWidgetList(Qt::Horizontal, pCard);
        pR->setSpacing(0); pR->setMargin(12, 0, 12, 0);
        for (r_int32 i = 0; i < columns.size(); ++i)
        {
            tkb::CLabel* pL = new tkb::CLabel(columns[i], pR);
            QFont f = pL->font(); f.setPointSize(9);
            pL->setFont(f); pL->resize(100, 40);
            pR->addFixedWidget(pL, tkb::WAC_MIDDLE);
        }
        pCard->setInnerStretchWidget(pR);
        m_pLayout->addFixedWidget(pCard, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(4);
    }

    void CHomePageBase::addSpacing(r_int32 nSpace) { m_pLayout->addFixedSpace(nSpace); }

    void CHomePageBase::addWidget(QWidget* pWidget, r_int32 nHeight)
    {
        pWidget->setFixedHeight(nHeight);
        m_pLayout->addFixedWidget(pWidget, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(12);
    }

    void CHomePageBase::addSectionTitle(const QString& title, const QColor& accent, r_int32 faIcon)
    {
        if (faIcon != 0 && accent.isValid())
        {
            tkb::CWidget* pContainer = new tkb::CWidget(QString(), m_pLayout);
            pContainer->setFixedHeight(22);
            QHBoxLayout* pHL = new QHBoxLayout(pContainer);
            pHL->setContentsMargins(0, 0, 0, 0);
            pHL->setSpacing(6);

            tkb::CLabel* pIcon = new tkb::CLabel(pContainer);
            QVariantMap opts;
            opts["color"] = QVariant::fromValue(accent);
            QIcon icon = tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, faIcon, opts);
            pIcon->setPixmap(icon.pixmap(QSize(14, 14)));
            pIcon->setFixedSize(16, 16);
            pHL->addWidget(pIcon);

            tkb::CLabel* pTitle = new tkb::CLabel(title, pContainer);
            QFont f = pTitle->font();
            f.setPointSize(10);
            f.setBold(true);
            pTitle->setFont(f);
            pTitle->setStyleSheet(QString("color: %1;").arg(TK_COLOR(tkb::CLR_TXT_Normal)->name()));
            pHL->addWidget(pTitle);
            pHL->addStretch();

            m_pLayout->addFixedWidget(pContainer, tkb::WAC_FORWARD);
        }
        else
        {
            tkb::CLabel* pTitle = new tkb::CLabel(title, m_pLayout);
            QFont f = pTitle->font();
            f.setPointSize(10);
            f.setBold(true);
            pTitle->setFont(f);
            pTitle->setStyleSheet(QString("color: %1; padding-left: 2px;")
                .arg(TK_COLOR(tkb::CLR_TXT_Normal)->name()));
            pTitle->resize(200, 20);
            m_pLayout->addFixedWidget(pTitle, tkb::WAC_FORWARD);
        }
        m_pLayout->addFixedSpace(6);
    }

    QList<tkb::CLabel*> CHomePageBase::addHCardRow(const QStringList& titles,
                                               const QStringList& values,
                                               const QList<QColor>& colors)
    {
        QList<tkb::CLabel*> valueLabels;

        tkb::CWidget* pRow = new tkb::CWidget("home_hcard_row", m_pLayout);
        pRow->setFixedHeight(80);

        tkb::CWidgetList* pHL = new tkb::CWidgetList(Qt::Horizontal, pRow);
        pHL->setSpacing(12);
        pHL->setMargin(0, 0, 0, 0);

        r_int32 nCount = titles.size();
        for (r_int32 i = 0; i < nCount; ++i)
        {
            QColor clr = i < colors.size() ? colors[i] : TK_CLR(tkb::CLR_TXT_Normal);

            tkb::CWidget* pCard = new tkb::CWidget("home_hcard", pHL);
            pCard->setBackgroundColor(tkb::CLR_BasicBase);
            pCard->setRadius(8);
            pCard->setFixedHeight(80);

            // 卡片内: 左色条 + 内容区
            tkb::CWidgetList* pCardHL = new tkb::CWidgetList(Qt::Horizontal, pCard);
            pCardHL->setSpacing(0);
            pCardHL->setMargin(0, 0, 0, 0);

            // 左侧3px彩色竖条
            QWidget* pAccent = new tkb::CWidget(QString(), pCardHL);
            pAccent->setFixedWidth(3);
            pAccent->setStyleSheet(QString("background: %1; border-top-left-radius: 8px; border-bottom-left-radius: 8px;")
                .arg(clr.name()));
            pCardHL->addFixedWidget(pAccent, tkb::WAC_FILL);

            // 内容区
            tkb::CWidgetList* pVL = new tkb::CWidgetList(Qt::Vertical, pCardHL);
            pVL->setSpacing(4);
            pVL->setMargin(16, 14, 16, 14);

            tkb::CLabel* pTitle = new tkb::CLabel(titles[i], pVL);
            QFont tf = pTitle->font(); tf.setPointSize(9);
            pTitle->setFont(tf);
            pTitle->setStyleSheet("color: #6B7280;");
            pVL->addFixedWidget(pTitle, tkb::WAC_MIDDLE);

            tkb::CLabel* pValue = new tkb::CLabel(values.value(i), pVL);
            QFont vf = pValue->font(); vf.setPointSize(20); vf.setBold(true);
            pValue->setFont(vf);
            pValue->setStyleSheet(QString("color: %1;").arg(clr.name()));
            pVL->addFixedWidget(pValue, tkb::WAC_MIDDLE);

            pCardHL->addStretchWidget(pVL, 1);
            pCard->setInnerStretchWidget(pCardHL);
            pHL->addStretchWidget(pCard, 1);

            valueLabels.append(pValue);
        }

        pRow->setInnerStretchWidget(pHL);
        m_pLayout->addFixedWidget(pRow, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(10);
        return valueLabels;
    }
}
