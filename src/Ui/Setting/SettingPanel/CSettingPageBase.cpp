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

    void CSettingPageBase::showEvent(QShowEvent* e)
    {
        tkb::CWidget::showEvent(e);
        // 每次页面显示时重新加载暂存（丢弃未应用的修改）
        reloadStaging();
    }

    void CSettingPageBase::addRow(const QString& label, QWidget* pControl)
    {
        addRow(label, QList<QWidget*>{pControl});
    }

    void CSettingPageBase::addRow(const QString& label, const QList<QWidget*>& controls)
    {
        // 卡片容器
        tkb::CWidget* pCard = new tkb::CWidget("setting_card", m_pLayout);
        pCard->setBackgroundColor(tkb::CLR_BasicBase);
        pCard->setRadius(6);
        pCard->setFixedHeight(44);
        pCard->resize(100, 44);

        // 行内水平布局
        tkb::CWidgetList* pRowLayout = new tkb::CWidgetList(Qt::Horizontal, pCard);
        pRowLayout->setSpacing(0);
        pRowLayout->setMargin(16, 0, 16, 0);

        tkb::CLabel* pLabel = new tkb::CLabel(label, pRowLayout);
        QFont labelFont = pLabel->font();
        labelFont.setPointSize(10);
        pLabel->setFont(labelFont);
        pLabel->resize(120, 44);
        pRowLayout->addFixedWidget(pLabel, tkb::WAC_MIDDLE);
        pRowLayout->addFixedSpace(12);

        for (QWidget* pCtrl : controls)
        {
            pCtrl->setParent(pRowLayout);
            pRowLayout->addFixedWidget(pCtrl, tkb::WAC_MIDDLE);
            pRowLayout->addFixedSpace(8);
        }
        pRowLayout->addStretchSpace(1);

        pCard->setInnerStretchWidget(pRowLayout);
        m_pLayout->addFixedWidget(pCard, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(6);
    }

    void CSettingPageBase::addSection(const QString& title)
    {
        m_pLayout->addFixedSpace(8);
        tkb::CLabel* pLabel = new tkb::CLabel(title, m_pLayout);
        QFont f = pLabel->font();
        f.setPointSize(11);
        f.setBold(true);
        pLabel->setFont(f);
        pLabel->resize(200, 24);
        m_pLayout->addFixedWidget(pLabel, tkb::WAC_FORWARD);
        m_pLayout->addFixedSpace(4);
    }

    void CSettingPageBase::addSpacing(r_int32 nSpace)
    {
        m_pLayout->addFixedSpace(nSpace);
    }

}
