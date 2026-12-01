/**
 *  可停靠窗口基类
 *
 *  @since  2022-10-07
 */

#ifndef __LKB_LIBRARY_CUSTOMWIDGET_IDOCKABLEWIDGET_H__
#define __LKB_LIBRARY_CUSTOMWIDGET_IDOCKABLEWIDGET_H__

#include "CDockDef.h"
#include <QWidget/BaseWidget/CWidget.h>

namespace LKB
{
    // 前向声明
    class CDockPanel;
    class CDockTabPage;
    class CDockContainer;

    class DLL_TRANS_DOCKWIDGET IDockableWidget : public CWidget
    {
        Q_OBJECT
    public:
        IDockableWidget(QWidget* parent = NULL);
        IDockableWidget(const QString& qsTitle, QWidget* parent = NULL);
        virtual ~IDockableWidget();

        int groupID() const;
        QIcon icon() const;

        CDockTabPage* tabPage() const;
        CDockPanel* dockPanel() const;

        void setDockContainer(CDockContainer* pContainer);
        CDockContainer* dockContainer() const;

        void setFeature(EDockFeature eFlag, bool bOn);
        void setFeatures(EDockFeatures features);
        EDockFeatures features() const;

        void setWidget(QWidget* pWidget);
        QWidget* widget() const;
        QWidget* takeWidget();


    protected:
        int                                m_nPanelGroupID;
        EDockFeatures                      m_features;
        CDockTabPage*                      m_pPageWidget;
        CDockContainer*                    m_pDockContainer;
    };
}
#endif