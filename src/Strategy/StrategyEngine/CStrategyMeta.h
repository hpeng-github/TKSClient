#ifndef __TKC_STRATEGYENGINE_CStrategyMeta_H__
#define __TKC_STRATEGYENGINE_CStrategyMeta_H__

#pragma once

#include "IStrategyEngine.h"

namespace tkc
{
    struct DLL_TRANS_STRATEGYENGINE SStrategyMeta
    {
        r_int32         m_nID;
        QString         m_qsName;
        QString         m_qsFilePath;
        QString         m_qsDescription;
        QString         m_qsGroup;           // 策略分组（默认 "默认分组"）
        EStrategyStatus m_eStatus;
        QDateTime       m_dtLastRun;
        QString         m_qsLastError;

        SStrategyMeta();

        QJsonObject toJson() const;
        static SStrategyMeta fromJson(const QJsonObject& obj);

        static QString metaFilePath(const QString& pyFilePath);
    };
}

#endif // __TKC_STRATEGYENGINE_CStrategyMeta_H__
