#include "CSettingPageBase.h"
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <UiResource/CThemeManager.h>

namespace tkc
{
    CSettingPageBase::CSettingPageBase(const QString& name, const QString& title, QWidget* parent)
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

    CSettingPageBase::~CSettingPageBase()
    {
    }

    void CSettingPageBase::addRow(const QString& label, QWidget* pControl)
    {
        // 卡片容器
        tkb::CWidget* pCard = new tkb::CWidget("setting_card", m_pLayout);
        pCard->setBackgroundColor(tkb::CLR_BasicBase);
        pCard->setRadius(6);
        pCard->setFixedHeight(52);
        pCard->resize(100, 52);

        // 行内水平布局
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

    void CSettingPageBase::addSpacing(r_int32 nSpace)
    {
        m_pLayout->addFixedSpace(nSpace);
    }

}
