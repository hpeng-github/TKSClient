#ifndef __TKC_UI_STRATEGY_CSTRATEGYPAGEBASE_H__
#define __TKC_UI_STRATEGY_CSTRATEGYPAGEBASE_H__

#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    class CWidgetList;
}

namespace tkc
{
    class CStrategyPageBase : public tkb::CWidget
    {
    public:
        CStrategyPageBase(const QString& name, const QString& title, QWidget* parent = nullptr);
        virtual ~CStrategyPageBase();

    protected:
        tkb::CWidgetList* m_pLayout;
    };
}

#endif
