#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CTEXTWIDGET_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CTEXTWIDGET_H__

#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    class DLL_TRANS_CUSTOMWIDGET CTextWidget : public CWidget
    {
    public:
        CTextWidget(const QString& qsText, QWidget* parent = nullptr);
        CTextWidget(r_int32 nID, const QString& qsText, bool bClickable, QWidget* parent = nullptr);
        virtual ~CTextWidget();

        QString getText() const;
        void setText(const QString& qsText, const r_int32 nMaxLineCount = 100000);

        EThemeFont getFont() const;
        EThemeColor getColor() const;
        EThemeColor getShadowColor() const;

        void setFontKey(EThemeFont eThemeFont);
        void setColorKey(EThemeColor eThemeColor);
        void setDisableColorKey(EThemeColor eThemeColor);

        r_int32 flag() const;
        void setFlag(r_int32 nFlag);

        r_int32 getLineSpace() const;
        void setLineSpace(r_int32 nLineSpace);

        void setTight(bool bTight);
        void setEnabled(bool bEnabled);
        void setShadowInfo(r_int32 nXOffset, r_int32 nYOffset, EThemeColor eThemeColor, EThemeColor eThemeDisableColor);
        r_int32 heightForWidth(r_int32 nWidth) const;

        virtual QSize sizeHint() const;
        virtual QSize minimumSizeHint() const;

        r_int32 textAttribute()const;
        void setTextAttribute(r_int32 nAttribute);

    protected:
        void paintEvent(QPaintEvent* e);
        void resizeEvent(QResizeEvent* e);
        void mouseMoveEvent(QMouseEvent* e);
        void mousePressEvent(QMouseEvent* e);
        void leaveEvent(QEvent* e);
        void showEvent(QShowEvent* e);

    protected:
        virtual void scaleChanged() override;

        void init();
        void resetSize(QSize size);
        void splitShowLines(QSize size);
        void splitNatrualLines();
        void resetCacheData();
        void resetHintSize();
        void resetDefaultSize();
        void resetCurrentWidthSize();

        r_int32 getDrawFlag() const;
        r_int32 getTextLineHeight() const;
        bool isMultiLine() const;

        const bool                  c_bClickable;
        const r_int32                   c_nID;
        r_int32                         m_nFlag;
        r_int32                         m_nMaxLineCount;
        r_int32                         m_nAttribute;
        r_int32                         m_nLineSpace;
        r_int32                         m_nShadowXOffset;
        r_int32                         m_nShadowYOffset;
        mutable r_int32                 m_nCurrentWidth;
        mutable r_int32                 m_nCurrentHeight;
        bool                        m_bShowShadow;
        bool                        m_bTight;
        bool                        m_bHovered;
        bool                        m_bEnabled;
        EThemeFont                  m_font;
        EThemeColor                 m_color;
        EThemeColor                 m_disableColor;
        EThemeColor                 m_shadowColor;
        EThemeColor                 m_shadowDisableColor;
        QString                     m_qsText;
        QVector<QString>            m_vNatrualLines;
        QVector<QString>            m_vLines;
    };
}
#endif