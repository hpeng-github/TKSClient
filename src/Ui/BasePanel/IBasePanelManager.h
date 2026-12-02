/**
 *  主界面框架
 *  @since：  2024-02-06
 */

#ifndef __TKC_UI_BASEPANEL_IBASEPANELMANAGER_H__
#define __TKC_UI_BASEPANEL_IBASEPANELMANAGER_H__

#include <QWidget/DockWidget/IDockManager.h>

namespace tkc
{
    TK_CLS_PTR_DECL(IBasePanelPrivate);

    // 前项声明
    class DLL_TRANS_BASEPANEL IBasePanelManager : public tkb::IDockManager
    {
        TK_CLS_IMPL_DECL(IBasePanelPrivate, IDockManager);

    public:
        IBasePanelManager(QWidget* parent = nullptr);
        virtual ~IBasePanelManager();


    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void createUi();

        // 便捷重载：直接传 QWidget，内部自动包装成 IDockableWidget
        tkb::CDockArea* setCentralWidget(QWidget* pWidget);

    }; // class IBasePanelManager
} // namespace tkc
#endif // __TKC_UI_BASEPANEL_IBASEPANELMANAGER_H__
