/****************************************************************************
 *  @brief   双行表格代理 (Dual-Line Delegate)
 *           每个 cell 内画两行文本, 每行可独立设置颜色/对齐/字体
 *
 *  @author  hxp
 *  @date    2026-12-08
 ****************************************************************************/

#ifndef __TKB_LIBRARY_BASETABLE_CDUALLINEDELEGATE_H__
#define __TKB_LIBRARY_BASETABLE_CDUALLINEDELEGATE_H__

#include "IBaseTableDelegate.h"
#include <UiResource/CThemeDef.h>

namespace tkb
{
    class DLL_TRANS_BASETABLE CDualLineDelegate : public IBaseTableDelegate
    {
    public:
        CDualLineDelegate(r_int32 nColID, CHpfTableBody* pBody);

        /// 设置行对齐 (nLine: 0=上行, 1=下行)
        void setLineAlign(r_int32 nLine, EAligns align);

        /// 设置行固定颜色 (与 setLineUseDataColor 互斥, 后设的生效)
        void setLineColor(r_int32 nLine, EThemeColor color);

        /// 设置行是否用数据动态取色 (true=调 getTextColor(colID))
        void setLineUseDataColor(r_int32 nLine, bool bUse);

        /// 设置行字体 (空 QFont = 用列字体)
        void setLineFont(r_int32 nLine, const QFont& font);

        /// 设置两行间距 (px), 默认 2
        void setLineSpacing(r_int32 nSpacing) { m_nLineSpacing = nSpacing; }

        /// 设置行垂直微调 (px, 负值上移), 用于补偿字体形态造成的视觉偏差, 默认 0
        void setLineOffsetY(r_int32 nLine, r_int32 nOffsetY);

        virtual void handlePaint(QPainter& painter, r_int32 nRowIndex, const QRect& rect,
                                 r_uint64 fntHash, const QFont& fnt, const IBaseTableDataQtr& qData) override;

        virtual r_int32 columnMargin() const override { return 6; }

    private:
        struct LineSpec
        {
            EAligns      align   = ALN_LEFT | ALN_VCENTER;
            EThemeColor  color   = CLR_TXT_Normal;
            bool         useDataColor = false;
            QFont        font;
            bool         useCustomFont = false;  // true=用自定义字体, false=用列字体
            r_int32      nOffsetY = 0;           // 行垂直微调 (px)
        };

        LineSpec m_specs[2];  // 0=上行, 1=下行
        r_int32 m_nLineSpacing = 2;  // 两行间距 (px)
    };
}

#endif // __TKB_LIBRARY_BASETABLE_CDUALLINEDELEGATE_H__
