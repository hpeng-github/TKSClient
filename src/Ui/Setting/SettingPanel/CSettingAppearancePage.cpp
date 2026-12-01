#include "CSettingAppearancePage.h"
#include <QWidget/BaseWidget/CCheckBox.h>
#include <QWidget/BaseWidget/CComboBox.h>

namespace tkc
{
    CSettingAppearancePage::CSettingAppearancePage(QWidget* parent)
        : CSettingPageBase("setting_page_appearance", "外观设置", parent)
    {
        tkb::CComboBox* pTheme = new tkb::CComboBox(201, this);
        pTheme->addItems({ "浅色", "深色", "跟随系统" });
        pTheme->setViewWidth(160);
        addRow("主题模式", pTheme);

        tkb::CComboBox* pFont = new tkb::CComboBox(202, this);
        pFont->addItems({ "小", "中", "大" });
        pFont->setViewWidth(160);
        addRow("字体大小", pFont);

        tkb::CComboBox* pColor = new tkb::CComboBox(203, this);
        pColor->addItems({ "红涨绿跌 (A股)", "绿涨红跌 (美股)" });
        pColor->setViewWidth(160);
        addRow("涨跌色方案", pColor);

        addRow("显示 K 线网格线", new tkb::CCheckBox(204, this));

        addSpacing(1);
    }
}
