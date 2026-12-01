/***
  * 登陆对话框基类
  * 
  * @since 2020.5.22
***/
#ifndef __TKC_LOGINDIALOG_ILOGINDIALOG_H__
#define __TKC_LOGINDIALOG_ILOGINDIALOG_H__

namespace tkc
{
    class DLL_TRANS_LOGINDIALOG ILoginDialog : public QObject
    {
    public:
        ILoginDialog(QObject* parent = nullptr);
        virtual ~ILoginDialog();
    };
}
#endif