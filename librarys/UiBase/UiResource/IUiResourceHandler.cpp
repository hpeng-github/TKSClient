#include "IUiResourceHandler.h"
#include "CThemeManager.h"

namespace tkb
{
    /************************************************************************/
    /* class IUiResourceNotify                                              */
    /************************************************************************/
    IUiResourceNotify::IUiResourceNotify()
        : m_notifyFunc(NULL)
    {
        QObject::connect(CThemeManager::instance(), SIGNAL(sigThemeChanged(tkb::EThemeMode, tkb::EThemeMode)),
            this, SLOT(slotThemeChanged(tkb::EThemeMode, tkb::EThemeMode)));
    }

    IUiResourceNotify::~IUiResourceNotify()
    {
        // 应用退出时 CThemeManager 可能已销毁, 先断开连接避免 QBindingStorage 崩溃
        disconnect();
    }

    void IUiResourceNotify::setNotifyFunc(const boost::function<void(EThemeMode, EThemeMode)>& func)
    {
        m_notifyFunc = func;
    }

    void IUiResourceNotify::slotThemeChanged(EThemeMode omd, EThemeMode nmd)
    {
        if (m_notifyFunc)
        {
            m_notifyFunc(omd, nmd);
        }
    }


    /************************************************************************/
    /* class IUiResourceHandler                                             */
    /************************************************************************/
    IUiResourceHandler::IUiResourceHandler()
    {
        m_notify = boost::make_shared<IUiResourceNotify>();
        m_notify->setNotifyFunc(boost::bind(&IUiResourceHandler::themeChanged, this, _1, _2));
    }

    IUiResourceHandler::~IUiResourceHandler()
    {
        m_notify->setNotifyFunc(boost::function<void(EThemeMode, EThemeMode)>());
    }

    void IUiResourceHandler::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {

    }

    void IUiResourceHandler::scaleChanged()
    {

    }
}