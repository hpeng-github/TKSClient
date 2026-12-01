#include "CSettingGeneralPage.h"
#include <QWidget/BaseWidget/CCheckBox.h>
#include <QWidget/BaseWidget/CComboBox.h>

namespace tkc
{
    CSettingGeneralPage::CSettingGeneralPage(QWidget* parent)
        : CSettingPageBase("setting_page_general", "通用设置", parent)
    {
        addRow("启动时打开上次页面", new tkb::CCheckBox(101, this));
        addRow("关闭时最小化到托盘", new tkb::CCheckBox(102, this));
        addRow("自动检查更新",       new tkb::CCheckBox(103, this));

        tkb::CComboBox* pLang = new tkb::CComboBox(104, this);
        pLang->addItems({ "简体中文", "English" });
        pLang->setViewWidth(160);
        addRow("界面语言", pLang);

        addSpacing(1);
    }
}
