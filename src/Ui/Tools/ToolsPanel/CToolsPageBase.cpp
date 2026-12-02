#include "CToolsPageBase.h"
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <UiResource/CThemeManager.h>

namespace tkc
{
    CToolsPageBase::CToolsPageBase(const QString& name, const QString& title, QWidget* parent)
        : tkb::CWidget(name, parent)
        , m_pLayout(nullptr)
    {
        setBackgroundColor(tkb::CLR_WIDGET_Normal);

        m_pLayout = new tkb::CWidgetList(Qt::Vertical, this);
        m_pLayout->setSpacing(0);
        m_pLayout->setMargin(32, 24, 32, 24);

        tkb::CLabel* pTitle = new tkb::CLabel(title, m_pLayout);
        QFont f = pTitle->font();
        f.setPointSize(16);
        f.setBold(true);
        pTitle->setFont(f);
        pTitle->resize(300, 30);
        m_pLayout->addFixedWidget(pTitle, tkb::WAC_MIDDLE);
        m_pLayout->addFixedSpace(20);

        setInnerStretchWidget(m_pLayout);
    }

    CToolsPageBase::~CToolsPageBase() {}

    void CToolsPageBase::addRow(const QString& label, QWidget* pControl)
    {
        tkb::CWidget* pCard = new tkb::CWidget("tools_card", m_pLayout);
        pCard->setBackgroundColor(tkb::CLR_BasicBase);
        pCard->setRadius(6);
        pCard->setFixedHeight(52);
        pCard->resize(100, 52);

        tkb::CWidgetList* pRowLayout = new tkb::CWidgetList(Qt::Horizontal, pCard);
        pRowLayout->setSpacing(0);
        pRowLayout->setMargin(16, 0, 16, 0);

        tkb::CLabel* pLabel = new tkb::CLabel(label, pRowLayout);
        pLabel->resize(200, 52);
        pRowLayout->addFixedWidget(pLabel, tkb::WAC_MIDDLE);
        pRowLayout->addStretchSpace(1);
        pControl->setParent(pRowLayout);
        pRowLayout->addFixedWidget(pControl, tkb::WAC_MIDDLE);

        pCard->setInnerStretchWidget(pRowLayout);
        m_pLayout->addFixedWidget(pCard, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(8);
    }

    void CToolsPageBase::addHeaderRow(const QStringList& columns)
    {
        tkb::CWidget* pRow = new tkb::CWidget("tools_header", m_pLayout);
        pRow->setBackgroundColor(tkb::CLR_BasicBaseDeep);
        pRow->setRadius(6);
        pRow->setFixedHeight(36);
        pRow->resize(100, 36);

        tkb::CWidgetList* pHLayout = new tkb::CWidgetList(Qt::Horizontal, pRow);
        pHLayout->setSpacing(0);
        pHLayout->setMargin(12, 0, 12, 0);

        for (r_int32 i = 0; i < columns.size(); ++i)
        {
            tkb::CLabel* pLabel = new tkb::CLabel(columns[i], pHLayout);
            QFont f = pLabel->font();
            f.setPointSize(9);
            f.setBold(true);
            pLabel->setFont(f);
            pLabel->resize(100, 36);
            pHLayout->addFixedWidget(pLabel, tkb::WAC_MIDDLE);
        }

        pRow->setInnerStretchWidget(pHLayout);
        m_pLayout->addFixedWidget(pRow, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(2);
    }

    void CToolsPageBase::addDataRow(const QStringList& columns)
    {
        tkb::CWidget* pCard = new tkb::CWidget("tools_data_row", m_pLayout);
        pCard->setBackgroundColor(tkb::CLR_BasicBase);
        pCard->setRadius(6);
        pCard->setFixedHeight(40);
        pCard->resize(100, 40);

        tkb::CWidgetList* pRowLayout = new tkb::CWidgetList(Qt::Horizontal, pCard);
        pRowLayout->setSpacing(0);
        pRowLayout->setMargin(12, 0, 12, 0);

        for (r_int32 i = 0; i < columns.size(); ++i)
        {
            tkb::CLabel* pLabel = new tkb::CLabel(columns[i], pRowLayout);
            QFont f = pLabel->font();
            f.setPointSize(9);
            pLabel->setFont(f);
            pLabel->resize(100, 40);
            pRowLayout->addFixedWidget(pLabel, tkb::WAC_MIDDLE);
        }

        pCard->setInnerStretchWidget(pRowLayout);
        m_pLayout->addFixedWidget(pCard, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(4);
    }

    void CToolsPageBase::addCard(const QString& title, const QString& value, const QColor& color)
    {
        tkb::CWidget* pCard = new tkb::CWidget("tools_summary_card", m_pLayout);
        pCard->setBackgroundColor(tkb::CLR_BasicBase);
        pCard->setRadius(8);
        pCard->setFixedHeight(80);
        pCard->resize(100, 80);

        tkb::CWidgetList* pCardLayout = new tkb::CWidgetList(Qt::Vertical, pCard);
        pCardLayout->setSpacing(4);
        pCardLayout->setMargin(20, 16, 20, 16);

        tkb::CLabel* pTitle = new tkb::CLabel(title, pCardLayout);
        QFont titleFont = pTitle->font();
        titleFont.setPointSize(9);
        pTitle->setFont(titleFont);
        pTitle->resize(200, 18);
        pCardLayout->addFixedWidget(pTitle, tkb::WAC_MIDDLE);

        tkb::CLabel* pValue = new tkb::CLabel(value, pCardLayout);
        QFont valFont = pValue->font();
        valFont.setPointSize(16);
        valFont.setBold(true);
        pValue->setFont(valFont);
        pValue->resize(200, 28);
        pValue->setStyleSheet(QString("color: %1;").arg(color.name()));
        pCardLayout->addFixedWidget(pValue, tkb::WAC_MIDDLE);

        pCard->setInnerStretchWidget(pCardLayout);
        m_pLayout->addFixedWidget(pCard, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(8);
    }

    void CToolsPageBase::addSpacing(r_int32 nSpace)
    {
        m_pLayout->addFixedSpace(nSpace);
    }
}
