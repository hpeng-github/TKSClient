#ifndef __TKC_STRATEGYENGINE_CPythonEngine_H__
#define __TKC_STRATEGYENGINE_CPythonEngine_H__

#include "IStrategyEngine.h"
#include "CPythonOutputCapture.h"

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
        SStrategyExecResult execCode(const QString& code, const QString& filename,
            const QStringList& extraPaths = QStringList()) override;
        SStrategyExecResult execFile(const QString& filePath,
            const QStringList& extraPaths = QStringList()) override;
        void stop() override;
        bool isRunning() const override;
        void registerNativeModule() override;
        QString pipInstall(const QString& packageName) override;

        // ── 异步执行 ──
        void execCodeAsync(const QString& code, const QString& filename,
            const QStringList& extraPaths,
            boost::function<void(const SStrategyExecResult&)> callback) override;
        void execFileAsync(const QString& filePath,
            const QStringList& extraPaths,
            boost::function<void(const SStrategyExecResult&)> callback) override;
        void pipInstallAsync(const QString& packageName,
            boost::function<void(const QString&)> callback) override;

    private:
        tku::RWMutex             m_mutex;
        std::atomic<bool>   m_bInitialized;
        std::atomic<bool>   m_bRunning;
        std::atomic<bool>   m_bStopRequested;
        CPythonOutputCapture m_outputCapture;
        std::thread         m_execThread;
        std::thread         m_pipThread;

        // 内部执行 (不检查状态, 由 execCode/execCodeAsync 设置状态后调用)
        SStrategyExecResult execCodeInternal(const QString& code, const QString& filename,
            const QStringList& extraPaths);
    };
}

#endif // __TKC_STRATEGYENGINE_CPythonEngine_H__
