#ifndef __TKC_UI_STRATEGY_CCODEEDITOR_H__
#define __TKC_UI_STRATEGY_CCODEEDITOR_H__

#include <QWidget/BaseWidget/CPlainTextEdit.h>
#include <QWidget/BaseWidget/CWidget.h>

namespace tkc
{
    struct SCodeColors;

    class CCodeEditor;

    class DLL_TRANS_STRATEGYPANEL CLineNumberArea : public tkb::CWidget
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

    class DLL_TRANS_STRATEGYPANEL CCodeEditor : public tkb::CPlainTextEdit
    {
        Q_OBJECT

    public:
        CCodeEditor(QWidget* parent = nullptr);
        virtual ~CCodeEditor();

        void lineNumberAreaPaintEvent(QPaintEvent* e);
        r_int32 lineNumberAreaWidth();

        /// 应用配色方案 (从 CCodeColorScheme::resolve 取得的 SCodeColors)
        void applyColors(const SCodeColors& colors);

        /// 应用字体
        void applyFont(const QString& family, r_int32 nSize);

    protected:
        void resizeEvent(QResizeEvent* e) override;
        void keyPressEvent(QKeyEvent* e) override;

    private slots:
        void updateLineNumberAreaWidth(r_int32 newBlockCount);
        void updateLineNumberArea(const QRect& rect, r_int32 dy);

    private:
        CLineNumberArea* m_pLineNumberArea;
        QColor m_lineNumberBg;
        QColor m_lineNumberFg;
        QColor m_lineNumberCur;
    };
}

#endif
