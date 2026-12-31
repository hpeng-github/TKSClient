/**
 *  自定义背景对话框
 *
 */

#ifndef __TKB_LIBRARY_BASEDIALOG_CCUSTOMDIALOG_H__
#define __TKB_LIBRARY_BASEDIALOG_CCUSTOMDIALOG_H__

#include "IBaseDialog.h"

namespace tkb
{
    // 前项声明
    class CJiuGongImage;

    class DLL_TRANS_BASEDIALOG CCustomDialog : public IBaseDialog
    {
    public:
        // 图片位置枚举
        enum EImagePosition
        {
            POS_FULL,       // 全屏
            POS_TOP,        // 顶部
            POS_BOTTOM,     // 底部
            POS_LEFT,       // 左侧
            POS_RIGHT,      // 右侧
        };

        CCustomDialog(
            r_int32 nBorderMargin,
            r_int32 nTitleHeight,
            const char* szImageFile,
            r_int32 nSrcImageX1,
            r_int32 nSrcImageX2,
            r_int32 nSrcImageY1,
            r_int32 nSrcImageY2,
            QWidget* parent = nullptr
        );
        virtual ~CCustomDialog();

        // 设置背景颜色（图片覆盖不到的区域）
        void setBackgroundColor(const QColor& color);

        // 设置图片显示区域
        // position: 图片位置（上/下/左/右/全屏）
        // nSize: 图片尺寸（高度或宽度），根据position自动判断
        void setImageRegion(EImagePosition position, r_int32 nSize = -1);

        // 设置是否绘制窗口外边框（关闭后由子类自行绘制）
        void setBorderVisible(bool bVisible);

        // 设置边框颜色 (默认取主题 CLR_BasicBorder)
        void setBorderColor(const QColor& color);

    protected:
        void paintEvent(QPaintEvent* e);

        CJiuGongImage*                                  m_pBackImg;
        QColor                                          m_backgroundColor;    // 背景色
        QColor                                          m_borderColor;        // 边框色
        QPixmap                                         m_cachePixmap;        // 缓存的绘制结果
        EImagePosition                                  m_imagePosition;      // 图片位置
        r_int32                                             m_nImageSize;         // 图片尺寸（高度或宽度）
        bool                                            m_bBorderVisible;     // 是否绘制外边框
    };
}
#endif
