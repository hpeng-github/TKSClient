#include "CHpfTableBodyColumn.h"
#include "CHpfTableBody.h"
#include "Delegate/IBaseTableDelegate.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    /************************************************************************/
    /* class CHpfTableBodyColumn                                            */
    /************************************************************************/
    CHpfTableBodyColumn::CHpfTableBodyColumn(r_int32 nID, CHpfTableBody* pBody, QWidget* parent/* = nullptr*/)
        : CWidget("hpf_table_body_column", parent)
        , m_nID(nID)
        , m_pBody(pBody)
        , m_bLocked(false)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);

        m_qDelegate = QSharedPointer<IBaseTableDelegate>::create(nID, pBody);
    }

    CHpfTableBodyColumn::~CHpfTableBodyColumn()
    {

    }

    r_int32 CHpfTableBodyColumn::id() const
    {
        return m_nID;
    }

    r_int32 CHpfTableBodyColumn::rowHeight() const
    {
        return m_pBody->rowHeightWithLine();
    }

    r_int32 CHpfTableBodyColumn::rowTotalHeight() const
    {
        return m_pBody->rowTotalHeight();
    }

    r_int32 CHpfTableBodyColumn::rowStartIndex() const
    {
        return m_pBody->rowStartIndex();
    }

    r_int32 CHpfTableBodyColumn::rowEndIndex(bool bRender) const
    {
        return m_pBody->rowEndIndex(bRender, height());
    }

    r_int32 CHpfTableBodyColumn::rowCount() const
    {
        return TK_GETFUNC(m_pBody, rowCount, 0);
    }

    r_int32 CHpfTableBodyColumn::getAdaptiveWidth(bool bEstimate/* = true*/) const
    {
        TK_NULL(m_pBody, 0);

        r_int32 nAdaptiveWidth = 0;
        r_int32 nRowCount = rowCount();
        if (0 == nRowCount)
        {
            return nAdaptiveWidth;
        }

        r_int32 nMaxTextLength = 0;
        r_int32 nMaxPxWidth = 0;   // 缓存最宽文本的实际像素宽度
        QString qsMaxLengthText = "";
        QFontMetrics fm(TK_FNT(m_pBody->columnFont(m_nID)));

        // 估算视觉宽度: CJK 字符算 2, ASCII 算 1
        struct VisualWidth {
            r_int32 operator()(const QString& s) const {
                r_int32 w = 0;
                for (const QChar& ch : s)
                    w += (ch.unicode() >= 0x4E00 && ch.unicode() <= 0x9FFF) ? 2 : 1;
                return w;
            }
        };
        VisualWidth visualWidth;

        r_int32 nIndex = 0;
        if (TABLE_NUMBER_COL_ID == m_nID)
        {
            nIndex = nRowCount - 1;
        }

        // 采样上限: 避免遍历全部行（如3045行→200行），列宽精度足够
        r_int32 nCheckLimit = (TABLE_NUMBER_COL_ID == m_nID) ? nRowCount : qMin(nRowCount, 200);

        for (; nIndex < nCheckLimit; ++nIndex)
        {
            const QString& qsText = TK_GETFUNC(m_pBody, getDisplayQString, "", m_nID, nIndex);
            // 多行文本 ('\n' 分隔): 取最宽的一行测列宽, 而非整体拼接
            QStringList lines = qsText.split('\n');
            for (const QString& qsLine : lines)
            {
                if (bEstimate)
                {
                    r_int32 nLength = visualWidth(qsLine);
                    if (nLength < nMaxTextLength)
                        continue;
                    if (nLength == nMaxTextLength)
                    {
                        r_int32 nPx = fm.horizontalAdvance(qsLine);
                        if (nPx <= nMaxPxWidth)
                            continue;
                        nMaxPxWidth = nPx;
                    }
                    else
                    {
                        nMaxPxWidth = fm.horizontalAdvance(qsLine);
                    }
                    nMaxTextLength = nLength;
                    qsMaxLengthText = qsLine;
                }
                else
                {
                    r_int32 nWidth = fm.horizontalAdvance(qsLine);
                    if (nWidth > nAdaptiveWidth)
                    {
                        nAdaptiveWidth = nWidth;
                    }
                }
            }
        }

        if (bEstimate)
        {
            nAdaptiveWidth = fm.horizontalAdvance(qsMaxLengthText);
        }
        return nAdaptiveWidth + TABLE_COL_MINIMUM_MARGIN * 2 + m_pBody->borderWidth() * 2;
    }

    r_int32 CHpfTableBodyColumn::getAdaptiveRowWidth(r_int32 nRowIndex) const
    {
        TK_NULL(m_pBody, 0);

        const QString& qsText = TK_GETFUNC(m_pBody, getDisplayQString, "", m_nID, nRowIndex);

        QFontMetrics fm(TK_FNT(m_pBody->columnFont(m_nID)));
        // 多行文本: 取最宽的一行
        r_int32 nMaxWidth = 0;
        QStringList lines = qsText.split('\n');
        for (const QString& qsLine : lines)
        {
            r_int32 nWidth = fm.horizontalAdvance(qsLine);
            if (nWidth > nMaxWidth)
                nMaxWidth = nWidth;
        }
        return nMaxWidth;
    }

    r_int32 CHpfTableBodyColumn::vOffset() const
    {
        return TK_GETFUNC(m_pBody, vOffset, 0);
    }

    QRect CHpfTableBodyColumn::cellRectOuter(r_int32 nRowIndex) const
    {
        r_int32 nX = 0;
        r_int32 nY = m_pBody->borderWidth() + rowHeight() * nRowIndex - vOffset();
        r_int32 nWidth = width();
        r_int32 nHeight = m_pBody->rowHeight();
        return QRect(nX, nY, nWidth, nHeight);
    }

    QRect CHpfTableBodyColumn::cellRectInner(r_int32 nRowIndex) const
    {
        r_int32 nX = m_pBody->borderWidth();
        r_int32 nY = m_pBody->borderWidth() + rowHeight() * nRowIndex - vOffset();
        r_int32 nWidth = width() - m_pBody->borderWidth() * 2;
        r_int32 nHeight = m_pBody->rowHeight();
        return QRect(nX, nY, nWidth, nHeight);
    }

    QRect CHpfTableBodyColumn::cellRect(r_int32 nRowIndex) const
    {
        return m_bLocked ? cellRectOuter(nRowIndex) : cellRectInner(nRowIndex);
    }

    void CHpfTableBodyColumn::setDelegate(IBaseTableDelegateQtr qDelegate)
    {
        m_qDelegate = qDelegate;
    }

    void CHpfTableBodyColumn::paintEvent(QPaintEvent* e)
    {
        TK_NULL(m_pBody);
        TK_NULL(m_qDelegate);

        QRect rtUpdate = e->rect();

        QRect rtSelect;
        QVector<QRect> selectRts;
        bool bDrawUnderLine = !m_pBody->hasFlag(TF_MULTI_SELECT) && m_pBody->hasFlag(TF_UNDERLINE_WHEN_SELECTED);
        r_int32 nRowLastetSelectIndex = -1;

        // 用 update rect 限制遍历范围, 避免遍历全部可见行
        r_int32 nRH = rowHeight();
        r_int32 nBorderW = m_pBody->borderWidth();
        r_int32 nVOff = vOffset();
        r_int32 nRowStartIndex = qMax(rowStartIndex(), (rtUpdate.y() + nVOff - nBorderW) / nRH);
        r_int32 nRowEndIndex = qMin(rowEndIndex(false), (rtUpdate.bottom() + nVOff - nBorderW) / nRH);
        const QFont* fnt = TK_FONT(m_pBody->columnFont(m_nID));
        r_uint64 fntHash = TK_FONTHASH(*fnt);
        r_int32 nHoverRow = m_pBody->hoverRow();

        double dpr = devicePixelRatioF();
        if (dpr <= 0) dpr = 1.0;

        QPainter painter(this);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
        painter.setFont(*fnt);

        // 仅填充 update 区域背景（用 body 背景色，适配深色行情表格）
        QColor clrBodyBg = TK_CLR(m_pBody->backgroundColor());
        painter.fillRect(rtUpdate, clrBodyBg);

        for (r_int32 nIndex = nRowStartIndex; nIndex < qMin(nRowEndIndex + 1, m_pBody->rowCount()); ++nIndex)
        {
            QRect rt = cellRect(nIndex);
            QRect rtFull(0, rt.y(), width(), rt.height());  // 背景填满列宽，消除列间间隙

            // 1. 交替行背景（深色 body 用 lighter 派生交替色）
            if (nIndex % 2 == 0)
                painter.fillRect(rtFull, clrBodyBg);
            else
                painter.fillRect(rtFull, clrBodyBg.lightness() < 128 ? clrBodyBg.lighter(115) : TK_CLR(CLR_TABLE_RowAlt));

            // 2. Data 背景
            EThemeColor bgColor = m_pBody->getBackgroundColor(nIndex);
            if (CLR_NONE != bgColor)
                painter.fillRect(rtFull, TK_CLR(bgColor));

            // 3. Hover 背景（非选中行）
            if (nIndex == nHoverRow && !m_pBody->isRowSelected(nIndex))
                painter.fillRect(rtFull, TK_CLR(m_pBody->getHoverColor()));

            // 4. 选中背景（非下划线模式）
            bool bSelected = m_pBody->isRowSelected(nIndex);
            if (bSelected && !bDrawUnderLine)
                painter.fillRect(rtFull, TK_CLR(m_pBody->getSelectedColor()));

            // 5. 文本 (Delegate 负责文本, 可 override handlePaint 叠加背景)
            IBaseTableDataQtr qData = TK_GETFUNC(m_pBody, getDataByIndex, IBaseTableDataQtr(), nIndex);
            TK_CALLFUNC(m_qDelegate, handlePaint, painter, nIndex, rt, fntHash, *fnt, qData);

            // 6. 选中区域收集（用全宽，边框线跨列连贯）
            if (bSelected)
            {
                if (bDrawUnderLine)
                {
                    rtSelect = QRect(0, rt.y() - 1, width(), rt.height() + m_pBody->borderWidth() * 2);
                    selectRts.push_back(rtSelect);
                }
                else
                {
                    if (-1 == nRowLastetSelectIndex)
                    {
                        nRowLastetSelectIndex = nIndex;
                        rtSelect = QRect(0, rt.y() - 1, width(), rt.height() + m_pBody->borderWidth() * 2);
                    }
                    else
                    {
                        r_int32 nCount = nIndex - nRowLastetSelectIndex;
                        if (1 == nCount)
                        {
                            r_int32 nHeight = rtSelect.bottom() + rt.height() + m_pBody->borderWidth();
                            rtSelect.setBottom(nHeight);
                            nRowLastetSelectIndex = nIndex;
                            continue;
                        }
                        else
                        {
                            selectRts.push_back(rtSelect);
                            nRowLastetSelectIndex = nIndex;
                            rtSelect = QRect(0, rt.y() - 1, width(), rt.height() + m_pBody->borderWidth() * 2);
                        }
                    }
                }
            }
        }

        // 填充数据行下方所有剩余空白区域，用画布底色统一填充（不交替着色）
        r_int32 nDataRowEnd = qMin(nRowEndIndex + 1, m_pBody->rowCount());
        r_int32 nRowEndIndexWithEmptyRow = rowEndIndex(true);
        r_int32 nEmptyStart = qMax(nDataRowEnd, (rtUpdate.y() + nVOff - nBorderW) / nRH);
        r_int32 nEmptyEnd = qMin(nRowEndIndexWithEmptyRow, (rtUpdate.bottom() + nVOff - nBorderW) / nRH);
        for (r_int32 nEmptyIndex = nEmptyStart; nEmptyIndex <= nEmptyEnd; ++nEmptyIndex)
        {
            QRect rtEmpty = cellRect(nEmptyIndex);
            QRect rtFull(0, rtEmpty.y(), width(), rtEmpty.height());
            painter.fillRect(rtFull, clrBodyBg);
        }

        if (!rtSelect.isEmpty())
        {
            selectRts.append(rtSelect);
        }

        // 画选中状态
        if (!selectRts.empty())
        {
            painter.save();
            for (r_int32 nIndex = 0; nIndex < selectRts.size(); ++nIndex)
            {
                QRect& rt = selectRts[nIndex];
                if (bDrawUnderLine)
                {
                    QPen pen(TK_CLR(CLR_LINE_StockTableUnder));
                    pen.setWidthF(1.0 / dpr);
                    painter.setPen(pen);
                    painter.drawLine(QPointF(rt.left(), rt.bottom()), QPointF(rt.right(), rt.bottom()));
                }
                else
                {
                    // 选中背景已在 step 4 画过，这里只画边框线
                    QPen pen(TK_CLR(CLR_TABLE_SelectedBorder));
                    pen.setWidthF(1.0 / dpr);
                    painter.setPen(pen);
                    painter.drawLine(QPointF(rt.left(), rt.bottom()), QPointF(rt.right() + 1, rt.bottom()));
                    painter.drawLine(QPointF(rt.left(), rt.top()), QPointF(rt.right() + 1, rt.top()));
                }
            }
            painter.restore();
        }

        // 水平网格线（可选，TF_SHOW_ROW_GRID 控制）
        if (m_pBody->hasFlag(TF_SHOW_ROW_GRID))
        {
            QPen gridPen(TK_CLR(CLR_TABLE_GridLine));
            gridPen.setWidthF(1.0 / dpr);
            painter.setPen(gridPen);
            r_int32 nBorderW = m_pBody->borderWidth();
            r_int32 nRowH = rowHeight();
            for (r_int32 nIndex = nRowStartIndex; nIndex <= nRowEndIndex; ++nIndex)
            {
                double dY = nBorderW + nRowH * nIndex - vOffset() + 0.5 / dpr;
                if (dY >= 0 && dY < height())
                {
                    painter.drawLine(QPointF(0, dY), QPointF(width(), dY));
                }
            }
        }
    }
}
