/***
  *  公共结构
  *
  *  @since  2022-8-22
***/

#ifndef __TKU_UTILS_UI_COMMONSTRUCT_H__
#define __TKU_UTILS_UI_COMMONSTRUCT_H__

#include <string>
#include <UiResource/CThemeDef.h>

namespace tkb
{
    /**
     *  边距信息
    */
    class DLL_TRANS_UIUTILS CSpaceInfo
    {
    public:
        CSpaceInfo();
        CSpaceInfo(r_int32 nLeft, r_int32 nTop, r_int32 nRight, r_int32 nBottom);

        r_int32 left() const;
        r_int32 top() const;
        r_int32 right() const;
        r_int32 bottom() const;
        r_int32 horizontalSpace() const;
        r_int32 verticalSpace() const;

        r_int32                       m_nLeft;
        r_int32                       m_nTop;
        r_int32                       m_nRight;
        r_int32                       m_nBottom;
    };


    /**
     *  文本辅助类
     *  提供文本区域大小计算的功能
    **/
    class DLL_TRANS_UIUTILS CSimpleText
    {
    public:
        CSimpleText();
        CSimpleText(const QString& qsText, EThemeColor eThemeColor, EThemeFont eThemeFont);
        virtual ~CSimpleText();

        static QSize getSize(const QString& qsText, EThemeFont eThemeFont);
        static QSize getSize(const QString& qsText, const QFont* pFont);
        static QSize getTightSize(const QString& qsText, EThemeFont eThemeFont);
        static QSize getTightSize(const QString& qsText, const QFont* pFont);


        /**
         *  得到大小
         */
        virtual QSize getSize(bool bBold = false) const;
        virtual QSize getTightSize(bool bBold = false) const;

        /**
         *  绘制文本
         *  @param  painter    绘制工具
         *  @param  x           左上角x坐标
         *  @param  y           左上角y坐标
         *  @param  width       目标区域宽度
         *  @param  height      目标区域高度
         *  @param  flags       标记位
         *  @param  bUnderline  是否画下划线
         *  @param  bBold       是否加粗
         */
        virtual void drawText(QPainter* painter, r_int32 x, r_int32 y, r_int32 width, r_int32 height, r_int32 flags, bool bUnderline = false, bool bBold = false) const;

        /**
         *  绘制文本
         *  @param  painter    绘制工具
         *  @param  rcText      目标区域
         *  @param  flags       标记位
         *  @param  bUnderline  是否画下划线
         *  @param  bBold       是否加粗
         */
        virtual void drawText(QPainter* painter, const QRect& rcText, r_int32 flags, bool bUnderline = false, bool bBold = false) const;
        virtual void drawText(QPainter* painter, const QRectF& rcText, r_int32 flags, bool bUnderline = false, bool bBold = false) const;

        /**
         *  绘制文本
         *  @param  painter    绘制工具
         *  @param  x           左上角x坐标
         *  @param  y           左上角y坐标
         *  @param  bUnderline  是否画下划线
         *  @param  bBold       是否加粗
         */
        virtual void drawText(QPainter* painter, r_int32 x, r_int32 y, bool bUnderline = false, bool bBold = false) const;

        /**
         *  根据指定宽度，栽掉右边一些字符，保证不超过宽度。
         *  最少保留一个字符。
         *  采用二分查找，加快速度。
         *  @param  nWidth      宽度
         */
        virtual void limitWidth(r_int32 nWidth, const QString& qsPostFix);

        /**
         *    根据指定宽度和行数，裁掉一些字符。
         *  调用limieWidth实现
         *  如果qsPostFix不为空且确实裁掉了字符，则以qsPostFix结尾（如“……”）
         *
         *  @param  nWidth      宽度
         *  @param  nLineCount  行数
         *  @param  qsPostFix   省略符，如“……”
         *  @return             是否完整保留了全文（没有省略任何字符）
         */
        virtual bool limitMultiLineWidth(r_int32 nWidth, r_int32 nLineCount, const QString& qsPostFix);

        QString                 m_qsText;         // 文本
        EThemeColor             m_textColor;      // 颜色
        EThemeFont              m_textFont;       // 字体
    };


    class DLL_TRANS_UIUTILS CSimpleTextImpl : public CSimpleText
    {
    public:
        CSimpleTextImpl();
        CSimpleTextImpl(const QString& qsText, EThemeColor eThemeColor, EThemeFont eThemeFont);
        virtual ~CSimpleTextImpl();

        /**
         *  测量宽高
         */
        void measure(bool bBold = false);

        r_int16                 m_nWidth;
        r_int16                 m_nHeight;
    };


    /****************************************************************************
     *  @brief   可缓存绘图用 Pixmap 封装类
     *
     *  @details
     *    在普通 QPixmap 基础上增加 “是否需要重绘” 标记。
     *    适合高性能绘图（例如 K 线图、坐标网格等）的缓存管理。
     *
     *  @author  hxp
     *  @date    2025-10-23
     ****************************************************************************/
    class DLL_TRANS_UIUTILS CPixmap : public QPixmap
    {
    public:
        CPixmap();
        CPixmap(r_int32 w, r_int32 h);
        CPixmap(const QSize& size);
        CPixmap(const CPixmap& other);
        CPixmap(CPixmap&& other);
        CPixmap(const QString& fileName, const char* format = nullptr, Qt::ImageConversionFlags flags = Qt::AutoColor);
        explicit CPixmap(QPlatformPixmap* data);
        virtual ~CPixmap();

        CPixmap& operator=(const CPixmap& other);

        inline void makeRedraw();
        inline void resetRedraw();
        inline bool redraw() const;

    private:
        bool                                m_bRedraw;
    };
}
#endif