#include "CPythonHighlighter.h"
#include <UiResource/CCodeColorScheme.h>
#include "CCodeColorUtils.h"
#include <Env/CUserSettings.h>
#include <UiResource/CThemeManager.h>

namespace tkc
{
    static const QString kSecEditor      = "strategy/editor";
    static const QString kKeyColorScheme = "colorScheme";

    CPythonHighlighter::CPythonHighlighter(QTextDocument* parent)
        : QSyntaxHighlighter(parent)
    {
        m_tripleQuoteRegex = QRegularExpression("(\"\"\"|''')");

        QString qsScheme = tksc::CUserSettings::instance()->getString(
            kSecEditor, kKeyColorScheme, QStringLiteral("auto"));
        SCodeColors colors = resolveColorsWithOverrides(qsScheme, TK_THEME());
        buildRules(colors);
    }

    CPythonHighlighter::~CPythonHighlighter() {}

    void CPythonHighlighter::buildRules(const SCodeColors& colors)
    {
        m_rules.clear();

        // 关键字
        QTextCharFormat kwFmt;
        kwFmt.setForeground(colors.keyword);
        if (colors.keywordFont.bold)      kwFmt.setFontWeight(QFont::Bold);
        if (colors.keywordFont.italic)    kwFmt.setFontItalic(true);
        if (colors.keywordFont.underline) kwFmt.setFontUnderline(true);
        if (colors.keywordBg.isValid())   kwFmt.setBackground(colors.keywordBg);
        const QStringList keywords = {
            "def", "class", "import", "from", "return", "if", "elif", "else",
            "for", "while", "try", "except", "finally", "with", "as",
            "pass", "break", "continue", "lambda", "yield", "global",
            "nonlocal", "async", "await", "in", "not", "and", "or", "is", "del", "raise", "assert"
        };
        for (const QString& kw : keywords)
        {
            HighlightRule rule;
            rule.pattern = QRegularExpression(QString("\\b%1\\b").arg(kw));
            rule.format = kwFmt;
            m_rules.push_back(rule);
        }

        // 内置常量/函数
        QTextCharFormat builtinFmt;
        builtinFmt.setForeground(colors.builtin);
        if (colors.builtinFont.bold)      builtinFmt.setFontWeight(QFont::Bold);
        if (colors.builtinFont.italic)    builtinFmt.setFontItalic(true);
        if (colors.builtinFont.underline) builtinFmt.setFontUnderline(true);
        if (colors.builtinBg.isValid())   builtinFmt.setBackground(colors.builtinBg);
        const QStringList builtins = {
            "print", "len", "range", "int", "float", "str", "list", "dict",
            "set", "tuple", "bool", "None", "True", "False", "type",
            "isinstance", "enumerate", "zip", "map", "filter", "sorted",
            "open", "abs", "round", "min", "max", "sum", "format"
        };
        for (const QString& bi : builtins)
        {
            HighlightRule rule;
            rule.pattern = QRegularExpression(QString("\\b%1\\b").arg(bi));
            rule.format = builtinFmt;
            m_rules.push_back(rule);
        }

        // 注释
        QTextCharFormat commentFmt;
        commentFmt.setForeground(colors.comment);
        if (colors.commentFont.bold)      commentFmt.setFontWeight(QFont::Bold);
        if (colors.commentFont.italic)    commentFmt.setFontItalic(true);
        if (colors.commentFont.underline) commentFmt.setFontUnderline(true);
        if (colors.commentBg.isValid())   commentFmt.setBackground(colors.commentBg);
        {
            HighlightRule rule;
            rule.pattern = QRegularExpression("#[^\\n]*");
            rule.format = commentFmt;
            m_rules.push_back(rule);
        }

        // 数字
        QTextCharFormat numFmt;
        numFmt.setForeground(colors.number);
        if (colors.numberFont.bold)      numFmt.setFontWeight(QFont::Bold);
        if (colors.numberFont.italic)    numFmt.setFontItalic(true);
        if (colors.numberFont.underline) numFmt.setFontUnderline(true);
        if (colors.numberBg.isValid())   numFmt.setBackground(colors.numberBg);
        {
            HighlightRule rule;
            rule.pattern = QRegularExpression("\\b\\d+\\.?\\d*\\b");
            rule.format = numFmt;
            m_rules.push_back(rule);
        }

        // 函数名 (def xxx)
        QTextCharFormat funcFmt;
        funcFmt.setForeground(colors.funcName);
        if (colors.funcNameFont.bold)      funcFmt.setFontWeight(QFont::Bold);
        if (colors.funcNameFont.italic)    funcFmt.setFontItalic(true);
        if (colors.funcNameFont.underline) funcFmt.setFontUnderline(true);
        if (colors.funcNameBg.isValid())   funcFmt.setBackground(colors.funcNameBg);
        {
            HighlightRule rule;
            rule.pattern = QRegularExpression("\\bdef\\s+(\\w+)");
            rule.format = funcFmt;
            m_rules.push_back(rule);
        }

        // 字符串（单引号/双引号，不含跨行）
        m_stringFormat.setForeground(colors.string);
        if (colors.stringFont.bold)      m_stringFormat.setFontWeight(QFont::Bold);
        if (colors.stringFont.italic)    m_stringFormat.setFontItalic(true);
        if (colors.stringFont.underline) m_stringFormat.setFontUnderline(true);
        if (colors.stringBg.isValid())   m_stringFormat.setBackground(colors.stringBg);
        {
            HighlightRule rule;
            rule.pattern = QRegularExpression("\"[^\"\\n]*\"");
            rule.format = m_stringFormat;
            m_rules.push_back(rule);
        }
        {
            HighlightRule rule;
            rule.pattern = QRegularExpression("'[^'\\n]*'");
            rule.format = m_stringFormat;
            m_rules.push_back(rule);
        }
    }

    void CPythonHighlighter::applyColors(const SCodeColors& colors)
    {
        buildRules(colors);
        rehighlight();
    }

    void CPythonHighlighter::highlightBlock(const QString& text)
    {
        // 处理三引号多行字符串
        r_int32 tripleState = previousBlockState();
        r_int32 pos = 0;

        if (tripleState == 1)
        {
            // 继续上一块的三引号字符串
            QRegularExpression closeRegex(m_tripleQuoteRegex);
            QRegularExpressionMatch m = closeRegex.match(text, 0);
            if (m.hasMatch())
            {
                r_int32 endPos = m.capturedEnd();
                setFormat(0, endPos, m_stringFormat);
                pos = endPos;
                setCurrentBlockState(0);
            }
            else
            {
                setFormat(0, text.length(), m_stringFormat);
                setCurrentBlockState(1);
                return;
            }
        }

        // 查找新的三引号开始 — 手动前向扫描, 避免闭合引号被重复匹配
        while (pos < text.length())
        {
            QRegularExpressionMatch m = m_tripleQuoteRegex.match(text, pos);
            if (!m.hasMatch())
                break;
            r_int32 startPos = m.capturedStart();
            QString quote = m.captured(0);
            r_int32 endPos = text.indexOf(quote, m.capturedEnd());
            if (endPos == -1)
            {
                // 跨行字符串
                setFormat(startPos, text.length() - startPos, m_stringFormat);
                setCurrentBlockState(1);
                return;
            }
            endPos += quote.length();
            setFormat(startPos, endPos - startPos, m_stringFormat);
            pos = endPos; // 跳过闭合引号, 不会被重复匹配
        }

        // 应用其余规则
        for (const HighlightRule& rule : m_rules)
        {
            QRegularExpressionMatchIterator rit = rule.pattern.globalMatch(text);
            while (rit.hasNext())
            {
                QRegularExpressionMatch rm = rit.next();
                // 跳过已被三引号格式化的区域
                QTextCharFormat existing = format(rm.capturedStart());
                if (existing.foreground() == m_stringFormat.foreground())
                    continue;
                setFormat(rm.capturedStart(), rm.capturedLength(), rule.format);
            }
        }
    }
}
