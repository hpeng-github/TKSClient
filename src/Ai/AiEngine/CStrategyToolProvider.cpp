#include "CStrategyToolProvider.h"
#include "Strategy/StrategyEngine/IStrategyEngine.h"
#include "Env/CPathProvider.h"
#include <utils/Log/CLogCenter.h>

namespace tkc
{
    namespace
    {
        QString jsonToString(const QJsonObject& jsonObj)
        {
            QJsonDocument jsonDoc(jsonObj);
            return QString::fromUtf8(jsonDoc.toJson(QJsonDocument::Compact));
        }
    }

    CStrategyToolProvider::CStrategyToolProvider()
        : m_pEngine(nullptr)
    {

    }

    CStrategyToolProvider::~CStrategyToolProvider()
    {
        shutdown();
    }

    QString CStrategyToolProvider::providerName() const
    {
        return QStringLiteral("CStrategyToolProvider");
    }

    bool CStrategyToolProvider::initialize()
    {
        m_qsStrategyDir = tkc::strategyDir();
        tkc::ensureDir(m_qsStrategyDir);
        buildToolDefinitions();
        LOGI("[AI Tool] StrategyToolProvider initialized, dir='{}'",
             m_qsStrategyDir.toStdString());
        return true;
    }

    void CStrategyToolProvider::shutdown()
    {
        // 不释放 m_pEngine, 引擎由外部管理
        m_pEngine = nullptr;
    }

    void CStrategyToolProvider::setStrategyEngine(IStrategyEngine* pEngine)
    {
        m_pEngine = pEngine;
        if (pEngine)
        {
            LOGI("[AI Tool] StrategyToolProvider: engine set");
        }
    }

    std::vector<SAiToolDef> CStrategyToolProvider::getToolDefinitions() const
    {
        return m_vToolDefs;
    }

    SAiToolResult CStrategyToolProvider::executeTool(
        const QString& qsToolName,
        const QJsonObject& jsonArgs)
    {
        if (qsToolName == QStringLiteral("list_strategies"))
        {
            return toolListStrategies();
        }
        else if (qsToolName == QStringLiteral("get_strategy_code"))
        {
            return toolGetStrategyCode(jsonArgs);
        }
        else if (qsToolName == QStringLiteral("save_strategy"))
        {
            return toolSaveStrategy(jsonArgs);
        }
        else if (qsToolName == QStringLiteral("run_strategy_code"))
        {
            return toolRunStrategyCode(jsonArgs);
        }
        else if (qsToolName == QStringLiteral("stop_strategy"))
        {
            return toolStopStrategy();
        }

        SAiToolResult sResult;
        sResult.m_bSuccess = false;
        sResult.m_qsError = QStringLiteral("Unknown strategy tool: %1").arg(qsToolName);
        return sResult;
    }

    // === 工具定义构建 ===

    void CStrategyToolProvider::buildToolDefinitions()
    {
        m_vToolDefs.clear();

        // 1. list_strategies
        {
            SAiToolDef sDef;
            sDef.m_qsName = QStringLiteral("list_strategies");
            sDef.m_qsDescription = QStringLiteral(
                "List all saved strategy files in the strategy directory. "
                "Returns an array of strategy names with file sizes.");
            sDef.m_qsCategory = QStringLiteral("strategy");
            sDef.m_nSafety = AI_SAFETY_READONLY;
            m_vToolDefs.push_back(sDef);
        }

        // 2. get_strategy_code
        {
            SAiToolDef sDef;
            sDef.m_qsName = QStringLiteral("get_strategy_code");
            sDef.m_qsDescription = QStringLiteral(
                "Read the Python source code of an existing strategy by name.");
            sDef.m_qsCategory = QStringLiteral("strategy");
            sDef.m_nSafety = AI_SAFETY_READONLY;

            SAiToolParam sParam;
            sParam.m_qsName = QStringLiteral("name");
            sParam.m_qsDescription = QStringLiteral("Strategy name (without .py extension)");
            sParam.m_nType = AI_PARAM_STRING;
            sParam.m_bRequired = true;
            sDef.m_vParams.push_back(sParam);

            m_vToolDefs.push_back(sDef);
        }

        // 3. save_strategy
        {
            SAiToolDef sDef;
            sDef.m_qsName = QStringLiteral("save_strategy");
            sDef.m_qsDescription = QStringLiteral(
                "Save Python strategy code to a .py file in the strategy directory. "
                "TKS strategy framework: import tks, on_init(), on_tick(). "
                "Example: import tks\\n"
                "def on_init():\\n    tks.log('init')\\n"
                "def on_tick():\\n    pass\\n"
                "if __name__ == '__main__':\\n    on_init()");
            sDef.m_qsCategory = QStringLiteral("strategy");
            sDef.m_nSafety = AI_SAFETY_SYSTEM;  // 写文件需用户审批

            SAiToolParam sParamName;
            sParamName.m_qsName = QStringLiteral("name");
            sParamName.m_qsDescription = QStringLiteral("Strategy name (without .py extension)");
            sParamName.m_nType = AI_PARAM_STRING;
            sParamName.m_bRequired = true;
            sDef.m_vParams.push_back(sParamName);

            SAiToolParam sParamCode;
            sParamCode.m_qsName = QStringLiteral("code");
            sParamCode.m_qsDescription = QStringLiteral("Complete Python strategy source code");
            sParamCode.m_nType = AI_PARAM_STRING;
            sParamCode.m_bRequired = true;
            sDef.m_vParams.push_back(sParamCode);

            SAiToolParam sParamDesc;
            sParamDesc.m_qsName = QStringLiteral("description");
            sParamDesc.m_qsDescription = QStringLiteral("Optional strategy description");
            sParamDesc.m_nType = AI_PARAM_STRING;
            sParamDesc.m_bRequired = false;
            sDef.m_vParams.push_back(sParamDesc);

            m_vToolDefs.push_back(sDef);
        }

        // 4. run_strategy_code
        {
            SAiToolDef sDef;
            sDef.m_qsName = QStringLiteral("run_strategy_code");
            sDef.m_qsDescription = QStringLiteral(
                "Execute Python code in the TKS strategy engine and return stdout/stderr. "
                "Use this to test strategy code before saving. "
                "The 'import tks' module is available with functions: "
                "tks.log(msg), tks.get_price(code).");
            sDef.m_qsCategory = QStringLiteral("strategy");
            sDef.m_nSafety = AI_SAFETY_SYSTEM;  // 执行代码需用户审批

            SAiToolParam sParam;
            sParam.m_qsName = QStringLiteral("code");
            sParam.m_qsDescription = QStringLiteral("Python code to execute");
            sParam.m_nType = AI_PARAM_STRING;
            sParam.m_bRequired = true;
            sDef.m_vParams.push_back(sParam);

            m_vToolDefs.push_back(sDef);
        }

        // 5. stop_strategy
        {
            SAiToolDef sDef;
            sDef.m_qsName = QStringLiteral("stop_strategy");
            sDef.m_qsDescription = QStringLiteral(
                "Stop the currently running strategy execution.");
            sDef.m_qsCategory = QStringLiteral("strategy");
            sDef.m_nSafety = AI_SAFETY_SYSTEM;  // 停止策略需用户审批
            m_vToolDefs.push_back(sDef);
        }
    }

    // === 工具实现 ===

    SAiToolResult CStrategyToolProvider::toolListStrategies()
    {
        SAiToolResult sResult;

        QDir dir(m_qsStrategyDir);

        // 目录格式: 每个策略是一个子目录, 含 main.py
        QFileInfoList subDirs = dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);

        QJsonArray jaStrategies;
        r_int32 nCount = 0;
        for (r_int32 i = 0; i < static_cast<r_int32>(subDirs.size()); ++i)
        {
            const QFileInfo& dirInfo = subDirs[i];
            QString qsMainPy = QDir(dirInfo.absoluteFilePath()).filePath("main.py");
            if (!QFile::exists(qsMainPy))
                continue;

            QFileInfo mainInfo(qsMainPy);
            QJsonObject jsonStrategy;
            jsonStrategy["name"] = dirInfo.fileName();
            jsonStrategy["file"] = QStringLiteral("main.py");
            jsonStrategy["size"] = static_cast<qint64>(mainInfo.size());
            jaStrategies.append(jsonStrategy);
            ++nCount;
        }

        QJsonObject jsonResult;
        jsonResult["strategies"] = jaStrategies;
        jsonResult["count"] = nCount;

        sResult.m_bSuccess = true;
        sResult.m_qsResultJson = jsonToString(jsonResult);
        return sResult;
    }

    SAiToolResult CStrategyToolProvider::toolGetStrategyCode(const QJsonObject& jsonArgs)
    {
        SAiToolResult sResult;

        QString qsName = jsonArgs["name"].toString();
        if (qsName.isEmpty())
        {
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral("Missing required parameter: name");
            return sResult;
        }

        // 路径遍历防护
        if (qsName.contains('/') || qsName.contains('\\') || qsName.contains(".."))
        {
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral("Invalid strategy name");
            return sResult;
        }

        // 目录格式: <baseDir>/<name>/main.py
        QString qsStrategyDir = QDir(m_qsStrategyDir).filePath(qsName);
        QString qsFilePath = QDir(qsStrategyDir).filePath("main.py");
        QFile file(qsFilePath);
        if (!file.exists())
        {
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral("Strategy file not found: %1/main.py").arg(qsName);
            return sResult;
        }

        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral("Cannot open file: %1").arg(qsFilePath);
            return sResult;
        }

        QString qsCode = QString::fromUtf8(file.readAll());
        file.close();

        QJsonObject jsonResult;
        jsonResult["name"] = qsName;
        jsonResult["code"] = qsCode;
        jsonResult["size"] = static_cast<qint64>(qsCode.length());

        sResult.m_bSuccess = true;
        sResult.m_qsResultJson = jsonToString(jsonResult);
        return sResult;
    }

    SAiToolResult CStrategyToolProvider::toolSaveStrategy(const QJsonObject& jsonArgs)
    {
        SAiToolResult sResult;

        QString qsName = jsonArgs["name"].toString();
        QString qsCode = jsonArgs["code"].toString();

        if (qsName.isEmpty())
        {
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral("Missing required parameter: name");
            return sResult;
        }

        // 路径遍历防护
        if (qsName.contains('/') || qsName.contains('\\') || qsName.contains(".."))
        {
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral("Invalid strategy name");
            return sResult;
        }

        if (qsCode.isEmpty())
        {
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral("Missing required parameter: code");
            return sResult;
        }

        // 目录格式: 确保策略目录存在, 保存到 <dir>/main.py
        QString qsStrategyDir = QDir(m_qsStrategyDir).filePath(qsName);
        tkc::ensureDir(qsStrategyDir);

        QString qsFilePath = QDir(qsStrategyDir).filePath("main.py");

        // 检查是否覆盖已有策略, 在结果中包含警告
        bool bOverwrite = QFile::exists(qsFilePath);

        QFile file(qsFilePath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral("Cannot create file: %1").arg(qsFilePath);
            return sResult;
        }

        QByteArray baCode = qsCode.toUtf8();
        r_int64 nWritten = file.write(baCode);
        file.close();

        if (nWritten != baCode.size())
        {
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral("Failed to write complete file");
            return sResult;
        }

        QJsonObject jsonResult;
        jsonResult["name"] = qsName;
        jsonResult["file_path"] = qsFilePath;
        jsonResult["size"] = nWritten;
        if (bOverwrite)
            jsonResult["warning"] = QStringLiteral("Overwrote existing strategy");

        sResult.m_bSuccess = true;
        sResult.m_qsResultJson = jsonToString(jsonResult);
        LOGI("[AI Tool] strategy saved: '{}' (overwrite={})", qsName.toStdString(), bOverwrite);
        return sResult;
    }

    SAiToolResult CStrategyToolProvider::toolRunStrategyCode(const QJsonObject& jsonArgs)
    {
        SAiToolResult sResult;

        QString qsCode = jsonArgs["code"].toString();
        if (qsCode.isEmpty())
        {
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral("Missing required parameter: code");
            return sResult;
        }

        if (!m_pEngine)
        {
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral(
                "Strategy engine not available. Code not executed. "
                "Save the strategy and run it from the strategy panel.");
            return sResult;
        }

        if (m_pEngine->isRunning())
        {
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral(
                "Another strategy is already running. Stop it first.");
            return sResult;
        }

        // 传递策略目录到 sys.path, 使 import 生效 (多文件策略)
        QString qsName = jsonArgs.value("name").toString();
        QStringList extraPaths;
        if (!qsName.isEmpty())
        {
            QString qsStrategyDir = QDir(m_qsStrategyDir).filePath(qsName);
            if (QDir(qsStrategyDir).exists())
                extraPaths << qsStrategyDir;
        }

        SStrategyExecResult sExecResult = m_pEngine->execCode(
            qsCode, QStringLiteral("ai_strategy.py"), extraPaths);

        QJsonObject jsonResult;
        jsonResult["success"] = sExecResult.bSuccess;
        jsonResult["stdout"] = sExecResult.qsStdout;
        jsonResult["stderr"] = sExecResult.qsStderr;

        if (!sExecResult.qsErrorMessage.isEmpty())
        {
            jsonResult["error"] = sExecResult.qsErrorMessage;
        }

        sResult.m_bSuccess = sExecResult.bSuccess;
        if (sExecResult.bSuccess)
        {
            sResult.m_qsResultJson = jsonToString(jsonResult);
        }
        else
        {
            // 失败时也返回 stdout/stderr 供 AI 分析
            sResult.m_qsResultJson = jsonToString(jsonResult);
            sResult.m_qsError = sExecResult.qsErrorMessage;
        }

        return sResult;
    }

    SAiToolResult CStrategyToolProvider::toolStopStrategy()
    {
        SAiToolResult sResult;

        if (!m_pEngine)
        {
            sResult.m_bSuccess = false;
            sResult.m_qsError = QStringLiteral("Strategy engine not available");
            return sResult;
        }

        if (!m_pEngine->isRunning())
        {
            QJsonObject jsonResult;
            jsonResult["success"] = true;
            jsonResult["message"] = QStringLiteral("No strategy is running");
            sResult.m_bSuccess = true;
            sResult.m_qsResultJson = jsonToString(jsonResult);
            return sResult;
        }

        m_pEngine->stop();

        QJsonObject jsonResult;
        jsonResult["success"] = true;
        jsonResult["message"] = QStringLiteral("Strategy stopped");

        sResult.m_bSuccess = true;
        sResult.m_qsResultJson = jsonToString(jsonResult);
        return sResult;
    }
}
