#ifndef __TKC_UI_TOOLS_CTOOLSSIDEBAR_H__
#define __TKC_UI_TOOLS_CTOOLSSIDEBAR_H__

#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    class CWidgetList;
    class CWidget;
}

namespace tkc
{
    enum EToolsCatID
    {
        ID_TOOLS_BACKTEST = 1,
        ID_TOOLS_SELECTOR = 2,
        ID_TOOLS_EXPORT   = 3,
        ID_TOOLS_CALC     = 4,
        ID_TOOLS_CALENDAR = 5,
        ID_TOOLS_NOTE     = 6,
    };
    static const r_int32 TOOLS_CAT_COUNT = 6;

    class CToolsSidebar : public tkb::CWidget
    {
    public:
        CToolsSidebar(QWidget* parent = nullptr);
        virtual ~CToolsSidebar();

        void selectCategory(r_int32 nIndex);

    protected:
        void paintEvent(QPaintEvent* e) override;

    private:
        tkb::CWidgetList*                   m_pLayout;
        QList<QWidget*>                     m_catButtons;
    };
}

#endif
