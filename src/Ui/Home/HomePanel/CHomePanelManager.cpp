#include "CHomePanelManager.h"
#include "CHomeSidebar.h"
#include "CHomeView.h"
#include <DataCenter/CMarketStatsCollector.h>
#include <DataCenter/CFutureStatsCollector.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <UiEvent/eventDef.h>
#include <utils/Concurrency/CExecutorHub.h>
#include <thread>

namespace tkc
{
    class CHomePanelManagerPrivate
    {
    public:
        CHomePanelManagerPrivate(CHomePanelManager* _this)
            : impl(_this)
            , m_pSidebar(nullptr)
            , m_pHomeView(nullptr)
        {
        }

        CHomePanelManager*                      impl;
        CHomeSidebar*                           m_pSidebar;
        CHomeView*                              m_pHomeView;
    };

    /************************************************************************/
    /* class CHomePanelManager                                              */
    /************************************************************************/
    CHomePanelManager::CHomePanelManager(QWidget* parent /*= nullptr*/)
        : tkc::IBasePanelManager(parent)
    {
        impl = boost::make_shared<CHomePanelManagerPrivate>(this);
        // 统计采集器初始化放到后台线程, 不阻塞主线程 UI 创建
        tku::CExecutorHub::instance()->submit(tku::POOL_GENERAL, []() {
            tkd::CMarketStatsCollector::instance()->init();
            tkd::CFutureStatsCollector::instance()->init();
        });
        createUi();
    }

    CHomePanelManager::~CHomePanelManager()
    {
    }

    bool CHomePanelManager::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        if (nEventID == tkb::EVT_PUSH_BUTTON_CLICKED)
        {
            if (nSenderID >= ID_HOME_OVERVIEW && nSenderID <= ID_HOME_QUICK)
            {
                r_int32 nIndex = nSenderID - ID_HOME_OVERVIEW;
                impl->m_pSidebar->selectCategory(nIndex);
                impl->m_pHomeView->setCurrentPageIndex(nIndex);
                return true;
            }
        }
        return tkc::IBasePanelManager::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CHomePanelManager::createUi()
    {
        tkb::CWidgetList* pMainLayout = new tkb::CWidgetList(Qt::Horizontal, this);
        pMainLayout->setSpacing(0);
        pMainLayout->setMargin(0, 0, 0, 0);

        // 左侧分类栏
        impl->m_pSidebar = new CHomeSidebar(pMainLayout);
        pMainLayout->addFixedWidget(impl->m_pSidebar, tkb::WAC_FILL);

        // 右侧内容 — QML 视图
        impl->m_pHomeView = new CHomeView(pMainLayout);
        pMainLayout->addStretchWidget(impl->m_pHomeView, 1, tkb::WAC_FILL);

        setInnerStretchWidget(pMainLayout);
    }

}
