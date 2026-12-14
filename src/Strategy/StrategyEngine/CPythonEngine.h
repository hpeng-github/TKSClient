#ifndef __TKC_STRATEGYENGINE_CPythonEngine_H__
#define __TKC_STRATEGYENGINE_CPythonEngine_H__

#pragma once

#include "IStrategyEngine.h"
#include "CPythonOutputCapture.h"

#include <QMutex>
#include <atomic>

namespace tkc
{
    class DLL_TRANS_STRATEGYENGINE CPythonEngine : public IStrategyEngine
    {
    public:
        CPythonEngine();
        ~CPythonEngine() override;

        CPythonEngine(const CPythonEngine&) = delete;
        CPythonEngine& operator=(const CPythonEngine&) = delete;

        bool initialize() override;
        void shutdown() override;
        SStrategyExecResult execCode(const QString& code, const QString& filename) override;
        SStrategyExecResult execFile(const QString& filePath) override;
        void stop() override;
        bool isRunning() const override;
        void registerNativeModule() override;
        QString pipInstall(const QString& packageName) override;

    private:
        QMutex              m_mutex;
        std::atomic<bool>   m_bInitialized;
        std::atomic<bool>   m_bRunning;
        std::atomic<bool>   m_bStopRequested;
        CPythonOutputCapture m_outputCapture;
    };
}

#endif // __TKC_STRATEGYENGINE_CPythonEngine_H__
