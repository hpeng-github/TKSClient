#include "stdafx.h"
#include "CStrategyManager.h"
#include <Env/CPathProvider.h>
#include <QtCore/qfileinfo.h>
#include <QtCore/qdir.h>

namespace tkc
{
    CStrategyManager::CStrategyManager()
        : m_mapStrategies()
        , m_nNextID(1)
        , m_pEngine(NULL)
        , m_mutex()
    {
    }

    CStrategyManager::~CStrategyManager()
    {
    }

    void CStrategyManager::setEngine(IStrategyEngine* pEngine)
    {
        QMutexLocker locker(&m_mutex);
        m_pEngine = pEngine;
    }

    QString CStrategyManager::strategyDir() const
    {
        return tkc::strategyDir();
    }

    QString CStrategyManager::strategyTemplate() const
    {
        return QStringLiteral(
            "import tks\n"
            "\n"
            "def on_tick():\n"
            "    \"\"\"Called on each market tick.\"\"\"\n"
            "    pass\n"
            "\n"
            "def on_init():\n"
            "    \"\"\"Called when the strategy is initialized.\"\"\"\n"
            "    tks.log(\"Strategy initialized\")\n"
            "\n"
            "if __name__ == \"__main__\":\n"
            "    on_init()\n"
        );
    }

    r_int32 CStrategyManager::nextID()
    {
        return m_nNextID++;
    }

    bool CStrategyManager::saveMeta(const SStrategyMeta& meta) const
    {
        QString qsMetaPath = SStrategyMeta::metaFilePath(meta.m_qsFilePath);

        QJsonObject obj = meta.toJson();
        QJsonDocument doc(obj);

        QFile file(qsMetaPath);
        if (!file.open(QIODevice::WriteOnly))
        {
            LOGE_OBJ("failed to open meta file: {}",
                          qsMetaPath.toStdString());
            return false;
        }

        file.write(doc.toJson(QJsonDocument::Indented));
        file.close();
        return true;
    }

    bool CStrategyManager::loadMeta(SStrategyMeta& meta, const QString& metaPath) const
    {
        QFile file(metaPath);
        if (!file.open(QIODevice::ReadOnly))
        {
            return false;
        }

        QByteArray baData = file.readAll();
        file.close();

        QJsonParseError parseError;
        QJsonDocument doc = QJsonDocument::fromJson(baData, &parseError);
        if (parseError.error != QJsonParseError::NoError)
        {
            LOGE_OBJ("JSON parse error: {}",
                          parseError.errorString().toStdString());
            return false;
        }

        meta = SStrategyMeta::fromJson(doc.object());
        return true;
    }

    r_int32 CStrategyManager::createStrategy(const QString& name, const QString& description)
    {
        return createStrategy(name, description, QStringLiteral("默认分组"));
    }

    r_int32 CStrategyManager::createStrategy(const QString& name, const QString& description, const QString& group)
    {
        QMutexLocker locker(&m_mutex);

        QString qsDir = strategyDir();
        tkc::ensureDir(qsDir);

        QString qsPyPath = QDir(qsDir).filePath(name + ".py");

        if (QFile::exists(qsPyPath))
        {
            LOGE_OBJ("strategy file already exists: {}",
                          qsPyPath.toStdString());
            return -1;
        }

        QFile file(qsPyPath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            LOGE_OBJ("failed to create file: {}",
                          qsPyPath.toStdString());
            return -1;
        }

        QString qsTemplate = strategyTemplate();
        file.write(qsTemplate.toUtf8());
        file.close();

        r_int32 id = nextID();
        SStrategyMeta meta;
        meta.m_nID          = id;
        meta.m_qsName       = name;
        meta.m_qsFilePath   = qsPyPath;
        meta.m_qsDescription = description;
        meta.m_qsGroup      = group.isEmpty() ? QStringLiteral("默认分组") : group;
        meta.m_eStatus      = STRATEGY_STOPPED;

        saveMeta(meta);
        m_mapStrategies.insert(id, meta);

        LOGI_OBJ("created strategy '{}' (ID {}) in group '{}'",
                     name.toStdString(), id, meta.m_qsGroup.toStdString());

        return id;
    }

    bool CStrategyManager::deleteStrategy(r_int32 id)
    {
        QMutexLocker locker(&m_mutex);

        QHash<r_int32, SStrategyMeta>::iterator it = m_mapStrategies.find(id);
        if (it == m_mapStrategies.end())
        {
            LOGW_OBJ("strategy {} not found", id);
            return false;
        }

        SStrategyMeta meta = it.value();

        if (QFile::exists(meta.m_qsFilePath))
        {
            QFile::remove(meta.m_qsFilePath);
        }

        QString qsMetaPath = SStrategyMeta::metaFilePath(meta.m_qsFilePath);
        if (QFile::exists(qsMetaPath))
        {
            QFile::remove(qsMetaPath);
        }

        m_mapStrategies.erase(it);

        LOGI_OBJ("deleted strategy {}", id);

        return true;
    }

    bool CStrategyManager::importStrategy(const QString& sourceFilePath, const QString& name)
    {
        QMutexLocker locker(&m_mutex);

        QString qsDir = strategyDir();
        tkc::ensureDir(qsDir);

        QString qsDestPath = QDir(qsDir).filePath(name + ".py");

        if (QFile::exists(qsDestPath))
        {
            QFile::remove(qsDestPath);
        }

        if (!QFile::copy(sourceFilePath, qsDestPath))
        {
            LOGE_OBJ("failed to copy '{}' to '{}'",
                          sourceFilePath.toStdString(), qsDestPath.toStdString());
            return false;
        }

        r_int32 id = nextID();
        SStrategyMeta meta;
        meta.m_nID        = id;
        meta.m_qsName     = name;
        meta.m_qsFilePath = qsDestPath;
        meta.m_eStatus    = STRATEGY_STOPPED;

        saveMeta(meta);
        m_mapStrategies.insert(id, meta);

        LOGI_OBJ("imported strategy '{}' (ID {})",
                     name.toStdString(), id);

        return true;
    }

    bool CStrategyManager::updateStrategy(r_int32 id, const SStrategyMeta& meta)
    {
        QMutexLocker locker(&m_mutex);

        QHash<r_int32, SStrategyMeta>::iterator it = m_mapStrategies.find(id);
        if (it == m_mapStrategies.end())
        {
            LOGW_OBJ("strategy {} not found", id);
            return false;
        }

        SStrategyMeta& existing = it.value();
        existing.m_qsName        = meta.m_qsName;
        existing.m_qsDescription = meta.m_qsDescription;
        existing.m_qsGroup       = meta.m_qsGroup;

        saveMeta(existing);
        return true;
    }

    QStringList CStrategyManager::getGroups() const
    {
        QMutexLocker locker(&m_mutex);
        QStringList groups;
        for (const auto& meta : m_mapStrategies)
        {
            if (!groups.contains(meta.m_qsGroup))
                groups.append(meta.m_qsGroup);
        }
        // 确保"默认分组"始终在列表中
        if (!groups.contains(QStringLiteral("默认分组")))
            groups.prepend(QStringLiteral("默认分组"));
        return groups;
    }

    bool CStrategyManager::moveStrategyToGroup(r_int32 id, const QString& group)
    {
        QMutexLocker locker(&m_mutex);

        QHash<r_int32, SStrategyMeta>::iterator it = m_mapStrategies.find(id);
        if (it == m_mapStrategies.end())
            return false;

        SStrategyMeta& meta = it.value();
        meta.m_qsGroup = group.isEmpty() ? QStringLiteral("默认分组") : group;
        saveMeta(meta);
        return true;
    }

    bool CStrategyManager::deleteGroup(const QString& group)
    {
        if (group == QStringLiteral("默认分组"))
            return false;  // 不能删除默认分组

        QMutexLocker locker(&m_mutex);
        bool bChanged = false;
        for (auto& meta : m_mapStrategies)
        {
            if (meta.m_qsGroup == group)
            {
                meta.m_qsGroup = QStringLiteral("默认分组");
                saveMeta(meta);
                bChanged = true;
            }
        }
        return bChanged;
    }

    SStrategyMeta CStrategyManager::getStrategy(r_int32 id) const
    {
        QMutexLocker locker(&m_mutex);

        QHash<r_int32, SStrategyMeta>::const_iterator it = m_mapStrategies.find(id);
        if (it != m_mapStrategies.end())
        {
            return it.value();
        }

        return SStrategyMeta();
    }

    QList<SStrategyMeta> CStrategyManager::getAllStrategies() const
    {
        QMutexLocker locker(&m_mutex);

        QList<SStrategyMeta> list;
        list.reserve(m_mapStrategies.size());

        QHash<r_int32, SStrategyMeta>::const_iterator it  = m_mapStrategies.constBegin();
        QHash<r_int32, SStrategyMeta>::const_iterator end = m_mapStrategies.constEnd();
        for (; it != end; ++it)
        {
            list.append(it.value());
        }

        return list;
    }

    SStrategyExecResult CStrategyManager::runStrategy(r_int32 id)
    {
        QMutexLocker locker(&m_mutex);

        SStrategyExecResult result;
        result.bSuccess = false;

        QHash<r_int32, SStrategyMeta>::iterator it = m_mapStrategies.find(id);
        if (it == m_mapStrategies.end())
        {
            result.qsErrorMessage = QString("Strategy %1 not found").arg(id);
            return result;
        }

        if (m_pEngine == NULL)
        {
            result.qsErrorMessage = QStringLiteral("No execution engine set");
            return result;
        }

        SStrategyMeta& meta = it.value();

        meta.m_eStatus    = STRATEGY_RUNNING;
        meta.m_qsLastError.clear();

        result = m_pEngine->execFile(meta.m_qsFilePath);

        meta.m_dtLastRun = QDateTime::currentDateTime();

        if (result.bSuccess)
        {
            meta.m_eStatus = STRATEGY_STOPPED;
        }
        else
        {
            meta.m_eStatus   = STRATEGY_ERROR;
            meta.m_qsLastError = result.qsErrorMessage;
        }

        saveMeta(meta);

        return result;
    }

    void CStrategyManager::stopStrategy(r_int32 id)
    {
        QMutexLocker locker(&m_mutex);

        QHash<r_int32, SStrategyMeta>::iterator it = m_mapStrategies.find(id);
        if (it == m_mapStrategies.end())
        {
            LOGW_OBJ("strategy {} not found", id);
            return;
        }

        if (m_pEngine != NULL)
        {
            m_pEngine->stop();
        }

        SStrategyMeta& meta = it.value();
        meta.m_eStatus = STRATEGY_STOPPED;
        saveMeta(meta);
    }

    void CStrategyManager::loadAll()
    {
        QMutexLocker locker(&m_mutex);

        m_mapStrategies.clear();
        m_nNextID = 1;

        QString qsDir = strategyDir();
        tkc::ensureDir(qsDir);

        QDir dir(qsDir);
        QStringList filters;
        filters << "*.py";
        QFileInfoList files = dir.entryInfoList(filters, QDir::Files);

        r_int32 nMaxID = 0;

        for (r_int32 i = 0; i < static_cast<r_int32>(files.size()); ++i)
        {
            const QFileInfo& fileInfo = files.at(i);
            QString qsPyPath   = fileInfo.absoluteFilePath();
            QString qsMetaPath = SStrategyMeta::metaFilePath(qsPyPath);

            SStrategyMeta meta;
            if (QFile::exists(qsMetaPath))
            {
                if (!loadMeta(meta, qsMetaPath))
                {
                    meta.m_nID        = 0;
                    meta.m_qsName     = fileInfo.completeBaseName();
                    meta.m_qsFilePath = qsPyPath;
                    meta.m_eStatus    = STRATEGY_STOPPED;
                }
            }
            else
            {
                meta.m_nID        = 0;
                meta.m_qsName     = fileInfo.completeBaseName();
                meta.m_qsFilePath = qsPyPath;
                meta.m_eStatus    = STRATEGY_STOPPED;
            }

            if (meta.m_nID <= 0)
            {
                meta.m_nID = ++nMaxID;
            }

            if (meta.m_nID > nMaxID)
            {
                nMaxID = meta.m_nID;
            }

            m_mapStrategies.insert(meta.m_nID, meta);
        }

        m_nNextID = nMaxID + 1;

        LOGI_OBJ("loaded {} strategies from '{}'",
                     m_mapStrategies.size(), qsDir.toStdString());
    }
}
