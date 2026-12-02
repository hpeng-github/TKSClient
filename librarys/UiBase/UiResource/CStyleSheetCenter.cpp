/**
 * 样式处理中心实现
 */

#include "CStyleSheetCenter.h"
#include "CThemeManager.h"
#include <QRegularExpression>
#include <QFile>
#include <QDir>
#include <QTextStream>
#include <QMetaEnum>

namespace tkb
{
    /************************************************************************/
    /* class CStyleSheetCenterPrivate                                       */
    /************************************************************************/
    class CStyleSheetCenterPrivate
    {
    public:
        CStyleSheetCenterPrivate(CStyleSheetCenter* _public)
            : _this(_public)
        {
        }

        CStyleSheetCenter*                             _this;
        QString                                        m_qsRootDir;
        map<CStyleSheetCenter::EStyleSheet, QString>   m_styleSheets;
    };


    /************************************************************************/
    /* class CStyleSheetCenter                                              */
    /************************************************************************/
    CStyleSheetCenter::CStyleSheetCenter()
    {
        _this = boost::make_shared<CStyleSheetCenterPrivate>(this);
    }

    CStyleSheetCenter::~CStyleSheetCenter()
    {
    }

    void CStyleSheetCenter::setRootDir(const QString& qsRootDir)
    {
        _this->m_qsRootDir = qsRootDir;
        // 清缓存，下次重新加载
        _this->m_styleSheets.clear();
    }

    QString CStyleSheetCenter::getMainQss()
    {
        return getStyleSheet(STYLE_SHEET_MAIN);
    }

    QString CStyleSheetCenter::getStyleSheet(EStyleSheet eStyle)
    {
        // 命中缓存直接返回（注意：Token 替换结果已缓存，主题切换时要清缓存）
        QString qsCached;
        if (tku::getMapValue(_this->m_styleSheets, eStyle, qsCached))
        {
            return qsCached;
        }

        QString qsStyleSheet;
        QString qsRootPath = _this->m_qsRootDir + QDir::separator() + "stylesheet" + QDir::separator();

        switch (eStyle)
        {
        case STYLE_SHEET_DOCKMANAGER:
            qsStyleSheet = readStyleSheet(qsRootPath + "dockmanager_focus_highlighting.css");
            break;

        case STYLE_SHEET_MAIN:
        {
            // 从 Qt 二进制资源加载
            QString qsMainPath = ":/style_sheet/styles/main.qss";
            qsStyleSheet = readStyleSheet(qsMainPath);
            if (qsStyleSheet.isEmpty())
            {
                break;
            }
            // 处理 @import（递归展开）
            QString qsBaseDir = ":/style_sheet/styles";
            qsStyleSheet = processImports(qsStyleSheet, qsBaseDir);
            // 替换 Token（{{CLR_xxx}} → 实际颜色）
            qsStyleSheet = resolveTokens(qsStyleSheet);
            break;
        }

        default:
            break;
        }

        _this->m_styleSheets[eStyle] = qsStyleSheet;
        return qsStyleSheet;
    }

    QString CStyleSheetCenter::readStyleSheet(const QString& qsFilePath)
    {
        QString qsContent;

        // 优先尝试 Qt 二进制资源
        QFile file(qsFilePath);
        if (file.exists() && file.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            QTextStream stream(&file);
            qsContent = stream.readAll();
            file.close();
        }
        else
        {
            // 回退到文件系统
            file.setFileName(_this->m_qsRootDir + QDir::separator() + qsFilePath);
            if (file.exists() && file.open(QIODevice::ReadOnly | QIODevice::Text))
            {
                QTextStream stream(&file);
                qsContent = stream.readAll();
                file.close();
            }
        }

        return qsContent;
    }

    QString CStyleSheetCenter::processImports(const QString& qsTemplate, const QString& qsBaseDir)
    {
        QString qsResult = qsTemplate;

        // @import "xxx.qss";
        QRegularExpression importExp(R"REG(@import\s+"([^"]+)"\s*;?)REG");
        QRegularExpressionMatchIterator it = importExp.globalMatch(qsTemplate);

        // 收集所有匹配（位置 + 长度 + 文件名）
        struct ImportMatch { r_int32 pos; r_int32 len; QString file; };
        QList<ImportMatch> matches;
        while (it.hasNext())
        {
            QRegularExpressionMatch match = it.next();
            matches.append({static_cast<r_int32>(match.capturedStart(0)),
                            static_cast<r_int32>(match.capturedLength(0)),
                            match.captured(1)});
        }

        // 从后向前替换，保证前面的偏移量不变
        for (r_int32 i = matches.size() - 1; i >= 0; --i)
        {
            const ImportMatch& m = matches[i];
            QString qsFullPath = qsBaseDir + "/" + m.file;
            QString qsImported = readStyleSheet(qsFullPath);
            if (!qsImported.isEmpty())
            {
                // 递归处理嵌套 import
                qsImported = processImports(qsImported, qsBaseDir);
            }
            qsResult.replace(m.pos, m.len, qsImported);
        }

        return qsResult;
    }

    QString CStyleSheetCenter::resolveTokens(const QString& qsTemplate)
    {
        QString qsResult = qsTemplate;

        // 正则匹配 {{TOKEN_NAME}}
        QRegularExpression tokenExp(R"REG(\{\{\s*(\w+)\s*\}\})REG");
        QRegularExpressionMatchIterator it = tokenExp.globalMatch(qsTemplate);

        // 收集所有 Token 后统一替换（避免替换顺序冲突）
        QMap<QString, QString> qsTokenMap;
        while (it.hasNext())
        {
            QRegularExpressionMatch match = it.next();
            QString qsTokenName = match.captured(1);
            if (!qsTokenMap.contains(qsTokenName))
            {
                qsTokenMap[qsTokenName] = resolveOneToken(qsTokenName);
            }
        }

        for (QMap<QString, QString>::const_iterator cIter = qsTokenMap.constBegin(); cIter != qsTokenMap.constEnd(); ++cIter)
        {
            qsResult.replace(QString("{{%1}}").arg(cIter.key()), cIter.value());
        }

        return qsResult;
    }

    QString CStyleSheetCenter::resolveOneToken(const QString& qsTokenName)
    {
        // CLR_xxx → 颜色（通过 QMetaEnum 自动解析枚举名 → 值）
        if (qsTokenName.startsWith("CLR_"))
        {
            QMetaEnum meta = QMetaEnum::fromType<tkb::EThemeColor>();
            if (meta.isValid())
            {
                r_int32 nVal = meta.keyToValue(qsTokenName.toUtf8().constData());
                if (nVal != -1)
                {
                    const QColor* pColor = tkb::CThemeManager::instance()->getColor((tkb::EThemeColor)nVal);
                    if (pColor)
                    {
                        return pColor->name(QColor::HexRgb);  // "#rrggbb"
                    }
                }
            }
            return "#ff00ff";  // 未解析 Token 用品红色占位，便于发现
        }

        // MTR_xxx → 度量
        if (qsTokenName.startsWith("MTR_"))
        {
            QMetaEnum meta = QMetaEnum::fromType<tkb::EThemeMetrics>();
            if (meta.isValid())
            {
                r_int32 nVal = meta.keyToValue(qsTokenName.toUtf8().constData());
                if (nVal != -1)
                {
                    return QString::number(tkb::CThemeManager::instance()->getMetric((tkb::EThemeMetrics)nVal));
                }
            }
            return "0";
        }

        return qsTokenName;  // 未知 Token 原样返回
    }

}
