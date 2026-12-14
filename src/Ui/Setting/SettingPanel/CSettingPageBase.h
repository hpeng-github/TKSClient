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

        /// 应用暂存设置到 CUserSettings（子类可重写）
        virtual void applySettings() {}
        /// 从 CUserSettings 重新加载暂存（切页时调用，丢弃未应用的修改）
        virtual void reloadStaging() {}

    protected:
        tkb::CWidgetList* m_pLayout;

        virtual void showEvent(QShowEvent* e) override;

        // 添加一个设置行：标签 + 控件，带卡片背景
        void addRow(const QString& label, QWidget* pControl);
        // 添加一个设置行：标签 + 多个控件（水平排列）
        void addRow(const QString& label, const QList<QWidget*>& controls);
        // 添加分区标题
        void addSection(const QString& title);
        // 添加固定间距
        void addSpacing(r_int32 nSpace);
    };
}

#endif // __TKC_UI_SETTING_CSETTINGPAGEBASE_H__
