#ifndef __TKC_STRATEGYENGINE_CStrategyManager_H__
#define __TKC_STRATEGYENGINE_CStrategyManager_H__

#pragma once

#include "IStrategyEngine.h"
#include "CStrategyMeta.h"

#include <QHash>
#include <QList>
#include <QMutex>

namespace tkc
{
    class DLL_TRANS_STRATEGYENGINE CStrategyManager
    {
    public:
        CStrategyManager();
        ~CStrategyManager();

        CStrategyManager(const CStrategyManager&) = delete;
        CStrategyManager& operator=(const CStrategyManager&) = delete;

        void setEngine(IStrategyEngine* pEngine);

        r_int32 createStrategy(const QString& name, const QString& description);
        r_int32 createStrategy(const QString& name, const QString& description, const QString& group);
        bool deleteStrategy(r_int32 id);
        bool importStrategy(const QString& sourceFilePath, const QString& name);
        bool updateStrategy(r_int32 id, const SStrategyMeta& meta);
        SStrategyMeta getStrategy(r_int32 id) const;
        QList<SStrategyMeta> getAllStrategies() const;

        // ── 分组管理 ──
        QStringList getGroups() const;                       // 获取所有分组名
        bool moveStrategyToGroup(r_int32 id, const QString& group);  // 移动策略到分组
        bool deleteGroup(const QString& group);              // 删除分组（策略移到"默认分组"）

        SStrategyExecResult runStrategy(r_int32 id);
        void stopStrategy(r_int32 id);
        QString strategyDir() const;
        void loadAll();

    private:
        QHash<r_int32, SStrategyMeta> m_mapStrategies;
        r_int32                       m_nNextID;
        IStrategyEngine*              m_pEngine;
        mutable QMutex                m_mutex;

        QString strategyTemplate() const;
        r_int32 nextID();
        bool saveMeta(const SStrategyMeta& meta) const;
        bool loadMeta(SStrategyMeta& meta, const QString& metaPath) const;
    };
}

#endif // __TKC_STRATEGYENGINE_CStrategyManager_H__
