#include "CUserSettings.h"
#include <Env/CPathProvider.h>
#include <utils/Template/CAutoSingletonT.hpp>
#include <quoter/QuoteMeta.h>
#include <QtCore/QCoreApplication>
#include <QtCore/QFile>
#include <QtCore/QDir>
#include <QtCore/QJsonParseError>
#include <QtCore/QJsonDocument>
#include <QtCore/QStringList>

IMPL_AUTOSINGLETONT(tksc::CUserSettings);

namespace tksc
{
    /************************************************************************/
    /* class CUserSettingsPrivate                                          */
    /************************************************************************/
    class CUserSettingsPrivate
    {
    public:
        CUserSettingsPrivate(CUserSettings* _this) : impl(_this) {}

        CUserSettings*  impl;
        mutable QMutex  m_mutex;
        QJsonObject     m_root;
        QString         m_sFilePath;
    };

    static const r_int32 kConfigVersion = 1;

    // 按 / 分割路径遍历到最深层级（只读），返回副本
    static QJsonObject resolvePath(const QJsonObject& root, const QString& qsSection)
    {
        QStringList parts = qsSection.split('/', Qt::SkipEmptyParts);
        QJsonObject cur = root;
        for (const QString& part : parts)
        {
            QJsonValue v = cur.value(part);
            if (!v.isObject()) return QJsonObject();
            cur = v.toObject();
        }
        return cur;
    }

    // 按 / 分割路径遍历并创建中间对象（读写），返回最深层级副本
    static QJsonObject resolvePathCreate(const QJsonObject& root, const QString& qsSection)
    {
        QStringList parts = qsSection.split('/', Qt::SkipEmptyParts);
        QJsonObject cur = root;
        for (const QString& part : parts)
            cur = cur.value(part).toObject();
        return cur;
    }

    // 递归写回多级路径到 root
    static QJsonObject setInPath(QJsonObject obj, const QStringList& parts, r_int32 idx, const QJsonObject& value)
    {
        if (idx >= parts.size()) return obj;
        if (idx == parts.size() - 1)
        {
            obj[parts[idx]] = value;
            return obj;
        }
        QJsonObject child = obj.value(parts[idx]).toObject();
        obj[parts[idx]] = setInPath(child, parts, idx + 1, value);
        return obj;
    }

    // 市场选择默认表 (无配置时返回)
    static std::vector<tksc::MarketSelectionItem> defaultMarketSelection()
    {
        std::vector<tksc::MarketSelectionItem> items;
        items.push_back(tksc::MarketSelectionItem(MARKET_SHANGHAI.str,  "上海A股",       true,  true,  false));
        items.push_back(tksc::MarketSelectionItem(MARKET_SHENZHEN.str,  "深圳A股",       true,  true,  false));
        items.push_back(tksc::MarketSelectionItem(MARKET_CFFEX.str,     "中金所期货",    true,  false, true));
        items.push_back(tksc::MarketSelectionItem(MARKET_SHFE.str,      "上期所期货",    true,  false, true));
        items.push_back(tksc::MarketSelectionItem(MARKET_DCE.str,       "大商所期货",    true,  false, true));
        items.push_back(tksc::MarketSelectionItem(MARKET_CZCE.str,      "郑商所期货",    true,  false, true));
        items.push_back(tksc::MarketSelectionItem(MARKET_INE.str,       "能源中心",      true,  false, true));
        items.push_back(tksc::MarketSelectionItem(MARKET_GFEX.str,      "广期所",        true,  false, true));
        items.push_back(tksc::MarketSelectionItem(MARKET_IFO.str,      "股指期权",      false, false, true));
        items.push_back(tksc::MarketSelectionItem(MARKET_SHO.str,      "上海股票期权",  false, false, true));
        items.push_back(tksc::MarketSelectionItem(MARKET_SZO.str,      "深圳股票期权",  false, false, true));
        return items;
    }

    /************************************************************************/
    /* class CUserSettings                                                 */
    /************************************************************************/
    CUserSettings::CUserSettings()
    {
        impl = boost::make_shared<CUserSettingsPrivate>(this);
    }

    CUserSettings::~CUserSettings() {}

    bool CUserSettings::loadFromPath(const QString& qsPath)
    {
        QMutexLocker locker(&impl->m_mutex);
        impl->m_sFilePath = qsPath;
        QFile f(qsPath);
        if (!f.exists() || !f.open(QIODevice::ReadOnly))
        {
            impl->m_root = QJsonObject();
            impl->m_root["version"] = kConfigVersion;
            return false;
        }
        QJsonParseError err;
        QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
        f.close();
        impl->m_root = (err.error == QJsonParseError::NoError && doc.isObject())
            ? doc.object() : QJsonObject();
        if (!impl->m_root.contains("version"))
            impl->m_root["version"] = kConfigVersion;
        return true;
    }

    QString CUserSettings::loadUserConfig(const QString& qsUsername)
    {
        // 用户配置：<root>/_runtime/userdata/users/<username>/config/tks_user_settings.json
        QString qsUserDir = tkc::userSettingsDir(qsUsername) + QDir::separator() + "config";
        QString qsUserFile = qsUserDir + QDir::separator() + "tks_user_settings.json";

        // 有用户配置 → 用用户的
        if (QFile::exists(qsUserFile))
        {
            loadFromPath(qsUserFile);
            return qsUserFile;
        }

        // 没有 → 用默认用户配置：<root>/_runtime/config/tks_default_user.json
        QString qsDefaultFile = tkc::configDir() + QDir::separator() + "tks_default_user.json";
        loadFromPath(qsDefaultFile);
        return qsDefaultFile;
    }

    bool CUserSettings::save()
    {
        QMutexLocker locker(&impl->m_mutex);
        if (impl->m_sFilePath.isEmpty())
            return false;
        QDir().mkpath(QFileInfo(impl->m_sFilePath).absolutePath());
        QFile f(impl->m_sFilePath);
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        {
            f.write(QJsonDocument(impl->m_root).toJson(QJsonDocument::Indented));
            f.close();
            return true;
        }
        return false;
    }

    QString CUserSettings::filePath() const
    {
        QMutexLocker locker(&impl->m_mutex);
        return impl->m_sFilePath;
    }

    QJsonObject CUserSettings::getSection(const QString& qsSection) const
    {
        QMutexLocker locker(&impl->m_mutex);
        return resolvePath(impl->m_root, qsSection);
    }

    void CUserSettings::setSection(const QString& qsSection, const QJsonObject& obj)
    {
        {
            QMutexLocker locker(&impl->m_mutex);
            QStringList parts = qsSection.split('/', Qt::SkipEmptyParts);
            if (!parts.isEmpty())
                impl->m_root = setInPath(impl->m_root, parts, 0, obj);
        }
        settingChanged(qsSection, QString());
    }

    r_int32 CUserSettings::getInt(const QString& qsSection, const QString& qsKey, r_int32 nDefault) const
    {
        QMutexLocker locker(&impl->m_mutex);
        QJsonObject sec = resolvePath(impl->m_root, qsSection);
        return sec.value(qsKey).toInt(nDefault);
    }

    void CUserSettings::setInt(const QString& qsSection, const QString& qsKey, r_int32 nValue)
    {
        {
            QMutexLocker locker(&impl->m_mutex);
            QJsonObject sec = resolvePathCreate(impl->m_root, qsSection);
            sec[qsKey] = nValue;
            QStringList parts = qsSection.split('/', Qt::SkipEmptyParts);
            if (!parts.isEmpty())
                impl->m_root = setInPath(impl->m_root, parts, 0, sec);
        }
        settingChanged(qsSection, qsKey);
    }

    QString CUserSettings::getString(const QString& qsSection, const QString& qsKey,
                                     const QString& qsDefault) const
    {
        QMutexLocker locker(&impl->m_mutex);
        QJsonObject sec = resolvePath(impl->m_root, qsSection);
        QJsonValue v = sec.value(qsKey);
        return v.isString() ? v.toString() : qsDefault;
    }

    void CUserSettings::setString(const QString& qsSection, const QString& qsKey, const QString& qsValue)
    {
        {
            QMutexLocker locker(&impl->m_mutex);
            QJsonObject sec = resolvePathCreate(impl->m_root, qsSection);
            sec[qsKey] = qsValue;
            QStringList parts = qsSection.split('/', Qt::SkipEmptyParts);
            if (!parts.isEmpty())
                impl->m_root = setInPath(impl->m_root, parts, 0, sec);
        }
        settingChanged(qsSection, qsKey);
    }

    QJsonArray CUserSettings::getArray(const QString& qsSection, const QString& qsKey) const
    {
        QMutexLocker locker(&impl->m_mutex);
        QJsonObject sec = resolvePath(impl->m_root, qsSection);
        QJsonValue v = sec.value(qsKey);
        return v.isArray() ? v.toArray() : QJsonArray();
    }

    void CUserSettings::setArray(const QString& qsSection, const QString& qsKey, const QJsonArray& arr)
    {
        {
            QMutexLocker locker(&impl->m_mutex);
            QJsonObject sec = resolvePathCreate(impl->m_root, qsSection);
            sec[qsKey] = arr;
            QStringList parts = qsSection.split('/', Qt::SkipEmptyParts);
            if (!parts.isEmpty())
                impl->m_root = setInPath(impl->m_root, parts, 0, sec);
        }
        settingChanged(qsSection, qsKey);
    }

    /************************************************************************/
    /* 市场选择 (quote/markets)                                             */
    /************************************************************************/
    std::vector<tksc::MarketSelectionItem> CUserSettings::getMarketSelection() const
    {
        QJsonArray arr = getArray("quote", "markets");
        if (arr.isEmpty())
            return defaultMarketSelection();

        std::vector<tksc::MarketSelectionItem> defaults = defaultMarketSelection();
        std::vector<tksc::MarketSelectionItem> result;
        for (const QJsonValue& v : arr)
        {
            if (!v.isObject()) continue;
            QJsonObject o = v.toObject();
            std::string strMarket = o.value("market").toString().toStdString();
            bool bSelected    = o.value("selected").toBool(false);
            bool bInitialized = o.value("initialized").toBool(false);

            // 从默认表查找显示名称和是否期货
            std::string strName = strMarket;
            bool bIsFuture = false;
            for (const tksc::MarketSelectionItem& d : defaults)
            {
                if (d.strMarket == strMarket)
                {
                    strName   = d.strDisplayName;
                    bIsFuture = d.bIsFuture;
                    break;
                }
            }
            result.push_back(tksc::MarketSelectionItem(strMarket, strName,
                                                       bSelected, bInitialized, bIsFuture));
        }
        return result;
    }

    void CUserSettings::setMarketSelection(const std::vector<tksc::MarketSelectionItem>& items)
    {
        QJsonArray arr;
        for (const tksc::MarketSelectionItem& item : items)
        {
            QJsonObject o;
            o["market"]      = QString::fromStdString(item.strMarket);
            o["selected"]    = item.bSelected;
            o["initialized"] = item.bInitialized;
            arr.append(o);
        }
        setArray("quote", "markets", arr);
    }
}
