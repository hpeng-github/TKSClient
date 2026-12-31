#ifndef __TKC_STRATEGYENGINE_CStrategyMeta_H__
#define __TKC_STRATEGYENGINE_CStrategyMeta_H__

#include "IStrategyEngine.h"

namespace tkc
{
    struct DLL_TRANS_STRATEGYENGINE SStrategyMeta
    {
        r_int32         m_nID;
        QString         m_qsName;
        QString         m_qsDirPath;         // 策略目录路径 (多文件策略)
        QString         m_qsFilePath;        // 主文件路径 (main.py)
        QString         m_qsDescription;
        QString         m_qsGroup;           // 策略分组（默认 "默认分组"）
        EStrategyStatus m_eStatus;
        QDateTime       m_dtLastRun;
        QString         m_qsLastError;

        SStrategyMeta();

        QJsonObject toJson() const;
        static SStrategyMeta fromJson(const QJsonObject& obj);

        // 旧格式: <name>.meta.json 与 .py 同级 (兼容迁移)
        static QString metaFilePath(const QString& pyFilePath);
        // 新格式: <dir>/strategy.json
        static QString strategyMetaPath(const QString& dirPath);
    };
}

#endif // __TKC_STRATEGYENGINE_CStrategyMeta_H__
