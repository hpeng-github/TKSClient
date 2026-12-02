/****************************************************************************
 *  @brief   闪烁代理控件 — 最新价变化时按涨跌方向高亮单元格背景
 *
 *  时间驱动闪烁: 不依赖快速定时器, 在重绘时按流逝时间计算 alpha,
 *  适配低频刷新(3s)场景, 闪烁2秒内自然衰减。
 *
 *  @author  hxp
 *  @date    2025-11-24
 ****************************************************************************/

#ifndef __TKB_LIBRARY_BASETABLE_CFLASHDELEGATE_H__
#define __TKB_LIBRARY_BASETABLE_CFLASHDELEGATE_H__

#include "IBaseTableDelegate.h"
#include <QHash>
#include <QElapsedTimer>

namespace tkb
{
    /// 闪烁方向
    enum EFlashDir
    {
        FD_Up,    // 涨 (红闪)
        FD_Down   // 跌 (绿闪)
    };

    class DLL_TRANS_BASETABLE CFlashDelegate : public IBaseTableDelegate
    {
    public:
        CFlashDelegate(r_int32 nColID, CHpfTableBody* pBody);
        virtual ~CFlashDelegate();

        void setFlashColorUp(EThemeColor color);
        void setFlashColorDown(EThemeColor color);

        /// 标记某行闪烁 (带涨跌方向), 记录触发时间戳
        void flashRow(r_int32 nRowIndex, EFlashDir dir);

        /// 清除全部闪烁状态
        void clear();

        /// 清理已过期的闪烁行 (衰减超过 m_nDecayMs), 返回是否仍有活跃行
        bool tick();

        bool hasActiveFlash() const;

        /// 设置衰变参数
        /// @param nMaxAlpha  初始 alpha (0~255)
        /// @param nDecayMs    衰变持续时间 (毫秒)
        void setDecayParams(r_int32 nMaxAlpha, r_int32 nDecayMs);

        // === override ===
        virtual void handlePaint(QPainter& painter, r_int32 nRowIndex, const QRect& rect,
                                 r_uint64 fntHash, const QFont& fnt, const IBaseTableDataQtr& qData) override;

    private:
        struct FlashRowData
        {
            EFlashDir   dir;
            qint64      startMs;    // 触发时间戳 (m_elapsed.elapsed())
        };

        QHash<r_int32, FlashRowData>                 m_flashRows;
        QElapsedTimer                                m_elapsed;   // 全局计时器
        EThemeColor                                  m_colorUp;
        EThemeColor                                  m_colorDown;
        r_int32                                          m_nMaxAlpha;
        r_int32                                          m_nDecayMs;  // 衰变持续时间
    };
    using CFlashDelegateQtr = QSharedPointer<CFlashDelegate>;
}

#endif // __TKB_LIBRARY_BASETABLE_CFLASHDELEGATE_H__
