#include "CHpfTableHeaderColumn.h"
#include "CHpfTableModel.h"
#include <UiResource/CThemeManager.h>
#include <UiResource/CQtAwesomeHelper.h>
#include <QtAwesome/QtAwesome.h>
#include <QPainterPath>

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
        , m_bResizable(false)
        , m_bSortable(false)
        , m_eAlign(ALN_CENTER)
        , m_nTextMargin(6)
        , m_bDragging(false)
        , m_nDragStartGlobalX(0)
        , m_nDragStartWidth(0)
        , m_bPressed(false)
        , m_pressPos()
    {
        m_text = CSimpleTextImpl(qsName, CLR_TXT_Normal, FNT_QuoteTableHeader);
        m_text.measure();
        setMouseTracking(true);  // 悬停时检测鼠标位置以切换光标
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

    void CHpfTableHeaderColumn::setTableModel(CHpfTableModelQtr qModel)
    {
        m_qModel = qModel;
        update();
    }

    bool CHpfTableHeaderColumn::isNearRightEdge(r_int32 nX) const
    {
        return nX >= width() - TABLE_COL_RESIZE_THRESHOLD;
    }

    void CHpfTableHeaderColumn::paintEvent(QPaintEvent* e)
    {
        QPainter painter(this);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

        // 表头背景 (优先使用 model 的 getHeaderBackgroundColor, 兼容行情表格深色表头)
        EThemeColor eHeaderBg = CLR_TABLE_HeaderBg;
        if (m_qModel)
            eHeaderBg = m_qModel->getHeaderBackgroundColor();
        painter.fillRect(rect(), TK_CLR(eHeaderBg));

        // 深色表头用浅色文字，浅色表头用正常文字
        QColor bgClr = TK_CLR(eHeaderBg);
        m_text.m_textColor = (bgClr.lightness() < 128) ? CLR_TABLE_HeaderText : CLR_TXT_Normal;

        // 判断是否为当前排序列
        bool bIsSortColumn = false;
        bool bSortAscending = false;
        if (m_bSortable && m_qModel && m_nID == m_qModel->sortColumn())
        {
            bIsSortColumn = true;
            bSortAscending = m_qModel->isAscendingOrder();
        }

        // 文本绘制 (排序列时右侧留出图标空间)
        QSize sizeText = m_text.getSize(false);
        r_int32 nIconSpace = bIsSortColumn ? 18 : 0;
        r_int32 nAvailWidth = width() - nIconSpace;
        r_int32 nX = (nAvailWidth - sizeText.width()) / 2;
        if (m_eAlign & ALN_RIGHT)
            nX = nAvailWidth - m_nTextMargin - sizeText.width();
        else if (m_eAlign & ALN_LEFT)
            nX = m_nTextMargin;
        r_int32 nY = (height() - sizeText.height()) / 2;
        QRectF rtText(nX, nY, sizeText.width(), sizeText.height());
        m_text.drawText(
            &painter, rtText, Qt::TextSingleLine | Qt::AlignHCenter | Qt::AlignVCenter,
            false, false
        );

        // 排序指示图标 (QtAwesome)
        if (bIsSortColumn)
        {
            r_int32 nIconChar = bSortAscending ? fa::fa_caret_up : fa::fa_caret_down;
            QVariantMap opts;
            opts["color"] = TK_CLR(CLR_TXT_DetailsNormal);
            opts["scale-factor"] = 1.0;
            QIcon icon = CQtAwesomeHelper::instance()->icon(fa::fa_solid, nIconChar, opts);

            r_int32 nIconSize = 14;
            r_int32 nIconX = (m_eAlign & ALN_RIGHT)
                ? (nX - 2 - nIconSize)
                : (nX + sizeText.width() + 2);
            r_int32 nIconY = (height() - nIconSize) / 2;
            icon.paint(&painter, nIconX, nIconY, nIconSize, nIconSize);
        }

        double dpr = devicePixelRatioF();
        if (dpr <= 0) dpr = 1.0;

        // 列间竖直分隔线（由 setShowSeparator 控制）
        if (m_bShowSeparator)
        {
            QPen sepPen(TK_CLR(CLR_TABLE_HeaderGridLine));
            sepPen.setWidthF(1.0 / dpr);
            painter.setPen(sepPen);
            double dX = width() - 0.5 / dpr;
            painter.drawLine(QPointF(dX, 0), QPointF(dX, height()));
        }

        // 底部分隔线（淡色）
        QPen accentPen(TK_CLR(CLR_TABLE_HeaderGridLine));
        accentPen.setWidthF(1.0 / dpr);
        painter.setPen(accentPen);
        double dY = height() - 1.0 / dpr;
        painter.drawLine(QPointF(0, dY), QPointF(width(), dY));
    }

    void CHpfTableHeaderColumn::mousePressEvent(QMouseEvent* e)
    {
        CWidget::mousePressEvent(e);

        if (e->button() != Qt::LeftButton)
            return;

        // 序号列/占位列不响应拖拽和排序
        if (isNumberColumn(m_nID) || isPlaceholderColumn(m_nID))
            return;

        m_bPressed = true;
        m_pressPos = e->pos();

        // 检测是否在右边缘 → 启动拖拽列宽
        if (m_bResizable && isNearRightEdge(e->x()))
        {
            m_bDragging = true;
            m_nDragStartGlobalX = e->globalPos().x();
            m_nDragStartWidth = width();
        }
    }

    void CHpfTableHeaderColumn::mouseMoveEvent(QMouseEvent* e)
    {
        CWidget::mouseMoveEvent(e);

        if (m_bDragging)
        {
            // 实时计算新列宽
            r_int32 nDelta = e->globalPos().x() - m_nDragStartGlobalX;
            r_int32 nNewWidth = m_nDragStartWidth + nDelta;
            nNewWidth = max(nNewWidth, TABLE_COL_MINIMUM_WIDTH);

            deliverEvent(EVT_TABLE_COLUMN_RESIZE, nNewWidth, static_cast<r_uint64>(m_nID));
        }
        else if (m_bResizable && !isNumberColumn(m_nID) && !isPlaceholderColumn(m_nID))
        {
            // 悬停时根据位置切换光标
            if (isNearRightEdge(e->x()))
                setCursorShape(Qt::SplitHCursor);
            else
                setCursorShape(Qt::ArrowCursor);
        }
    }

    void CHpfTableHeaderColumn::mouseReleaseEvent(QMouseEvent* e)
    {
        CWidget::mouseReleaseEvent(e);

        if (e->button() != Qt::LeftButton)
            return;

        if (m_bDragging)
        {
            m_bDragging = false;
            // 最终宽度已在 mouseMove 中持续更新, 这里只需重置光标
            setCursorShape(Qt::ArrowCursor);
        }
        else if (m_bPressed && m_bSortable && !isNumberColumn(m_nID) && !isPlaceholderColumn(m_nID))
        {
            // 判断是否为有效点击 (移动距离小于阈值)
            QPoint ptDelta = e->pos() - m_pressPos;
            if (qAbs(ptDelta.x()) <= TABLE_COL_RESIZE_THRESHOLD && qAbs(ptDelta.y()) <= TABLE_COL_RESIZE_THRESHOLD)
            {
                deliverEvent(EVT_TABLE_SORT_REQUEST, 0, static_cast<r_uint64>(m_nID));
            }
        }

        m_bPressed = false;
    }

}
