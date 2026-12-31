#include "CStrategyEditorPage.h"
#include "CAddStrategyDialog.h"
#include "CAiDiffWidget.h"
#include "CCodeColorUtils.h"
#include "CCodeEditor.h"
#include "CPythonHighlighter.h"
#include "CStrategyInfoPanel.h"
#include <QtWidgets/qfiledialog.h>
#include <Ai/AiEngine/CAiEngine.h>
#include <Env/CPathProvider.h>
#include <Env/CUserSettings.h>
#include <QWidget/AiWidget/CAiChatView.h>
#include <QWidget/BaseDialog/CMessageBox.h>
#include <QWidget/BaseWidget/CInputDialog.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <QWidget/BaseWidget/CMenu.h>
#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/BaseWidget/CSplitter.h>
#include <QWidget/BaseWidget/CTabWidget.h>
#include <QWidget/BaseWidget/CTextBrowser.h>
#include <QWidget/BaseWidget/CTreeWidget.h>
#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <Strategy/StrategyEngine/CStrategyManager.h>
#include <Strategy/StrategyEngine/CStrategyMeta.h>
#include <Strategy/StrategyEngine/IStrategyEngine.h>
#include <UiResource/CCodeColorScheme.h>
#include <UiResource/CQtAwesomeHelper.h>
#include <UiResource/CThemeDef.h>
#include <UiResource/CThemeManager.h>

using tku::safeDeletePtr;

namespace tkc
{
    using namespace tkb;

    static const char* STRATEGY_TEMPLATE =
        "# 策略示例\n"
        "import tks\n"
        "\n"
        "def on_tick():\n"
        "    price = tks.get_price(\"IF2401\")\n"
        "    if price:\n"
        "        print(f\"最新价: {price['lastPrice']}\")\n"
        "\n"
        "on_tick()\n";

    // ══════════════════════════════════════════════════════════════
    //  构造 / 析构
    // ══════════════════════════════════════════════════════════════

    CStrategyEditorPage::CStrategyEditorPage(QWidget* parent)
        : CStrategyPageBase("strategy_editor_page", "策略编辑器", parent)
        , m_pToolbar(nullptr)
        , m_pSidebar(nullptr)
        , m_pSidebarTitle(nullptr)
        , m_pBtnSidebarNew(nullptr)
        , m_pFileTree(nullptr)
        , m_pTabWidget(nullptr)
        , m_pDiffView(nullptr)
        , m_bDiffActive(false)
        , m_pConsolePanel(nullptr)
        , m_pConsoleTitle(nullptr)
        , m_pBtnClearConsole(nullptr)
        , m_pConsole(nullptr)
        , m_pHSplitter(nullptr)
        , m_pVSplitter(nullptr)
        , m_pInfoPanel(nullptr)
        , m_pBtnRun(nullptr)
        , m_pBtnStop(nullptr)
        , m_pBtnBack(nullptr)
        , m_pBtnAiToggle(nullptr)
        , m_pAiPanel(nullptr)
        , m_bAiPanelVisible(false)
        , m_newFileCounter(0)
        , m_pStrategyManager(nullptr)
        , m_qsStrategyDir()
        , m_pEngine(nullptr)
        , m_nCurrentStrategyID(-1)
    {
        tkb::CWidget* pContainer = new tkb::CWidget(QString(), this);
        QVBoxLayout* pLayout = new QVBoxLayout(pContainer);
        pLayout->setSpacing(0);
        pLayout->setContentsMargins(0, 0, 0, 0);

        // 工具栏
        setupToolbar(pContainer);
        pLayout->addWidget(m_pToolbar);

        // 主区域: 水平分割 — 侧边栏 / 编辑器+控制台
        m_pHSplitter = new tkb::CSplitter(Qt::Horizontal, pContainer);
        m_pHSplitter->setChildrenCollapsible(false);
        m_pHSplitter->setHandleWidth(1);

        setupSidebar(m_pHSplitter);

        // 右侧: 垂直分割 — 编辑器 / 控制台
        m_pVSplitter = new tkb::CSplitter(Qt::Vertical, m_pHSplitter);
        m_pVSplitter->setChildrenCollapsible(false);
        m_pVSplitter->setHandleWidth(1);

        // 编辑器区(含信息面板 + tab)
        tkb::CWidget* pEditorArea = new tkb::CWidget(QString(), m_pVSplitter);
        QVBoxLayout* pEditorLayout = new QVBoxLayout(pEditorArea);
        pEditorLayout->setSpacing(0);
        pEditorLayout->setContentsMargins(0, 0, 0, 0);

        setupInfoPanel(pEditorArea);
        if (m_pInfoPanel)
        {
            m_pInfoPanel->setFixedHeight(48);
            pEditorLayout->addWidget(m_pInfoPanel);
        }
        setupEditorArea(pEditorArea);
        pEditorLayout->addWidget(m_pTabWidget);

        // 控制台面板
        setupConsolePanel(m_pVSplitter);

        // AI 助手面板
        setupAiPanel(m_pHSplitter);

        m_pVSplitter->setStretchFactor(0, 1);
        m_pVSplitter->setStretchFactor(1, 0);
        m_pVSplitter->setSizes({500, 180});

        m_pHSplitter->setStretchFactor(0, 0);
        m_pHSplitter->setStretchFactor(1, 1);
        m_pHSplitter->setStretchFactor(2, 0);
        m_pHSplitter->setSizes({220, 600, 0});

        pLayout->addWidget(m_pHSplitter);
        m_pLayout->addStretchWidget(pContainer, 1, tkb::WAC_FILL);

        // 快捷键
        QShortcut* scSave = new QShortcut(QKeySequence::Save, this);
        connect(scSave, &QShortcut::activated, this, &CStrategyEditorPage::onSaveFile);
        QShortcut* scRun = new QShortcut(QKeySequence(Qt::Key_F5), this);
        connect(scRun, &QShortcut::activated, this, &CStrategyEditorPage::onRunScript);
        QShortcut* scNew = new QShortcut(QKeySequence::New, this);
        connect(scNew, &QShortcut::activated, this, &CStrategyEditorPage::onNewFile);
        QShortcut* scOpen = new QShortcut(QKeySequence::Open, this);
        connect(scOpen, &QShortcut::activated, this, &CStrategyEditorPage::onOpenFile);
        QShortcut* scEsc = new QShortcut(QKeySequence(Qt::Key_Escape), this);
        connect(scEsc, &QShortcut::activated, this, &CStrategyEditorPage::onBackToList);

        // 监听配色/字体变更
        m_settingsConn = tksc::CUserSettings::instance()->settingChanged.connect(
            [this](const QString& section, const QString& key) {
                if (section == "strategy/editor")
                    applyEditorColors();
            });

        refreshFileTree();
        applyAllStyles();
    }

    CStrategyEditorPage::~CStrategyEditorPage()
    {
        // 断开 settings 信号连接, 防止单例信号回调已销毁的对象
        m_settingsConn.disconnect();
        // AI 引擎是单例, 不在此释放
        m_pAiEngine = nullptr;
    }

    void CStrategyEditorPage::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {
        applyAllStyles();
        applyEditorColors();
    }

    // ══════════════════════════════════════════════════════════════
    //  样式 — 统一应用, 主题切换时刷新
    // ══════════════════════════════════════════════════════════════

    void CStrategyEditorPage::applyAllStyles()
    {
        applyToolbarStyle();
        applySidebarStyle();
        applyTabStyle();
        applyConsoleStyle();

        // 信息面板 — CWidget 有自己的 paintEvent, 必须用 setBackgroundColor
        if (m_pInfoPanel)
            m_pInfoPanel->setBackgroundColor(tkb::CLR_Toolbar_Base);

        // splitter 分隔线
        QString handleStyle = QString(
            "QSplitter::handle { background: %1; }"
            "QSplitter::handle:horizontal { width: 1px; }"
            "QSplitter::handle:vertical { height: 1px; }")
            .arg(TK_CLR(CLR_BasicBorder).name());
        m_pHSplitter->setStyleSheet(handleStyle);
        m_pVSplitter->setStyleSheet(handleStyle);
    }

    void CStrategyEditorPage::applyToolbarStyle()
    {
        if (!m_pToolbar) return;
        m_pToolbar->setStyleSheet(
            QString(
                "QWidget#strategy_toolbar { background: %1; border-bottom: 1px solid %2; }"
                "QPushButton { color: %3; border: none; padding: 6px 10px;"
                "  border-radius: 4px; font-size: 12px; }"
                "QPushButton:hover { background: %4; }"
                "QPushButton:pressed { background: %5; }"
                "QPushButton:disabled { color: %6; }"
            ).arg(TK_CLR(CLR_Toolbar_Base).name(),     // %1 背景
                  TK_CLR(CLR_BasicBorder).name(),       // %2 底边框
                  TK_CLR(CLR_TXT_Normal).name(),        // %3 文字
                  TK_CLR(CLR_Button_Hover).name(),      // %4 hover
                  TK_CLR(CLR_Button_Pressed).name(),    // %5 pressed
                  TK_CLR(CLR_TXT_DisableNormal).name()) // %6 disabled
        );
    }

    void CStrategyEditorPage::applySidebarStyle()
    {
        if (!m_pSidebar) return;
        // 侧边栏容器
        m_pSidebar->setStyleSheet(
            QString(
                "QWidget#sidebar { background: %1; }"
                "QLabel#sidebar_title { color: %2; font-size: 12px; font-weight: bold; }"
                "QPushButton#sidebar_new { background: transparent; border: none;"
                "  border-radius: 3px; padding: 2px; }"
                "QPushButton#sidebar_new:hover { background: %3; }"
            ).arg(TK_CLR(CLR_TitleBar_Base).name(),       // %1 侧边栏背景
                  TK_CLR(CLR_TXT_Normal).name(),           // %2 标题文字
                  TK_CLR(CLR_Button_Hover).name())         // %3 hover
        );

        // 文件树样式直接设在 tree widget 上 (hover 全行生效)
        if (m_pFileTree)
        {
            m_pFileTree->setStyleSheet(
                QString(
                    "QTreeWidget { background: %1; color: %2;"
                    "  border: none; font-size: 12px; outline: none; }"
                    "QTreeWidget::item { padding: 6px 4px; border: none; background: transparent; }"
                    "QTreeWidget::item:hover { background: %3; }"
                    "QTreeWidget::item:selected { background: %4; color: %2; }"
                    "QTreeWidget::branch { border: none; background: transparent; }"
                ).arg(TK_CLR(CLR_TitleBar_Base).name(),       // %1 树背景
                      TK_CLR(CLR_TXT_Normal).name(),           // %2 树文字
                      TK_CLR(CLR_Button_Hover).name(),         // %3 hover
                      TK_CLR(CLR_Nav_Selected).name())         // %4 选中
            );
        }
    }

    void CStrategyEditorPage::applyTabStyle()
    {
        if (!m_pTabWidget) return;

        // 纯 stylesheet 方案: QTabWidget 背景覆盖 tab 栏区域, pane 覆盖内容区
        m_pTabWidget->setStyleSheet(
            QString(
                "QTabWidget { background: %2; }"
                "QTabWidget::pane { border: none; background: %1; }"
                "QTabBar::tab {"
                "  background: %2; color: %3;"
                "  padding: 8px 16px;"
                "  border: none; border-right: 1px solid %4;"
                "  border-bottom: 1px solid %4;"
                "  font-size: 12px; margin: 0px;"
                "}"
                "QTabBar::tab:selected { background: #FFD700; color: %5; border-bottom: 1px solid #FFD700; }"
                "QTabBar::tab:hover:!selected { background: %6; color: %5; }"
            ).arg(TK_CLR(CLR_WIDGET_Normal).name(),        // %1 编辑器背景(pane + 选中tab)
                  TK_CLR(CLR_TitleBar_Base).name(),         // %2 tab栏/未选中背景
                  TK_CLR(CLR_TXT_DetailsNormal).name(),     // %3 未选中文字
                  TK_CLR(CLR_BasicBorder).name(),           // %4 分隔线/底部贯穿线
                  TK_CLR(CLR_TXT_Normal).name(),            // %5 选中文字
                  TK_CLR(CLR_Button_Hover).name())          // %6 hover背景
        );
    }

    void CStrategyEditorPage::applyConsoleStyle()
    {
        if (!m_pConsolePanel) return;
        m_pConsolePanel->setStyleSheet(
            QString(
                "QWidget#console_panel { background: %1; }"
                "QLabel#console_title { color: %2; font-size: 12px; padding: 4px 8px; }"
                "QPushButton#console_clear { color: %3; border: none; border-radius: 3px;"
                "  padding: 2px 8px; font-size: 11px; }"
                "QPushButton#console_clear:hover { background: %4; }"
                "QTextBrowser { background: %5; color: %6; border: none;"
                "  font-family: 'Consolas', 'Microsoft YaHei', monospace;"
                "  font-size: 12px; padding: 6px 8px; }"
            ).arg(TK_CLR(CLR_TitleBar_Base).name(),       // %1 控制台面板背景
                  TK_CLR(CLR_TXT_Normal).name(),           // %2 标题文字
                  TK_CLR(CLR_TXT_DetailsNormal).name(),     // %3 清空按钮文字
                  TK_CLR(CLR_Button_Hover).name(),         // %4 hover
                  TK_CLR(CLR_WIDGET_Normal).name(),        // %5 控制台内容背景
                  TK_CLR(CLR_TXT_Normal).name())           // %6 控制台文字
        );
    }

    // ══════════════════════════════════════════════════════════════
    //  布局构建
    // ══════════════════════════════════════════════════════════════

    void CStrategyEditorPage::setupToolbar(QWidget* parent)
    {
        m_pToolbar = new tkb::CWidget(QString(), parent);
        m_pToolbar->setObjectName("strategy_toolbar");
        m_pToolbar->setFixedHeight(40);

        QHBoxLayout* pLayout = new QHBoxLayout(m_pToolbar);
        pLayout->setSpacing(4);
        pLayout->setContentsMargins(10, 4, 10, 4);

        std::function<tkb::CPushButton*(const QString&)> makeBtn = [this](const QString& text) -> tkb::CPushButton* {
            tkb::CPushButton* btn = new tkb::CPushButton(0, m_pToolbar);
            btn->setText(text);
            btn->setCursor(Qt::PointingHandCursor);
            btn->setFixedHeight(30);
            return btn;
        };

        m_pBtnBack = makeBtn(QStringLiteral("返回"));
        tkb::CPushButton* btnNew = makeBtn(QStringLiteral("新建"));
        tkb::CPushButton* btnOpen = makeBtn(QStringLiteral("打开"));
        tkb::CPushButton* btnSave = makeBtn(QStringLiteral("保存"));
        m_pBtnRun = makeBtn(QStringLiteral("运行"));
        m_pBtnStop = makeBtn(QStringLiteral("停止"));

        m_pBtnBack->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_arrow_left));
        btnNew->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_plus));
        btnOpen->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_folder_open));
        btnSave->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_floppy_disk));
        m_pBtnRun->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_play));
        m_pBtnStop->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_stop));

        for (tkb::CPushButton* btn : {m_pBtnBack, btnNew, btnOpen, btnSave, m_pBtnRun, m_pBtnStop})
            btn->setIconSize(QSize(12, 12));

        m_pBtnStop->setEnabled(false);

        pLayout->addWidget(m_pBtnBack);
        pLayout->addSpacing(8);
        pLayout->addWidget(btnNew);
        pLayout->addWidget(btnOpen);
        pLayout->addWidget(btnSave);
        pLayout->addSpacing(12);
        pLayout->addWidget(m_pBtnRun);
        pLayout->addWidget(m_pBtnStop);
        pLayout->addStretch();

        // AI 助手按钮（用 logo 图标替代文字+robot图标）
        m_pBtnAiToggle = makeBtn(QString());
        {
            const QPixmap* pixLogo = TK_SVG_PIXMAP(
                QStringLiteral(":/ai_widget/image/svg/AiWidget/tk_img_ai_logo.svg"),
                CLR_PrimaryNormal);
            if (pixLogo && !pixLogo->isNull())
            {
                QPixmap scaled = pixLogo->scaledToHeight(24, Qt::SmoothTransformation);
                m_pBtnAiToggle->setIcon(QIcon(scaled));
                m_pBtnAiToggle->setIconSize(QSize(scaled.width(), 24));
                m_pBtnAiToggle->setFixedSize(scaled.width() + 20, 30);
            }
        }
        m_pBtnAiToggle->setCheckable(true);
        pLayout->addWidget(m_pBtnAiToggle);

        connect(m_pBtnAiToggle, &tkb::CPushButton::toggled, this, [this](bool checked) {
            if (checked != m_bAiPanelVisible)
                onAiToggle();
        });

        connect(m_pBtnBack, &tkb::CPushButton::clicked, this, &CStrategyEditorPage::onBackToList);
        connect(btnNew, &tkb::CPushButton::clicked, this, &CStrategyEditorPage::onNewFile);
        connect(btnOpen, &tkb::CPushButton::clicked, this, &CStrategyEditorPage::onOpenFile);
        connect(btnSave, &tkb::CPushButton::clicked, this, &CStrategyEditorPage::onSaveFile);
        connect(m_pBtnRun, &tkb::CPushButton::clicked, this, &CStrategyEditorPage::onRunScript);
        connect(m_pBtnStop, &tkb::CPushButton::clicked, this, &CStrategyEditorPage::onStopScript);
    }

    void CStrategyEditorPage::setupSidebar(tkb::CSplitter* parent)
    {
        m_pSidebar = new tkb::CWidget(QString(), parent);
        m_pSidebar->setObjectName("sidebar");

        QVBoxLayout* pLayout = new QVBoxLayout(m_pSidebar);
        pLayout->setSpacing(0);
        pLayout->setContentsMargins(0, 0, 0, 0);

        // 侧边栏头部
        tkb::CWidget* pHeader = new tkb::CWidget(QString(), m_pSidebar);
        pHeader->setFixedHeight(32);
        QHBoxLayout* pHeaderLayout = new QHBoxLayout(pHeader);
        pHeaderLayout->setContentsMargins(10, 0, 6, 0);
        pHeaderLayout->setSpacing(4);

        m_pSidebarTitle = new tkb::CLabel(QStringLiteral("策略文件"), pHeader);
        m_pSidebarTitle->setObjectName("sidebar_title");
        pHeaderLayout->addWidget(m_pSidebarTitle);
        pHeaderLayout->addStretch();

        m_pBtnSidebarNew = new tkb::CPushButton(0, pHeader);
        m_pBtnSidebarNew->setObjectName("sidebar_new");
        m_pBtnSidebarNew->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_plus));
        m_pBtnSidebarNew->setIconSize(QSize(12, 12));
        m_pBtnSidebarNew->setFixedSize(24, 24);
        m_pBtnSidebarNew->setCursor(Qt::PointingHandCursor);
        m_pBtnSidebarNew->setToolTip(QStringLiteral("新建策略文件"));
        pHeaderLayout->addWidget(m_pBtnSidebarNew);

        pLayout->addWidget(pHeader);

        // 文件树
        m_pFileTree = new tkb::CTreeWidget(m_pSidebar);
        m_pFileTree->setHeaderHidden(true);
        m_pFileTree->setColumnCount(1);
        m_pFileTree->setRootIsDecorated(true);
        m_pFileTree->setUniformRowHeights(true);
        m_pFileTree->setIndentation(16);
        pLayout->addWidget(m_pFileTree);

        connect(m_pBtnSidebarNew, &tkb::CPushButton::clicked, this, &CStrategyEditorPage::onNewFile);
        m_pFileTree->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(m_pFileTree, &tkb::CTreeWidget::customContextMenuRequested,
                this, &CStrategyEditorPage::onFileTreeContextMenu);
        connect(m_pFileTree, &tkb::CTreeWidget::itemDoubleClicked,
                this, &CStrategyEditorPage::onFileTreeItemClicked);
    }

    void CStrategyEditorPage::setupInfoPanel(QWidget* parent)
    {
        m_pInfoPanel = new CStrategyInfoPanel(parent);
        m_pInfoPanel->setObjectName("info_panel");
    }

    void CStrategyEditorPage::setupEditorArea(QWidget* parent)
    {
        m_pTabWidget = new tkb::CTabWidget(parent);
        m_pTabWidget->setTabsClosable(true);
        m_pTabWidget->setMovable(true);

        // diff 视图作为 TabWidget 的子控件, 覆盖在内容区上 (tab 栏仍可见)
        m_pDiffView = new CAiDiffWidget(m_pTabWidget);
        m_pDiffView->hide();

        connect(m_pTabWidget, &tkb::CTabWidget::currentChanged,
                this, &CStrategyEditorPage::onTabChanged);
        connect(m_pTabWidget, &tkb::CTabWidget::tabCloseRequested,
                this, &CStrategyEditorPage::onTabCloseRequested);
        connect(m_pDiffView, &CAiDiffWidget::accepted,
                this, &CStrategyEditorPage::onDiffAccepted);
        connect(m_pDiffView, &CAiDiffWidget::rejected,
                this, &CStrategyEditorPage::onDiffRejected);
    }

    void CStrategyEditorPage::setupAiPanel(tkb::CSplitter* parent)
    {
        m_pAiPanel = new tkb::CWidget(QString(), parent);
        m_pAiPanel->setObjectName("ai_panel");
        m_pAiPanel->setVisible(false);

        QVBoxLayout* pLayout = new QVBoxLayout(m_pAiPanel);
        pLayout->setSpacing(0);
        pLayout->setContentsMargins(0, 0, 0, 0);

        // Strategy-specific AI quick actions
        tkb::CWidget* pActionRow = new tkb::CWidget(QString(), m_pAiPanel);
        pActionRow->setFixedHeight(32);
        QHBoxLayout* pActionLayout = new QHBoxLayout(pActionRow);
        pActionLayout->setContentsMargins(8, 4, 8, 4);
        pActionLayout->setSpacing(4);

        struct AiAction { const char* label; void (CStrategyEditorPage::*fn)(); };
        const AiAction actions[] = {
            { "解释代码",   &CStrategyEditorPage::onAiExplainCode },
            { "优化策略",   &CStrategyEditorPage::onAiOptimizeStrategy },
            { "诊断错误",   &CStrategyEditorPage::onAiDebugError },
            { "生成策略",   &CStrategyEditorPage::onAiGenerateStrategy },
        };
        QColor clrText = tkb::CThemeManager::instance()->getColorRef(tkb::CLR_TXT_DetailsNormal);
        QColor clrHover = tkb::CThemeManager::instance()->getColorRef(tkb::CLR_BasicHover);
        for (const AiAction& act : actions)
        {
            tkb::CPushButton* pBtn = new tkb::CPushButton(0, pActionRow);
            pBtn->setText(QString::fromUtf8(act.label));
            pBtn->setCursor(Qt::PointingHandCursor);
            pBtn->setStyleSheet(QString(
                "QPushButton { border: none; border-radius: 4px; color: %1; font-size: 11px;"
                "  background: transparent; padding: 2px 8px; }"
                "QPushButton:hover { background-color: %2; color: %3; }")
                .arg(clrText.name(), clrHover.name(),
                     tkb::CThemeManager::instance()->getColorRef(tkb::CLR_TXT_Normal).name()));
            connect(pBtn, &tkb::CPushButton::clicked, this, act.fn);
            pActionLayout->addWidget(pBtn);
        }
        pActionLayout->addStretch();
        pLayout->addWidget(pActionRow);

        // AI Chat widget
        m_pAiChat = new tkb::CAiChatView(m_pAiPanel);
        connect(m_pAiChat, &tkb::CAiChatView::closeRequested, this, &CStrategyEditorPage::onAiToggle);
        pLayout->addWidget(m_pAiChat, 1);

        // 策略面板卡片两列居中
        if (auto* root = m_pAiChat->rootObject())
            root->setProperty("cardColumns", 2);

        // 初始化引擎、绑定 observer、加载共享模型配置
        setupAiChat(m_pAiChat, CAiEngine::instance());
        loadCustomModelFromSettings();
        restoreCurrentModel();

        parent->addWidget(m_pAiPanel);
    }

    void CStrategyEditorPage::onAiToggle()
    {
        m_bAiPanelVisible = !m_bAiPanelVisible;
        m_pAiPanel->setVisible(m_bAiPanelVisible);

        if (m_bAiPanelVisible)
        {
            QList<int> sizes = {220, 500, 650};
            m_pHSplitter->setSizes(sizes);
        }
        else
        {
            QList<int> sizes = {220, 800, 0};
            m_pHSplitter->setSizes(sizes);
        }
    }

    QString CStrategyEditorPage::currentCode() const
    {
        if (!m_pTabWidget || m_pTabWidget->count() == 0)
            return QString();
        r_int32 idx = m_pTabWidget->currentIndex();
        if (idx < 0)
            return QString();
        const EditorTab* pTab = getTab(idx);
        if (!pTab || !pTab->editor)
            return QString();
        return pTab->editor->toPlainText();
    }

    void CStrategyEditorPage::sendAiRequest(const QString& qsPrompt, r_int32 nReqType,
                                            const QString& qsDisplayMessage)
    {
        if (!m_pAiEngine || !m_pAiChat)
            return;

        m_qsAiResponseBuffer.clear();
        // 显示消息: 有则用短描述, 无则用完整 prompt
        m_pAiChat->appendUserMessage(qsDisplayMessage.isEmpty() ? qsPrompt : qsDisplayMessage);

        tkc::SAiRequest sReq;
        sReq.m_nType = nReqType;
        sReq.m_qsUserInput = qsPrompt;
        sReq.m_vHistory = m_vAiHistory;

        m_pAiEngine->requestStream(sReq,
            [this](const QString& qsChunk) {
                QMetaObject::invokeMethod(this,
                    [this, qsChunk]() {
                        m_qsAiResponseBuffer += qsChunk;
                        if (m_pAiChat)
                            m_pAiChat->appendAiStreamChunk(qsChunk);
                    }, Qt::QueuedConnection);
            },
            [this, nReqType, qsPrompt]() {
                QMetaObject::invokeMethod(this,
                    [this, nReqType, qsPrompt]() {
                        if (m_pAiChat)
                            m_pAiChat->finishAiStream();
                        // 保存对话历史 (最多保留 40 条)
                        tkc::SAiMessage userMsg;
                        userMsg.m_nRole = tkc::AI_ROLE_USER;
                        userMsg.m_qsContent = qsPrompt;
                        m_vAiHistory.push_back(userMsg);

                        tkc::SAiMessage aiMsg;
                        aiMsg.m_nRole = tkc::AI_ROLE_ASSISTANT;
                        aiMsg.m_qsContent = m_qsAiResponseBuffer;
                        m_vAiHistory.push_back(aiMsg);

                        if (m_vAiHistory.size() > 40)
                        {
                            m_vAiHistory.erase(m_vAiHistory.begin(),
                                m_vAiHistory.begin() + (m_vAiHistory.size() - 40));
                        }

                        onAiResponseFinished(nReqType);
                    }, Qt::QueuedConnection);
            });
    }

    void CStrategyEditorPage::onAiResponseFinished(r_int32 nReqType)
    {
        // 只对策略生成类和聊天类请求检测代码变更
        if (nReqType != AI_REQ_STRATEGY_GEN && nReqType != AI_REQ_CHAT)
            return;

        QStringList vCodeBlocks = extractCodeBlocks(m_qsAiResponseBuffer);
        if (vCodeBlocks.isEmpty())
            return;

        // 取最长的代码块作为新代码 (通常是完整的策略代码)
        // 过滤掉短小的代码片段 (如解释中引用的单行代码)
        QString qsNewCode;
        for (const QString& code : vCodeBlocks)
        {
            if (code.length() > qsNewCode.length())
                qsNewCode = code;
        }

        // 少于 3 行的代码片段不触发 diff (避免解释性引用误弹)
        if (qsNewCode.count('\n') < 2)
            return;

        QString qsOldCode = currentCode();

        // 新旧代码相同则不显示 diff
        if (qsOldCode.trimmed() == qsNewCode.trimmed())
            return;

        // 延迟到下一事件循环迭代再 show diff 视图
        // 避免 QNetworkReply::finished 回调中直接 setCurrentWidget 触发
        // QAccessible 递归 showChildren 崩溃
        QMetaObject::invokeMethod(this,
            [this, qsOldCode, qsNewCode]() {
                showDiffView(qsOldCode, qsNewCode);
            }, Qt::QueuedConnection);
    }

    void CStrategyEditorPage::showDiffView(const QString& qsOldCode, const QString& qsNewCode)
    {
        if (!m_pDiffView || !m_pTabWidget)
            return;

        // 确保有 tab 可供应用结果
        if (m_pTabWidget->count() == 0)
            newTab(QStringLiteral("AI生成"), QString());

        // 获取当前文件名用于标题
        QString qsFileName;
        r_int32 idx = m_pTabWidget->currentIndex();
        if (idx >= 0)
        {
            EditorTab* tab = getTab(idx);
            if (tab && !tab->filePath.isEmpty())
                qsFileName = QFileInfo(tab->filePath).fileName();
        }

        m_pDiffView->setDiff(qsOldCode, qsNewCode, qsFileName);
        m_bDiffActive = true;
        positionDiffView();
        m_pDiffView->show();
        m_pDiffView->raise();
        // diff 激活时禁止切换 tab 和关闭 tab
        m_pTabWidget->tabBar()->setEnabled(false);
    }

    void CStrategyEditorPage::positionDiffView()
    {
        if (!m_pDiffView || !m_pTabWidget)
            return;

        // 覆盖 tab 内容区 (tab 栏下方), 不遮挡 tab 栏
        r_int32 nTabBarH = m_pTabWidget->tabBar()->height();
        // QTabWidget::tabPosition 默认 North, 内容区在 tab 栏下方
        QRect r = m_pTabWidget->rect();
        if (m_pTabWidget->tabPosition() == QTabWidget::North)
            r.setTop(nTabBarH);
        m_pDiffView->setGeometry(r);
    }

    void CStrategyEditorPage::onDiffAccepted(const QString& qsMergedCode)
    {
        r_int32 idx = m_pTabWidget->currentIndex();
        if (idx >= 0)
        {
            EditorTab* tab = getTab(idx);
            if (tab && tab->editor)
            {
                tab->editor->setPlainText(qsMergedCode);
                tab->modified = true;
                updateTabTitle(idx);
            }
        }
        m_bDiffActive = false;
        m_pDiffView->hide();
        m_pTabWidget->tabBar()->setEnabled(true);
        appendOutput(">> AI 代码变更已应用");
    }

    void CStrategyEditorPage::onDiffRejected()
    {
        m_bDiffActive = false;
        m_pDiffView->hide();
        m_pTabWidget->tabBar()->setEnabled(true);
    }

    QStringList CStrategyEditorPage::extractCodeBlocks(const QString& qsResponse)
    {
        QStringList vCodeBlocks;
        // 兼容 \n 和 \r\n 换行符; 结尾 ``` 前的换行可选
        QRegularExpression re(QStringLiteral("```(?:python|py)?\\r?\\n(.*?)\\r?\\n?```"),
                              QRegularExpression::DotMatchesEverythingOption);
        QRegularExpressionMatchIterator it = re.globalMatch(qsResponse);
        while (it.hasNext())
        {
            QRegularExpressionMatch match = it.next();
            vCodeBlocks.append(match.captured(1));
        }
        return vCodeBlocks;
    }

    void CStrategyEditorPage::onAiExplainCode()
    {
        QString qsCode = currentCode();
        if (qsCode.isEmpty())
            return;
        if (!m_bAiPanelVisible)
            onAiToggle();

        QString qsPrompt = QStringLiteral("请解释以下策略代码的逻辑、关键指标和交易信号:\n\n```python\n%1\n```").arg(qsCode);
        sendAiRequest(qsPrompt, AI_REQ_CHAT, QStringLiteral("解释代码"));
    }

    void CStrategyEditorPage::onAiOptimizeStrategy()
    {
        QString qsCode = currentCode();
        if (qsCode.isEmpty())
            return;
        if (!m_bAiPanelVisible)
            onAiToggle();

        QString qsPrompt = QStringLiteral("请优化以下交易策略代码，提出改进建议(性能、逻辑、风控):\n\n```python\n%1\n```").arg(qsCode);
        sendAiRequest(qsPrompt, AI_REQ_STRATEGY_GEN, QStringLiteral("优化策略"));
    }

    void CStrategyEditorPage::onAiDebugError()
    {
        QString qsCode = currentCode();
        QString qsError = m_pConsole ? m_pConsole->toPlainText() : QString();
        if (qsCode.isEmpty())
            return;
        if (!m_bAiPanelVisible)
            onAiToggle();

        QString qsPrompt = QStringLiteral("策略代码运行出错，请帮忙诊断和修复:\n\n代码:\n```python\n%1\n```\n\n错误输出:\n%2")
            .arg(qsCode, qsError);
        sendAiRequest(qsPrompt, AI_REQ_CHAT, QStringLiteral("诊断错误"));
    }

    void CStrategyEditorPage::onAiGenerateStrategy()
    {
        if (!m_bAiPanelVisible)
            onAiToggle();

        QString qsPrompt = QStringLiteral("请生成一个基于均线交叉的量化交易策略，包含买入卖出信号、止损止盈逻辑和仓位管理。使用 Python 语法。");
        sendAiRequest(qsPrompt, AI_REQ_STRATEGY_GEN, QStringLiteral("生成策略"));
    }

    // IAiWidgetObserver implementation
    void CStrategyEditorPage::onAiUserMessage(const QString& qsText)
    {
        if (!m_pAiEngine || !m_pAiChat)
            return;

        m_qsAiResponseBuffer.clear();

        tkc::SAiRequest sReq;
        sReq.m_nType = AI_REQ_CHAT;
        sReq.m_qsUserInput = qsText;
        sReq.m_vHistory = m_vAiHistory;

        m_pAiEngine->requestStream(sReq,
            [this](const QString& qsChunk) {
                QMetaObject::invokeMethod(this,
                    [this, qsChunk]() {
                        m_qsAiResponseBuffer += qsChunk;
                        if (m_pAiChat)
                            m_pAiChat->appendAiStreamChunk(qsChunk);
                    }, Qt::QueuedConnection);
            },
            [this, qsText]() {
                QMetaObject::invokeMethod(this,
                    [this, qsText]() {
                        if (m_pAiChat)
                            m_pAiChat->finishAiStream();
                        // 保存对话历史
                        tkc::SAiMessage userMsg;
                        userMsg.m_nRole = tkc::AI_ROLE_USER;
                        userMsg.m_qsContent = qsText;
                        m_vAiHistory.push_back(userMsg);

                        tkc::SAiMessage aiMsg;
                        aiMsg.m_nRole = tkc::AI_ROLE_ASSISTANT;
                        aiMsg.m_qsContent = m_qsAiResponseBuffer;
                        m_vAiHistory.push_back(aiMsg);

                        if (m_vAiHistory.size() > 40)
                        {
                            m_vAiHistory.erase(m_vAiHistory.begin(),
                                m_vAiHistory.begin() + (m_vAiHistory.size() - 40));
                        }

                        onAiResponseFinished(AI_REQ_CHAT);
                    }, Qt::QueuedConnection);
            });
    }

    void CStrategyEditorPage::onAiModelChanged(r_int32 nModel)
    {
        IAiPanel::onAiModelChanged(nModel);

        if (nModel == 0 && m_pAiChat && m_pAiEngine)
        {
            QString qsStatus = m_pAiEngine->autoStatusMessage();
            m_pAiChat->appendAssistantMessage(qsStatus);
        }
    }

    void CStrategyEditorPage::onAiClearChatRequested()
    {
        IAiPanel::onAiClearChatRequested();
        m_vAiHistory.clear();
    }

    void CStrategyEditorPage::onAiQuickAction(r_int32 nActionID, const QString& qsParam)
    {
        switch (nActionID)
        {
        case tkb::AI_QUICK_ACTION_EXPLAIN_CODE:      onAiExplainCode();      break;
        case tkb::AI_QUICK_ACTION_OPTIMIZE_STRATEGY: onAiOptimizeStrategy(); break;
        case tkb::AI_QUICK_ACTION_DEBUG_ERROR:       onAiDebugError();       break;
        case tkb::AI_QUICK_ACTION_STRATEGY_GENERATE: onAiGenerateStrategy(); break;
        default: break;
        }
    }

    tkb::SAiWelcomeConfig CStrategyEditorPage::welcomeConfig() const
    {
        tkb::SAiWelcomeConfig cfg;
        cfg.qsTitle    = QStringLiteral("策略 AI 助手");
        cfg.qsSubtitle = QStringLiteral("我可以帮你解释代码、优化策略、诊断错误、生成策略...");
        cfg.vCards = {
            { tkb::AI_QUICK_ACTION_EXPLAIN_CODE,       QStringLiteral("释"), QStringLiteral("解释代码"),   QStringLiteral("逐行解读当前编辑器中的策略代码") },
            { tkb::AI_QUICK_ACTION_OPTIMIZE_STRATEGY,  QStringLiteral("优"), QStringLiteral("优化策略"),   QStringLiteral("分析并优化当前策略的逻辑与性能") },
            { tkb::AI_QUICK_ACTION_DEBUG_ERROR,        QStringLiteral("诊"), QStringLiteral("诊断错误"),   QStringLiteral("排查策略运行时的报错与异常") },
            { tkb::AI_QUICK_ACTION_STRATEGY_GENERATE,  QStringLiteral("生"), QStringLiteral("生成策略"),   QStringLiteral("根据需求描述自动生成策略代码") },
        };
        return cfg;
    }

    void CStrategyEditorPage::setupConsolePanel(tkb::CSplitter* parent)
    {
        m_pConsolePanel = new tkb::CWidget(QString(), parent);
        m_pConsolePanel->setObjectName("console_panel");

        QVBoxLayout* pLayout = new QVBoxLayout(m_pConsolePanel);
        pLayout->setSpacing(0);
        pLayout->setContentsMargins(0, 0, 0, 0);

        // 控制台头部
        tkb::CWidget* pHeader = new tkb::CWidget(QString(), m_pConsolePanel);
        pHeader->setFixedHeight(28);
        QHBoxLayout* pHeaderLayout = new QHBoxLayout(pHeader);
        pHeaderLayout->setContentsMargins(10, 0, 6, 0);
        pHeaderLayout->setSpacing(4);

        m_pConsoleTitle = new tkb::CLabel(QStringLiteral("输出控制台"), pHeader);
        m_pConsoleTitle->setObjectName("console_title");
        pHeaderLayout->addWidget(m_pConsoleTitle);
        pHeaderLayout->addStretch();

        m_pBtnClearConsole = new tkb::CPushButton(0, pHeader);
        m_pBtnClearConsole->setText(QStringLiteral("清空"));
        m_pBtnClearConsole->setObjectName("console_clear");
        m_pBtnClearConsole->setCursor(Qt::PointingHandCursor);
        m_pBtnClearConsole->setFixedHeight(22);
        pHeaderLayout->addWidget(m_pBtnClearConsole);

        pLayout->addWidget(pHeader);

        // 控制台内容
        m_pConsole = new tkb::CTextBrowser(m_pConsolePanel);
        m_pConsole->setReadOnly(true);
        m_pConsole->setOpenExternalLinks(false);
        m_pConsole->setOpenLinks(false);
        pLayout->addWidget(m_pConsole);

        m_pConsole->append(">> 策略编辑器已就绪");

        connect(m_pBtnClearConsole, &tkb::CPushButton::clicked, this, &CStrategyEditorPage::onClearConsole);
        connect(m_pConsole, &tkb::CTextBrowser::anchorClicked,
                this, &CStrategyEditorPage::onInstallLinkClicked);
    }

    // ══════════════════════════════════════════════════════════════
    //  文件树刷新 — 按分组组织
    // ══════════════════════════════════════════════════════════════

    void CStrategyEditorPage::refreshFileTree()
    {
        m_pFileTree->clear();

        if (m_pStrategyManager)
        {
            QList<SStrategyMeta> strategies = m_pStrategyManager->getAllStrategies();
            QMap<QString, QList<SStrategyMeta> > groupMap;
            for (const SStrategyMeta& meta : strategies)
            {
                QString g = meta.m_qsGroup.isEmpty() ? QStringLiteral("默认分组") : meta.m_qsGroup;
                groupMap[g].append(meta);
            }

            for (QMap<QString, QList<SStrategyMeta> >::iterator it = groupMap.begin(); it != groupMap.end(); ++it)
            {
                QTreeWidgetItem* pGroup = new QTreeWidgetItem(m_pFileTree);
                pGroup->setText(0, QString("%1 (%2)").arg(it.key()).arg(it.value().size()));
                pGroup->setExpanded(true);
                QFont f = pGroup->font(0);
                f.setBold(true);
                pGroup->setFont(0, f);

                for (const SStrategyMeta& meta : it.value())
                {
                    QTreeWidgetItem* pItem = new QTreeWidgetItem(pGroup);
                    pItem->setText(0, meta.m_qsName);
                    pItem->setData(0, Qt::UserRole, meta.m_qsFilePath);
                    pItem->setData(0, Qt::UserRole + 1, meta.m_nID);

                    // 多文件: 展开策略显示目录下所有 .py 文件
                    if (m_pStrategyManager && !meta.m_qsDirPath.isEmpty())
                    {
                        QStringList files = m_pStrategyManager->getStrategyFiles(meta.m_nID);
                        for (r_int32 k = 0; k < files.size(); ++k)
                        {
                            QTreeWidgetItem* pFileItem = new QTreeWidgetItem(pItem);
                            pFileItem->setText(0, files.at(k));
                            pFileItem->setData(0, Qt::UserRole, QDir(meta.m_qsDirPath).filePath(files.at(k)));
                            pFileItem->setData(0, Qt::UserRole + 1, meta.m_nID);
                            pFileItem->setData(0, Qt::UserRole + 2, files.at(k));
                        }
                    }

                    // 当前打开的策略自动展开
                    if (meta.m_nID == m_nCurrentStrategyID)
                        pItem->setExpanded(true);
                }
            }

            if (strategies.isEmpty())
            {
                QTreeWidgetItem* pEmpty = new QTreeWidgetItem(m_pFileTree);
                pEmpty->setText(0, QStringLiteral("(空)"));
                pEmpty->setForeground(0, TK_CLR(CLR_TXT_DisableNormal));
            }
            return;
        }

        // 无 manager 时回退到文件系统扫描
        QString dirPath = tkc::strategyDir();
        QDir dir(dirPath);
        if (!dir.exists())
            dir.mkpath(".");

        QTreeWidgetItem* pRoot = new QTreeWidgetItem(m_pFileTree);
        pRoot->setText(0, QStringLiteral("默认分组"));
        pRoot->setExpanded(true);
        QFont f = pRoot->font(0);
        f.setBold(true);
        pRoot->setFont(0, f);

        dir.setNameFilters(QStringList() << "*.py");
        QFileInfoList files = dir.entryInfoList(QDir::Files, QDir::Name);
        for (const QFileInfo& fi : files)
        {
            QTreeWidgetItem* pItem = new QTreeWidgetItem(pRoot);
            pItem->setText(0, fi.fileName());
            pItem->setData(0, Qt::UserRole, fi.absoluteFilePath());
        }

        if (files.isEmpty())
        {
            QTreeWidgetItem* pEmpty = new QTreeWidgetItem(pRoot);
            pEmpty->setText(0, QStringLiteral("(空)"));
            pEmpty->setForeground(0, TK_CLR(CLR_TXT_DisableNormal));
        }
    }

    // ══════════════════════════════════════════════════════════════
    //  编辑器配色
    // ══════════════════════════════════════════════════════════════

    void CStrategyEditorPage::applyEditorColors()
    {
        QString qsScheme = tksc::CUserSettings::instance()->getString(
            "strategy/editor", "colorScheme", QStringLiteral("auto"));
        SCodeColors colors = resolveColorsWithOverrides(qsScheme, TK_THEME());

        for (r_int32 i = 0; i < m_pTabWidget->count(); ++i)
        {
            EditorTab* pTab = getTab(i);
            if (!pTab) continue;
            if (pTab->editor)
            {
                pTab->editor->applyColors(colors);
                pTab->editor->applyFont(colors.fontFamily, colors.fontSize);
            }
            if (pTab->highlighter)
                pTab->highlighter->applyColors(colors);
        }
    }

    void CStrategyEditorPage::setStrategyManager(CStrategyManager* pManager, IStrategyEngine* pEngine)
    {
        m_pStrategyManager = pManager;
        m_pEngine = pEngine;
    }

    void CStrategyEditorPage::loadStrategy(r_int32 nStrategyID)
    {
        m_nCurrentStrategyID = nStrategyID;
        if (!m_pStrategyManager || nStrategyID < 0)
            return;

        SStrategyMeta meta = m_pStrategyManager->getStrategy(nStrategyID);
        if (meta.m_qsFilePath.isEmpty() || !QFile::exists(meta.m_qsFilePath))
        {
            appendOutput(">> 策略文件不存在: " + meta.m_qsFilePath);
            return;
        }

        m_qsStrategyDir = meta.m_qsDirPath;

        // 关闭所有现有 tab (旧策略的文件), 避免多策略标签页混杂
        while (m_pTabWidget->count() > 0)
        {
            EditorTab* tab = getTab(0);
            if (tab)
            {
                if (!tab->filePath.isEmpty())
                    m_filePathToTab.remove(tab->filePath);
                QWidget* pWidget = m_pTabWidget->widget(0);
                m_pTabWidget->removeTab(0);
                if (pWidget)
                    pWidget->deleteLater();
                if (tab->editor)
                    tab->editor->deleteLater();
                if (tab->highlighter)
                    tab->highlighter->deleteLater();
                safeDeletePtr(tab);
            }
            else
            {
                m_pTabWidget->removeTab(0);
            }
        }
        m_filePathToTab.clear();

        if (m_pInfoPanel)
            m_pInfoPanel->setStrategyMeta(meta);

        openFileToTab(meta.m_qsFilePath);
        refreshFileTree();
    }

    // ══════════════════════════════════════════════════════════════
    //  Tab 管理
    // ══════════════════════════════════════════════════════════════

    r_int32 CStrategyEditorPage::newTab(const QString& title, const QString& content)
    {
        CCodeEditor* editor = new CCodeEditor(m_pTabWidget);
        CPythonHighlighter* hl = new CPythonHighlighter(editor->document());
        editor->setPlainText(content);

        r_int32 idx = m_pTabWidget->addTab(editor, title);
        m_pTabWidget->setCurrentIndex(idx);

        EditorTab* tab = new EditorTab{editor, hl, "", false};
        editor->setProperty("tabPtr", QVariant::fromValue(static_cast<void*>(tab)));

        connect(editor, &QPlainTextEdit::textChanged, this, [this, editor]() {
            for (r_int32 i = 0; i < m_pTabWidget->count(); ++i)
            {
                if (m_pTabWidget->widget(i) == editor)
                {
                    onEditorModified();
                    updateTabTitle(i);
                    break;
                }
            }
        });

        return idx;
    }

    r_int32 CStrategyEditorPage::openFileToTab(const QString& filePath)
    {
        QHash<QString, r_int32>::iterator it = m_filePathToTab.find(filePath);
        if (it != m_filePathToTab.end() && it.value() < m_pTabWidget->count())
        {
            m_pTabWidget->setCurrentIndex(it.value());
            return it.value();
        }

        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            appendOutput(">> 无法打开文件: " + filePath);
            return -1;
        }
        // 使用 UTF-8 编码读写, 兼容含中文注释的 Python 文件
        QString content = QString::fromUtf8(file.readAll());
        file.close();

        QFileInfo fi(filePath);
        r_int32 idx = newTab(fi.fileName(), content);

        EditorTab* tab = getTab(idx);
        if (tab)
        {
            tab->filePath = filePath;
            m_filePathToTab[filePath] = idx;
        }

        return idx;
    }

    void CStrategyEditorPage::saveTab(r_int32 index)
    {
        EditorTab* tab = getTab(index);
        if (!tab) return;

        QString filePath = tab->filePath;
        if (filePath.isEmpty())
        {
            // 匿名 Tab 保存: 默认目录为当前策略目录 (而非策略根目录)
            QString strDir = m_qsStrategyDir.isEmpty() ? tkc::strategyDir() : m_qsStrategyDir;
            filePath = QFileDialog::getSaveFileName(
                this, "保存文件", strDir, "Python Files (*.py)");
            if (filePath.isEmpty()) return;
        }

        QFile file(filePath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            appendOutput(">> 无法保存文件: " + filePath);
            return;
        }
        // 使用 UTF-8 编码写入, 避免中文 Windows locale (GBK) 导致乱码
        file.write(tab->editor->toPlainText().toUtf8());
        file.close();

        tab->filePath = filePath;
        tab->modified = false;
        m_filePathToTab[filePath] = index;
        updateTabTitle(index);
        refreshFileTree();
        appendOutput(">> 已保存: " + QFileInfo(filePath).fileName());
    }

    void CStrategyEditorPage::updateTabTitle(r_int32 index)
    {
        EditorTab* tab = getTab(index);
        if (!tab) return;
        QString title;
        if (tab->filePath.isEmpty())
            title = QString("新建%1").arg(tab->modified ? " *" : "");
        else
            title = QFileInfo(tab->filePath).fileName() + (tab->modified ? " *" : "");
        m_pTabWidget->setTabText(index, title);
    }

    CStrategyEditorPage::EditorTab* CStrategyEditorPage::getTab(r_int32 index) const
    {
        if (index < 0 || index >= m_pTabWidget->count()) return nullptr;
        QWidget* w = m_pTabWidget->widget(index);
        if (!w) return nullptr;
        QVariant v = w->property("tabPtr");
        if (!v.isValid()) return nullptr;
        return static_cast<EditorTab*>(v.value<void*>());
    }

    void CStrategyEditorPage::appendOutput(const QString& text)
    {
        m_pConsole->append(text);
    }

    // ══════════════════════════════════════════════════════════════
    //  Slots
    // ══════════════════════════════════════════════════════════════

    void CStrategyEditorPage::onBackToList()
    {
        // 检查未保存的 Tab
        bool bHasUnsaved = false;
        for (r_int32 i = 0; i < m_pTabWidget->count(); ++i)
        {
            EditorTab* tab = getTab(i);
            if (tab && tab->modified)
            {
                bHasUnsaved = true;
                break;
            }
        }
        if (bHasUnsaved)
        {
            tkb::CMessageBox::StandardButton ret = tkb::CMessageBox::question(
                this, QStringLiteral("未保存"),
                QStringLiteral("有未保存的修改，是否保存？"),
                tkb::CMessageBox::Yes | tkb::CMessageBox::No | tkb::CMessageBox::Cancel);
            if (ret == tkb::CMessageBox::Cancel)
                return;
            if (ret == tkb::CMessageBox::Yes)
            {
                for (r_int32 i = 0; i < m_pTabWidget->count(); ++i)
                {
                    EditorTab* tab = getTab(i);
                    if (tab && tab->modified)
                    {
                        saveTab(i);
                        // 若保存被取消 (匿名 Tab 弹出对话框后用户取消), 不继续返回
                        if (tab->modified)
                            return;
                    }
                }
            }
        }
        if (m_fnBackToList)
            m_fnBackToList();
    }

    void CStrategyEditorPage::onNewFile()
    {
        // 侧边栏 [+] 按钮
        if (m_pStrategyManager && m_nCurrentStrategyID >= 0)
        {
            // 已有策略打开 → 在当前策略目录新建文件
            bool bOk = false;
            QString qsFileName = tkb::CInputDialog::getText(
                this, QStringLiteral("新建文件"),
                QStringLiteral("文件名 (例如 indicators.py):"),
                QLineEdit::Normal, ".py", &bOk);
            if (!bOk || qsFileName.isEmpty())
                return;
            if (!qsFileName.endsWith(".py"))
                qsFileName += ".py";

            if (m_pStrategyManager->createStrategyFile(m_nCurrentStrategyID, qsFileName))
            {
                refreshFileTree();
                SStrategyMeta meta = m_pStrategyManager->getStrategy(m_nCurrentStrategyID);
                if (!meta.m_qsDirPath.isEmpty())
                    openFileToTab(QDir(meta.m_qsDirPath).filePath(qsFileName));
            }
            return;
        }

        // 无策略打开 → 弹对话框创建新策略
        if (m_pStrategyManager)
        {
            QStringList groups = m_pStrategyManager->getGroups();
            CAddStrategyDialog dlg(groups, this);
            if (dlg.exec() != QDialog::Accepted)
                return;
            QString qsName = dlg.strategyName();
            if (qsName.isEmpty())
                return;
            r_int32 nID = m_pStrategyManager->createStrategy(
                qsName, dlg.strategyDescription(), dlg.strategyGroup());
            if (nID >= 0)
            {
                refreshFileTree();
                loadStrategy(nID);
            }
            return;
        }

        // 无 manager → 直接建空白 tab
        ++m_newFileCounter;
        newTab(QString("新建%1.py").arg(m_newFileCounter), STRATEGY_TEMPLATE);
    }

    void CStrategyEditorPage::onOpenFile()
    {
        QString strDir = tkc::strategyDir();
        QString filePath = QFileDialog::getOpenFileName(
            this, "打开策略", strDir, "Python Files (*.py)");
        if (!filePath.isEmpty())
            openFileToTab(filePath);
    }

    void CStrategyEditorPage::onSaveFile()
    {
        r_int32 idx = m_pTabWidget->currentIndex();
        if (idx >= 0)
            saveTab(idx);
    }

    void CStrategyEditorPage::onRunScript()
    {
        r_int32 idx = m_pTabWidget->currentIndex();
        if (idx < 0)
        {
            appendOutput(">> 没有打开的策略文件");
            return;
        }

        EditorTab* tab = getTab(idx);
        if (!tab) return;

        if (!m_pEngine)
        {
            appendOutput(">> Python 引擎未初始化");
            return;
        }

        if (m_pEngine->isRunning())
        {
            appendOutput(">> 正在执行中，请等待或停止后再试");
            return;
        }

        m_pBtnRun->setEnabled(false);
        m_pBtnStop->setEnabled(true);

        QString qsFilename = tab->filePath.isEmpty() ? QString("<untitled>") : QFileInfo(tab->filePath).fileName();
        appendOutput(">> 运行: " + qsFilename);
        appendOutput(">> --- 开始执行 ---");

        QString qsCode = tab->editor->toPlainText();
        // 从当前文件路径推断策略目录 (不依赖 m_qsStrategyDir, 避免跨策略打开文件后过期)
        QStringList extraPaths;
        if (m_pStrategyManager && m_nCurrentStrategyID >= 0)
        {
            SStrategyMeta meta = m_pStrategyManager->getStrategy(m_nCurrentStrategyID);
            if (!meta.m_qsDirPath.isEmpty())
                extraPaths << meta.m_qsDirPath;
        }
        m_pEngine->execCodeAsync(qsCode, qsFilename, extraPaths,
            [this](const SStrategyExecResult& result) {
                QMetaObject::invokeMethod(this,
                    [this, result]() { onExecFinished(result); },
                    Qt::QueuedConnection);
            });
    }

    void CStrategyEditorPage::onExecFinished(const SStrategyExecResult& result)
    {
        if (!result.qsStdout.isEmpty())
            appendOutput(result.qsStdout.trimmed());
        if (!result.qsStderr.isEmpty())
            appendOutput(">> [stderr] " + result.qsStderr.trimmed());

        bool bKeyboardInterrupt = result.qsStderr.contains("KeyboardInterrupt", Qt::CaseInsensitive)
            || result.qsErrorMessage.contains("Strategy stopped by user", Qt::CaseInsensitive);

        if (result.bSuccess)
        {
            appendOutput(">> --- 执行完毕 ---");
        }
        else if (bKeyboardInterrupt)
        {
            appendOutput(">> --- 已停止 ---");
        }
        else
        {
            appendOutput(">> [错误] " + result.qsErrorMessage);

            QString qsCombined = result.qsErrorMessage + "\n" + result.qsStderr;
            QRegularExpression re("No module named '([^']+)'");
            QRegularExpressionMatch match = re.match(qsCombined);
            if (match.hasMatch())
            {
                QString qsModule = match.captured(1);
                QString qsHtml = QString(">> 缺少模块: <a href='pip:%1' style='color:#569CD6;'>安装 %1</a>").arg(qsModule);
                appendOutput(qsHtml);
            }
        }

        if (m_pStrategyManager && m_nCurrentStrategyID >= 0)
        {
            SStrategyMeta meta = m_pStrategyManager->getStrategy(m_nCurrentStrategyID);
            meta.m_dtLastRun = QDateTime::currentDateTime();
            if (result.bSuccess || bKeyboardInterrupt)
            {
                meta.m_eStatus = STRATEGY_STOPPED;
                meta.m_qsLastError = "";
            }
            else
            {
                meta.m_eStatus = STRATEGY_ERROR;
                meta.m_qsLastError = result.qsErrorMessage;
            }
            m_pStrategyManager->updateStrategy(m_nCurrentStrategyID, meta);
            if (m_pInfoPanel)
                m_pInfoPanel->setStrategyMeta(meta);
        }

        m_pBtnRun->setEnabled(true);
        m_pBtnStop->setEnabled(false);
    }

    void CStrategyEditorPage::onStopScript()
    {
        if (m_pEngine && m_pEngine->isRunning())
        {
            m_pEngine->stop();
            appendOutput(">> 正在停止...");
        }
        else
        {
            appendOutput(">> 没有正在执行的脚本");
            m_pBtnRun->setEnabled(true);
            m_pBtnStop->setEnabled(false);
        }
    }

    void CStrategyEditorPage::resizeEvent(QResizeEvent* e)
    {
        CStrategyPageBase::resizeEvent(e);
        if (m_bDiffActive)
            positionDiffView();
    }

    void CStrategyEditorPage::onTabChanged(r_int32 index) {}

    void CStrategyEditorPage::onTabCloseRequested(r_int32 index)
    {
        EditorTab* tab = getTab(index);
        if (!tab) return;

        if (tab->modified)
        {
            tkb::CMessageBox::StandardButton ret = tkb::CMessageBox::question(this, "未保存",
                QString("文件 \"%1\" 已修改，是否保存？").arg(m_pTabWidget->tabText(index)),
                tkb::CMessageBox::Save | tkb::CMessageBox::Discard | tkb::CMessageBox::Cancel);
            if (ret == tkb::CMessageBox::Save)
            {
                saveTab(index);
                // 若保存被取消 (匿名 Tab 弹出保存对话框后用户取消), 不关闭
                if (tab->modified)
                    return;
            }
            else if (ret == tkb::CMessageBox::Cancel)
                return;
        }

        if (!tab->filePath.isEmpty())
            m_filePathToTab.remove(tab->filePath);

        // 修正后续标签页的 filePath→index 映射 (removeTab 后索引前移)
        for (QHash<QString, r_int32>::iterator it = m_filePathToTab.begin();
             it != m_filePathToTab.end(); ++it)
        {
            if (it.value() > index)
                it.value() = it.value() - 1;
        }

        QWidget* pWidget = m_pTabWidget->widget(index);
        m_pTabWidget->removeTab(index);
        if (pWidget)
            pWidget->deleteLater();
        if (tab->editor)
            tab->editor->deleteLater();
        if (tab->highlighter)
            tab->highlighter->deleteLater();
        safeDeletePtr(tab);
    }

    void CStrategyEditorPage::onFileTreeItemClicked(QTreeWidgetItem* item, r_int32)
    {
        QVariant fileData = item->data(0, Qt::UserRole + 2);
        QVariant idData   = item->data(0, Qt::UserRole + 1);

        if (fileData.isValid())
        {
            // 文件节点 — 直接打开
            QVariant data = item->data(0, Qt::UserRole);
            if (data.isValid())
            {
                QString filePath = data.toString();
                if (!filePath.isEmpty())
                    openFileToTab(filePath);
            }
        }
        else if (idData.isValid())
        {
            // 策略节点 — 调用 loadStrategy 更新当前策略上下文
            r_int32 nID = idData.toInt();
            if (nID >= 0)
                loadStrategy(nID);
        }
    }

    void CStrategyEditorPage::onFileTreeContextMenu(const QPoint& pos)
    {
        QTreeWidgetItem* pItem = m_pFileTree->itemAt(pos);
        if (!pItem || !m_pStrategyManager)
            return;

        tkb::CMenu menu(m_pFileTree);

        // 判断点击的是文件节点还是策略节点
        QVariant fileData = pItem->data(0, Qt::UserRole + 2);
        QVariant idData = pItem->data(0, Qt::UserRole + 1);

        if (fileData.isValid())
        {
            // 文件节点 — 删除文件 (main.py 不可删)
            QString qsFileName = fileData.toString();
            if (qsFileName != "main.py" && idData.isValid())
            {
                QAction* pDel = menu.addAction(QStringLiteral("删除文件"));
                // 同时传递策略 ID 和文件名, 避免用 currentItem() 取到错误项
                QVariantMap dataMap;
                dataMap["id"] = idData.toInt();
                dataMap["file"] = qsFileName;
                pDel->setData(dataMap);
                connect(pDel, &QAction::triggered, this, &CStrategyEditorPage::onDeleteFileInTree);
            }
        }
        else if (idData.isValid())
        {
            // 策略节点 — 新建文件
            QAction* pNew = menu.addAction(QStringLiteral("新建文件"));
            pNew->setData(idData.toInt());
            connect(pNew, &QAction::triggered, this, &CStrategyEditorPage::onNewFileInTree);
        }

        if (!menu.actions().isEmpty())
            menu.exec(m_pFileTree->viewport()->mapToGlobal(pos));
    }

    void CStrategyEditorPage::onNewFileInTree()
    {
        QAction* pAction = qobject_cast<QAction*>(sender());
        if (!pAction || !m_pStrategyManager)
            return;

        r_int32 nID = pAction->data().toInt();

        // 输入文件名
        bool bOk = false;
        QString qsFileName = tkb::CInputDialog::getText(
            this, QStringLiteral("新建文件"),
            QStringLiteral("文件名 (例如 indicators.py):"),
            QLineEdit::Normal, ".py", &bOk);
        if (!bOk || qsFileName.isEmpty())
            return;

        if (!qsFileName.endsWith(".py"))
            qsFileName += ".py";

        if (m_pStrategyManager->createStrategyFile(nID, qsFileName))
        {
            refreshFileTree();
            // 自动打开新文件
            SStrategyMeta meta = m_pStrategyManager->getStrategy(nID);
            if (!meta.m_qsDirPath.isEmpty())
                openFileToTab(QDir(meta.m_qsDirPath).filePath(qsFileName));
        }
    }

    void CStrategyEditorPage::onDeleteFileInTree()
    {
        QAction* pAction = qobject_cast<QAction*>(sender());
        if (!pAction || !m_pStrategyManager)
            return;

        QVariantMap dataMap = pAction->data().toMap();
        r_int32 nID = dataMap["id"].toInt();
        QString qsFileName = dataMap["file"].toString();
        if (qsFileName.isEmpty())
            return;

        tkb::CMessageBox::StandardButton btn = tkb::CMessageBox::question(
            this, QStringLiteral("删除文件"),
            QStringLiteral("确定删除 '%1' ?").arg(qsFileName));
        if (btn != tkb::CMessageBox::Yes)
            return;

        if (m_pStrategyManager->deleteStrategyFile(nID, qsFileName))
        {
            // 关闭可能打开的 tab + 清理映射 + 释放内存
            SStrategyMeta meta = m_pStrategyManager->getStrategy(nID);
            QString qsFilePath = QDir(meta.m_qsDirPath).filePath(qsFileName);
            for (r_int32 i = 0; i < m_pTabWidget->count(); ++i)
            {
                EditorTab* tab = getTab(i);
                if (tab && tab->filePath == qsFilePath)
                {
                    m_filePathToTab.remove(tab->filePath);
                    // 修正后续标签页映射索引
                    for (QHash<QString, r_int32>::iterator it = m_filePathToTab.begin();
                         it != m_filePathToTab.end(); ++it)
                    {
                        if (it.value() > i)
                            it.value() = it.value() - 1;
                    }
                    QWidget* pWidget = m_pTabWidget->widget(i);
                    m_pTabWidget->removeTab(i);
                    if (pWidget)
                        pWidget->deleteLater();
                    if (tab->editor)
                        tab->editor->deleteLater();
                    if (tab->highlighter)
                        tab->highlighter->deleteLater();
                    safeDeletePtr(tab);
                    break;
                }
            }
            refreshFileTree();
        }
    }

    void CStrategyEditorPage::onEditorModified()
    {
        r_int32 idx = m_pTabWidget->currentIndex();
        EditorTab* tab = getTab(idx);
        if (tab) tab->modified = true;
    }

    void CStrategyEditorPage::onInstallLinkClicked(const QUrl& url)
    {
        if (url.scheme() != "pip")
            return;

        QString qsPackage = url.toString();
        if (qsPackage.startsWith("pip:"))
            qsPackage = qsPackage.mid(4);
        if (qsPackage.isEmpty())
            return;

        appendOutput(">> 正在安装 " + qsPackage + " ... (后台执行中)");

        if (!m_pEngine)
        {
            appendOutput(">> Python 引擎未初始化");
            return;
        }

        m_pEngine->pipInstallAsync(qsPackage,
            [this](const QString& qsResult) {
                QMetaObject::invokeMethod(this,
                    [this, qsResult]() { onPipInstallFinished(qsResult); },
                    Qt::QueuedConnection);
            });
    }

    void CStrategyEditorPage::onPipInstallFinished(const QString& qsResult)
    {
        appendOutput(qsResult.trimmed());
        appendOutput(">> 安装完成，请重新运行脚本");
    }

    void CStrategyEditorPage::onClearConsole()
    {
        m_pConsole->clear();
    }
}
