#ifndef __TKC_UI_STRATEGY_CPYTHONHIGHLIGHTER_H__
#define __TKC_UI_STRATEGY_CPYTHONHIGHLIGHTER_H__

#include <QtGui/qsyntaxhighlighter.h>
#include <QtGui/qtextformat.h>
#include <QtCore/qregularexpression.h>
#include <vector>

namespace tkc
{
    struct SCodeColors;

    struct DLL_TRANS_STRATEGYPANEL HighlightRule
    {
        QRegularExpression pattern;
        QTextCharFormat    format;
    };

    class DLL_TRANS_STRATEGYPANEL CPythonHighlighter : public QSyntaxHighlighter
    {
        Q_OBJECT

    public:
        CPythonHighlighter(QTextDocument* parent = nullptr);
        virtual ~CPythonHighlighter();

        /// 用配色方案重建规则并重新高亮
        void applyColors(const SCodeColors& colors);

    protected:
        void highlightBlock(const QString& text) override;

    private:
        void buildRules(const SCodeColors& colors);

        std::vector<HighlightRule> m_rules;
        QTextCharFormat m_stringFormat;
        QRegularExpression m_tripleQuoteRegex;
    };
}

#endif
