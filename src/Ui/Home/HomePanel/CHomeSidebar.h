#ifndef __TKC_UI_HOME_CHOMESIDEBAR_H__
#define __TKC_UI_HOME_CHOMESIDEBAR_H__
#include <QWidget/BaseWidget/CWidget.h>
namespace tkb { class CWidgetList; class CWidget; }
namespace tkc
{
    enum EHomeCatID
    {
        ID_HOME_OVERVIEW  = 1,
        ID_HOME_WATCHLIST = 2,
        ID_HOME_NEWS      = 3,
        ID_HOME_QUICK     = 4,
    };
    static const r_int32 HOME_CAT_COUNT = 4;

    class CHomeSidebar : public tkb::CWidget
    {
    public:
        CHomeSidebar(QWidget* parent = nullptr);
        virtual ~CHomeSidebar();
        void selectCategory(r_int32 nIndex);
    protected:
        void paintEvent(QPaintEvent* e) override;
    private:
        tkb::CWidgetList* m_pLayout;
        QList<QWidget*> m_catButtons;
    };
}
#endif
