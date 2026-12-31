#include "stdafx.h"
#include "CStrategyManager.h"
#include <Env/CPathProvider.h>
#include <utils/Log/CLogCenter.h>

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
        tku::WriteLock wl(m_mutex);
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
        // 新格式: <策略目录>/strategy.json; 兼容旧格式
        QString qsMetaPath = meta.m_qsDirPath.isEmpty()
            ? SStrategyMeta::metaFilePath(meta.m_qsFilePath)
            : SStrategyMeta::strategyMetaPath(meta.m_qsDirPath);

        QJsonObject obj = meta.toJson();
        QJsonDocument doc(obj);

        QFile file(qsMetaPath);
        if (!file.open(QIODevice::WriteOnly))
        {
            LOGE_OBJ("failed to open meta file: {}", qsMetaPath.toStdString());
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
        tku::WriteLock wl(m_mutex);

        QString qsBaseDir = strategyDir();
        tkc::ensureDir(qsBaseDir);

        // 每个策略一个目录
        QString qsStrategyDir = QDir(qsBaseDir).filePath(name);
        if (QDir(qsStrategyDir).exists())
        {
            LOGE_OBJ("strategy directory already exists: {}", qsStrategyDir.toStdString());
            return -1;
        }
        if (!QDir().mkdir(qsStrategyDir))
        {
            LOGE_OBJ("failed to create strategy directory: {}", qsStrategyDir.toStdString());
            return -1;
        }

        // 主文件 main.py
        QString qsMainPy = QDir(qsStrategyDir).filePath("main.py");
        QFile file(qsMainPy);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            LOGE_OBJ("failed to create main.py: {}", qsMainPy.toStdString());
            return -1;
        }
        file.write(strategyTemplate().toUtf8());
        file.close();

        r_int32 id = nextID();
        SStrategyMeta meta;
        meta.m_nID          = id;
        meta.m_qsName       = name;
        meta.m_qsDirPath    = qsStrategyDir;
        meta.m_qsFilePath   = qsMainPy;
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
        tku::WriteLock wl(m_mutex);

        QHash<r_int32, SStrategyMeta>::iterator it = m_mapStrategies.find(id);
        if (it == m_mapStrategies.end())
        {
            LOGW_OBJ("strategy {} not found", id);
            return false;
        }

        SStrategyMeta meta = it.value();

        // 不允许删除正在运行的策略
        if (meta.m_eStatus == STRATEGY_RUNNING)
        {
            LOGW_OBJ("cannot delete strategy {} while running", id);
            return false;
        }

        // 删除整个策略目录 (新格式); 兼容旧格式 (单文件)
        if (!meta.m_qsDirPath.isEmpty() && QDir(meta.m_qsDirPath).exists())
        {
            QDir(meta.m_qsDirPath).removeRecursively();
        }
        else
        {
            if (QFile::exists(meta.m_qsFilePath))
                QFile::remove(meta.m_qsFilePath);
            QString qsMetaPath = SStrategyMeta::metaFilePath(meta.m_qsFilePath);
            if (QFile::exists(qsMetaPath))
                QFile::remove(qsMetaPath);
        }

        m_mapStrategies.erase(it);

        LOGI_OBJ("deleted strategy {}", id);

        return true;
    }

    bool CStrategyManager::importStrategy(const QString& sourceFilePath, const QString& name)
    {
        tku::WriteLock wl(m_mutex);

        QString qsBaseDir = strategyDir();
        tkc::ensureDir(qsBaseDir);

        // 创建策略目录
        QString qsStrategyDir = QDir(qsBaseDir).filePath(name);
        if (QDir(qsStrategyDir).exists())
        {
            // 检查是否属于已注册策略
            bool bRegistered = false;
            for (QHash<r_int32, SStrategyMeta>::const_iterator it = m_mapStrategies.constBegin();
                 it != m_mapStrategies.constEnd(); ++it)
            {
                if (it.value().m_qsDirPath == qsStrategyDir)
                {
                    bRegistered = true;
                    break;
                }
            }
            if (bRegistered)
            {
                LOGE_OBJ("strategy directory already registered: {}", qsStrategyDir.toStdString());
                return false;
            }
            QDir(qsStrategyDir).removeRecursively();
        }
        if (!QDir().mkdir(qsStrategyDir))
        {
            LOGE_OBJ("failed to create strategy directory: {}", qsStrategyDir.toStdString());
            return false;
        }

        // 复制源文件为 main.py
        QString qsMainPy = QDir(qsStrategyDir).filePath("main.py");
        if (!QFile::copy(sourceFilePath, qsMainPy))
        {
            LOGE_OBJ("failed to copy '{}' to '{}'",
                          sourceFilePath.toStdString(), qsMainPy.toStdString());
            return false;
        }

        r_int32 id = nextID();
        SStrategyMeta meta;
        meta.m_nID          = id;
        meta.m_qsName       = name;
        meta.m_qsDirPath    = qsStrategyDir;
        meta.m_qsFilePath   = qsMainPy;
        meta.m_qsDescription = QStringLiteral("");
        meta.m_qsGroup      = QStringLiteral("默认分组");
        meta.m_eStatus      = STRATEGY_STOPPED;

        saveMeta(meta);
        m_mapStrategies.insert(id, meta);

        LOGI_OBJ("imported strategy '{}' (ID {})",
                     name.toStdString(), id);

        return true;
    }

    bool CStrategyManager::updateStrategy(r_int32 id, const SStrategyMeta& meta)
    {
        tku::WriteLock wl(m_mutex);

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
        tku::ReadLock rl(m_mutex);
        QStringList groups;
        for (const SStrategyMeta& meta : m_mapStrategies)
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
        tku::WriteLock wl(m_mutex);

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

        tku::WriteLock wl(m_mutex);
        bool bChanged = false;
        for (SStrategyMeta& meta : m_mapStrategies)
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
        tku::ReadLock rl(m_mutex);

        QHash<r_int32, SStrategyMeta>::const_iterator it = m_mapStrategies.find(id);
        if (it != m_mapStrategies.end())
        {
            return it.value();
        }

        return SStrategyMeta();
    }

    QList<SStrategyMeta> CStrategyManager::getAllStrategies() const
    {
        tku::ReadLock rl(m_mutex);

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

    void CStrategyManager::runStrategyAsync(r_int32 id,
        boost::function<void(const SStrategyExecResult&)> callback)
    {
        SStrategyExecResult errorResult;
        errorResult.bSuccess = false;

        // Brief lock to get strategy meta and set status to RUNNING
        SStrategyMeta meta;
        QStringList extraPaths;
        {
            tku::WriteLock wl(m_mutex);

            QHash<r_int32, SStrategyMeta>::iterator it = m_mapStrategies.find(id);
            if (it == m_mapStrategies.end())
            {
                errorResult.qsErrorMessage = QString("Strategy %1 not found").arg(id);
                callback(errorResult);
                return;
            }

            if (m_pEngine == NULL)
            {
                errorResult.qsErrorMessage = QStringLiteral("No execution engine set");
                callback(errorResult);
                return;
            }

            SStrategyMeta& ref = it.value();
            ref.m_eStatus = STRATEGY_RUNNING;
            ref.m_qsLastError.clear();
            saveMeta(ref);

            meta = ref;
            extraPaths = ref.m_qsDirPath.isEmpty()
                ? QStringList()
                : QStringList() << ref.m_qsDirPath;
        }
        // Lock released — execution happens without holding the mutex

        // Execute async — no lock held during Python execution
        m_pEngine->execFileAsync(meta.m_qsFilePath, extraPaths,
            [this, id, callback](const SStrategyExecResult& result) {
                // Brief lock to update strategy status after execution
                {
                    tku::WriteLock wl(m_mutex);
                    QHash<r_int32, SStrategyMeta>::iterator it = m_mapStrategies.find(id);
                    if (it != m_mapStrategies.end())
                    {
                        SStrategyMeta& ref = it.value();
                        ref.m_dtLastRun = QDateTime::currentDateTime();

                        bool bKeyboardInterrupt = result.qsStderr.contains("KeyboardInterrupt", Qt::CaseInsensitive)
                            || result.qsErrorMessage.contains("Strategy stopped by user", Qt::CaseInsensitive);

                        if (result.bSuccess || bKeyboardInterrupt)
                        {
                            ref.m_eStatus = STRATEGY_STOPPED;
                            if (!result.bSuccess)
                                ref.m_qsLastError.clear();  // User-interrupted, not an error
                        }
                        else
                        {
                            ref.m_eStatus = STRATEGY_ERROR;
                            ref.m_qsLastError = result.qsErrorMessage;
                        }
                        saveMeta(ref);
                    }
                }
                callback(result);
            });
    }

    void CStrategyManager::stopStrategy(r_int32 id)
    {
        tku::WriteLock wl(m_mutex);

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
        tku::WriteLock wl(m_mutex);

        m_mapStrategies.clear();
        m_nNextID = 1;

        QString qsBaseDir = strategyDir();
        tkc::ensureDir(qsBaseDir);

        QDir baseDir(qsBaseDir);

        // 1. 自动迁移旧格式: .py 文件 → 目录/main.py
        QStringList pyFilters;
        pyFilters << "*.py";
        QFileInfoList oldFiles = baseDir.entryInfoList(pyFilters, QDir::Files);
        for (r_int32 i = 0; i < static_cast<r_int32>(oldFiles.size()); ++i)
        {
            const QFileInfo& fi = oldFiles.at(i);
            QString qsName = fi.completeBaseName();
            QString qsStrategyDir = QDir(qsBaseDir).filePath(qsName);

            if (!QDir(qsStrategyDir).exists())
            {
                QDir().mkdir(qsStrategyDir);

                // 移动 .py → main.py
                QString qsOldPy = fi.absoluteFilePath();
                QString qsNewPy = QDir(qsStrategyDir).filePath("main.py");
                QFile::rename(qsOldPy, qsNewPy);

                // 移动 .meta.json → strategy.json
                QString qsOldMeta = SStrategyMeta::metaFilePath(qsOldPy);
                if (QFile::exists(qsOldMeta))
                {
                    QString qsNewMeta = SStrategyMeta::strategyMetaPath(qsStrategyDir);
                    QFile::rename(qsOldMeta, qsNewMeta);
                }

                LOGI_OBJ("migrated strategy '{}' to directory format", qsName.toStdString());
            }
            else
            {
                // 目录已存在: 将孤立 .py 移入目录 (若目录内无 main.py 则作为 main.py, 否则保留原名)
                QString qsMainPy = QDir(qsStrategyDir).filePath("main.py");
                if (!QFile::exists(qsMainPy))
                {
                    QFile::rename(fi.absoluteFilePath(), qsMainPy);
                }
                else
                {
                    // 移入目录保留原文件名
                    QFile::rename(fi.absoluteFilePath(), QDir(qsStrategyDir).filePath(fi.fileName()));
                }
                LOGW_OBJ("orphan .py '{}' merged into existing directory", qsName.toStdString());

                // 清理孤立的 .meta.json
                QString qsOldMeta = SStrategyMeta::metaFilePath(fi.absoluteFilePath());
                if (QFile::exists(qsOldMeta))
                    QFile::remove(qsOldMeta);
            }
        }

        // 2. 扫描策略目录 (含 main.py 的子目录)
        QDir::Filters dirFilters = QDir::Dirs | QDir::NoDotAndDotDot;
        QFileInfoList dirs = baseDir.entryInfoList(dirFilters);

        r_int32 nMaxID = 0;

        for (r_int32 i = 0; i < static_cast<r_int32>(dirs.size()); ++i)
        {
            const QFileInfo& dirInfo = dirs.at(i);
            QString qsStrategyDir = dirInfo.absoluteFilePath();
            QString qsMainPy = QDir(qsStrategyDir).filePath("main.py");

            if (!QFile::exists(qsMainPy))
                continue;  // 不是策略目录

            QString qsMetaPath = SStrategyMeta::strategyMetaPath(qsStrategyDir);

            SStrategyMeta meta;
            if (QFile::exists(qsMetaPath))
            {
                if (!loadMeta(meta, qsMetaPath))
                {
                    meta.m_nID       = 0;
                    meta.m_qsName    = dirInfo.fileName();
                    meta.m_eStatus   = STRATEGY_STOPPED;
                }
            }
            else
            {
                meta.m_nID       = 0;
                meta.m_qsName    = dirInfo.fileName();
                meta.m_eStatus   = STRATEGY_STOPPED;
            }

            // 确保路径一致
            meta.m_qsDirPath  = qsStrategyDir;
            meta.m_qsFilePath = qsMainPy;

            if (meta.m_nID <= 0)
                meta.m_nID = ++nMaxID;
            if (meta.m_nID > nMaxID)
                nMaxID = meta.m_nID;

            m_mapStrategies.insert(meta.m_nID, meta);
        }

        m_nNextID = nMaxID + 1;

        LOGI_OBJ("loaded {} strategies from '{}'",
                     m_mapStrategies.size(), qsBaseDir.toStdString());
    }

    // ── 多文件策略: 文件管理 ──

    QStringList CStrategyManager::getStrategyFiles(r_int32 id) const
    {
        tku::ReadLock rl(m_mutex);

        QHash<r_int32, SStrategyMeta>::const_iterator it = m_mapStrategies.find(id);
        if (it == m_mapStrategies.end())
            return QStringList();

        const SStrategyMeta& meta = it.value();
        if (meta.m_qsDirPath.isEmpty())
            return QStringList() << QFileInfo(meta.m_qsFilePath).fileName();

        QDir dir(meta.m_qsDirPath);
        QStringList filters;
        filters << "*.py";
        QFileInfoList files = dir.entryInfoList(filters, QDir::Files);

        QStringList result;
        // main.py 排第一位 (仅当文件存在时)
        if (QFile::exists(QDir(meta.m_qsDirPath).filePath("main.py")))
            result << QStringLiteral("main.py");
        for (r_int32 i = 0; i < static_cast<r_int32>(files.size()); ++i)
        {
            QString qsName = files.at(i).fileName();
            if (qsName != QStringLiteral("main.py"))
                result << qsName;
        }

        return result;
    }

    bool CStrategyManager::createStrategyFile(r_int32 id, const QString& fileName)
    {
        tku::WriteLock wl(m_mutex);

        QHash<r_int32, SStrategyMeta>::iterator it = m_mapStrategies.find(id);
        if (it == m_mapStrategies.end())
            return false;

        SStrategyMeta& meta = it.value();
        if (meta.m_qsDirPath.isEmpty())
            return false;

        // 净化文件名: 仅允许字母/数字/下划线/连字符/点, 防止路径遍历
        QString qsCleanName = fileName;
        if (qsCleanName.contains('/') || qsCleanName.contains('\\') ||
            qsCleanName.contains("..") || qsCleanName.startsWith('.'))
        {
            LOGW_OBJ("rejected suspicious file name: {}", fileName.toStdString());
            return false;
        }

        QString qsPath = QDir(meta.m_qsDirPath).filePath(qsCleanName);
        // 二次验证: 确保最终路径仍在策略目录内
        if (!QDir::cleanPath(qsPath).startsWith(QDir::cleanPath(meta.m_qsDirPath)))
            return false;

        if (QFile::exists(qsPath))
            return false;

        QFile file(qsPath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
            return false;

        file.write("\n", 1);
        file.close();
        return true;
    }

    bool CStrategyManager::deleteStrategyFile(r_int32 id, const QString& fileName)
    {
        tku::WriteLock wl(m_mutex);

        QHash<r_int32, SStrategyMeta>::iterator it = m_mapStrategies.find(id);
        if (it == m_mapStrategies.end())
            return false;

        SStrategyMeta& meta = it.value();
        if (meta.m_qsDirPath.isEmpty())
            return false;

        // 不允许删除 main.py
        if (fileName == "main.py")
            return false;

        // 路径遍历防护 (与 createStrategyFile 一致)
        if (fileName.contains('/') || fileName.contains('\\') ||
            fileName.contains("..") || fileName.startsWith('.'))
            return false;

        QString qsPath = QDir(meta.m_qsDirPath).filePath(fileName);
        QString qsCleanPath = QDir::cleanPath(qsPath);
        if (!qsCleanPath.startsWith(QDir::cleanPath(meta.m_qsDirPath)))
            return false;

        return QFile::remove(qsCleanPath);
    }
}
