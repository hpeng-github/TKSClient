/**
 * 路径辅助类
 *
 * 所有路径相对应用根目录（rootDir()），根目录 = appBinDir() 的上一级。
 *
 * 目录结构：
 *   <root>/
 *   ├── _runtime/
 *   │   ├── config/          静态配置文件（tks_system_config.json 等）
 *   │   ├── data/            用户数据
 *   │   ├── python/          Python embeddable 运行时
 *   │   └── userdata/
 *   │       ├── log/         日志输出
 *   │       ├── strategies/  策略脚本文件
 *   │       └── <username>/  按用户名隔离的设置/偏好（默认 admin）
 *   └── resource/            资源文件
 */

#ifndef __TKC_ENV_CPathProvider_H__
#define __TKC_ENV_CPathProvider_H__

namespace tkc
{
    // 根目录
    DLL_TRANS_ENV QString appBinDir();
    DLL_TRANS_ENV QString rootDir();

    // 资源文件目录
    DLL_TRANS_ENV QString resourceDir();

    // 运行时目录（_runtime/ 下）
    DLL_TRANS_ENV QString runtimeDir();           // <root>/_runtime/
    DLL_TRANS_ENV QString configDir();            // <root>/_runtime/config/
    DLL_TRANS_ENV QString dataDir();              // <root>/_runtime/data/
    DLL_TRANS_ENV QString userdataDir();          // <root>/_runtime/userdata/
    DLL_TRANS_ENV QString logDir();               // <root>/_runtime/userdata/log/

    /// 用户设置目录（按用户名隔离，默认 admin）
    /// <root>/_runtime/userdata/users/<username>/
    DLL_TRANS_ENV QString userSettingsDir(const QString& username = "admin");

    /// Python 运行时目录
    /// <root>/_runtime/python/
    DLL_TRANS_ENV QString pythonRuntimeDir();

    /// 策略文件存储目录（用户数据）
    /// <root>/_runtime/userdata/strategies/
    DLL_TRANS_ENV QString strategyDir();

    /// 确保目录存在（递归创建）
    DLL_TRANS_ENV void ensureDir(const QString& dir);
}
#endif
