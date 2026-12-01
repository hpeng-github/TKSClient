#include "IDockStruct.h"
#include "IDockWindow.h"
#include "CDockContainer.h"
#include "CDockBerth.h"
#include "CDockContainer.h"
#include "CDockPanel.h"
#include "CDockManager.h"

namespace LKB
{
    CDockInsertParam dockAreaInsertParameters(EDockAreaState state)
    {
        switch (state)
        {
        case EArea_TopDock: return CDockInsertParam(Qt::Vertical, false);
        case EArea_RightDock: return CDockInsertParam(Qt::Horizontal, true);
        case EArea_CenterDock:
        case EArea_BottomDock: return CDockInsertParam(Qt::Vertical, true);
        case EArea_LeftDock: return CDockInsertParam(Qt::Horizontal, false);
        default: return CDockInsertParam(Qt::Vertical, false);
        }
    }

    /************************************************************************/
    /* class CDockXmlReader                                                 */
    /************************************************************************/
    CDockXmlReader::CDockXmlReader()
        : m_nFileVersion(-1)
    {

    }

    CDockXmlReader::~CDockXmlReader()
    {

    }

    int CDockXmlReader::fileVersion() const
    {
        return m_nFileVersion;
    }

    void CDockXmlReader::setFileVersion(int nFileVersion)
    {
        m_nFileVersion = nFileVersion;
    }


    /************************************************************************/
    /*class IDock                                                           */
    /************************************************************************/
    IDock::IDock()
        : m_eDragState(EDGS_Inactive)
        , m_nPanelGroupID(-1)
    {

    }

    IDock::~IDock()
    {

    }

    bool IDock::isState(EDragState eState) const
    {
        return eState == m_eDragState;
    }


    /************************************************************************/
    /* class IDockWidget                                                    */
    /************************************************************************/
    IDockWidget::IDockWidget(
        const QString& qsObjectName/* = "lk_idockwidget"*/,
        bool bOpaquePaint/* = false*/,
        QWidget* parent/* = NULL*/)
        : CWidget(qsObjectName, bOpaquePaint, parent)
        , m_nIndex(-1)
    {

    }

    IDockWidget::~IDockWidget()
    {

    }

    void IDockWidget::setIndex(int nIndex)
    {
        m_nIndex = nIndex;
    }

    int IDockWidget::index() const
    {
        return m_nIndex;
    }

    QPoint IDockWidget::getGlobalMoveDest(const QPoint& ptLocal)
    {
        int nBorderSize = (frameSize().width() - size().width()) / 2;
        QPoint ptMouseGlobal = mapToGlobal(ptLocal);
        QPoint pt = ptMouseGlobal - m_dragStartGlobal - QPoint(nBorderSize, 0);;
        return pt;
    }

    CDockPanel* IDockWidget::dockPanel()
    {
        return findParent<CDockPanel*>(this);
    }

    void IDockWidget::moveEvent(QMoveEvent* e)
    {
        CWidget::moveEvent(e);
    }


    /************************************************************************/
    /* class IDockFrame                                                     */
    /************************************************************************/
    IDockFrame::IDockFrame(
        const QString& qsObjectName /*= "lk_idockframe"*/,
        bool bOpaquePaint /*= false*/,
        QWidget* parent /*= NULL*/)
        : CFrame(parent)
    {

    }

    IDockFrame::~IDockFrame()
    {

    }

    CDockPanel* IDockFrame::dockPanel()
    {
        return findParent<CDockPanel*>(this);
    }

    QPoint IDockFrame::getGlobalMoveDest(const QPoint& ptLocal)
    {
        int nBorderSize = (frameSize().width() - size().width()) / 2;
        QPoint ptMouseGlobal = mapToGlobal(ptLocal);
        QPoint pt = ptMouseGlobal - m_dragStartGlobal - QPoint(nBorderSize, 0);;
        return pt;
    }

    void IDockFrame::moveEvent(QMoveEvent* e)
    {
        CFrame::moveEvent(e);
    }

    /*DLL_TRANS_DOCKWIDGET IDockFrame* fromConfig(const IDockElement* pElement, const CreateDockableWidgetFunc& func)
    {
        return NULL;
    }*/

}