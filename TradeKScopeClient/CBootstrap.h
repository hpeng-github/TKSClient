/***
  *  主函数辅助类
  *
  *  @since  2020-5-14
***/

#ifndef _TKC__LEEKKING_CBootstrap_H_
#define _TKC__LEEKKING_CBootstrap_H_

#include <utils/Template/CAutoSingletonT.h>
#include <QtCore/QString>

namespace tkc
{
    class CBootstrap : public tku::CAutoSingletonT<CBootstrap>
    {
    public:
        CBootstrap();
        ~CBootstrap();

        /// 登录前初始化（阶段1+2）
        /// 阶段1：加载系统配置（CConfigCenter）
        /// 阶段2：按系统配置初始化各 center（日志/线程池/主题/QSS/类型注册）
        void initBeforeLogin();

        /// 登录后初始化（阶段3+4）
        /// 阶段3：加载用户配置（CUserSettings，按用户名隔离）
        /// 阶段4：初始化各 manager（DataCenter/ClientManager/UiManager）
        void initAfterLogin(const QString& qsUsername);

    private:
        // 阶段1：加载系统配置
        void _loadSystemConfig();
        // 阶段2：按系统配置初始化各 center
        void _initCenters();
        // 阶段3：加载用户配置
        void _loadUserConfig(const QString& qsUsername);
        // 阶段4：初始化各 manager
        void _initManagers();

        void _register();
        void _initResource();
        void _initStyleSheet();
        void _initMessageHandler();
    };
}

#endif
