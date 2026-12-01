#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CDOCKCOMPONENTSFACTORY_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CDOCKCOMPONENTSFACTORY_H__

namespace tkb
{
    class CDockTabPage;
    class CDockTitleBar;
    class CDockTabBar;
    class CDockArea;
    class IDockableWidget;
    class CAutoHideTab;

    class DLL_TRANS_DOCKWIDGET CDockComponentsFactory
    {
    public:
        virtual ~CDockComponentsFactory() {}

        virtual CAutoHideTab* createAutoHideTab(IDockableWidget* pDockWidget) const;
        virtual CDockTitleBar* createDockAreaTitleBar(CDockArea* pDockArea) const;
        virtual CDockTabPage* createDockWidgetTab(IDockableWidget* pDockWidget) const;
        virtual CDockTabBar* createDockAreaTabBar(CDockArea* pDockArea) const;

        static const CDockComponentsFactory* factory();
        static void setFactory(CDockComponentsFactory* factory);
        static void resetDefaultFactory();
    };

    inline const CDockComponentsFactory* componentsFactory()
    {
        return CDockComponentsFactory::factory();
    }

} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_CDOCKCOMPONENTSFACTORY_H__
