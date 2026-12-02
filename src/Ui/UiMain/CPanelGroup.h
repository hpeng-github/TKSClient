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
        CPanelGroup(r_int32 nGroupID, QObject* parent = nullptr);
        virtual ~CPanelGroup();

        r_int32 groupID() const;
        void initAllWindow();
        void raiseAllWindow();
        void addWindow(tkb::IDockWindow* pWindow);
        void delWindow(tkb::IDockWindow* pWindow);
        CMainWindow* mainWindow();

    protected:

        r_int32                                       m_nGroupID;
        QMap<r_int32, tkb::IDockWindow*>              m_windows;
    };
}

#endif
