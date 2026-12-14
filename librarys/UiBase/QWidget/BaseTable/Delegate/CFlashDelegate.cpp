#include "CFlashDelegate.h"
#include <UiResource/CThemeManager.h>
#include <QDateTime>

namespace tkb
{
    /************************************************************************/
    /* CFlashDelegate                                                       */
    /************************************************************************/
    CFlashDelegate::CFlashDelegate(r_int32 nColID, CHpfTableBody* pBody)
        : IBaseTableDelegate(nColID, pBody)
        , m_colorUp(CLR_TABLE_FlashUp)
        , m_colorDown(CLR_TABLE_FlashDown)
        , m_nMaxAlpha(80)
        , m_nDecayMs(1500)    // 1.5 秒衰变
    {
        m_elapsed.start();
    }

    CFlashDelegate::~CFlashDelegate()
    {
    }

    void CFlashDelegate::setDecayParams(r_int32 nMaxAlpha, r_int32 nDecayMs)
    {
        m_nMaxAlpha = nMaxAlpha;
        m_nDecayMs = nDecayMs;
    }

    void CFlashDelegate::setFlashColorUp(EThemeColor color)
    {
        m_colorUp = color;
    }

    void CFlashDelegate::setFlashColorDown(EThemeColor color)
    {
        m_colorDown = color;
    }

    void CFlashDelegate::flashRow(r_int32 nRowIndex, EFlashDir dir)
    {
        if (nRowIndex < 0)
            return;

        m_flashRows[nRowIndex] = FlashRowData{ dir, m_elapsed.elapsed() };
    }

    void CFlashDelegate::clear()
    {
        m_flashRows.clear();
    }

    bool CFlashDelegate::tick()
    {
        if (m_flashRows.isEmpty())
            return false;

        // 清理已过期行 (超过衰变时间)
        qint64 nNow = m_elapsed.elapsed();
        QList<r_int32> toRemove;
        for (QHash<r_int32, FlashRowData>::iterator it = m_flashRows.begin(); it != m_flashRows.end(); ++it)
        {
            if (nNow - it.value().startMs >= m_nDecayMs)
                toRemove.append(it.key());
        }
        for (r_int32 nRow : toRemove)
            m_flashRows.remove(nRow);

        return !m_flashRows.isEmpty();
    }

    bool CFlashDelegate::hasActiveFlash() const
    {
        return !m_flashRows.isEmpty();
    }

    void CFlashDelegate::handlePaint(QPainter& painter, r_int32 nRowIndex, const QRect& rect,
                                     r_uint64 fntHash, const QFont& fnt, const IBaseTableDataQtr& qData)
    {
        // 按流逝时间计算 alpha (不依赖快速定时器, 适配低频刷新)
        QHash<r_int32, FlashRowData>::const_iterator it = m_flashRows.constFind(nRowIndex);
        if (it != m_flashRows.constEnd())
        {
            const FlashRowData& st = it.value();
            qint64 nElapsed = m_elapsed.elapsed() - st.startMs;
            if (nElapsed < m_nDecayMs)
            {
                // 线性衰减: alpha = maxAlpha * (1 - elapsed / decayMs)
                double dRatio = 1.0 - (double)nElapsed / m_nDecayMs;
                r_int32 nAlpha = (r_int32)(m_nMaxAlpha * dRatio);
                if (nAlpha > 0)
                {
                    QColor clrBase = TK_CLR(st.dir == FD_Up ? m_colorUp : m_colorDown);
                    QColor clrFade = QColor(clrBase.red(), clrBase.green(), clrBase.blue(), nAlpha);
                    painter.fillRect(rect, clrFade);
                }
            }
        }

        // 调基类画文本
        IBaseTableDelegate::handlePaint(painter, nRowIndex, rect, fntHash, fnt, qData);
    }
}
