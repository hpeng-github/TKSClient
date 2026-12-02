/**
 *  @file    CMainWindow.h
 *  @brief   主窗口类定义
 *  @author  hxp
 *  @since   2022-09-10
 */

#ifndef __TKC_UI_UIMAIN_CMAINWINDOW_H__
#define __TKC_UI_UIMAIN_CMAINWINDOW_H__

#include <QWidget/DockWidget/IDockWindow.h>

namespace tkb
{
    class CWidgetList;
    class IDockManager;
}

namespace tkc
{
    TK_CLS_ADV_DECL(CMainNavigationWidget);
    TK_CLS_ADV_DECL(CMainTitleBar);
    TK_CLS_ADV_DECL(CStatusBarManager);
    class CGlobalSearchDialog;

    class CMainWindow : public tkb::IDockWindow
    {
        Q_OBJECT

    public:
        CMainWindow(QWidget* parent = nullptr);
        ~CMainWindow();

        void showInRect(QRect rt) override;
        void showInScreen(r_int32 nScreenID) override;

        void mainMenuChange(r_int32 nID);

        r_int32 borderMargin() const;

    protected:
        virtual void resetLayout(QSize sz) override;
        virtual void paintEvent(QPaintEvent* e) override;
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual bool handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam);

        /// 全局事件过滤: 捕获键盘输入, 无文本控件聚焦时唤起全局搜索
        virtual bool eventFilter(QObject* obj, QEvent* e) override;

        void triggerGlobalSearch(const QString& qsInitialText);

        void createUi();
        tkb::IDockManager* createDockPanel(r_int32 nID);
        void preCreatePanels();    // 空闲时预创建面板（行情等），首次切换秒出

        r_int32                                                    m_nMainMenuID;

        tkb::CWidgetList*                                      m_pMainWidgetList;
        tkb::CWidgetList*                                      m_pContentWidgetList;

        CMainNavigationWidget*                                 m_pMainNavigationWidget;
        CMainTitleBar*                                         m_pMainTitleBar;
        CStatusBarManager*                                     m_pStatusBar;

        QStackedLayout*                                        m_pCentralLayout;
        tkb::IDockManager*                                  m_pCurrentDockPanel;
        map<r_int32, tkb::IDockManager*>                        m_mapPanelManager;
    };
}

#endif