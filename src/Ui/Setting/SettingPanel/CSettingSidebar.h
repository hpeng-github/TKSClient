#ifndef __TKC_UI_SETTING_CSETTINGSIDEBAR_H__
#define __TKC_UI_SETTING_CSETTINGSIDEBAR_H__

#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    class CWidgetList;
    class CWidget;
}

namespace tkc
{
    // 分类按钮 ID
    enum ESettingCatID
    {
        ID_CAT_GENERAL    = 1,
        ID_CAT_APPEARANCE = 2,
        ID_CAT_QUOTE      = 3,
        ID_CAT_TRADE      = 4,
        ID_CAT_SHORTCUT   = 5,
        ID_CAT_ABOUT      = 6,
        ID_CAT_EDITOR     = 7,
    };
    static const r_int32 SETTING_CAT_COUNT = 7;

    class CSettingSidebar : public tkb::CWidget
    {

    public:
        CSettingSidebar(QWidget* parent = nullptr);
        virtual ~CSettingSidebar();

        void selectCategory(r_int32 nIndex);

    protected:
        void paintEvent(QPaintEvent* e) override;

    private:
        tkb::CWidgetList*                   m_pLayout;
        QList<QWidget*>                     m_catButtons;
    };
}

#endif // __TKC_UI_SETTING_CSETTINGSIDEBAR_H__
