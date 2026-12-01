#ifndef __LKB_LIBRARY_CUSTOMWIDGET_CDOCKMANAGER_H__
#define __LKB_LIBRARY_CUSTOMWIDGET_CDOCKMANAGER_H__

#include "CDockDef.h"
#include <utils/ClassTemplate/CAutoSingletonT.h>

namespace LKB
{
    // 前项声明
    class IDockWindow;
    class CDockBerth;
    class CDockPanel;
    class CDockPreview;
    class CDockContainer;
    class CDockFocusController;

    class DLL_TRANS_DOCKWIDGET CDockManager : public LKP::CAutoSingletonT<CDockManager>
    {
    public:
        CDockManager();
        virtual ~CDockManager();

        static int startDragDistance();
        static bool testAttribute(EDockAttribute ab);

        void init();
        void setMainWindow(QMainWindow* pMainWindow);
        QMainWindow* mainWindow() const;

        void addWindow(IDockWindow* pWindow);
        void delWindow(IDockWindow* pWindow);
        QSet<IDockWindow*> getAllWindows() const;

        void registerDockPanel(CDockPanel* pPanel);
        void removeDockPanel(CDockPanel* pPanel);
        void setMainDockPanel(CDockPanel* pPanel);
        CDockPanel* mainDockPanel() const;
        QList<CDockPanel*> dockPanels() const;

        void setWidgetFocus(QWidget* pWidget);
        void registerDockPreview(CDockPreview* pPreview);
        void removeDockPreview(CDockPreview* pPreview);

        void hideBerth();
        CDockBerth* centerBerth();
        CDockBerth* borderBerth();
        EDockAreaState centerState(bool bForceVisible);
        EDockAreaState borderState(bool bForceVisible);

        EDockAttributes attributes() const;
        void setAttributes(EDockAttributes abs);
        void setAttribute(EDockAttribute ab, bool bOn);

        CDockFocusController* focusController();

    protected:
        bool doTestAttribute(EDockAttribute ab);

        EDockAttributes                         m_attributes;
        CDockBerth*                             m_pBorderBerth;
        CDockBerth*                             m_pCenterBerth;
        CDockPanel*                             m_pMainDockPanel;
        QMainWindow*                            m_pMainWindow;
        CDockFocusController*                   m_pFocusController;
        QSet<IDockWindow*>                      m_allWindows;
        QList<CDockPanel*>                      m_panels;
        QList<CDockPreview*>                    m_previews;
    };
}
#endif