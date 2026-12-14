#ifndef __TKC_UI_STRATEGY_CCODEEDITOR_H__
#define __TKC_UI_STRATEGY_CCODEEDITOR_H__

#include <QtWidgets/qplaintextedit.h>

namespace tkc
{
    struct SCodeColors;

    class CCodeEditor;

    class DLL_TRANS_STRATEGYPANEL CLineNumberArea : public QWidget
    {
    public:
        CLineNumberArea(CCodeEditor* editor);
        ~CLineNumberArea() {}

        QSize sizeHint() const override;

    protected:
        void paintEvent(QPaintEvent* e) override;

    private:
        CCodeEditor* m_pEditor;
    };

    class DLL_TRANS_STRATEGYPANEL CCodeEditor : public QPlainTextEdit
    {
        Q_OBJECT

    public:
        CCodeEditor(QWidget* parent = nullptr);
        virtual ~CCodeEditor();

        void lineNumberAreaPaintEvent(QPaintEvent* e);
        int lineNumberAreaWidth();

        /// 应用配色方案 (从 CCodeColorScheme::resolve 取得的 SCodeColors)
        void applyColors(const SCodeColors& colors);

        /// 应用字体
        void applyFont(const QString& family, int nSize);

    protected:
        void resizeEvent(QResizeEvent* e) override;
        void keyPressEvent(QKeyEvent* e) override;

    private slots:
        void updateLineNumberAreaWidth(int newBlockCount);
        void updateLineNumberArea(const QRect& rect, int dy);

    private:
        CLineNumberArea* m_pLineNumberArea;
        QColor m_lineNumberBg;
        QColor m_lineNumberFg;
        QColor m_lineNumberCur;
    };
}

#endif
