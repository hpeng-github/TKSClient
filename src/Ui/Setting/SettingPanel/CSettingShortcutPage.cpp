#include "CSettingShortcutPage.h"
#include <QWidget/BaseWidget/CLabel.h>

namespace tkc
{
    CSettingShortcutPage::CSettingShortcutPage(QWidget* parent)
        : CSettingPageBase("setting_page_shortcut", "快捷键", parent)
    {
        addRow("切换到行情", new tkb::CLabel("Ctrl + Q", this));
        addRow("切换到交易", new tkb::CLabel("Ctrl + T", this));
        addRow("切换到首页", new tkb::CLabel("Ctrl + H", this));
        addRow("搜索",       new tkb::CLabel("Ctrl + F", this));

        addSpacing(1);
    }
}
