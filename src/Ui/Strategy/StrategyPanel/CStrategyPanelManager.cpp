#include "CStrategyPanelManager.h"
#include "CStrategyEditorPage.h"
#include "CStrategyListPage.h"
#include <Strategy/StrategyEngine/CStrategyManager.h>
#include <Strategy/StrategyEngine/CPythonEngine.h>
#include <UiEvent/eventDef.h>
#include <QWidget/BaseWidget/CStackedWidget.h>
#include <Env/CPathProvider.h>
#include <memory>

namespace tkc
{
    class CStrategyPanelManagerPrivate
    {
    public:
        CStrategyPanelManagerPrivate(CStrategyPanelManager* _this)
            : impl(_this)
            , m_pStackedWidget(nullptr)
            , m_pListPage(nullptr)
            , m_pEditorPage(nullptr)
            , m_pStrategyManager(nullptr)
            , m_pEngine(nullptr)
        {
        }

        CStrategyPanelManager*      impl;
        tkb::CStackedWidget*        m_pStackedWidget;
        CStrategyListPage*          m_pListPage;
        CStrategyEditorPage*        m_pEditorPage;
        CStrategyManager*           m_pStrategyManager;
        IStrategyEngine*            m_pEngine;
    };

    /************************************************************************/
    /* class CStrategyPanelManager                                          */
    /************************************************************************/
    CStrategyPanelManager::CStrategyPanelManager(QWidget* parent /*= nullptr*/)
        : tkc::IBasePanelManager(parent)
    {
        impl = boost::make_shared<CStrategyPanelManagerPrivate>(this);

        createUi();
    }

    CStrategyPanelManager::~CStrategyPanelManager()
    {
        if (impl->m_pEngine)
        {
            impl->m_pEngine->shutdown();
            delete impl->m_pEngine;
            impl->m_pEngine = nullptr;
        }
        if (impl->m_pStrategyManager)
        {
            delete impl->m_pStrategyManager;
            impl->m_pStrategyManager = nullptr;
        }
    }

    bool CStrategyPanelManager::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        return tkc::IBasePanelManager::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CStrategyPanelManager::createUi()
    {
        // 创建 Python 引擎和策略管理器
        impl->m_pEngine = new CPythonEngine();
        impl->m_pEngine->initialize();

        impl->m_pStrategyManager = new CStrategyManager();
        impl->m_pStrategyManager->setEngine(impl->m_pEngine);
        impl->m_pStrategyManager->loadAll();

        // 双页面: Page 0 = 策略列表, Page 1 = 编辑器
        impl->m_pStackedWidget = new tkb::CStackedWidget(this);

        impl->m_pListPage = new CStrategyListPage(impl->m_pStrategyManager, this);
        impl->m_pStackedWidget->addWidget(impl->m_pListPage);

        impl->m_pEditorPage = new CStrategyEditorPage(this);
        impl->m_pEditorPage->setStrategyManager(impl->m_pStrategyManager, impl->m_pEngine);
        impl->m_pStackedWidget->addWidget(impl->m_pEditorPage);

        // 列表页双击 → 进入编辑器
        impl->m_pListPage->setOpenEditorCallback(
            [this](r_int32 nStrategyID) { showEditorPage(nStrategyID); });

        // 编辑器返回 → 回到列表页
        impl->m_pEditorPage->setBackToListCallback(
            [this]() { showListPage(); });

        impl->m_pStackedWidget->setCurrentIndex(0);
        setInnerStretchWidget(impl->m_pStackedWidget);
    }

    void CStrategyPanelManager::showListPage()
    {
        if (impl->m_pStackedWidget)
            impl->m_pStackedWidget->setCurrentIndex(0);
        if (impl->m_pListPage)
            impl->m_pListPage->refreshStrategyList();
    }

    void CStrategyPanelManager::showEditorPage(r_int32 nStrategyID)
    {
        if (impl->m_pStackedWidget)
            impl->m_pStackedWidget->setCurrentIndex(1);
        if (impl->m_pEditorPage && nStrategyID >= 0)
            impl->m_pEditorPage->loadStrategy(nStrategyID);
    }

}
