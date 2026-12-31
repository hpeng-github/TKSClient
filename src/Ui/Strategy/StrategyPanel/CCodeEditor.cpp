#include "CCodeEditor.h"
#include <UiResource/CCodeColorScheme.h>
#include "CCodeColorUtils.h"
#include <Env/CUserSettings.h>
#include <UiResource/CThemeManager.h>

namespace tkc
{
    /************************************************************************/
    /* CLineNumberArea                                                      */
    /************************************************************************/
    CLineNumberArea::CLineNumberArea(CCodeEditor* editor)
        : tkb::CWidget("code_lineno_area", editor), m_pEditor(editor) {}

    QSize CLineNumberArea::sizeHint() const
    {
        return QSize(m_pEditor->lineNumberAreaWidth(), 0);
    }

    void CLineNumberArea::paintEvent(QPaintEvent* e)
    {
        m_pEditor->lineNumberAreaPaintEvent(e);
    }

    /************************************************************************/
    /* CCodeEditor                                                          */
    /************************************************************************/
    static const QString kSecEditor     = "strategy/editor";
    static const QString kKeyColorScheme= "colorScheme";

    CCodeEditor::CCodeEditor(QWidget* parent)
        : tkb::CPlainTextEdit(parent)
        , m_pLineNumberArea(nullptr)
        , m_lineNumberBg(QColor(0x1E, 0x1E, 0x1E))
        , m_lineNumberFg(QColor(0x85, 0x85, 0x85))
        , m_lineNumberCur(QColor(0xC6, 0xC6, 0xC6))
    {
        m_pLineNumberArea = new CLineNumberArea(this);

        // 无边框，避免底部线条和选中变色
        setFrameStyle(QFrame::NoFrame);

        // 等宽字体: 英文/数字用 Consolas, 中文回退到微软雅黑
        QFont font;
        font.setFamilies({ "Consolas", "Microsoft YaHei", "Courier New" });
        font.setPointSize(10);
        font.setStyleHint(QFont::Monospace);
        font.setFixedPitch(true);
        setFont(font);

        setLineWrapMode(NoWrap);
        setTabStopDistance(40); // 4 spaces * 10px
        setCursorWidth(2);

        // 读取配色方案并应用（含自定义覆盖，含字体族/字号）
        QString qsScheme = tksc::CUserSettings::instance()->getString(
            kSecEditor, kKeyColorScheme, QStringLiteral("auto"));
        SCodeColors colors = resolveColorsWithOverrides(qsScheme, TK_THEME());
        applyFont(colors.fontFamily, colors.fontSize);
        applyColors(colors);

        // 行号关联信号
        connect(this, &QPlainTextEdit::blockCountChanged,
                this, &CCodeEditor::updateLineNumberAreaWidth);
        connect(this, &QPlainTextEdit::updateRequest,
                this, &CCodeEditor::updateLineNumberArea);
        connect(this, &QPlainTextEdit::cursorPositionChanged,
                this, [this]() { m_pLineNumberArea->update(); });

        updateLineNumberAreaWidth(0);
    }

    CCodeEditor::~CCodeEditor() {}

    void CCodeEditor::applyFont(const QString& family, r_int32 nSize)
    {
        QFont font;
        font.setFamilies({ family, "Microsoft YaHei", "Courier New" });
        font.setPointSize(nSize);
        font.setStyleHint(QFont::Monospace);
        font.setFixedPitch(true);
        setFont(font);
        document()->setDefaultFont(font);
    }

    void CCodeEditor::applyColors(const SCodeColors& colors)
    {
        // 全局 QSS QWidget{background:...} 覆盖 viewport 背景，
        // 需同时对 QPlainTextEdit 本体和 viewport 设样式。
        setStyleSheet(QString(
            "QPlainTextEdit { background: %1; color: %2;"
            " selection-background-color: %3; selection-color: %2; }")
            .arg(colors.editorBg.name(), colors.editorText.name(), colors.selectionBg.name()));
        viewport()->setStyleSheet(QString("background: %1; color: %2;")
            .arg(colors.editorBg.name(), colors.editorText.name()));

        m_lineNumberBg  = colors.lineNumberBg;
        m_lineNumberFg  = colors.lineNumberFg;
        m_lineNumberCur = colors.lineNumberCur;
        m_pLineNumberArea->update();
    }

    r_int32 CCodeEditor::lineNumberAreaWidth()
    {
        r_int32 digits = 1;
        r_int32 max = qMax(1, blockCount());
        while (max >= 10) { max /= 10; ++digits; }
        r_int32 space = 8 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits + 8;
        return space;
    }

    void CCodeEditor::updateLineNumberAreaWidth(r_int32)
    {
        setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
    }

    void CCodeEditor::updateLineNumberArea(const QRect& rect, r_int32 dy)
    {
        if (dy > 0)
            m_pLineNumberArea->scroll(0, dy);
        else
            m_pLineNumberArea->update(0, rect.y(), m_pLineNumberArea->width(), rect.height());

        if (rect.contains(viewport()->rect()))
            updateLineNumberAreaWidth(0);
    }

    void CCodeEditor::resizeEvent(QResizeEvent* e)
    {
        tkb::CPlainTextEdit::resizeEvent(e);
        QRect cr = contentsRect();
        m_pLineNumberArea->setGeometry(QRect(cr.left(), cr.top(),
            lineNumberAreaWidth(), cr.height()));
    }

    void CCodeEditor::lineNumberAreaPaintEvent(QPaintEvent* e)
    {
        QPainter p(m_pLineNumberArea);
        p.fillRect(e->rect(), m_lineNumberBg);

        QTextBlock block = firstVisibleBlock();
        r_int32 blockNumber = block.blockNumber();
        r_int32 top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
        r_int32 bottom = top + qRound(blockBoundingRect(block).height());

        r_int32 currentLine = textCursor().blockNumber();
        QFont f = font();
        f.setFixedPitch(true);

        while (block.isValid() && top <= e->rect().bottom())
        {
            if (block.isVisible() && bottom >= e->rect().top())
            {
                bool bCurrent = (blockNumber == currentLine);
                f.setBold(bCurrent);
                p.setFont(f);
                p.setPen(bCurrent ? m_lineNumberCur : m_lineNumberFg);
                p.drawText(0, top, m_pLineNumberArea->width() - 8,
                           fontMetrics().height(),
                           Qt::AlignRight | Qt::AlignTop,
                           QString::number(blockNumber + 1));
            }
            block = block.next();
            top = bottom;
            bottom = top + qRound(blockBoundingRect(block).height());
            ++blockNumber;
        }
    }

    void CCodeEditor::keyPressEvent(QKeyEvent* e)
    {
        // Tab → 4 spaces
        if (e->key() == Qt::Key_Tab && !e->isAutoRepeat())
        {
            insertPlainText("    ");
            return;
        }

        // Enter → auto indent
        if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter)
        {
            QString currLine = textCursor().block().text();
            QString indent;
            for (QChar ch : currLine)
            {
                if (ch == ' ' || ch == '\t')
                    indent += ch;
                else
                    break;
            }
            // 行尾冒号 → 多一级缩进
            QString trimmed = currLine.trimmed();
            if (trimmed.endsWith(':'))
                indent += "    ";

            tkb::CPlainTextEdit::keyPressEvent(e);
            insertPlainText(indent);
            return;
        }

        tkb::CPlainTextEdit::keyPressEvent(e);
    }
}
