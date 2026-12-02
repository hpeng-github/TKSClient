#include "CHpfTableHeaderColumn.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    /************************************************************************/
    /* class CHpfTableHeaderColumn                                          */
    /************************************************************************/
    CHpfTableHeaderColumn::CHpfTableHeaderColumn(r_int32 nID, const QString& qsName, CHpfTableModelQtr qModel, QWidget* parent/* = nullptr*/)
        : CWidget("hpf_table_header_cell", parent)
        , m_nID(nID)
        , m_qModel(qModel)
        , m_bShowSeparator(false)
    {
        m_text = CSimpleTextImpl(qsName, CLR_basics_White, FNT_QuoteTableHeader);
        m_text.measure();
    }

    CHpfTableHeaderColumn::~CHpfTableHeaderColumn()
    {

    }

    r_int32 CHpfTableHeaderColumn::id()
    {
        return m_nID;
    }

    r_int32 CHpfTableHeaderColumn::mWidth() const
    {
        return max(TABLE_COL_MINIMUM_WIDTH, m_text.m_nWidth + TABLE_COL_MINIMUM_MARGIN * 2);
    }

    void CHpfTableHeaderColumn::setShowSeparator(bool bShow)
    {
        m_bShowSeparator = bShow;
        update();
    }

    void CHpfTableHeaderColumn::paintEvent(QPaintEvent* e)
    {
        QPainter painter(this);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

        // 表头背景
        painter.fillRect(rect(), TK_CLR(CLR_TABLE_HeaderBg));

        // 文本居中绘制
        QSize size = m_text.getSize(false);
        r_int32 nX = (width() - size.width()) / 2;
        r_int32 nY = (height() - size.height()) / 2;
        QRectF rtText(nX, nY, size.width(), size.height());
        m_text.drawText(
            &painter, rtText, Qt::TextSingleLine | Qt::AlignHCenter | Qt::AlignVCenter,
            false, false
        );

        double dpr = devicePixelRatioF();
        if (dpr <= 0) dpr = 1.0;

        // 列间竖直分隔线（由 setShowSeparator 控制）
        if (m_bShowSeparator)
        {
            QPen sepPen(TK_CLR(CLR_TABLE_GridLine));
            sepPen.setWidthF(1.0 / dpr);
            painter.setPen(sepPen);
            double dX = width() - 0.5 / dpr;
            painter.drawLine(QPointF(dX, 0), QPointF(dX, height()));
        }

        // 底部分隔线（淡色）
        QPen accentPen(TK_CLR(CLR_TABLE_GridLine));
        accentPen.setWidthF(1.0 / dpr);
        painter.setPen(accentPen);
        double dY = height() - 1.0 / dpr;
        painter.drawLine(QPointF(0, dY), QPointF(width(), dY));
    }

}