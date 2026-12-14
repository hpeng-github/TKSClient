#include "stdafx.h"
#include "CPythonEngine.h"
#include "CTksPythonModule.h"
#include <Env/CPathProvider.h>
#include <QtCore/qfileinfo.h>
#include <QtCore/qprocess.h>
#include <QtCore/qdir.h>

namespace tkc
{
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
        QMutexLocker locker(&m_mutex);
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

        m_bInitialized.store(true);
        return true;
    }

    void CPythonEngine::shutdown()
    {
        QMutexLocker locker(&m_mutex);

        if (!m_bInitialized.load())
        {
            return;
        }

        if (m_bRunning.load())
        {
            LOGW_OBJ("a script is still running, requesting stop");
            m_bStopRequested.store(true);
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

    SStrategyExecResult CPythonEngine::execCode(const QString& code, const QString& filename)
    {
        SStrategyExecResult result;
        result.bSuccess = false;
        result.qsErrorMessage = QString();
        result.qsStdout = QString();
        result.qsStderr = QString();

        QMutexLocker locker(&m_mutex);

        if (!m_bInitialized.load())
        {
            result.qsErrorMessage = QStringLiteral("Python engine is not initialized");
            return result;
        }

        m_bStopRequested.store(false);
        m_bRunning.store(true);

        // Acquire the GIL
        PyGILState_STATE gilState = PyGILState_Ensure();

        // Install output capture
        m_outputCapture.install();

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
        PyGILState_Release(gilState);

        m_bRunning.store(false);

        return result;
    }

    SStrategyExecResult CPythonEngine::execFile(const QString& filePath)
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

        return execCode(qsCode, qsFilename);
    }

    void CPythonEngine::stop()
    {
        m_bStopRequested.store(true);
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
}
