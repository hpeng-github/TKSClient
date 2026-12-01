#ifndef __TKC_LOGINDIALOG_CLOGINGUIGQML_H__
#define __TKC_LOGINDIALOG_CLOGINGUIGQML_H__

#include "ILoginDialog.h"

namespace tkc
{
    class DLL_TRANS_LOGINDIALOG CLoginGuiQml : public ILoginDialog
    {
        Q_OBJECT
    public:
        CLoginGuiQml(QObject* parent = nullptr);
        ~CLoginGuiQml();

    Q_SIGNALS:
        void sig_test();
    };
}
#endif
