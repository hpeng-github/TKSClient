#include "CStrategyEditorPage.h"
#include "CCodeEditor.h"
#include "CPythonHighlighter.h"
#include <UiResource/CCodeColorScheme.h>
#include "CCodeColorUtils.h"
#include "CStrategyInfoPanel.h"
#include "CAddStrategyDialog.h"
#include <Strategy/StrategyEngine/CStrategyManager.h>
#include <Strategy/StrategyEngine/CStrategyMeta.h>
#include <Strategy/StrategyEngine/IStrategyEngine.h>
#include <Env/CPathProvider.h>
#include <Env/CUserSettings.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <UiResource/CThemeManager.h>
#include <UiResource/CThemeDef.h>
#include <UiResource/CQtAwesomeHelper.h>
#include <QtAwesome/QtAwesome.h>

#include <QWidget/AiWidget/CAiChatWidget.h>
#include <Ai/AiEngine/IAiEngine.h>
#include <Ai/AiEngine/CAiEngine.h>

#include <QtWidgets/qtabwidget.h>
#include <QtWidgets/qtreewidget.h>
#include <QtWidgets/qtextbrowser.h>
#include <QtWidgets/qsplitter.h>
#include <QtWidgets/qlayout.h>
#include <QtWidgets/qlabel.h>
#include <QtWidgets/qscrollarea.h>
#include <QtCore/qfileinfo.h>
#include <QtCore/qdir.h>
#include <QtCore/qfile.h>
#include <QtCore/qtextstream.h>
#include <QtCore/qregularexpression.h>
#include <QtCore/qurl.h>
#include <QtWidgets/qfiledialog.h>
#include <QtWidgets/qmessagebox.h>
#include <QtWidgets/qinputdialog.h>
#include <QtWidgets/qdialogbuttonbox.h>
#include <QtWidgets/qlineedit.h>
#include <QtWidgets/qformlayout.h>
#include <QtWidgets/qshortcut.h>
#include <QtGui/qkeysequence.h>
#include <QtGui/qpalette.h>
#include <QtCore/qdatetime.h>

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
        , m_pAiChat(nullptr)
        , m_pAiEngine(nullptr)
        , m_bAiPanelVisible(false)
        , m_newFileCounter(0)
        , m_pStrategyManager(nullptr)
        , m_pEngine(nullptr)
        , m_nCurrentStrategyID(-1)
    {
        QWidget* pContainer = new QWidget(this);
        QVBoxLayout* pLayout = new QVBoxLayout(pContainer);
        pLayout->setSpacing(0);
        pLayout->setContentsMargins(0, 0, 0, 0);

        // 工具栏
        setupToolbar(pContainer);
        pLayout->addWidget(m_pToolbar);

        // 主区域: 水平分割 — 侧边栏 / 编辑器+控制台
        m_pHSplitter = new QSplitter(Qt::Horizontal, pContainer);
        m_pHSplitter->setChildrenCollapsible(false);
        m_pHSplitter->setHandleWidth(1);

        setupSidebar(m_pHSplitter);

        // 右侧: 垂直分割 — 编辑器 / 控制台
        m_pVSplitter = new QSplitter(Qt::Vertical, m_pHSplitter);
        m_pVSplitter->setChildrenCollapsible(false);
        m_pVSplitter->setHandleWidth(1);

        // 编辑器区(含信息面板 + tab)
        QWidget* pEditorArea = new QWidget(m_pVSplitter);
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
        if (m_pAiEngine)
        {
            m_pAiEngine->shutdown();
            delete m_pAiEngine;
            m_pAiEngine = nullptr;
        }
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
        m_pToolbar = new QWidget(parent);
        m_pToolbar->setObjectName("strategy_toolbar");
        m_pToolbar->setFixedHeight(40);

        QHBoxLayout* pLayout = new QHBoxLayout(m_pToolbar);
        pLayout->setSpacing(4);
        pLayout->setContentsMargins(10, 4, 10, 4);

        auto makeBtn = [this](const QString& text) -> QPushButton* {
            QPushButton* btn = new QPushButton(text, m_pToolbar);
            btn->setCursor(Qt::PointingHandCursor);
            btn->setFixedHeight(30);
            return btn;
        };

        m_pBtnBack = makeBtn(QStringLiteral("返回"));
        QPushButton* btnNew = makeBtn(QStringLiteral("新建"));
        QPushButton* btnOpen = makeBtn(QStringLiteral("打开"));
        QPushButton* btnSave = makeBtn(QStringLiteral("保存"));
        m_pBtnRun = makeBtn(QStringLiteral("运行"));
        m_pBtnStop = makeBtn(QStringLiteral("停止"));

        m_pBtnBack->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_arrow_left));
        btnNew->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_plus));
        btnOpen->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_folder_open));
        btnSave->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_floppy_disk));
        m_pBtnRun->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_play));
        m_pBtnStop->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_stop));

        for (auto btn : {m_pBtnBack, btnNew, btnOpen, btnSave, m_pBtnRun, m_pBtnStop})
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

        // AI 助手按钮
        m_pBtnAiToggle = makeBtn(QStringLiteral("AI 助手"));
        m_pBtnAiToggle->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_robot));
        m_pBtnAiToggle->setIconSize(QSize(12, 12));
        m_pBtnAiToggle->setCheckable(true);
        pLayout->addWidget(m_pBtnAiToggle);

        connect(m_pBtnAiToggle, &QPushButton::toggled, this, [this](bool checked) {
            if (checked != m_bAiPanelVisible)
                onAiToggle();
        });

        connect(m_pBtnBack, &QPushButton::clicked, this, &CStrategyEditorPage::onBackToList);
        connect(btnNew, &QPushButton::clicked, this, &CStrategyEditorPage::onNewFile);
        connect(btnOpen, &QPushButton::clicked, this, &CStrategyEditorPage::onOpenFile);
        connect(btnSave, &QPushButton::clicked, this, &CStrategyEditorPage::onSaveFile);
        connect(m_pBtnRun, &QPushButton::clicked, this, &CStrategyEditorPage::onRunScript);
        connect(m_pBtnStop, &QPushButton::clicked, this, &CStrategyEditorPage::onStopScript);
    }

    void CStrategyEditorPage::setupSidebar(QSplitter* parent)
    {
        m_pSidebar = new QWidget(parent);
        m_pSidebar->setObjectName("sidebar");

        QVBoxLayout* pLayout = new QVBoxLayout(m_pSidebar);
        pLayout->setSpacing(0);
        pLayout->setContentsMargins(0, 0, 0, 0);

        // 侧边栏头部
        QWidget* pHeader = new QWidget(m_pSidebar);
        pHeader->setFixedHeight(32);
        QHBoxLayout* pHeaderLayout = new QHBoxLayout(pHeader);
        pHeaderLayout->setContentsMargins(10, 0, 6, 0);
        pHeaderLayout->setSpacing(4);

        m_pSidebarTitle = new QLabel(QStringLiteral("策略文件"), pHeader);
        m_pSidebarTitle->setObjectName("sidebar_title");
        pHeaderLayout->addWidget(m_pSidebarTitle);
        pHeaderLayout->addStretch();

        m_pBtnSidebarNew = new QPushButton(pHeader);
        m_pBtnSidebarNew->setObjectName("sidebar_new");
        m_pBtnSidebarNew->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_plus));
        m_pBtnSidebarNew->setIconSize(QSize(12, 12));
        m_pBtnSidebarNew->setFixedSize(24, 24);
        m_pBtnSidebarNew->setCursor(Qt::PointingHandCursor);
        m_pBtnSidebarNew->setToolTip(QStringLiteral("新建策略文件"));
        pHeaderLayout->addWidget(m_pBtnSidebarNew);

        pLayout->addWidget(pHeader);

        // 文件树
        m_pFileTree = new QTreeWidget(m_pSidebar);
        m_pFileTree->setHeaderHidden(true);
        m_pFileTree->setColumnCount(1);
        m_pFileTree->setRootIsDecorated(true);
        m_pFileTree->setUniformRowHeights(true);
        m_pFileTree->setIndentation(16);
        pLayout->addWidget(m_pFileTree);

        connect(m_pBtnSidebarNew, &QPushButton::clicked, this, &CStrategyEditorPage::onNewFile);
        connect(m_pFileTree, &QTreeWidget::itemDoubleClicked,
                this, &CStrategyEditorPage::onFileTreeItemClicked);
    }

    void CStrategyEditorPage::setupInfoPanel(QWidget* parent)
    {
        m_pInfoPanel = new CStrategyInfoPanel(parent);
        m_pInfoPanel->setObjectName("info_panel");
    }

    void CStrategyEditorPage::setupEditorArea(QWidget* parent)
    {
        m_pTabWidget = new QTabWidget(parent);
        m_pTabWidget->setTabsClosable(true);
        m_pTabWidget->setMovable(true);

        connect(m_pTabWidget, &QTabWidget::currentChanged,
                this, &CStrategyEditorPage::onTabChanged);
        connect(m_pTabWidget, &QTabWidget::tabCloseRequested,
                this, &CStrategyEditorPage::onTabCloseRequested);
    }

    void CStrategyEditorPage::setupAiPanel(QSplitter* parent)
    {
        m_pAiPanel = new QWidget(parent);
        m_pAiPanel->setObjectName("ai_panel");
        m_pAiPanel->setVisible(false);

        QVBoxLayout* pLayout = new QVBoxLayout(m_pAiPanel);
        pLayout->setSpacing(0);
        pLayout->setContentsMargins(0, 0, 0, 0);

        // Strategy-specific AI quick actions
        QWidget* pActionRow = new QWidget(m_pAiPanel);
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
        for (const auto& act : actions)
        {
            QPushButton* pBtn = new QPushButton(QString::fromUtf8(act.label), pActionRow);
            pBtn->setCursor(Qt::PointingHandCursor);
            pBtn->setStyleSheet(QString(
                "QPushButton { border: none; border-radius: 4px; color: %1; font-size: 11px;"
                "  background: transparent; padding: 2px 8px; }"
                "QPushButton:hover { background-color: %2; color: %3; }")
                .arg(clrText.name(), clrHover.name(),
                     tkb::CThemeManager::instance()->getColorRef(tkb::CLR_TXT_Normal).name()));
            connect(pBtn, &QPushButton::clicked, this, act.fn);
            pActionLayout->addWidget(pBtn);
        }
        pActionLayout->addStretch();
        pLayout->addWidget(pActionRow);

        // AI Chat widget
        m_pAiChat = new tkb::CAiChatWidget(m_pAiPanel);
        m_pAiChat->setObserver(this);
        connect(m_pAiChat, &tkb::CAiChatWidget::closeRequested, this, &CStrategyEditorPage::onAiToggle);
        pLayout->addWidget(m_pAiChat, 1);

        m_pAiEngine = new CAiEngine();
        m_pAiEngine->initialize();
        parent->addWidget(m_pAiPanel);
    }

    void CStrategyEditorPage::onAiToggle()
    {
        m_bAiPanelVisible = !m_bAiPanelVisible;
        m_pAiPanel->setVisible(m_bAiPanelVisible);

        if (m_bAiPanelVisible)
        {
            QList<int> sizes = {220, 500, 300};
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
        int idx = m_pTabWidget->currentIndex();
        if (idx < 0)
            return QString();
        const EditorTab* pTab = getTab(idx);
        if (!pTab || !pTab->editor)
            return QString();
        return pTab->editor->toPlainText();
    }

    void CStrategyEditorPage::sendAiRequest(const QString& qsPrompt, r_int32 nReqType)
    {
        if (!m_pAiEngine || !m_pAiChat)
            return;

        m_pAiChat->appendUserMessage(qsPrompt);

        tkc::SAiRequest sReq;
        sReq.m_nType = nReqType;
        sReq.m_qsUserInput = qsPrompt;

        m_pAiEngine->requestStream(sReq,
            [this](const QString& qsChunk) {
                if (m_pAiChat)
                    m_pAiChat->appendAiStreamChunk(qsChunk);
            },
            [this]() {
                if (m_pAiChat)
                    m_pAiChat->finishAiStream();
            });
    }

    void CStrategyEditorPage::onAiExplainCode()
    {
        QString qsCode = currentCode();
        if (qsCode.isEmpty())
            return;
        if (!m_bAiPanelVisible)
            onAiToggle();

        QString qsPrompt = QStringLiteral("请解释以下策略代码的逻辑、关键指标和交易信号:\n\n```python\n%1\n```").arg(qsCode);
        sendAiRequest(qsPrompt, AI_REQ_CHAT);
    }

    void CStrategyEditorPage::onAiOptimizeStrategy()
    {
        QString qsCode = currentCode();
        if (qsCode.isEmpty())
            return;
        if (!m_bAiPanelVisible)
            onAiToggle();

        QString qsPrompt = QStringLiteral("请优化以下交易策略代码，提出改进建议(性能、逻辑、风控):\n\n```python\n%1\n```").arg(qsCode);
        sendAiRequest(qsPrompt, AI_REQ_STRATEGY_GEN);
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
        sendAiRequest(qsPrompt, AI_REQ_CHAT);
    }

    void CStrategyEditorPage::onAiGenerateStrategy()
    {
        if (!m_bAiPanelVisible)
            onAiToggle();

        QString qsPrompt = QStringLiteral("请生成一个基于均线交叉的量化交易策略，包含买入卖出信号、止损止盈逻辑和仓位管理。使用 Python 语法。");
        sendAiRequest(qsPrompt, AI_REQ_STRATEGY_GEN);
    }

    // IAiWidgetObserver implementation
    void CStrategyEditorPage::onAiUserMessage(const QString& qsText)
    {
        if (!m_pAiEngine || !m_pAiChat)
            return;

        tkc::SAiRequest sReq;
        sReq.m_nType = AI_REQ_CHAT;
        sReq.m_qsUserInput = qsText;

        m_pAiEngine->requestStream(sReq,
            [this](const QString& qsChunk) {
                if (m_pAiChat)
                    m_pAiChat->appendAiStreamChunk(qsChunk);
            },
            [this]() {
                if (m_pAiChat)
                    m_pAiChat->finishAiStream();
            });
    }

    void CStrategyEditorPage::onAiCardAction(r_int32 nActionID, const QString& qsParam) {}
    void CStrategyEditorPage::onAiAbortRequest()
    {
        if (m_pAiEngine)
            m_pAiEngine->abort();
    }
    void CStrategyEditorPage::onAiModelChanged(r_int32 nModel)
    {
        if (m_pAiEngine)
        {
            m_pAiEngine->setModel(nModel);
            if (nModel == 0 && m_pAiChat)
            {
                // Auto model: show status message as system message
                QString qsStatus = m_pAiEngine->autoStatusMessage();
                m_pAiChat->appendAssistantMessage(qsStatus);
            }
        }
    }
    void CStrategyEditorPage::onAiQuickAction(r_int32 nActionID, const QString& qsParam) {}
    void CStrategyEditorPage::onAiSettingsRequested()
    {
        if (!m_pAiEngine)
            return;

        QDialog dlg(this);
        dlg.setWindowTitle(QStringLiteral("AI 设置"));
        dlg.setFixedSize(420, 320);
        QVBoxLayout* pLayout = new QVBoxLayout(&dlg);
        pLayout->setContentsMargins(20, 20, 20, 20);
        pLayout->setSpacing(12);

        QLabel* pKeyLabel = new QLabel(QStringLiteral("API Key"), &dlg);
        pKeyLabel->setStyleSheet("font-size: 13px; font-weight: bold;");
        QLineEdit* pKeyEdit = new QLineEdit(&dlg);
        pKeyEdit->setPlaceholderText(QStringLiteral("粘贴 API Key（GPT/Claude/DeepSeek/Qwen/硅基流动通用）"));
        pKeyEdit->setEchoMode(QLineEdit::Password);

        QLabel* pKeyHint = new QLabel(QStringLiteral(
            "获取免费 API Key：\n"
            "  硅基流动：https://siliconflow.cn（注册送免费额度，GLM-4-9B/Qwen2.5-7B 免费使用）"), &dlg);
        pKeyHint->setStyleSheet("font-size: 11px; color: gray;");

        QLabel* pCustomLabel = new QLabel(QStringLiteral("自定义模型（可选）"), &dlg);
        pCustomLabel->setStyleSheet("font-size: 13px; font-weight: bold;");

        QLineEdit* pEndpointEdit = new QLineEdit(&dlg);
        pEndpointEdit->setPlaceholderText(QStringLiteral("API 端点 URL"));

        QLineEdit* pModelEdit = new QLineEdit(&dlg);
        pModelEdit->setPlaceholderText(QStringLiteral("模型名称"));

        QDialogButtonBox* pBtns = new QDialogButtonBox(
            QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
        connect(pBtns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        connect(pBtns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

        pLayout->addWidget(pKeyLabel);
        pLayout->addWidget(pKeyEdit);
        pLayout->addWidget(pKeyHint);
        pLayout->addSpacing(8);
        pLayout->addWidget(pCustomLabel);
        pLayout->addWidget(pEndpointEdit);
        pLayout->addWidget(pModelEdit);
        pLayout->addStretch();
        pLayout->addWidget(pBtns);

        if (dlg.exec() == QDialog::Accepted)
        {
            QString qsKey = pKeyEdit->text().trimmed();
            if (!qsKey.isEmpty())
                m_pAiEngine->setApiKey(qsKey);

            QString qsEndpoint = pEndpointEdit->text().trimmed();
            QString qsModel = pModelEdit->text().trimmed();
            if (!qsEndpoint.isEmpty() && !qsModel.isEmpty())
                m_pAiEngine->setCustomModel(qsEndpoint, qsModel, qsKey);

            QMessageBox::information(this, QStringLiteral("AI 设置"), QStringLiteral("设置已保存。"));
        }
    }
    void CStrategyEditorPage::onAiClearChatRequested()
    {
        if (m_pAiChat)
            m_pAiChat->clearMessages();
    }

    void CStrategyEditorPage::setupConsolePanel(QSplitter* parent)
    {
        m_pConsolePanel = new QWidget(parent);
        m_pConsolePanel->setObjectName("console_panel");

        QVBoxLayout* pLayout = new QVBoxLayout(m_pConsolePanel);
        pLayout->setSpacing(0);
        pLayout->setContentsMargins(0, 0, 0, 0);

        // 控制台头部
        QWidget* pHeader = new QWidget(m_pConsolePanel);
        pHeader->setFixedHeight(28);
        QHBoxLayout* pHeaderLayout = new QHBoxLayout(pHeader);
        pHeaderLayout->setContentsMargins(10, 0, 6, 0);
        pHeaderLayout->setSpacing(4);

        m_pConsoleTitle = new QLabel(QStringLiteral("输出控制台"), pHeader);
        m_pConsoleTitle->setObjectName("console_title");
        pHeaderLayout->addWidget(m_pConsoleTitle);
        pHeaderLayout->addStretch();

        m_pBtnClearConsole = new QPushButton(QStringLiteral("清空"), pHeader);
        m_pBtnClearConsole->setObjectName("console_clear");
        m_pBtnClearConsole->setCursor(Qt::PointingHandCursor);
        m_pBtnClearConsole->setFixedHeight(22);
        pHeaderLayout->addWidget(m_pBtnClearConsole);

        pLayout->addWidget(pHeader);

        // 控制台内容
        m_pConsole = new QTextBrowser(m_pConsolePanel);
        m_pConsole->setReadOnly(true);
        m_pConsole->setOpenExternalLinks(false);
        m_pConsole->setOpenLinks(false);
        pLayout->addWidget(m_pConsole);

        m_pConsole->append(">> 策略编辑器已就绪");

        connect(m_pBtnClearConsole, &QPushButton::clicked, this, &CStrategyEditorPage::onClearConsole);
        connect(m_pConsole, &QTextBrowser::anchorClicked,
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
            QMap<QString, QList<SStrategyMeta>> groupMap;
            for (const auto& meta : strategies)
            {
                QString g = meta.m_qsGroup.isEmpty() ? QStringLiteral("默认分组") : meta.m_qsGroup;
                groupMap[g].append(meta);
            }

            for (auto it = groupMap.begin(); it != groupMap.end(); ++it)
            {
                QTreeWidgetItem* pGroup = new QTreeWidgetItem(m_pFileTree);
                pGroup->setText(0, QString("%1 (%2)").arg(it.key()).arg(it.value().size()));
                pGroup->setExpanded(true);
                QFont f = pGroup->font(0);
                f.setBold(true);
                pGroup->setFont(0, f);

                for (const auto& meta : it.value())
                {
                    QTreeWidgetItem* pItem = new QTreeWidgetItem(pGroup);
                    pItem->setText(0, meta.m_qsName);
                    pItem->setData(0, Qt::UserRole, meta.m_qsFilePath);
                    pItem->setData(0, Qt::UserRole + 1, meta.m_nID);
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

        for (int i = 0; i < m_pTabWidget->count(); ++i)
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
        if (meta.m_qsFilePath.isEmpty())
            return;

        if (m_pInfoPanel)
            m_pInfoPanel->setStrategyMeta(meta);

        openFileToTab(meta.m_qsFilePath);
        refreshFileTree();
    }

    // ══════════════════════════════════════════════════════════════
    //  Tab 管理
    // ══════════════════════════════════════════════════════════════

    int CStrategyEditorPage::newTab(const QString& title, const QString& content)
    {
        CCodeEditor* editor = new CCodeEditor(m_pTabWidget);
        CPythonHighlighter* hl = new CPythonHighlighter(editor->document());
        editor->setPlainText(content);

        int idx = m_pTabWidget->addTab(editor, title);
        m_pTabWidget->setCurrentIndex(idx);

        EditorTab* tab = new EditorTab{editor, hl, "", false};
        editor->setProperty("tabPtr", QVariant::fromValue(static_cast<void*>(tab)));

        connect(editor, &QPlainTextEdit::textChanged, this, [this, editor]() {
            for (int i = 0; i < m_pTabWidget->count(); ++i)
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

    int CStrategyEditorPage::openFileToTab(const QString& filePath)
    {
        auto it = m_filePathToTab.find(filePath);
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
        QString content = QTextStream(&file).readAll();
        file.close();

        QFileInfo fi(filePath);
        int idx = newTab(fi.fileName(), content);

        EditorTab* tab = getTab(idx);
        if (tab)
        {
            tab->filePath = filePath;
            m_filePathToTab[filePath] = idx;
        }

        return idx;
    }

    void CStrategyEditorPage::saveTab(int index)
    {
        EditorTab* tab = getTab(index);
        if (!tab) return;

        QString filePath = tab->filePath;
        if (filePath.isEmpty())
        {
            QString strDir = tkc::strategyDir();
            filePath = QFileDialog::getSaveFileName(
                this, "保存策略", strDir, "Python Files (*.py)");
            if (filePath.isEmpty()) return;
        }

        QFile file(filePath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            appendOutput(">> 无法保存文件: " + filePath);
            return;
        }
        QTextStream(&file) << tab->editor->toPlainText();
        file.close();

        tab->filePath = filePath;
        tab->modified = false;
        m_filePathToTab[filePath] = index;
        updateTabTitle(index);
        refreshFileTree();
        appendOutput(">> 已保存: " + QFileInfo(filePath).fileName());
    }

    void CStrategyEditorPage::updateTabTitle(int index)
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

    CStrategyEditorPage::EditorTab* CStrategyEditorPage::getTab(int index) const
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
        if (m_fnBackToList)
            m_fnBackToList();
    }

    void CStrategyEditorPage::onNewFile()
    {
        // 侧边栏 [+] 按钮 → 弹对话框创建策略(含分组)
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
        int idx = m_pTabWidget->currentIndex();
        if (idx >= 0)
            saveTab(idx);
    }

    void CStrategyEditorPage::onRunScript()
    {
        int idx = m_pTabWidget->currentIndex();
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

        m_pBtnRun->setEnabled(false);
        m_pBtnStop->setEnabled(true);

        QString qsFilename = tab->filePath.isEmpty() ? QString("<untitled>") : QFileInfo(tab->filePath).fileName();
        appendOutput(">> 运行: " + qsFilename);
        appendOutput(">> --- 开始执行 ---");

        QString qsCode = tab->editor->toPlainText();
        SStrategyExecResult result = m_pEngine->execCode(qsCode, qsFilename);

        if (!result.qsStdout.isEmpty())
            appendOutput(result.qsStdout.trimmed());
        if (!result.qsStderr.isEmpty())
            appendOutput(">> [stderr] " + result.qsStderr.trimmed());

        if (result.bSuccess)
        {
            appendOutput(">> --- 执行完毕 ---");
            if (m_pStrategyManager && m_nCurrentStrategyID >= 0)
            {
                SStrategyMeta meta = m_pStrategyManager->getStrategy(m_nCurrentStrategyID);
                meta.m_eStatus = STRATEGY_STOPPED;
                meta.m_dtLastRun = QDateTime::currentDateTime();
                meta.m_qsLastError = "";
                m_pStrategyManager->updateStrategy(m_nCurrentStrategyID, meta);
                if (m_pInfoPanel)
                    m_pInfoPanel->setStrategyMeta(meta);
            }
        }
        else
        {
            appendOutput(">> [错误] " + result.qsErrorMessage);

            {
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
                meta.m_eStatus = STRATEGY_ERROR;
                meta.m_dtLastRun = QDateTime::currentDateTime();
                meta.m_qsLastError = result.qsErrorMessage;
                m_pStrategyManager->updateStrategy(m_nCurrentStrategyID, meta);
                if (m_pInfoPanel)
                    m_pInfoPanel->setStrategyMeta(meta);
            }
        }

        m_pBtnRun->setEnabled(true);
        m_pBtnStop->setEnabled(false);
    }

    void CStrategyEditorPage::onStopScript()
    {
        if (m_pEngine)
            m_pEngine->stop();
        appendOutput(">> 已停止");
        m_pBtnRun->setEnabled(true);
        m_pBtnStop->setEnabled(false);

        if (m_pStrategyManager && m_nCurrentStrategyID >= 0)
        {
            SStrategyMeta meta = m_pStrategyManager->getStrategy(m_nCurrentStrategyID);
            meta.m_eStatus = STRATEGY_STOPPED;
            m_pStrategyManager->updateStrategy(m_nCurrentStrategyID, meta);
            if (m_pInfoPanel)
                m_pInfoPanel->setStrategyMeta(meta);
        }
    }

    void CStrategyEditorPage::onTabChanged(int index) {}

    void CStrategyEditorPage::onTabCloseRequested(int index)
    {
        EditorTab* tab = getTab(index);
        if (!tab) return;

        if (tab->modified)
        {
            auto ret = QMessageBox::question(this, "未保存",
                QString("文件 \"%1\" 已修改，是否保存？").arg(m_pTabWidget->tabText(index)),
                QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
            if (ret == QMessageBox::Save)
                saveTab(index);
            else if (ret == QMessageBox::Cancel)
                return;
        }

        if (!tab->filePath.isEmpty())
            m_filePathToTab.remove(tab->filePath);

        m_pTabWidget->removeTab(index);
        delete tab;
    }

    void CStrategyEditorPage::onFileTreeItemClicked(QTreeWidgetItem* item, int)
    {
        QVariant data = item->data(0, Qt::UserRole);
        if (data.isValid())
        {
            QString filePath = data.toString();
            if (!filePath.isEmpty())
                openFileToTab(filePath);
        }
    }

    void CStrategyEditorPage::onEditorModified()
    {
        int idx = m_pTabWidget->currentIndex();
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

        appendOutput(">> 正在安装 " + qsPackage + " ...");

        if (!m_pEngine)
        {
            appendOutput(">> Python 引擎未初始化");
            return;
        }

        QString qsResult = m_pEngine->pipInstall(qsPackage);
        appendOutput(qsResult.trimmed());
        appendOutput(">> 安装完成，请重新运行脚本");
    }

    void CStrategyEditorPage::onClearConsole()
    {
        m_pConsole->clear();
    }
}
