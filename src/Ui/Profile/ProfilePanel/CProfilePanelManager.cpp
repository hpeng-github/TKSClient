#include "CProfilePanelManager.h"
#include "CProfileSidebar.h"
#include "CProfileAccountPage.h"
#include "CProfileTradeLogPage.h"
#include "CProfileFundFlowPage.h"
#include "CProfileNoticePage.h"
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/BaseWidget/CStackedWidget.h>
#include <UiEvent/eventDef.h>
namespace tkc
{
    class CProfilePanelManagerPrivate
    {
    public:
        CProfilePanelManagerPrivate(CProfilePanelManager* _this)
            : impl(_this), m_pSidebar(nullptr), m_pStackedWidget(nullptr) {}
        CProfilePanelManager* impl;
        CProfileSidebar* m_pSidebar;
        tkb::CStackedWidget* m_pStackedWidget;
    };

    CProfilePanelManager::CProfilePanelManager(QWidget* parent)
        : tkc::IBasePanelManager(parent)
    {
        impl = boost::make_shared<CProfilePanelManagerPrivate>(this);
        createUi();
    }
    CProfilePanelManager::~CProfilePanelManager() {}

    bool CProfilePanelManager::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        if (nEventID == tkb::EVT_PUSH_BUTTON_CLICKED)
        {
            if (nSenderID >= ID_PROFILE_ACCOUNT && nSenderID <= ID_PROFILE_NOTICE)
            {
                r_int32 nIndex = nSenderID - ID_PROFILE_ACCOUNT;
                impl->m_pSidebar->selectCategory(nIndex);
                impl->m_pStackedWidget->setCurrentIndex(nIndex);
                return true;
            }
        }
        return tkc::IBasePanelManager::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CProfilePanelManager::createUi()
    {
        tkb::CWidgetList* pMainLayout = new tkb::CWidgetList(Qt::Horizontal, this);
        pMainLayout->setSpacing(0); pMainLayout->setMargin(0, 0, 0, 0);
        impl->m_pSidebar = new CProfileSidebar(pMainLayout);
        pMainLayout->addFixedWidget(impl->m_pSidebar, tkb::WAC_FILL);
        impl->m_pStackedWidget = new tkb::CStackedWidget(pMainLayout);
        impl->m_pStackedWidget->addWidget(new CProfileAccountPage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CProfileTradeLogPage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CProfileFundFlowPage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CProfileNoticePage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->setCurrentIndex(0);
        pMainLayout->addStretchWidget(impl->m_pStackedWidget, 1, tkb::WAC_FILL);
        setInnerStretchWidget(pMainLayout);
    }
}
