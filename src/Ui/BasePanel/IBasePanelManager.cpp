#include "IBasePanelManager.h"
#include <QWidget/DockWidget/CDockArea.h>
#include <QWidget/DockWidget/IDockableWidget.h>

namespace tkc
{
    class IBasePanelPrivate
    {
    public:
        IBasePanelPrivate(IBasePanelManager* _this)
            : impl(_this)
        {

        }


        IBasePanelManager*                    impl;
    };

    /************************************************************************/
    /* class IBasePanelManager                                                     */
    /************************************************************************/
    IBasePanelManager::IBasePanelManager(QWidget* parent /*= nullptr*/)
        : tkb::IDockManager(parent)
    {
        impl = boost::make_shared<IBasePanelPrivate>(this);
    }

    IBasePanelManager::~IBasePanelManager()
    {

    }

    bool IBasePanelManager::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        return tkb::IDockManager::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void IBasePanelManager::createUi()
    {

        //setInnerStretchWidget();
    }

    // 便捷重载：QWidget → 内部包装成 IDockableWidget → setCentralWidget
    tkb::CDockArea* IBasePanelManager::setCentralWidget(QWidget* pWidget)
    {
        tkb::IDockableWidget* pDock = new tkb::IDockableWidget("", this);
        pDock->setWidget(pWidget, tkb::IDockableWidget::Insert_NoScroll);
        return tkb::IDockManager::setCentralWidget(pDock);
    }

}
