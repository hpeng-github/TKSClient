#ifndef __TKC_UI_SETTING_CSETTINGPAGEBASE_H__
#define __TKC_UI_SETTING_CSETTINGPAGEBASE_H__

#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    class CWidgetList;
    class CLabel;
}

namespace tkc
{
    class CSettingPageBase : public tkb::CWidget
    {

    public:
        CSettingPageBase(const QString& name, const QString& title, QWidget* parent = nullptr);
        virtual ~CSettingPageBase();

    protected:
        tkb::CWidgetList* m_pLayout;

        // 添加一个设置行：标签 + 控件，带卡片背景
        void addRow(const QString& label, QWidget* pControl);
        // 添加固定间距
        void addSpacing(r_int32 nSpace);
    };
}

#endif // __TKC_UI_SETTING_CSETTINGPAGEBASE_H__
