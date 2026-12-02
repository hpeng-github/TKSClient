#ifndef __TKC_UI_TRADE_CTRADESIDEBAR_H__
#define __TKC_UI_TRADE_CTRADESIDEBAR_H__

#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    class CWidgetList;
    class CWidget;
}

namespace tkc
{
    enum ETradeCatID
    {
        ID_TRADE_ACCOUNT  = 1,
        ID_TRADE_POSITION = 2,
        ID_TRADE_ORDER    = 3,
        ID_TRADE_DEAL     = 4,
        ID_TRADE_RISK     = 5,
    };
    static const r_int32 TRADE_CAT_COUNT = 5;

    class CTradeSidebar : public tkb::CWidget
    {
    public:
        CTradeSidebar(QWidget* parent = nullptr);
        virtual ~CTradeSidebar();

        void selectCategory(r_int32 nIndex);

    protected:
        void paintEvent(QPaintEvent* e) override;

    private:
        tkb::CWidgetList*                   m_pLayout;
        QList<QWidget*>                     m_catButtons;
    };
}

#endif
