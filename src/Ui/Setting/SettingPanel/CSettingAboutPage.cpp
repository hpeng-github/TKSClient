#include "CSettingAboutPage.h"
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <QWidget/BaseWidget/CWidget.h>
#include <UiResource/CThemeManager.h>

namespace tkc
{
    CSettingAboutPage::CSettingAboutPage(QWidget* parent)
        : CSettingPageBase("setting_page_about", "关于", parent)
    {
        // 信息卡片
        tkb::CWidget* pCard = new tkb::CWidget("about_card", this);
        pCard->setBackgroundColor(tkb::CLR_BasicBase);
        pCard->setRadius(8);
        pCard->resize(400, 120);

        tkb::CWidgetList* pCardLayout = new tkb::CWidgetList(Qt::Vertical, pCard);
        pCardLayout->setSpacing(8);
        pCardLayout->setMargin(20, 20, 20, 20);

        tkb::CLabel* pName = new tkb::CLabel("TradeKScope", pCardLayout);
        QFont nameFont = pName->font();
        nameFont.setPointSize(18);
        nameFont.setBold(true);
        pName->setFont(nameFont);
        pName->resize(360, 30);
        pCardLayout->addFixedWidget(pName, tkb::WAC_MIDDLE);

        tkb::CLabel* pVer = new tkb::CLabel("版本: 1.0.0", pCardLayout);
        pVer->resize(360, 20);
        pCardLayout->addFixedWidget(pVer, tkb::WAC_MIDDLE);

        tkb::CLabel* pDesc = new tkb::CLabel("量化交易终端 · 深度行情 · 策略回测", pCardLayout);
        pDesc->resize(360, 20);
        pCardLayout->addFixedWidget(pDesc, tkb::WAC_MIDDLE);

        pCard->setInnerStretchWidget(pCardLayout);
        m_pLayout->addFixedWidget(pCard, tkb::WAC_FILL);

        addSpacing(1);
    }
}
