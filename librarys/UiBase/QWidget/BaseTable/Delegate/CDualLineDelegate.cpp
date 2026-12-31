#include "CDualLineDelegate.h"
#include "../CHpfTableBody.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    /************************************************************************/
    /* class CDualLineDelegate                                              */
    /************************************************************************/
    CDualLineDelegate::CDualLineDelegate(r_int32 nColID, CHpfTableBody* pBody)
        : IBaseTableDelegate(nColID, pBody)
    {
    }

    void CDualLineDelegate::setLineAlign(r_int32 nLine, EAligns align)
    {
        if (nLine >= 0 && nLine < 2)
            m_specs[nLine].align = align;
    }

    void CDualLineDelegate::setLineColor(r_int32 nLine, EThemeColor color)
    {
        if (nLine >= 0 && nLine < 2)
        {
            m_specs[nLine].color = color;
            m_specs[nLine].useDataColor = false;
        }
    }

    void CDualLineDelegate::setLineUseDataColor(r_int32 nLine, bool bUse)
    {
        if (nLine >= 0 && nLine < 2)
            m_specs[nLine].useDataColor = bUse;
    }

    void CDualLineDelegate::setLineFont(r_int32 nLine, const QFont& font)
    {
        if (nLine >= 0 && nLine < 2)
        {
            m_specs[nLine].font = font;
            m_specs[nLine].useCustomFont = true;
        }
    }

    void CDualLineDelegate::setLineOffsetY(r_int32 nLine, r_int32 nOffsetY)
    {
        if (nLine >= 0 && nLine < 2)
            m_specs[nLine].nOffsetY = nOffsetY;
    }

    void CDualLineDelegate::handlePaint(QPainter& painter, r_int32 nRowIndex, const QRect& rect,
                                        r_uint64 fntHash, const QFont& fnt, const IBaseTableDataQtr& qData)
    {
        TK_NULL(qData);
        TK_NULL(m_pBody);

        // 获取单元格文本, 按 '\n' 拆分为两行
        QString qsText = qData->getDisplayQString(m_nColumnID);
        if (qsText.isEmpty())
            return;

        QStringList lines = qsText.split('\n');
        r_int32 nLineCount = lines.size();
        if (nLineCount > 2) nLineCount = 2;  // 最多两行

        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing, true);

        for (r_int32 i = 0; i < nLineCount; ++i)
        {
            const LineSpec& spec = m_specs[i];

            // 双行/单行行矩形统一由基类 dualLineRect 计算
            QRect rtLine = dualLineRect(rect, i, nLineCount, m_nLineSpacing);
            rtLine.translate(0, spec.nOffsetY);

            // 字体
            painter.setFont(spec.useCustomFont ? spec.font : fnt);

            // 颜色
            if (spec.useDataColor)
                painter.setPen(TK_CLR(qData->getTextColor(m_nColumnID)));
            else
                painter.setPen(TK_CLR(spec.color));

            // 对齐: EAligns 与 Qt::AlignmentFlag 值一致 (见 commonDef.h)
            painter.drawText(rtLine, spec.align, lines[i]);
        }
    }

}
