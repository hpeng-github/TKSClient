#include "CStrategyPageBase.h"
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <UiResource/CThemeManager.h>

namespace tkc
{
    CStrategyPageBase::CStrategyPageBase(const QString& name, const QString& title, QWidget* parent)
        : tkb::CWidget(name, parent)
        , m_pLayout(nullptr)
    {
        setBackgroundColor(tkb::CLR_WIDGET_Normal);

        m_pLayout = new tkb::CWidgetList(Qt::Vertical, this);
        m_pLayout->setSpacing(0);
        m_pLayout->setMargin(0, 0, 0, 0);

        setInnerStretchWidget(m_pLayout);
    }

    CStrategyPageBase::~CStrategyPageBase() {}
}
