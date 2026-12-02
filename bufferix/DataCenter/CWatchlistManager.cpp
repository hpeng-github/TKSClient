#include "stdafx_3rd.h"
#include "CWatchlistManager.h"
#include <utils/Template/CAutoSingletonT.hpp>
#include <utils/Func/STLHelper.h>
#include <QSettings>
#include <QVariantList>

IMPL_AUTOSINGLETONT(tkd::CWatchlistManager);

namespace tkd
{
    static const char* WATCHLIST_ORG   = "TKS";
    static const char* WATCHLIST_APP   = "Watchlist";
    static const char* WATCHLIST_KEY   = "stockKeys";

    CWatchlistManager::CWatchlistManager()
    {
        loadFromFile();
    }

    CWatchlistManager::~CWatchlistManager()
    {
    }

    void CWatchlistManager::addStock(r_uint64 uKey)
    {
        {
            tku::WriteLock lk(m_mutex);
            for (r_uint64 k : m_keys)
            {
                if (k == uKey)
                    return; // 已存在
            }
            m_keys.push_back(uKey);
        }
        saveToFile();
        m_sigChanged();
    }

    void CWatchlistManager::removeStock(r_uint64 uKey)
    {
        {
            tku::WriteLock lk(m_mutex);
            std::vector<r_uint64>::iterator it = std::remove(m_keys.begin(), m_keys.end(), uKey);
            if (it == m_keys.end())
                return; // 不存在
            m_keys.erase(it, m_keys.end());
        }
        saveToFile();
        m_sigChanged();
    }

    bool CWatchlistManager::contains(r_uint64 uKey) const
    {
        tku::ReadLock lk(m_mutex);
        for (r_uint64 k : m_keys)
        {
            if (k == uKey)
                return true;
        }
        return false;
    }

    std::vector<r_uint64> CWatchlistManager::getWatchlist() const
    {
        tku::ReadLock lk(m_mutex);
        return m_keys;
    }

    void CWatchlistManager::clear()
    {
        {
            tku::WriteLock lk(m_mutex);
            m_keys.clear();
        }
        saveToFile();
        m_sigChanged();
    }

    boost::signals2::connection CWatchlistManager::connectChanged(std::function<void()> slot)
    {
        return m_sigChanged.connect(slot);
    }

    void CWatchlistManager::loadFromFile()
    {
        QSettings settings(QSettings::IniFormat, QSettings::UserScope, WATCHLIST_ORG, WATCHLIST_APP);
        QVariantList vars = settings.value(WATCHLIST_KEY).toList();

        tku::WriteLock lk(m_mutex);
        m_keys.clear();
        m_keys.reserve(vars.size());
        for (const QVariant& v : vars)
        {
            m_keys.push_back(v.toULongLong());
        }
    }

    void CWatchlistManager::saveToFile() const
    {
        tku::ReadLock lk(m_mutex);

        QVariantList vars;
        vars.reserve(m_keys.size());
        for (r_uint64 k : m_keys)
        {
            vars.append(static_cast<qulonglong>(k));
        }

        QSettings settings(QSettings::IniFormat, QSettings::UserScope, WATCHLIST_ORG, WATCHLIST_APP);
        settings.setValue(WATCHLIST_KEY, vars);
    }

}
