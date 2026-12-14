#include "CPathProvider.h"

namespace tkc
{
    QString appBinDir()
    {
        return QDir::toNativeSeparators(qApp->applicationDirPath());
    }

    QString rootDir()
    {
        // exe 在 <root>/_runtime/<platform.config>/ 下，需上溯两级到项目根
        QDir dir(appBinDir());
        dir.cdUp();   // _runtime/<platform.config> -> _runtime
        dir.cdUp();   // _runtime -> <root>
        return QDir::toNativeSeparators(dir.absolutePath());
    }

    QString resourceDir()
    {
        return rootDir() + QDir::separator() + "resource";
    }

    QString runtimeDir()
    {
        return rootDir() + QDir::separator() + "_runtime";
    }

    QString configDir()
    {
        return runtimeDir() + QDir::separator() + "config";
    }

    QString dataDir()
    {
        return runtimeDir() + QDir::separator() + "data";
    }

    QString userdataDir()
    {
        return runtimeDir() + QDir::separator() + "userdata";
    }

    QString logDir()
    {
        return userdataDir() + QDir::separator() + "log";
    }

    QString userSettingsDir(const QString& username)
    {
        QString qsUser = username.isEmpty() ? "admin" : username;
        return userdataDir() + QDir::separator() + "users" + QDir::separator() + qsUser;
    }

    QString pythonRuntimeDir()
    {
        return runtimeDir() + QDir::separator() + "python";
    }

    QString strategyDir()
    {
        return userdataDir() + QDir::separator() + "strategies";
    }

    void ensureDir(const QString& dir)
    {
        QDir d(dir);
        if (!d.exists())
            d.mkpath(dir);
    }
}
