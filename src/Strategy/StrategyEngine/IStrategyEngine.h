#ifndef __TKC_STRATEGYENGINE_IStrategyEngine_H__
#define __TKC_STRATEGYENGINE_IStrategyEngine_H__

#pragma once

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
        virtual SStrategyExecResult execCode(const QString& code, const QString& filename) = 0;
        virtual SStrategyExecResult execFile(const QString& filePath) = 0;
        virtual void stop() = 0;
        virtual bool isRunning() const = 0;
        virtual void registerNativeModule() = 0;
        virtual QString pipInstall(const QString& packageName) = 0;
    };
}

#endif // __TKC_STRATEGYENGINE_IStrategyEngine_H__
