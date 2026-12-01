#include "CSettingTradePage.h"
#include <QWidget/BaseWidget/CCheckBox.h>
#include <QWidget/BaseWidget/CComboBox.h>

namespace tkc
{
    CSettingTradePage::CSettingTradePage(QWidget* parent)
        : CSettingPageBase("setting_page_trade", "交易设置", parent)
    {
        addRow("委托前确认", new tkb::CCheckBox(401, this));
        addRow("风险提示",   new tkb::CCheckBox(402, this));

        tkb::CComboBox* pTimeout = new tkb::CComboBox(403, this);
        pTimeout->addItems({ "30 秒", "60 秒", "120 秒" });
        pTimeout->setViewWidth(160);
        addRow("委托超时", pTimeout);

        addRow("自动撤单", new tkb::CCheckBox(404, this));

        addSpacing(1);
    }
}
