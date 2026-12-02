#include "CToolsPanelManager.h"
#include "CToolsSidebar.h"
#include "CToolsBacktestPage.h"
#include "CToolsSelectorPage.h"
#include "CToolsExportPage.h"
#include "CToolsCalcPage.h"
#include "CToolsCalendarPage.h"
#include "CToolsNotePage.h"
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/BaseWidget/CStackedWidget.h>
#include <UiEvent/eventDef.h>

namespace tkc
{
    class CToolsPanelManagerPrivate
    {
    public:
        CToolsPanelManagerPrivate(CToolsPanelManager* _this)
            : impl(_this)
            , m_pSidebar(nullptr)
            , m_pStackedWidget(nullptr)
        {
        }

        CToolsPanelManager*                     impl;
        CToolsSidebar*                          m_pSidebar;
        tkb::CStackedWidget*                    m_pStackedWidget;
    };

    /************************************************************************/
    /* class CToolsPanelManager                                             */
    /************************************************************************/
    CToolsPanelManager::CToolsPanelManager(QWidget* parent /*= nullptr*/)
        : tkc::IBasePanelManager(parent)
    {
        impl = boost::make_shared<CToolsPanelManagerPrivate>(this);
        createUi();
    }

    CToolsPanelManager::~CToolsPanelManager()
    {
    }

    bool CToolsPanelManager::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        if (nEventID == tkb::EVT_PUSH_BUTTON_CLICKED)
        {
            if (nSenderID >= ID_TOOLS_BACKTEST && nSenderID <= ID_TOOLS_NOTE)
            {
                r_int32 nIndex = nSenderID - ID_TOOLS_BACKTEST;
                impl->m_pSidebar->selectCategory(nIndex);
                impl->m_pStackedWidget->setCurrentIndex(nIndex);
                return true;
            }
        }
        return tkc::IBasePanelManager::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CToolsPanelManager::createUi()
    {
        tkb::CWidgetList* pMainLayout = new tkb::CWidgetList(Qt::Horizontal, this);
        pMainLayout->setSpacing(0);
        pMainLayout->setMargin(0, 0, 0, 0);

        // 左侧分类栏
        impl->m_pSidebar = new CToolsSidebar(pMainLayout);
        pMainLayout->addFixedWidget(impl->m_pSidebar, tkb::WAC_FILL);

        // 右侧内容
        impl->m_pStackedWidget = new tkb::CStackedWidget(pMainLayout);
        impl->m_pStackedWidget->addWidget(new CToolsBacktestPage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CToolsSelectorPage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CToolsExportPage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CToolsCalcPage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CToolsCalendarPage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CToolsNotePage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->setCurrentIndex(0);
        pMainLayout->addStretchWidget(impl->m_pStackedWidget, 1, tkb::WAC_FILL);

        setInnerStretchWidget(pMainLayout);
    }

}
