#include "CMainWindow.h"
#include "CGlobalSearchDialog.h"
#include "CMainNavView.h"
#include "CMainTitleBar.h"
#include "COverviewDialog.h"
#include "CUiMainDef.h"
#include <utils/Log/CLogCenter.h>
#include <Client/ClientManager/CClientManager.h>
#include <QWidget/BaseWidget/CPlainTextEdit.h>
#include <QWidget/BaseWidget/CLineEdit.h>
#include <QWidget/BaseWidget/CTextEdit.h>
#include <QWidget/BaseWidget/CComboBox.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/CustomWidget/Component/CSystemButtonBar.h>
#include <QWidget/DockWidget/CDockConfig.h>
#include <QWidget/DockWidget/IDockManager.h>
#include <Ui/Ai/AiPanel/CAiPanelManager.h>
#include <Ui/Home/HomePanel/CHomePanelManager.h>
#include <Ui/Profile/ProfilePanel/CProfilePanelManager.h>
#include <Ui/Quote/QuotePanel/CQuotePanelManager.h>
#include <Ui/Setting/SettingPanel/CSettingPanelManager.h>
#include <Ui/StatusBar/CStatusBarView.h>
#include <Ui/Strategy/StrategyPanel/CStrategyPanelManager.h>
#include <Ui/Tools/ToolsPanel/CToolsPanelManager.h>
#include <Ui/Trade/TradePanel/CTradePanelManager.h>
#include <UiResource/CThemeManager.h>

using namespace tkb;

namespace tkc
{
    /************************************************************************/
    /* class CMainWindow                                                    */
    /************************************************************************/
    CMainWindow::CMainWindow(QWidget* parent)
        : tkb::IDockWindow(parent, tkb::ID_MAIN_WINDOW, true)
        , m_pMainWidgetList(nullptr)
        , m_pContentWidgetList(nullptr)
        , m_pMainNavigationWidget(nullptr)
        , m_pMainTitleBar(nullptr)
        , m_pStatusBar(nullptr)
        , m_pCentralLayout(nullptr)
        , m_pCurrentDockPanel(nullptr)
        , m_nMainMenuID(tkb::G_ID_HOME)
    {
        setAttribute(Qt::WA_DeleteOnClose, true);
        setMinimumSize(800, 600);
        resize(1280, 720);
        setWindowTitle("kaleidoscope");
        // 窗口图标：QSvgRenderer 渲染为 pixmap 再转 QIcon
        setWindowIcon(QIcon(tkb::CThemeManager::instance()->renderSvg(QStringLiteral(":/global/image/svg/app_logo.svg"), 256)));

        tkb::CDockConfig::instance()->setAttribute(tkb::Attr_FocusHighlight, true);

        createUi();

        setGeometry(QStyle::alignedRect(
            Qt::LeftToRight, Qt::AlignCenter, frameSize(),
            QGuiApplication::primaryScreen()->availableGeometry()
        ));
    }

    CMainWindow::~CMainWindow()
    {
    }

    void CMainWindow::showInRect(QRect rt)
    {
        IDockWindow::showInRect(rt);
    }

    void CMainWindow::showInScreen(r_int32 nScreenID)
    {
        IDockWindow::showInScreen(nScreenID);
    }

    void CMainWindow::createUi()
    {
        // 隐藏 CCustomWindow 自带的系统按钮栏（已由 CMainTitleBar 的窗口控制按钮替代）
        if (m_pSystemButtonBar)
        {
            m_pSystemButtonBar->hide();
        }

        // 外层：垂直布局 = 标题栏(全宽) + 内容区
        m_pMainWidgetList = new tkb::CWidgetList(Qt::Vertical, this);
        m_pMainWidgetList->setSpacing(0);
        m_pMainWidgetList->setMargin(0, 0, 0, 0);
        m_pMainWidgetList->setMouseEventRule(tkb::MER_IGNORE);  // 鼠标按下事件穿透，让 CCustomWindow 处理标题栏拖动

        // 标题栏（贯穿全宽）
        m_pMainTitleBar = new CMainTitleBar(m_pMainWidgetList);
        m_pMainTitleBar->resize(1280, 48);  // 强制 height=48，供 addFixedWidget 捕获
        m_pMainWidgetList->addFixedWidget(m_pMainTitleBar, tkb::WAC_FILL);

        connect(m_pMainTitleBar, &CMainTitleBar::menuClicked, this, [this]() {
            m_pMainNavigationWidget->toggleExpand();
        });

        // 窗口控制按钮
        connect(m_pMainTitleBar, &CMainTitleBar::minClicked, this, [this]() {
            showMinimized();
        });
        connect(m_pMainTitleBar, &CMainTitleBar::maxClicked, this, [this]() {
            if (m_bMaximized || isMaximized()) {
                // 还原
                m_bMaximized = false;
                showNormal();
                if (!m_rtNormal.isEmpty())
                    setGeometry(m_rtNormal);
            } else {
                // 最大化
                m_rtNormal = geometry();
                m_bMaximized = true;
                QScreen* pScreen = QGuiApplication::screenAt(this->frameGeometry().center());
                if (!pScreen) pScreen = QGuiApplication::primaryScreen();
                setGeometry(pScreen->availableGeometry());
            }
        });
        connect(m_pMainTitleBar, &CMainTitleBar::closeClicked, this, [this]() {
            close();
        });

        // 内层：水平布局 = 导航栏 + 中央内容
        m_pContentWidgetList = new tkb::CWidgetList(Qt::Horizontal, m_pMainWidgetList);
        m_pContentWidgetList->setSpacing(0);
        m_pContentWidgetList->setMargin(0, 0, 0, 0);

        m_pMainNavigationWidget = new CMainNavView(m_pContentWidgetList);
        m_pMainNavigationWidget->resize(64, 672);  // 强制 width=64，供 addFixedWidget 捕获
        m_pContentWidgetList->addFixedWidget(m_pMainNavigationWidget, tkb::WAC_FILL);

        tkb::CWidget* pCentralWidget = new tkb::CWidget("central_widget", m_pContentWidgetList);
        m_pCentralLayout = new QStackedLayout(pCentralWidget);
        pCentralWidget->setLayout(m_pCentralLayout);
        m_pContentWidgetList->addStretchWidget(pCentralWidget, 1, tkb::WAC_FILL, true);

        m_pMainWidgetList->addStretchWidget(m_pContentWidgetList, 1, tkb::WAC_FILL, true);

        // 底部状态栏（固定高度，滚动显示指数/自选股/服务器状态）
        m_pStatusBar = new CStatusBarView(m_pMainWidgetList);
        m_pMainWidgetList->addFixedWidget(m_pStatusBar, tkb::WAC_FILL);

        // 连接数据层状态消息 → 转发到状态栏 (进度提示/交易日切换等)
        tksc::CClientManager::instance()->onStatusMessage(
            [this](const std::string& strText, r_int32 severity, r_int32 category) {
                QString qsMsg = QString::fromStdString(strText);
                QMetaObject::invokeMethod(this, [this, qsMsg, severity, category]() {
                    if (m_pStatusBar)
                        m_pStatusBar->addMessage(qsMsg, severity, category);
                }, Qt::QueuedConnection);
            });

        mainMenuChange(tkb::G_ID_HOME);

        // 全局键盘搜索: 拦截键盘事件
        qApp->installEventFilter(this);

        // 测试: 改用 Ctrl+Shift+O (排除 F12 系统级问题)
        QShortcut* pF12 = new QShortcut(QKeySequence("Ctrl+Shift+O"), this);
        QObject::connect(pF12, &QShortcut::activated, this, []() {
            qDebug() << "Ctrl+Shift+O pressed, testing crash";
        });

        // 行情面板按需创建, 构造优化在 CQuoteStockListPanel::createCategoryBar 中处理

        // 触发初始布局（resize 在 createUi 之前调用，此时 m_pMainWidgetList 还是 nullptr）
        resetLayout(size());
    }

    void CMainWindow::preCreatePanels()
    {
        if (m_mapPanelManager.find(tkb::G_ID_QUOTE) == m_mapPanelManager.end())
        {
            tkb::IDockManager* pPanel = createDockPanel(tkb::G_ID_QUOTE);
            if (pPanel)
            {
                m_mapPanelManager[tkb::G_ID_QUOTE] = pPanel;
                m_pCentralLayout->addWidget(pPanel);
            }
        }
    }

    r_int32 CMainWindow::borderMargin() const
    {
        return 0;
    }

    void CMainWindow::resetLayout(QSize sz)
    {
        tkb::IDockWindow::resetLayout(sz);

        if (m_pMainWidgetList)
        {
            m_pMainWidgetList->setGeometry(0, 0, sz.width(), sz.height());
        }
    }

    void CMainWindow::paintEvent(QPaintEvent* e)
    {
        QPainter painter(this);
        painter.save();
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
        painter.setPen(Qt::NoPen);

        // 纯色背景 (避免 Qt6 Debug 模式 QLinearGradient 渲染崩溃)
        painter.setBrush(TK_CLR(CLR_BasicBase));
        painter.drawRect(rect());

        painter.restore();

        tkb::IDockWindow::paintEvent(e);
    }

    bool CMainWindow::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        switch (nEventID)
        {
        case tkb::EVT_PUSH_BUTTON_CLICKED:
            {
                if (handleButtonClicked(nSenderID, uIntParam, qsParam, pParam))
                {
                    return true;
                }
                else
                {
                    return tkb::IDockWindow::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
                }
            }

        case tkb::EVT_NAVIGATION_BTN_CLICKED:
            {
                mainMenuChange(nSenderID);
            }
            return true;

        case tkb::EVT_STATUSBAR_INDEX_CLICK:
            mainMenuChange(tkb::G_ID_QUOTE);
            QTimer::singleShot(50, this, [this]() {
                std::map<r_int32, tkb::IDockManager*>::iterator it = m_mapPanelManager.find(tkb::G_ID_QUOTE);
                if (it != m_mapPanelManager.end())
                {
                    CQuotePanelManager* pQuoteMgr = dynamic_cast<CQuotePanelManager*>(it->second);
                    if (pQuoteMgr) pQuoteMgr->switchToMainList();
                }
            });
            return true;

        case tkb::EVT_STATUSBAR_WATCHLIST_CLICK:
            mainMenuChange(tkb::G_ID_QUOTE);
            QTimer::singleShot(50, this, [this]() {
                std::map<r_int32, tkb::IDockManager*>::iterator it = m_mapPanelManager.find(tkb::G_ID_QUOTE);
                if (it != m_mapPanelManager.end())
                {
                    CQuotePanelManager* pQuoteMgr = dynamic_cast<CQuotePanelManager*>(it->second);
                    if (pQuoteMgr) pQuoteMgr->switchToWatchlist();
                }
            });
            return true;

        case tkb::EVT_QUOTE_SNAPSHOT_TRUN_DETAIL:
        {
            // 记录来源菜单 (ESC 时返回到此菜单), 切菜单前保存
            r_int32 nSourceMenu = m_nMainMenuID;
            mainMenuChange(tkb::G_ID_QUOTE);

            // 同步调用 showDetail (不加延迟, 避免先闪到合约列表页)
            std::map<r_int32, tkb::IDockManager*>::iterator it = m_mapPanelManager.find(tkb::G_ID_QUOTE);
            if (it != m_mapPanelManager.end())
            {
                CQuotePanelManager* pQuoteMgr = dynamic_cast<CQuotePanelManager*>(it->second);
                if (pQuoteMgr)
                {
                    pQuoteMgr->setSourceMenu(nSourceMenu);
                    pQuoteMgr->showDetail(uIntParam, qsParam.toStdString());
                }
            }
            return true;
        }

        default:
            return tkb::IDockWindow::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
        }
    }

    bool CMainWindow::handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam)
    {
        return false;
    }

    bool CMainWindow::eventFilter(QObject* obj, QEvent* e)
    {
        // 只拦截 KeyPress, 其他事件一律放行, 不干扰 Win32 消息分发
        if (e->type() != QEvent::KeyPress)
            return false;

        // 有弹窗(Popup)打开时不拦截, 让弹窗自己处理键盘输入
        if (QApplication::activePopupWidget())
            return false;

        QKeyEvent* pKeyEvent = static_cast<QKeyEvent*>(e);

        // 自动重复键不拦截
        if (pKeyEvent->isAutoRepeat())
            return false;

        // 有修饰键 (Ctrl/Alt/Meta) 时不拦截
        if (pKeyEvent->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))
            return false;

        r_int32 key = pKeyEvent->key();
        QString qsText = pKeyEvent->text();

        // 只拦截可打印字符 (字母/数字)
        if (qsText.isEmpty() || !qsText[0].isLetterOrNumber())
            return false;

        // 排除功能键
        if (key >= Qt::Key_F1 && key <= Qt::Key_F12)
            return false;

        // 检查当前焦点控件: 如果是文本输入控件, 不拦截
        QWidget* pFocus = QApplication::focusWidget();
        if (pFocus)
        {
            if (qobject_cast<QLineEdit*>(pFocus)
                || qobject_cast<QTextEdit*>(pFocus)
                || qobject_cast<QPlainTextEdit*>(pFocus))
            {
                return false;
            }

            QComboBox* pCombo = qobject_cast<QComboBox*>(pFocus);
            if (pCombo && pCombo->isEditable())
                return false;
        }

        // 直接触发搜索 (eventFilter 内创建弹窗安全, 不存在 reentrancy)
        triggerGlobalSearch(qsText);

        return true;  // 消费事件
    }

    void CMainWindow::triggerGlobalSearch(const QString& qsInitialText)
    {
        // static 局部: 创建一次, 复用 (不每次 new)
        static QPointer<CGlobalSearchDialog> s_pDialog;
        static bool s_bConnected = false;
        if (!s_pDialog)
            s_pDialog = new CGlobalSearchDialog(this);

        s_pDialog->setSearchText(qsInitialText);

        // 连接 finished 信号 (只连一次)
        if (!s_bConnected)
        {
            QObject::connect(s_pDialog, QOverload<int>::of(&QDialog::finished), this,
                [this](int result) {
                    if (result == QDialog::Accepted)
                    {
                        if (s_pDialog->isContractSelected())
                        {
                            // 搜索框选合约: 先创建报价面板 (跳过首次渲染), 进详情后再设当前面板
                            // 这样省掉报价面板空壳的首次渲染 (~58ms)
                            m_nMainMenuID = tkb::G_ID_QUOTE;
                            if (m_pMainNavigationWidget)
                                m_pMainNavigationWidget->setActiveMenu(tkb::G_ID_QUOTE);

                            if (m_pCentralLayout)
                            {
                                auto it = m_mapPanelManager.find(tkb::G_ID_QUOTE);
                                if (it != m_mapPanelManager.end())
                                {
                                    m_pCurrentDockPanel = it->second;
                                }
                                else
                                {
                                    tkb::IDockManager* pPanel = createDockPanel(tkb::G_ID_QUOTE);
                                    if (pPanel)
                                    {
                                        m_pCurrentDockPanel = pPanel;
                                        m_mapPanelManager[tkb::G_ID_QUOTE] = pPanel;
                                        m_pCentralLayout->addWidget(pPanel);
                                        // 不调 setCurrentWidget, 跳过报价面板首次渲染
                                    }
                                }
                            }

                            CQuotePanelManager* pQuotePanel = dynamic_cast<CQuotePanelManager*>(m_pCurrentDockPanel);
                            if (pQuotePanel)
                            {
                                pQuotePanel->setSourceMenu(-1);
                                pQuotePanel->showDetail(s_pDialog->selectedStockKey());
                            }

                            // 详情页就绪后再设当前面板, 报价面板的首次渲染被跳过
                            if (m_pCentralLayout)
                                m_pCentralLayout->setCurrentWidget(m_pCurrentDockPanel);
                        }
                        else if (s_pDialog->selectedMenuID() > 0)
                        {
                            mainMenuChange(s_pDialog->selectedMenuID());
                        }
                    }
                });
            s_bConnected = true;
        }

        // 定位: 右边贴主窗口右边缘, 下面贴状态栏上边缘
        QRect rtGeo = geometry();
        QPoint ptGlobal = mapToGlobal(QPoint(rtGeo.x(), rtGeo.y()));
        r_int32 nStatusH = (m_pStatusBar) ? m_pStatusBar->height() : 0;
        QPoint ptBottomRight(ptGlobal.x() + rtGeo.width(),
                             ptGlobal.y() + rtGeo.height() - nStatusH);
        s_pDialog->positionAt(ptBottomRight);

        s_pDialog->show();
    }

    void CMainWindow::mainMenuChange(r_int32 nID)
    {
        m_nMainMenuID = nID;

        // 更新导航栏选中态
        if (m_pMainNavigationWidget)
        {
            m_pMainNavigationWidget->setActiveMenu(nID);
        }

        if (m_pCentralLayout)
        {
            map<r_int32, tkb::IDockManager*>::iterator iter = m_mapPanelManager.find(nID);
            if (m_mapPanelManager.end() != iter)
            {
                m_pCurrentDockPanel = iter->second;
            }
            else
            {
                tkb::IDockManager* pCurrentDockPanel = createDockPanel(nID);
                if (!pCurrentDockPanel)
                {
                    return;
                }
                m_pCurrentDockPanel = pCurrentDockPanel;
                m_mapPanelManager[nID] = m_pCurrentDockPanel;
            }

            m_pCentralLayout->setCurrentWidget(m_pCurrentDockPanel);

            // 切到行情面板时, 确保合约列表已创建 (懒创建: 首次切行情时才构造)
            if (nID == tkb::G_ID_QUOTE)
            {
                CQuotePanelManager* pQuoteMgr = dynamic_cast<CQuotePanelManager*>(m_pCurrentDockPanel);
                if (pQuoteMgr && !pQuoteMgr->isInDetailMode())
                    pQuoteMgr->switchToMainList();
            }
        }
    }

    tkb::IDockManager* CMainWindow::createDockPanel(r_int32 nID)
    {
        tkb::IDockManager* pDockPanelManager = nullptr;
        switch (nID)
        {
        case tkb::G_ID_QUOTE:
            pDockPanelManager = new CQuotePanelManager(this);
            break;

        case tkb::G_ID_TOOLS:
            pDockPanelManager = new CToolsPanelManager(this);
            break;

        case tkb::G_ID_SETTING:
            pDockPanelManager = new CSettingPanelManager(this);
            break;

        case tkb::G_ID_PROFILE:
            pDockPanelManager = new CProfilePanelManager(this);
            break;

        case tkb::G_ID_HOME:
            pDockPanelManager = new CHomePanelManager(this);
            break;

        case tkb::G_ID_STATEGY:
            pDockPanelManager = new CStrategyPanelManager(this);
            break;

        case tkb::G_ID_TRADE:
            pDockPanelManager = new CTradePanelManager(this);
            break;

        case tkb::G_ID_AI:
            pDockPanelManager = new CAiPanelManager(this);
            break;

        default:
            break;
        }

        if (m_pCentralLayout && pDockPanelManager)
        {
            m_pCentralLayout->addWidget(pDockPanelManager);
        }
        return pDockPanelManager;
    }
}