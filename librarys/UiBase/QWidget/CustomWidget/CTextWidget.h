#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CTEXTWIDGET_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CTEXTWIDGET_H__

#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    class DLL_TRANS_CUSTOMWIDGET CTextWidget : public CWidget
    {
    public:
        CTextWidget(const QString& qsText, QWidget* parent = nullptr);
        CTextWidget(int nID, const QString& qsText, bool bClickable, QWidget* parent = nullptr);
        virtual ~CTextWidget();

        QString getText() const;
        void setText(const QString& qsText, const int nMaxLineCount = 100000);

        EThemeFont getFont() const;
        EThemeColor getColor() const;
        EThemeColor getShadowColor() const;

        void setFontKey(EThemeFont eThemeFont);
        void setColorKey(EThemeColor eThemeColor);
        void setDisableColorKey(EThemeColor eThemeColor);

        int flag() const;
        void setFlag(int nFlag);

        int getLineSpace() const;
        void setLineSpace(int nLineSpace);

        void setTight(bool bTight);
        void setEnabled(bool bEnabled);
        void setShadowInfo(int nXOffset, int nYOffset, EThemeColor eThemeColor, EThemeColor eThemeDisableColor);
        int heightForWidth(int nWidth) const;

        virtual QSize sizeHint() const;
        virtual QSize minimumSizeHint() const;

        int textAttribute()const;
        void setTextAttribute(int nAttribute);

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

        int getDrawFlag() const;
        int getTextLineHeight() const;
        bool isMultiLine() const;

        const bool                  c_bClickable;
        const int                   c_nID;
        int                         m_nFlag;
        int                         m_nMaxLineCount;
        int                         m_nAttribute;
        int                         m_nLineSpace;
        int                         m_nShadowXOffset;
        int                         m_nShadowYOffset;
        mutable int                 m_nCurrentWidth;
        mutable int                 m_nCurrentHeight;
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