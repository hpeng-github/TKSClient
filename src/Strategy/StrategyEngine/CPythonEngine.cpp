#include "stdafx.h"
#include "CPythonEngine.h"
#include "CTksPythonModule.h"
#include <Env/CPathProvider.h>
#include <utils/Log/CLogCenter.h>

namespace tkc
{
    // Pending-call callback: raises KeyboardInterrupt in the running Python code.
    // Called by the Python eval loop between bytecodes (with GIL held).
    static r_int32 tks_stopCallback(void* /*arg*/)
    {
        PyErr_SetString(PyExc_KeyboardInterrupt, "Strategy stopped by user");
        return -1;  // -1 = exception was set
    }

    CPythonEngine::CPythonEngine()
        : m_mutex()
        , m_bInitialized(false)
        , m_bRunning(false)
        , m_bStopRequested(false)
        , m_outputCapture()
    {
    }

    CPythonEngine::~CPythonEngine()
    {
        shutdown();
    }

    bool CPythonEngine::initialize()
    {
        tku::WriteLock wl(m_mutex);
        if (m_bInitialized.load())
        {
            LOGW_OBJ("already initialized");
            return true;
        }

        // PyImport_AppendInittab 必须在 Py_Initialize 之前调用
        registerNativeModule();

        // 设置 Python home 和模块搜索路径
        QString qsHome = tkc::pythonRuntimeDir();
        QDir dir(qsHome);
        if (!dir.exists())
        {
            LOGE_OBJ("python dir not found: {}", qsHome.toStdString());
            return false;
        }

        // Windows 上 QString 内部是 UTF-16, 直接当 wchar_t* 用
        Py_SetPythonHome((wchar_t*)qsHome.utf16());

        // python312.dll 在 exe 目录, 需显式指定 stdlib 路径
        QStringList paths;
        paths << dir.filePath("python312.zip")
              << dir.filePath("Lib/site-packages")
              << qsHome;
        QString qsPath = paths.join(QDir::listSeparator());
        Py_SetPath((wchar_t*)qsPath.utf16());

        LOGI_OBJ("home={}, path={}", qsHome.toStdString(), qsPath.toStdString());

        Py_Initialize();
        if (!Py_IsInitialized())
        {
            LOGE_OBJ("Py_Initialize failed");
            return false;
        }

        // 验证 tks 模块
        PyObject* pMod = PyImport_ImportModule("tks");
        if (pMod)
        {
            Py_DECREF(pMod);
            LOGI_OBJ("tks module OK");
        }
        else
        {
            PyErr_Clear();
            LOGW_OBJ("tks module import failed (non-fatal)");
        }

        // Release the GIL so worker threads can acquire it for async execution.
        // After Py_Initialize() the calling thread holds the GIL; without this
        // release, execCodeAsync's worker thread would deadlock on PyGILState_Ensure.
        PyEval_SaveThread();

        m_bInitialized.store(true);
        return true;
    }

    void CPythonEngine::shutdown()
    {
        // Stop any running script and wait for the worker thread to finish.
        // This must happen BEFORE acquiring m_mutex / finalizing the interpreter,
        // otherwise Py_FinalizeEx would crash while Python code is still running.
        if (m_bRunning.load())
        {
            LOGW_OBJ("a script is still running, requesting stop");
            stop();
        }

        if (m_execThread.joinable())
        {
            m_execThread.join();
        }

        if (m_pipThread.joinable())
        {
            m_pipThread.join();
        }

        tku::WriteLock wl(m_mutex);

        if (!m_bInitialized.load())
        {
            return;
        }

        // Acquire the GIL before finalization; Py_FinalizeEx destroys it
        PyGILState_STATE gilState = PyGILState_Ensure();
        (void)gilState;

        r_int32 nResult = Py_FinalizeEx();
        if (nResult != 0)
        {
            LOGW_OBJ("Py_FinalizeEx returned {}", nResult);
        }

        m_bInitialized.store(false);
        m_bRunning.store(false);
        m_bStopRequested.store(false);

        LOGI_OBJ("Python engine shut down");
    }

    SStrategyExecResult CPythonEngine::execCode(const QString& code, const QString& filename,
        const QStringList& extraPaths)
    {
        SStrategyExecResult result;
        result.bSuccess = false;

        if (!m_bInitialized.load())
        {
            result.qsErrorMessage = QStringLiteral("Python engine is not initialized");
            return result;
        }

        if (m_bRunning.load())
        {
            result.qsErrorMessage = QStringLiteral("Another execution is already running");
            return result;
        }

        m_bStopRequested.store(false);
        m_bRunning.store(true);

        result = execCodeInternal(code, filename, extraPaths);

        m_bRunning.store(false);
        return result;
    }

    void CPythonEngine::execCodeAsync(const QString& code, const QString& filename,
        const QStringList& extraPaths,
        boost::function<void(const SStrategyExecResult&)> callback)
    {
        SStrategyExecResult errorResult;
        errorResult.bSuccess = false;

        if (!m_bInitialized.load())
        {
            errorResult.qsErrorMessage = QStringLiteral("Python engine is not initialized");
            callback(errorResult);
            return;
        }

        if (m_bRunning.load())
        {
            errorResult.qsErrorMessage = QStringLiteral("Another execution is already running");
            callback(errorResult);
            return;
        }

        m_bStopRequested.store(false);
        m_bRunning.store(true);

        // Join any previous worker thread before starting a new one
        if (m_execThread.joinable())
        {
            m_execThread.join();
        }

        m_execThread = std::thread([this, code, filename, extraPaths, callback]() {
            SStrategyExecResult result = execCodeInternal(code, filename, extraPaths);
            m_bRunning.store(false);
            callback(result);
        });
    }

    SStrategyExecResult CPythonEngine::execCodeInternal(const QString& code,
        const QString& filename, const QStringList& extraPaths)
    {
        SStrategyExecResult result;
        result.bSuccess = false;
        result.qsErrorMessage = QString();
        result.qsStdout = QString();
        result.qsStderr = QString();

        // Acquire the GIL
        PyGILState_STATE gilState = PyGILState_Ensure();

        // Flush stale pending calls from any previous stop() requests.
        // If a stale stop callback fires here, it sets KeyboardInterrupt;
        // we clear it so the current execution is not affected.
        Py_MakePendingCalls();
        if (PyErr_ExceptionMatches(PyExc_KeyboardInterrupt))
            PyErr_Clear();

        // Install output capture
        m_outputCapture.install();

        // 将策略目录加入 sys.path, 使 import 生效 (执行后恢复, 避免泄漏)
        Py_ssize_t nOrigPathLen = 0;
        if (!extraPaths.isEmpty())
        {
            PyObject* pSysPath = PySys_GetObject("path");
            nOrigPathLen = PyList_Size(pSysPath);
            for (r_int32 i = 0; i < extraPaths.size(); ++i)
            {
                QByteArray baPath = extraPaths.at(i).toUtf8();
                PyObject* pPath = PyUnicode_FromString(baPath.constData());
                if (pPath != NULL)
                {
                    PyList_Insert(pSysPath, 0, pPath);
                    Py_DECREF(pPath);
                }
            }
        }

        // Get __main__ globals dict
        PyObject* pMainModule = PyImport_AddModule("__main__");
        PyObject* pGlobals = PyModule_GetDict(pMainModule);
        PyObject* pLocals = pGlobals;

        // Set __file__ so tracebacks reference the correct filename
        if (!filename.isEmpty())
        {
            QByteArray baFile = filename.toUtf8();
            PyObject* pFile = PyUnicode_FromString(baFile.constData());
            if (pFile != NULL)
            {
                PyDict_SetItemString(pGlobals, "__file__", pFile);
                Py_DECREF(pFile);
            }
        }

        // Run the code string with Py_file_input (accepts statements)
        QByteArray baCode = code.toUtf8();
        PyObject* pResult = PyRun_String(
            baCode.constData(),
            Py_file_input,
            pGlobals,
            pLocals
        );

        if (pResult != NULL)
        {
            Py_DECREF(pResult);
            result.bSuccess = true;
        }
        else
        {
            // Fetch the exception
            PyObject* pType = NULL;
            PyObject* pValue = NULL;
            PyObject* pTraceback = NULL;
            PyErr_Fetch(&pType, &pValue, &pTraceback);

            // Extract a human-readable error message from the exception value
            QString qsError;
            if (pValue != NULL)
            {
                PyObject* pStr = PyObject_Str(pValue);
                if (pStr != NULL)
                {
                    const char* pszError = PyUnicode_AsUTF8(pStr);
                    if (pszError != NULL)
                    {
                        qsError = QString::fromUtf8(pszError);
                    }
                    Py_DECREF(pStr);
                }
            }

            // Restore and print so the full traceback is captured in stderr
            PyErr_Restore(pType, pValue, pTraceback);
            PyErr_Print();

            if (qsError.isEmpty())
            {
                result.qsErrorMessage = QString("Execution failed in '%1'").arg(filename);
            }
            else
            {
                result.qsErrorMessage = QString("%1: %2").arg(filename, qsError);
            }
        }

        // Collect captured output
        result.qsStdout = m_outputCapture.takeStdout();
        result.qsStderr = m_outputCapture.takeStderr();

        // Uninstall output capture
        m_outputCapture.uninstall();

        // Release the GIL
        // 恢复 sys.path 原始长度 (移除插入的 extraPaths, 避免泄漏)
        if (nOrigPathLen > 0)
        {
            PyObject* pSysPath = PySys_GetObject("path");
            Py_ssize_t nCurLen = PyList_Size(pSysPath);
            Py_ssize_t nInserted = nCurLen - nOrigPathLen;
            if (nInserted > 0)
                PyList_SetSlice(pSysPath, 0, nInserted, NULL);
        }

        PyGILState_Release(gilState);

        return result;
    }

    SStrategyExecResult CPythonEngine::execFile(const QString& filePath,
        const QStringList& extraPaths)
    {
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            SStrategyExecResult result;
            result.bSuccess = false;
            result.qsErrorMessage = QString("Failed to open file: %1").arg(filePath);
            return result;
        }

        QString qsCode = QString::fromUtf8(file.readAll());
        file.close();

        QFileInfo fileInfo(filePath);
        QString qsFilename = fileInfo.fileName();

        return execCode(qsCode, qsFilename, extraPaths);
    }

    void CPythonEngine::execFileAsync(const QString& filePath,
        const QStringList& extraPaths,
        boost::function<void(const SStrategyExecResult&)> callback)
    {
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            SStrategyExecResult result;
            result.bSuccess = false;
            result.qsErrorMessage = QString("Failed to open file: %1").arg(filePath);
            callback(result);
            return;
        }

        QString qsCode = QString::fromUtf8(file.readAll());
        file.close();

        QFileInfo fileInfo(filePath);
        QString qsFilename = fileInfo.fileName();

        execCodeAsync(qsCode, qsFilename, extraPaths, callback);
    }

    void CPythonEngine::stop()
    {
        m_bStopRequested.store(true);
        // Py_AddPendingCall is thread-safe and does not require the GIL.
        // The callback will be executed by the eval loop in whichever thread
        // is currently running Python code (our worker thread).
        if (m_bRunning.load())
        {
            Py_AddPendingCall(tks_stopCallback, nullptr);
        }
        LOGI_OBJ("stop requested");
    }

    bool CPythonEngine::isRunning() const
    {
        return m_bRunning.load();
    }

    void CPythonEngine::registerNativeModule()
    {
        CTksPythonModule::registerModule();
    }

    QString CPythonEngine::pipInstall(const QString& packageName)
    {
        QString qsPythonDir = tkc::pythonRuntimeDir();
        QString qsPythonExe = qsPythonDir + QDir::separator() + "python.exe";

        // 检查并修复 python312._pth 文件 (BOM 或缺少 Lib 路径会导致 encodings 模块找不到)
        QString qsPthFile = qsPythonDir + QDir::separator() + "python312._pth";
        QFile pthFile(qsPthFile);
        if (pthFile.exists())
        {
            pthFile.open(QIODevice::ReadOnly);
            QByteArray baContent = pthFile.readAll();
            pthFile.close();
            // 检测 BOM 或缺少 Lib 路径
            bool bHasBOM = baContent.startsWith("\xEF\xBB\xBF");
            QString qsContent = QString::fromUtf8(baContent);
            bool bMissingLib = !qsContent.contains("Lib", Qt::CaseSensitive);
            if (bHasBOM || bMissingLib)
            {
                pthFile.open(QIODevice::WriteOnly | QIODevice::Truncate);
                pthFile.write("Lib\r\nDLLs\r\npython312.zip\r\n.\r\n\r\nimport site\r\n");
                pthFile.close();
            }
        }

        QProcess process;
        process.setWorkingDirectory(qsPythonDir);

        // 清除机器上的 Python 环境变量, 确保只使用嵌入式 Python
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.remove("PYTHONHOME");
        env.remove("PYTHONPATH");
        env.remove("PYTHONSTARTUP");
        env.insert("PYTHONHOME", qsPythonDir);
        process.setProcessEnvironment(env);

        process.start(qsPythonExe, QStringList() << "-m" << "pip" << "install" << packageName);
        if (!process.waitForStarted(10000))
        {
            return QString(">> 无法启动 pip: %1").arg(qsPythonExe);
        }
        process.waitForFinished(120000);  // 2 min timeout

        QString qsOutput = QString::fromUtf8(process.readAllStandardOutput());
        QString qsErrors = QString::fromUtf8(process.readAllStandardError());

        QString qsResult;
        if (!qsOutput.isEmpty())
            qsResult += qsOutput;
        if (!qsErrors.isEmpty())
            qsResult += qsErrors;
        if (qsResult.isEmpty())
            qsResult = QString(">> pip install %1 完成 (无输出)").arg(packageName);

        return qsResult;
    }

    void CPythonEngine::pipInstallAsync(const QString& packageName,
        boost::function<void(const QString&)> callback)
    {
        if (m_pipThread.joinable())
        {
            m_pipThread.join();
        }

        m_pipThread = std::thread([this, packageName, callback]() {
            QString qsResult = pipInstall(packageName);
            callback(qsResult);
        });
    }
}
