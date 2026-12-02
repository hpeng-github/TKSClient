#include "CTradePanelManager.h"
#include "CTradeSidebar.h"
#include "CTradeAccountPage.h"
#include "CTradePositionPage.h"
#include "CTradeOrderPage.h"
#include "CTradeDealPage.h"
#include "CTradeRiskPage.h"
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/BaseWidget/CStackedWidget.h>
#include <UiEvent/eventDef.h>

namespace tkc
{
    class CTradePanelManagerPrivate
    {
    public:
        CTradePanelManagerPrivate(CTradePanelManager* _this)
            : impl(_this)
            , m_pSidebar(nullptr)
            , m_pStackedWidget(nullptr)
        {
        }

        CTradePanelManager*                     impl;
        CTradeSidebar*                          m_pSidebar;
        tkb::CStackedWidget*                    m_pStackedWidget;
    };

    /************************************************************************/
    /* class CTradePanelManager                                             */
    /************************************************************************/
    CTradePanelManager::CTradePanelManager(QWidget* parent /*= nullptr*/)
        : tkc::IBasePanelManager(parent)
    {
        impl = boost::make_shared<CTradePanelManagerPrivate>(this);
        createUi();
    }

    CTradePanelManager::~CTradePanelManager()
    {
    }

    bool CTradePanelManager::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        if (nEventID == tkb::EVT_PUSH_BUTTON_CLICKED)
        {
            if (nSenderID >= ID_TRADE_ACCOUNT && nSenderID <= ID_TRADE_RISK)
            {
                r_int32 nIndex = nSenderID - ID_TRADE_ACCOUNT;
                impl->m_pSidebar->selectCategory(nIndex);
                impl->m_pStackedWidget->setCurrentIndex(nIndex);
                return true;
            }
        }
        return tkc::IBasePanelManager::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CTradePanelManager::createUi()
    {
        tkb::CWidgetList* pMainLayout = new tkb::CWidgetList(Qt::Horizontal, this);
        pMainLayout->setSpacing(0);
        pMainLayout->setMargin(0, 0, 0, 0);

        // 左侧分类栏
        impl->m_pSidebar = new CTradeSidebar(pMainLayout);
        pMainLayout->addFixedWidget(impl->m_pSidebar, tkb::WAC_FILL);

        // 右侧内容
        impl->m_pStackedWidget = new tkb::CStackedWidget(pMainLayout);
        impl->m_pStackedWidget->addWidget(new CTradeAccountPage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CTradePositionPage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CTradeOrderPage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CTradeDealPage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CTradeRiskPage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->setCurrentIndex(0);
        pMainLayout->addStretchWidget(impl->m_pStackedWidget, 1, tkb::WAC_FILL);

        setInnerStretchWidget(pMainLayout);
    }

}
