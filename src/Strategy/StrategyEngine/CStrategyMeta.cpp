#include "stdafx.h"
#include "CStrategyMeta.h"

namespace tkc
{
    SStrategyMeta::SStrategyMeta()
        : m_nID(0)
        , m_qsName()
        , m_qsDirPath()
        , m_qsFilePath()
        , m_qsDescription()
        , m_qsGroup(QStringLiteral("默认分组"))
        , m_eStatus(STRATEGY_STOPPED)
        , m_dtLastRun()
        , m_qsLastError()
    {
    }

    QJsonObject SStrategyMeta::toJson() const
    {
        QJsonObject obj;
        obj["id"]          = static_cast<r_int32>(m_nID);
        obj["name"]        = m_qsName;
        obj["dirPath"]     = m_qsDirPath;
        obj["filePath"]    = m_qsFilePath;
        obj["description"] = m_qsDescription;
        obj["group"]       = m_qsGroup;
        obj["status"]      = static_cast<r_int32>(m_eStatus);
        obj["lastRun"]     = m_dtLastRun.toString(Qt::ISODate);
        obj["lastError"]   = m_qsLastError;
        return obj;
    }

    SStrategyMeta SStrategyMeta::fromJson(const QJsonObject& obj)
    {
        SStrategyMeta meta;
        meta.m_nID          = static_cast<r_int32>(obj["id"].toInt());
        meta.m_qsName       = obj["name"].toString();
        meta.m_qsDirPath    = obj.value("dirPath").toString();
        meta.m_qsFilePath   = obj["filePath"].toString();
        meta.m_qsDescription = obj["description"].toString();
        meta.m_qsGroup      = obj.value("group").toString(QStringLiteral("默认分组"));
        meta.m_eStatus      = static_cast<EStrategyStatus>(obj["status"].toInt());
        meta.m_dtLastRun    = QDateTime::fromString(obj["lastRun"].toString(), Qt::ISODate);
        meta.m_qsLastError  = obj["lastError"].toString();
        return meta;
    }

    QString SStrategyMeta::metaFilePath(const QString& pyFilePath)
    {
        QFileInfo fileInfo(pyFilePath);
        QString qsDir       = fileInfo.absolutePath();
        QString qsBaseName  = fileInfo.completeBaseName();
        return QDir(qsDir).filePath(qsBaseName + ".meta.json");
    }

    QString SStrategyMeta::strategyMetaPath(const QString& dirPath)
    {
        return QDir(dirPath).filePath("strategy.json");
    }
}
