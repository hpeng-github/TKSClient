/**
 *  @file    CPanelGroup.h
 *  @brief   面板组类定义
 *  @author  hxp
 *  @since   2022-09-23
 */

#ifndef __TKC_UI_UIMAIN_CPANELGROUP_H__
#define __TKC_UI_UIMAIN_CPANELGROUP_H__

namespace tkb
{
    class IDockWindow;
}

namespace tkc
{
    // 前项声明
    class CMainWindow;

    class DLL_TRANS_UIMAIN CPanelGroup : public QObject
    {
    public:
        CPanelGroup(int nGroupID, QObject* parent = nullptr);
        virtual ~CPanelGroup();

        int groupID() const;
        void initAllWindow();
        void raiseAllWindow();
        void addWindow(tkb::IDockWindow* pWindow);
        void delWindow(tkb::IDockWindow* pWindow);
        CMainWindow* mainWindow();

    protected:

        int                                       m_nGroupID;
        QMap<int, tkb::IDockWindow*>              m_windows;
    };
}

#endif
