#include "IDockableWidget.h"
#include "CDockTabPage.h"
#include "CDockContainer.h"
#include <QtWidgets/QCalendarWidget.h>
#include <QtWidgets/QPlainTextEdit.h>

namespace LKB
{
    /************************************************************************/
    /* class IDockableWidget                                                */
    /************************************************************************/
    IDockableWidget::IDockableWidget(QWidget* parent/* = NULL*/)
        : IDockableWidget("", parent)
    {

    }

    IDockableWidget::IDockableWidget(const QString& qsTitle, QWidget* parent /*= NULL*/)
        : CWidget("lk_idockablewidget", parent)
        , m_pDockContainer(NULL)
        , m_nPanelGroupID(-1)
        , m_features(EFeature_Default)
    {
        setObjectName(qsTitle);
        setWindowTitle(qsTitle);

        // test
        if (qsTitle.contains("Calender"))
        {
            QCalendarWidget* w = new QCalendarWidget(this);
            setWidget(w);
        }
        else
        {
            QPlainTextEdit* w = new QPlainTextEdit(this);
            setWidget(w);
        }

        m_pPageWidget = new CDockTabPage(m_nPanelGroupID, ALN_TOP);
        m_pPageWidget->setDockableWidget(this);
    }

    IDockableWidget::~IDockableWidget()
    {

    }

    int IDockableWidget::groupID() const
    {
        return m_nPanelGroupID;
    }

    QIcon IDockableWidget::icon() const
    {
        return QIcon();
    }

    CDockTabPage* IDockableWidget::tabPage() const
    {
        return m_pPageWidget;
    }

    CDockPanel* IDockableWidget::dockPanel() const
    {
        if (m_pDockContainer)
        {
            return m_pDockContainer->dockPanel();
        }
        return NULL;
    }

    void IDockableWidget::setDockContainer(CDockContainer* pContainer)
    {
        m_pDockContainer = pContainer;
        //setParent(pContainer);
        if (m_pPageWidget)
        {
            m_pPageWidget->setDockContainer(pContainer);
        }
    }

    CDockContainer* IDockableWidget::dockContainer() const
    {
        return m_pDockContainer;
    }

    void IDockableWidget::setFeature(EDockFeature eFlag, bool bOn)
    {
        EDockFeatures fes = features();
        setFlag(fes, eFlag, bOn);
        setFeatures(fes);
    }

    void IDockableWidget::setFeatures(EDockFeatures features)
    {
        if (m_features == features)
        {
            return;
        }
        m_features = features;
    }

    EDockFeatures IDockableWidget::features() const
    {
        return m_features;
    }

    void IDockableWidget::setWidget(QWidget* pWidget)
    {
        takeWidget();

        setInnerStretchWidget(pWidget);
        pWidget->setProperty("dock_widget_content", true);
    }

    QWidget* IDockableWidget::widget() const
    {
        return innerWidget();
    }

    QWidget* IDockableWidget::takeWidget()
    {
        QWidget* pWidget = NULL;
        pWidget = innerWidget();
        setInnerStretchWidget(NULL);
        if (pWidget)
        {
            pWidget->setParent(NULL);
        }
        return pWidget;
    }

}