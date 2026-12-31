#include "IBaseTableDelegate.h"
#include "../CHpfTableBody.h"
#include <utils_ui/commonFunc.h>
#include <UiResource/CThemeManager.h>

namespace tkb
{
    /************************************************************************/
    /* class IBaseTableDelegate                                             */
    /************************************************************************/
    IBaseTableDelegate::IBaseTableDelegate(r_int32 nColumnID, CHpfTableBody* pBody)
        : m_nColumnID(nColumnID)
        , m_pBody(pBody)
    {

    }

    IBaseTableDelegate::~IBaseTableDelegate()
    {

    }

    QRect IBaseTableDelegate::dualLineRect(const QRect& rect, r_int32 nLine, r_int32 nLineCount, r_int32 nLineSpacing) const
    {
        const r_int32 nMargin = columnMargin();
        if (nLineCount <= 1)
            return QRect(rect.left() + nMargin, rect.top(), rect.width() - nMargin * 2, rect.height());

        // 双行时按间距紧凑排列: 上行下移、下行上移, 使两行间距 = nLineSpacing
        const r_int32 nHalfH = rect.height() / 2;
        const r_int32 nYOffset = (nLine == 0) ? nLineSpacing : -nLineSpacing;
        return QRect(rect.left() + nMargin,
                     rect.top() + nLine * nHalfH + nYOffset,
                     rect.width() - nMargin * 2,
                     (nLine == 0) ? nHalfH : rect.height() - nHalfH);
    }

    void IBaseTableDelegate::handlePaint(QPainter& painter, r_int32 nRowIndex, const QRect& rect, r_uint64 fntHash, const QFont& fnt, const IBaseTableDataQtr& qData)
    {
        TK_NULL(qData);
        TK_NULL(m_pBody);

        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing, true);

        QRect rtText = rect;
        r_int32 nMargin = columnMargin();
        rtText.setLeft(rect.left() + nMargin);
        rtText.setRight(rect.right() - nMargin);

        QString qsText = "";
        if (TABLE_NUMBER_COL_ID == m_nColumnID)
        {
            qsText = QString::number(nRowIndex + 1);
        }
        else
        {
            qsText = qData->getDisplayQString(m_nColumnID);
        }

        if (qsText.isEmpty())
        {
            return;
        }

        painter.setPen(TK_CLR(qData->getTextColor(m_nColumnID)));

        QVector<QStaticTextQtr> vTexts;
        TK_STATICTEXTS(qsText, fntHash, fnt, vTexts);

        QSize theSize = tkb::limitWidth(vTexts, rtText.width(), TK_POSTFIX());

        r_int32 nX = rtText.left();
        r_int32 nY = rtText.top();
        tkb::EAligns alignFlags = ALN_CENTER;
        if (!isNumberColumn(m_nColumnID))
        {
            alignFlags = qData->alignFlag(m_nColumnID);
        }

        if (alignFlags & ALN_RIGHT)
        {
            nX = rtText.left() + rtText.width() - theSize.width();
        }
        else if (alignFlags & ALN_HCENTER)
        {
            nX = rtText.left() + (rtText.width() - theSize.width()) / 2;
        }

        if (alignFlags & ALN_BOTTOM)
        {
            nY = rtText.top() + rtText.height() - theSize.height();
        }
        else if (alignFlags & ALN_VCENTER)
        {
            nY = rtText.top() + (rtText.height() - theSize.height()) / 2;
            if (rtText.height() > 24)
            {
                nY += 1;
            }
        }

        r_int32 nLeft = nX;
        r_int32 nTextHeight = theSize.height();

        painter.save();
        for (QVector<QStaticTextQtr>::const_iterator iter = vTexts.begin(); iter != vTexts.end(); ++iter)
        {
            QStaticTextQtr pText = *iter;
            if (NULL != pText)
            {
                double dTop = nY + (nTextHeight - pText->size().height()) / 2;
                painter.drawStaticText(QPointF(nLeft, dTop), *pText);
                nLeft += pText->size().width();
            }
        }
        painter.restore();
    }
}
