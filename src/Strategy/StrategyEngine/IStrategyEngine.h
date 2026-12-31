#ifndef __TKC_STRATEGYENGINE_IStrategyEngine_H__
#define __TKC_STRATEGYENGINE_IStrategyEngine_H__

#include "StrategyEngineCommon.h"
#include <boost/function.hpp>

namespace tkc
{
    enum EStrategyStatus
    {
        STRATEGY_STOPPED = 0,
        STRATEGY_RUNNING = 1,
        STRATEGY_ERROR   = 2
    };

    struct SStrategyExecResult
    {
        bool    bSuccess;
        QString qsErrorMessage;
        QString qsStdout;
        QString qsStderr;
    };

    class DLL_TRANS_STRATEGYENGINE IStrategyEngine
    {
    public:
        virtual ~IStrategyEngine() {}

        virtual bool initialize() = 0;
        virtual void shutdown() = 0;
        virtual SStrategyExecResult execCode(const QString& code, const QString& filename,
            const QStringList& extraPaths = QStringList()) = 0;
        virtual SStrategyExecResult execFile(const QString& filePath,
            const QStringList& extraPaths = QStringList()) = 0;
        virtual void stop() = 0;
        virtual bool isRunning() const = 0;
        virtual void registerNativeModule() = 0;
        virtual QString pipInstall(const QString& packageName) = 0;

        // ── 异步执行 (不阻塞 UI 线程) ──
        // callback 在工作线程中被调用, 调用方需自行 marshal 回 UI 线程
        virtual void execCodeAsync(const QString& code, const QString& filename,
            const QStringList& extraPaths,
            boost::function<void(const SStrategyExecResult&)> callback) = 0;
        virtual void execFileAsync(const QString& filePath,
            const QStringList& extraPaths,
            boost::function<void(const SStrategyExecResult&)> callback) = 0;
        virtual void pipInstallAsync(const QString& packageName,
            boost::function<void(const QString&)> callback) = 0;
    };
}

#endif // __TKC_STRATEGYENGINE_IStrategyEngine_H__
