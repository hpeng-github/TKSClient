/**
  *  主题风格切换驱动器
  *
 **/

#ifndef __TKB_LIBRARYS_UIRESOURCE_IUIRESOURCEHANDLER_H__
#define __TKB_LIBRARYS_UIRESOURCE_IUIRESOURCEHANDLER_H__

#include "CThemeDef.h"

namespace tkb
{
    class IUiResourceNotify : public QObject
    {
        Q_OBJECT

    public:
        explicit IUiResourceNotify();
        virtual ~IUiResourceNotify();

        void setNotifyFunc(const boost::function<void(EThemeMode, EThemeMode)>& func);

    protected slots:
        void slotThemeChanged(EThemeMode omd, EThemeMode nmd);

    private:
        boost::function<void(EThemeMode, EThemeMode)>                       m_notifyFunc;
    };
    using IUiResourceNotifyPtr = boost::shared_ptr<IUiResourceNotify>;


    class DLL_TRANS_UIRESOURCE IUiResourceHandler
    {
    public:
        IUiResourceHandler();
        virtual ~IUiResourceHandler();

    protected:
        virtual void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd);
        virtual void scaleChanged();

    private:
        IUiResourceNotifyPtr                                    m_notify;
    };
}
#endif
