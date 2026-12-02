#ifndef __TKSC_ENV_CUSERSETTINGS_H__
#define __TKSC_ENV_CUSERSETTINGS_H__

#include <utils/Template/CAutoSingletonT.h>
#include <utils/Func/commonFunc.h>
#include <vector>
#include <Client/ClientManager/QuoteSourceTypes.h>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonArray>
#include <QtCore/QMutex>
#include <QtCore/QString>
#include <boost/signals2.hpp>

namespace tksc
{
    TK_CLS_PTR_DECL(CUserSettingsPrivate);

    /// 用户设置中心 — 单例，按用户名隔离的运行时配置（JSON 文件，按 section 存储）
    ///
    /// 路径策略（由 CPathProvider 提供基础路径）：
    ///   - 用户配置：<root>/_runtime/userdata/users/<username>/config/tks_user_settings.json
    ///   - 默认用户配置（fallback）：<root>/_runtime/config/tks_default_user.json
    ///
    /// 加载逻辑（loadUserConfig）：
    ///   有用户配置 → 用用户的；没有 → 用默认用户配置。
    ///   如需回到系统默认，手动删除用户目录下的 tks_user_settings.json。
    ///
    /// section 支持多级路径，用 / 分割，如 "quote/active"。
    class DLL_TRANS_ENV CUserSettings : public tku::CAutoSingletonT<CUserSettings>
    {
        TK_CLS_IMPL_DECL(CUserSettingsPrivate, CUserSettings)
    public:
        CUserSettings();
        ~CUserSettings();

        /// 从指定路径加载配置（覆盖当前内存配置）
        bool loadFromPath(const QString& qsPath);

        /// 按用户名加载配置：先尝试用户配置，不存在则 fallback 到默认用户配置
        /// @return 实际加载的文件路径
        QString loadUserConfig(const QString& qsUsername);

        /// 保存到当前加载的路径（loadFromPath/loadUserConfig 记录的路径）
        bool save();

        /// 当前加载的文件路径
        QString filePath() const;

        // ========== section 级读写 ==========
        QJsonObject getSection(const QString& qsSection) const;
        void setSection(const QString& qsSection, const QJsonObject& obj);

        r_int32 getInt(const QString& qsSection, const QString& qsKey, r_int32 nDefault = 0) const;
        void setInt(const QString& qsSection, const QString& qsKey, r_int32 nValue);

        QString getString(const QString& qsSection, const QString& qsKey,
                          const QString& qsDefault = QString()) const;
        void setString(const QString& qsSection, const QString& qsKey, const QString& qsValue);

        QJsonArray getArray(const QString& qsSection, const QString& qsKey) const;
        void setArray(const QString& qsSection, const QString& qsKey, const QJsonArray& arr);

        // ── 市场选择 (quote/markets) ──
        std::vector<tksc::MarketSelectionItem> getMarketSelection() const;
        void setMarketSelection(const std::vector<tksc::MarketSelectionItem>& items);

        /// 设置变更信号 (section, key) — setInt/setString/setArray/setSection 写入后触发
        boost::signals2::signal<void(const QString&, const QString&)>  settingChanged;
    };
}

#endif // __TKSC_ENV_CUSERSETTINGS_H__
