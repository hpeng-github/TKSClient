#ifndef __TKC_UI_STRATEGY_CSTRATEGYEDITORPAGE_H__
#define __TKC_UI_STRATEGY_CSTRATEGYEDITORPAGE_H__

#include "CStrategyPageBase.h"
#include <Ui/Ai/AiPanelBase/IAiPanel.h>
#include <Strategy/StrategyEngine/IStrategyEngine.h>
#include <boost/function.hpp>
#include <boost/signals2/connection.hpp>

class QTreeWidgetItem;
class QUrl;
class QStackedWidget;

namespace tkb
{
    class CPushButton;
    class CLabel;
    class CTreeWidget;
    class CTabWidget;
    class CTextBrowser;
    class CSplitter;
    class CAiChatView;
}
namespace tkc
{
    class CCodeEditor;
    class CPythonHighlighter;
    class CStrategyManager;
    class IStrategyEngine;
    class CStrategyInfoPanel;
    class CAiDiffWidget;

    class CStrategyEditorPage : public CStrategyPageBase, public IAiPanel
    {
        Q_OBJECT

    public:
        CStrategyEditorPage(QWidget* parent = nullptr);
        virtual ~CStrategyEditorPage();

        void appendOutput(const QString& text);

        void setStrategyManager(CStrategyManager* pManager, IStrategyEngine* pEngine);
        void loadStrategy(r_int32 nStrategyID);
        void setBackToListCallback(boost::function<void()> fn) { m_fnBackToList = fn; }

    protected:
        void resizeEvent(QResizeEvent* e) override;

    private slots:
        void onNewFile();
        void onOpenFile();
        void onSaveFile();
        void onRunScript();
        void onStopScript();
        void onExecFinished(const SStrategyExecResult& result);
        void onPipInstallFinished(const QString& qsResult);
        void onTabChanged(r_int32 index);
        void onTabCloseRequested(r_int32 index);
        void onFileTreeItemClicked(QTreeWidgetItem* item, r_int32 column);
        void onFileTreeContextMenu(const QPoint& pos);
        void onNewFileInTree();
        void onDeleteFileInTree();
        void onEditorModified();
        void onBackToList();
        void onInstallLinkClicked(const QUrl& url);
        void onClearConsole();
        void onAiToggle();
        void onAiExplainCode();
        void onAiOptimizeStrategy();
        void onAiDebugError();
        void onAiGenerateStrategy();

    protected:
        virtual void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd) override;

    public:
        // IAiWidgetObserver — 策略编辑器实现
        void onAiUserMessage(const QString& qsText) override;
        void onAiModelChanged(r_int32 nModel) override;
        void onAiQuickAction(r_int32 nActionID, const QString& qsParam) override;
        void onAiClearChatRequested() override;
        tkb::SAiWelcomeConfig welcomeConfig() const override;

    private:
        struct EditorTab
        {
            CCodeEditor*         editor;
            CPythonHighlighter*  highlighter;
            QString              filePath;
            bool                 modified;
        };

        // 布局构建
        void setupToolbar(QWidget* parent);
        void setupSidebar(tkb::CSplitter* parent);
        void setupEditorArea(QWidget* parent);
        void setupConsolePanel(tkb::CSplitter* parent);
        void setupInfoPanel(QWidget* parent);
        void setupAiPanel(tkb::CSplitter* parent);
        void sendAiRequest(const QString& qsPrompt, r_int32 nReqType,
                           const QString& qsDisplayMessage = QString());
        void onAiResponseFinished(r_int32 nReqType);
        void showDiffView(const QString& qsOldCode, const QString& qsNewCode);
        void onDiffAccepted(const QString& qsMergedCode);
        void onDiffRejected();
        void positionDiffView();
        static QStringList extractCodeBlocks(const QString& qsResponse);
        QString currentCode() const;

        // 样式
        void applyToolbarStyle();
        void applyAllStyles();
        void applySidebarStyle();
        void applyTabStyle();
        void applyConsoleStyle();
        void applyEditorColors();

        // 编辑器 tab 管理
        r_int32  openFileToTab(const QString& filePath);
        r_int32  newTab(const QString& title, const QString& content);
        void saveTab(r_int32 index);
        void updateTabTitle(r_int32 index);
        void refreshFileTree();
        EditorTab* getTab(r_int32 index) const;

        // ── 控件 ──
        QWidget*            m_pToolbar;
        QWidget*            m_pSidebar;          // 侧边栏容器(header + tree)
        tkb::CLabel*        m_pSidebarTitle;     // 侧边栏标题
        tkb::CPushButton*   m_pBtnSidebarNew;    // 侧边栏新建按钮
        tkb::CTreeWidget*   m_pFileTree;
        tkb::CTabWidget*      m_pTabWidget;
        CAiDiffWidget*      m_pDiffView;         // 覆盖在当前 Tab 上的 diff 视图
        bool                m_bDiffActive;       // diff 视图是否激活
        QWidget*            m_pConsolePanel;     // 控制台容器(header + browser)
        tkb::CLabel*        m_pConsoleTitle;     // 控制台标题
        tkb::CPushButton*   m_pBtnClearConsole;  // 清空控制台
        tkb::CTextBrowser*    m_pConsole;
        tkb::CSplitter*       m_pHSplitter;
        tkb::CSplitter*       m_pVSplitter;
        CStrategyInfoPanel* m_pInfoPanel;

        tkb::CPushButton*   m_pBtnRun;
        tkb::CPushButton*   m_pBtnStop;
        tkb::CPushButton*   m_pBtnBack;
        tkb::CPushButton*   m_pBtnAiToggle;

        // AI 助手面板
        QWidget*            m_pAiPanel;
        bool                m_bAiPanelVisible;
        QString             m_qsAiResponseBuffer;

        QHash<QString, r_int32> m_filePathToTab;
        r_int32                 m_newFileCounter;

        CStrategyManager*   m_pStrategyManager;
        QString             m_qsStrategyDir;     // 策略目录路径 (多文件策略)
        IStrategyEngine*    m_pEngine;
        r_int32             m_nCurrentStrategyID;
        boost::function<void()> m_fnBackToList;
        boost::signals2::connection m_settingsConn;
        std::vector<tkc::SAiMessage>  m_vAiHistory;
    };
}

#endif
