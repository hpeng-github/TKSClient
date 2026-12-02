#include "CProfilePageBase.h"
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <UiResource/CThemeManager.h>
namespace tkc
{
    CProfilePageBase::CProfilePageBase(const QString& name, const QString& title, QWidget* parent)
        : tkb::CWidget(name, parent), m_pLayout(nullptr)
    {
        setBackgroundColor(tkb::CLR_WIDGET_Normal);
        m_pLayout = new tkb::CWidgetList(Qt::Vertical, this);
        m_pLayout->setSpacing(0);
        m_pLayout->setMargin(32, 24, 32, 24);
        tkb::CLabel* pTitle = new tkb::CLabel(title, m_pLayout);
        QFont f = pTitle->font(); f.setPointSize(16); f.setBold(true);
        pTitle->setFont(f); pTitle->resize(300, 30);
        m_pLayout->addFixedWidget(pTitle, tkb::WAC_MIDDLE);
        m_pLayout->addFixedSpace(20);
        setInnerStretchWidget(m_pLayout);
    }
    CProfilePageBase::~CProfilePageBase() {}

    void CProfilePageBase::addCard(const QString& title, const QString& value, const QColor& color)
    {
        tkb::CWidget* pCard = new tkb::CWidget("profile_card", m_pLayout);
        pCard->setBackgroundColor(tkb::CLR_BasicBase); pCard->setRadius(8);
        pCard->setFixedHeight(80); pCard->resize(100, 80);
        tkb::CWidgetList* pCL = new tkb::CWidgetList(Qt::Vertical, pCard);
        pCL->setSpacing(4); pCL->setMargin(20, 16, 20, 16);
        tkb::CLabel* pT = new tkb::CLabel(title, pCL);
        QFont tf = pT->font(); tf.setPointSize(9); pT->setFont(tf); pT->resize(200, 18);
        pCL->addFixedWidget(pT, tkb::WAC_MIDDLE);
        tkb::CLabel* pV = new tkb::CLabel(value, pCL);
        QFont vf = pV->font(); vf.setPointSize(16); vf.setBold(true);
        pV->setFont(vf); pV->resize(200, 28);
        pV->setStyleSheet(QString("color: %1;").arg(color.name()));
        pCL->addFixedWidget(pV, tkb::WAC_MIDDLE);
        pCard->setInnerStretchWidget(pCL);
        m_pLayout->addFixedWidget(pCard, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(8);
    }

    void CProfilePageBase::addHeaderRow(const QStringList& columns)
    {
        tkb::CWidget* pRow = new tkb::CWidget("profile_header", m_pLayout);
        pRow->setBackgroundColor(tkb::CLR_BasicBaseDeep); pRow->setRadius(6);
        pRow->setFixedHeight(36); pRow->resize(100, 36);
        tkb::CWidgetList* pH = new tkb::CWidgetList(Qt::Horizontal, pRow);
        pH->setSpacing(0); pH->setMargin(12, 0, 12, 0);
        for (r_int32 i = 0; i < columns.size(); ++i) {
            tkb::CLabel* pL = new tkb::CLabel(columns[i], pH);
            QFont f = pL->font(); f.setPointSize(9); f.setBold(true);
            pL->setFont(f); pL->resize(100, 36);
            pH->addFixedWidget(pL, tkb::WAC_MIDDLE);
        }
        pRow->setInnerStretchWidget(pH);
        m_pLayout->addFixedWidget(pRow, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(2);
    }

    void CProfilePageBase::addDataRow(const QStringList& columns)
    {
        tkb::CWidget* pCard = new tkb::CWidget("profile_data_row", m_pLayout);
        pCard->setBackgroundColor(tkb::CLR_BasicBase); pCard->setRadius(6);
        pCard->setFixedHeight(40); pCard->resize(100, 40);
        tkb::CWidgetList* pR = new tkb::CWidgetList(Qt::Horizontal, pCard);
        pR->setSpacing(0); pR->setMargin(12, 0, 12, 0);
        for (r_int32 i = 0; i < columns.size(); ++i) {
            tkb::CLabel* pL = new tkb::CLabel(columns[i], pR);
            QFont f = pL->font(); f.setPointSize(9); pL->setFont(f); pL->resize(100, 40);
            pR->addFixedWidget(pL, tkb::WAC_MIDDLE);
        }
        pCard->setInnerStretchWidget(pR);
        m_pLayout->addFixedWidget(pCard, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(4);
    }

    void CProfilePageBase::addSpacing(r_int32 nSpace) { m_pLayout->addFixedSpace(nSpace); }
}
