#include "CStrategyPanelManager.h"
#include "CStrategyEditorPage.h"
#include "CStrategyListPage.h"
#include <Ai/AiEngine/CAiEngine.h>
#include <Ai/AiEngine/CAiToolManager.h>
#include <Ai/AiEngine/AiToolDef.h>
#include <Env/CPathProvider.h>
#include <Strategy/StrategyEngine/CStrategyManager.h>
#include <Strategy/StrategyEngine/CPythonEngine.h>
#include <UiEvent/eventDef.h>
#include <QWidget/BaseWidget/CStackedWidget.h>
#include <QWidget/BaseDialog/CMessageBox.h>
#include <utils/Log/CLogCenter.h>

using tku::safeDeletePtr;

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
        // 先清除 AI 工具系统中的引擎引用, 防止 AI 工具访问已销毁的引擎
        CAiEngine::instance()->setStrategyEngine(nullptr);

        if (impl->m_pEngine)
        {
            impl->m_pEngine->shutdown();
            safeDeletePtr(impl->m_pEngine);
        }
        if (impl->m_pStrategyManager)
        {
            safeDeletePtr(impl->m_pStrategyManager);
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
        if (!impl->m_pEngine->initialize())
        {
            LOGE_OBJ("Python engine initialization failed — strategy execution disabled");
        }

        impl->m_pStrategyManager = new CStrategyManager();
        impl->m_pStrategyManager->setEngine(impl->m_pEngine);
        impl->m_pStrategyManager->loadAll();

        // 将策略引擎注入 AI 工具系统, 使 AI 能通过工具执行/停止策略代码
        CAiEngine::instance()->setStrategyEngine(impl->m_pEngine);

        // 双页面: Page 0 = 策略列表, Page 1 = 编辑器
        impl->m_pStackedWidget = new tkb::CStackedWidget(this);

        impl->m_pListPage = new CStrategyListPage(impl->m_pStrategyManager, this);
        impl->m_pStackedWidget->addWidget(impl->m_pListPage);

        impl->m_pEditorPage = new CStrategyEditorPage(this);
        impl->m_pEditorPage->setStrategyManager(impl->m_pStrategyManager, impl->m_pEngine);
        impl->m_pStackedWidget->addWidget(impl->m_pEditorPage);

        // 设置 AI 工具审批回调 — 交易/系统级工具需用户确认后才执行
        // 必须在编辑器页面创建后设置, 使用 QPointer 防止页面销毁后悬垂访问
        QPointer<CStrategyEditorPage> pGuard(impl->m_pEditorPage);
        CAiEngine::instance()->getToolManager()->setConfirmCallback(
            [pGuard](const tkc::SAiToolDef& sDef, const tkc::SAiToolCall& sCall) -> bool {
                if (!pGuard)
                    return false;  // UI 已销毁, 安全拒绝

                bool bResult = false;
                // BlockingQueuedConnection: 工作线程阻塞等待 UI 线程返回用户决定
                QMetaObject::invokeMethod(pGuard.data(),
                    [pGuard, &bResult, sDef, sCall]() {
                        QString qsMsg = QStringLiteral(
                            "AI 请求执行以下操作, 请审批:\n\n"
                            "工具: %1\n"
                            "说明: %2\n"
                            "参数: %3\n\n"
                            "是否允许执行?")
                            .arg(sDef.m_qsName, sDef.m_qsDescription, sCall.m_qsArgsJson);

                        tkb::CMessageBox::StandardButton ret = tkb::CMessageBox::question(
                            pGuard.data(), QStringLiteral("AI 工具审批"),
                            qsMsg, tkb::CMessageBox::Yes | tkb::CMessageBox::No, tkb::CMessageBox::No);
                        bResult = (ret == tkb::CMessageBox::Yes);
                    }, Qt::BlockingQueuedConnection);
                return bResult;
            });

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
        {
            // 清除当前焦点, 防止页面切换时 focusNextPrevChild 递归崩溃
            if (auto* focusW = QApplication::focusWidget())
                focusW->clearFocus();
            impl->m_pStackedWidget->setCurrentIndex(1);
        }
        if (impl->m_pEditorPage && nStrategyID >= 0)
            impl->m_pEditorPage->loadStrategy(nStrategyID);
    }

}
