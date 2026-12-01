#include "CDockManager.h"
#include "CDockBerth.h"
#include "CDockPanel.h"
#include "CDockPreview.h"
#include "CDockContainer.h"
#include "CDockFocusController.h"
#include <utils/ClassTemplate/CAutoSingletonT.hpp>
#include <UiBase/UiResource/CThemeManager.h>
#include <UiBase/UiResource/CStyleSheetCenter.h>

IMPL_AUTOSINGLETONT(LKB::CDockManager);

namespace LKB
{
    /************************************************************************/
    /* class CDockManager                                                   */
    /************************************************************************/
    CDockManager::CDockManager()
        : m_pMainWindow(NULL)
        , m_pBorderBerth(NULL)
        , m_pCenterBerth(NULL)
        , m_pMainDockPanel(NULL)
        , m_pFocusController(NULL)
        , m_attributes(EAB_DefaultNonOpaqueAttribute)
    {

    }

    CDockManager::~CDockManager()
    {

    }

    int CDockManager::startDragDistance()
    {
        return QApplication::startDragDistance() * 1.5;
    }

    bool CDockManager::testAttribute(EDockAttribute ab)
    {
        if (EAB_OpaqueUndocking == ab)
        {
            return true;
        }
        return CDockManager::instance()->doTestAttribute(ab);
    }

    void CDockManager::init()
    {

    }

    void CDockManager::setMainWindow(QMainWindow* pMainWindow)
    {
        m_pMainWindow = pMainWindow;
    }

    QMainWindow* CDockManager::mainWindow() const
    {
        return m_pMainWindow;
    }

    void CDockManager::addWindow(IDockWindow* pWindow)
    {
        m_allWindows.insert(pWindow);
    }

    void CDockManager::delWindow(IDockWindow* pWindow)
    {
        m_allWindows.remove(pWindow);
    }

    QSet<IDockWindow*> CDockManager::getAllWindows() const
    {
        return m_allWindows;
    }

    QList<CDockPanel*> CDockManager::dockPanels() const
    {
        return m_panels;
    }

    void CDockManager::setWidgetFocus(QWidget* pWidget)
    {
        if (pWidget && testAttribute(EAB_FocusHighlighting))
        {
            pWidget->setFocus(Qt::OtherFocusReason);
        }
    }

    void CDockManager::registerDockPanel(CDockPanel* pPanel)
    {
        if (pPanel)
        {
            pPanel->setStyleSheet(LKB_STYLESHEET(CStyleSheetCenter::STYLE_SHEET_DOCKMANAGER));
            m_panels.append(pPanel);
        }
    }

    void CDockManager::removeDockPanel(CDockPanel* pPanel)
    {
        if (pPanel)
        {
            m_panels.removeAll(pPanel);
        }
    }

    void CDockManager::setMainDockPanel(CDockPanel* pPanel)
    {
        m_pMainDockPanel = pPanel;
    }

    CDockPanel* CDockManager::mainDockPanel() const
    {
        return m_pMainDockPanel;
    }

    void CDockManager::registerDockPreview(CDockPreview* pPreview)
    {
        m_previews.append(pPreview);
    }

    void CDockManager::removeDockPreview(CDockPreview* pPreview)
    {
        m_previews.removeAll(pPreview);
    }

    void CDockManager::hideBerth()
    {
        if (m_pBorderBerth)
        {
            m_pBorderBerth->hide();
        }

        if (m_pCenterBerth)
        {
            m_pCenterBerth->hide();
        }
    }

    CDockBerth* CDockManager::borderBerth()
    {
        if (NULL == m_pBorderBerth)
        {
            m_pBorderBerth = new CDockBerth(EBerth_Mode_Border, m_pMainWindow);
        }
        return m_pBorderBerth;
    }

    EDockAreaState CDockManager::centerState(bool bForceVisible)
    {
        if (NULL != m_pCenterBerth)
        {
            return bForceVisible ? m_pCenterBerth->visibleDropAreaStateUnderCursor() : m_pCenterBerth->dockAreaStateUnderCursor();
        }
        return EArea_DefaultDock;
    }

    EDockAreaState CDockManager::borderState(bool bForceVisible)
    {
        if (NULL != m_pBorderBerth)
        {
            return bForceVisible ? m_pBorderBerth->visibleDropAreaStateUnderCursor() : m_pBorderBerth->dockAreaStateUnderCursor();
        }
        return EArea_DefaultDock;
    }

    CDockBerth* CDockManager::centerBerth()
    {
        if (NULL == m_pCenterBerth)
        {
            m_pCenterBerth = new CDockBerth(EBerth_Mode_Center, m_pMainWindow);
        }
        return m_pCenterBerth;
    }

    EDockAttributes CDockManager::attributes() const
    {
        return m_attributes;
    }

    void CDockManager::setAttributes(EDockAttributes abs)
    {
        m_attributes = abs;
    }

    void CDockManager::setAttribute(EDockAttribute ab, bool bOn)
    {
        setFlag(m_attributes, ab, bOn);
    }

    CDockFocusController* CDockManager::focusController()
    {
        if (CDockManager::testAttribute(EAB_FocusHighlighting)
            && NULL == m_pFocusController)
        {
            m_pFocusController = new CDockFocusController();
        }
        return m_pFocusController;
    }

    bool CDockManager::doTestAttribute(EDockAttribute ab)
    {
        return m_attributes.testFlag(ab);
    }

}