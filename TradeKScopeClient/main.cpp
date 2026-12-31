/**
 *
 *  主程序入口
 *  交易万花筒 - TradeKaleidoscope
 *
**/

#include "CBootstrap.h"
#include <QWidget/BaseWidget/CApplication.h>
#include <UiComponent/LoginDialog/CLoginDialog.h>
#include <QResource>
#include <QtWidgets/qdialog.h>

r_int32 main(r_int32 _Argc, char **_Argv)
{
    // 设置可打开文件句柄数
    _setmaxstdio(1024 * 2);

    // 建立app对象
    tkb::CApplication app(_Argc, _Argv);

#if (QT_VERSION >= QT_VERSION_CHECK(5, 6, 0))
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif

    // 注册二进制资源文件（.rcc 不经过 C++ 编译，避免编译器内存不足）
    QResource::registerResource(QCoreApplication::applicationDirPath() + "/TradeKScope.rcc");

    tkc::CBootstrap::instance()->initBeforeLogin();

    tkc::CLoginDialog* pDialog = new tkc::CLoginDialog();
    pDialog->setInitManagerFuc([](const QString& qsUser){tkc::CBootstrap::instance()->initAfterLogin(qsUser);});
    if (QDialog::Rejected == pDialog->exec())
    {
        return 0;
    }
    else
    {
        pDialog->deleteLater();
    }

    // 开始消息循环
    app.connect(&app, SIGNAL(lastWindowClosed()), &app, SLOT(quit()));
    return app.exec();
}
