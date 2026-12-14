#ifndef __TKC_UI_STRATEGY_CSTRATEGYEDITORPAGE_H__
#define __TKC_UI_STRATEGY_CSTRATEGYEDITORPAGE_H__

#include "CStrategyPageBase.h"
#include <QHash>
#include <QString>
#include <functional>
#include <boost/signals2/connection.hpp>
#include <QWidget/AiWidget/IAiWidgetObserver.h>

class QTabWidget;
class QTreeWidget;
class QTreeWidgetItem;
class QTextBrowser;
class QSplitter;
class QPushButton;
class QLabel;
class QUrl;

namespace tkb { class CAiChatWidget; }
namespace tkc
{
    class CCodeEditor;
    class CPythonHighlighter;
    class CStrategyManager;
    class IStrategyEngine;
    class CStrategyInfoPanel;
    class IAiEngine;

    class CStrategyEditorPage : public CStrategyPageBase, public tkb::IAiWidgetObserver
    {
        Q_OBJECT

    public:
        CStrategyEditorPage(QWidget* parent = nullptr);
        virtual ~CStrategyEditorPage();

        void appendOutput(const QString& text);

        void setStrategyManager(CStrategyManager* pManager, IStrategyEngine* pEngine);
        void loadStrategy(r_int32 nStrategyID);
        void setBackToListCallback(std::function<void()> fn) { m_fnBackToList = fn; }

    private slots:
        void onNewFile();
        void onOpenFile();
        void onSaveFile();
        void onRunScript();
        void onStopScript();
        void onTabChanged(int index);
        void onTabCloseRequested(int index);
        void onFileTreeItemClicked(QTreeWidgetItem* item, int column);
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
        // IAiWidgetObserver
        void onAiUserMessage(const QString& qsText) override;
        void onAiCardAction(r_int32 nActionID, const QString& qsParam) override;
        void onAiAbortRequest() override;
        void onAiModelChanged(r_int32 nModel) override;
        void onAiQuickAction(r_int32 nActionID, const QString& qsParam) override;
        void onAiSettingsRequested() override;
        void onAiClearChatRequested() override;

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
        void setupSidebar(QSplitter* parent);
        void setupEditorArea(QWidget* parent);
        void setupConsolePanel(QSplitter* parent);
        void setupInfoPanel(QWidget* parent);
        void setupAiPanel(QSplitter* parent);
        void sendAiRequest(const QString& qsPrompt, r_int32 nReqType);
        QString currentCode() const;

        // 样式
        void applyToolbarStyle();
        void applyAllStyles();
        void applySidebarStyle();
        void applyTabStyle();
        void applyConsoleStyle();
        void applyEditorColors();

        // 编辑器 tab 管理
        int  openFileToTab(const QString& filePath);
        int  newTab(const QString& title, const QString& content);
        void saveTab(int index);
        void updateTabTitle(int index);
        void refreshFileTree();
        EditorTab* getTab(int index) const;

        // ── 控件 ──
        QWidget*            m_pToolbar;
        QWidget*            m_pSidebar;          // 侧边栏容器(header + tree)
        QLabel*             m_pSidebarTitle;     // 侧边栏标题
        QPushButton*        m_pBtnSidebarNew;    // 侧边栏新建按钮
        QTreeWidget*        m_pFileTree;
        QTabWidget*         m_pTabWidget;
        QWidget*            m_pConsolePanel;     // 控制台容器(header + browser)
        QLabel*             m_pConsoleTitle;     // 控制台标题
        QPushButton*        m_pBtnClearConsole;  // 清空控制台
        QTextBrowser*       m_pConsole;
        QSplitter*          m_pHSplitter;
        QSplitter*          m_pVSplitter;
        CStrategyInfoPanel* m_pInfoPanel;

        QPushButton*        m_pBtnRun;
        QPushButton*        m_pBtnStop;
        QPushButton*        m_pBtnBack;
        QPushButton*        m_pBtnAiToggle;

        // AI 助手面板
        QWidget*            m_pAiPanel;
        tkb::CAiChatWidget*  m_pAiChat;
        IAiEngine*           m_pAiEngine;
        bool                 m_bAiPanelVisible;

        QHash<QString, int> m_filePathToTab;
        int                 m_newFileCounter;

        CStrategyManager*   m_pStrategyManager;
        IStrategyEngine*    m_pEngine;
        r_int32             m_nCurrentStrategyID;
        std::function<void()> m_fnBackToList;
        boost::signals2::connection m_settingsConn;
    };
}

#endif
