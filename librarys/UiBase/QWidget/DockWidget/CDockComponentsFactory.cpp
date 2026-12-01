#include "CDockComponentsFactory.h"

#include "CAutoHideTab.h"

#include <memory>

#include "CDockTabPage.h"
#include "CDockTabBar.h"
#include "CDockTitleBar.h"
#include "IDockableWidget.h"
#include "CDockArea.h"

namespace tkb
{
    static std::unique_ptr<CDockComponentsFactory> s_defaultFactory(new CDockComponentsFactory());

    CDockTabPage* CDockComponentsFactory::createDockWidgetTab(IDockableWidget* pDockWidget) const
    {
        return new CDockTabPage(pDockWidget);
    }

    CAutoHideTab* CDockComponentsFactory::createAutoHideTab(IDockableWidget* pDockWidget) const
    {
        return new CAutoHideTab(pDockWidget);
    }

    CDockTabBar* CDockComponentsFactory::createDockAreaTabBar(CDockArea* pDockArea) const
    {
        return new CDockTabBar(pDockArea);
    }

    CDockTitleBar* CDockComponentsFactory::createDockAreaTitleBar(CDockArea* pDockArea) const
    {
        return new CDockTitleBar(pDockArea);
    }

    const CDockComponentsFactory* CDockComponentsFactory::factory()
    {
        return s_defaultFactory.get();
    }

    void CDockComponentsFactory::setFactory(CDockComponentsFactory* factory)
    {
        s_defaultFactory.reset(factory);
    }

    void CDockComponentsFactory::resetDefaultFactory()
    {
        s_defaultFactory.reset(new CDockComponentsFactory());
    }
} // namespace tkb
// EOF DockComponentsFactory.cpp
