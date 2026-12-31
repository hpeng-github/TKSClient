#ifndef __TKB_UIBASE_AIWIDGET_CAIMARKDOWNWIDGET_H__
#define __TKB_UIBASE_AIWIDGET_CAIMARKDOWNWIDGET_H__

#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    class DLL_TRANS_AIWIDGET CAiMarkdownWidget : public CWidget
    {
        Q_OBJECT
    public:
        CAiMarkdownWidget(QWidget* pParent = nullptr);

        void setMarkdown(const QString& qsText, int nForcedWidth = 0);
        void appendText(const QString& qsChunk);
        void setShowCursor(bool bShow) { m_bShowCursor = bShow; update(); }
        QString text() const { return m_qsText; }
        int contentHeight() const { return m_nContentHeight; }
        void lockHeight() { m_bHeightLocked = true; }

    signals:
        void heightChanged(int nHeight);
        void stockCodeClicked(const QString& qsCode);

    protected:
        void paintEvent(QPaintEvent*) override;
        void resizeEvent(QResizeEvent*) override;
        void mousePressEvent(QMouseEvent*) override;
        void mouseMoveEvent(QMouseEvent*) override;
        void mouseReleaseEvent(QMouseEvent*) override;
        void contextMenuEvent(QContextMenuEvent*) override;
        void keyPressEvent(QKeyEvent*) override;
        QSize sizeHint() const override;

    private:
        struct Block
        {
            enum Type { Heading, CodeBlock, Paragraph, ListItem, HRule, Table } type;
            QString text;
            QString lang;       // code block language hint (e.g. "python")
            int level = 0;
            int height = 0;
            int y = 0;
            QStringList tableRows;  // table rows (each row is pipe-separated cells)
        };

        struct InlineSpan
        {
            QString text;
            bool bold = false;
            bool italic = false;
            bool code = false;
            bool stock = false;
            QString stockCode;
        };

        struct CodeBlockCopyInfo
        {
            QRect rect;
            QString code;
            bool hovered = false;
        };

        struct StockLinkInfo
        {
            QRect rect;
            QString code;
            bool hovered = false;
        };

        void parse();
        void layoutBlocks(int nForcedWidth = 0);
        void paintBlock(QPainter& p, const Block& blk, int idx) const;
        static QList<InlineSpan> parseInline(const QString& qsText);
        static int drawInline(QPainter& p, const QString& qsText, int x, int y, int nMaxWidth,
            const QFont& baseFont, const QColor& clrText, const QColor& clrCodeBg,
            QList<StockLinkInfo>* pStockLinks = nullptr, int nFirstLineIndent = 0,
            int* pEndX = nullptr, int* pEndY = nullptr);

        QString                 m_qsText;
        QList<Block>            m_blocks;
        int                     m_nContentHeight = 0;
        int                     m_nForcedWidth = 0;
        bool                    m_bInLayout = false;
        bool                    m_bHeightLocked = false;
        bool                    m_bShowCursor = false;
        mutable QList<CodeBlockCopyInfo> m_codeBlockCopies;
        mutable QList<StockLinkInfo> m_stockLinks;
        mutable int             m_nLastTextX = 0;
        mutable int             m_nLastTextY = 0;

        // 文本选择（字符级，基于 QTextLayout 定位）
        int                     m_nSelStartBlock = -1;
        int                     m_nSelStartChar = 0;
        int                     m_nSelEndBlock = -1;
        int                     m_nSelEndChar = 0;
        bool                    m_bSelecting = false;
        int                     blockAtY(int y) const;
        int                     charAtPos(int blockIdx, int mx, int my) const;
        QString                 selectedText() const;
        void                    clearSelection();
    };
}

#endif
