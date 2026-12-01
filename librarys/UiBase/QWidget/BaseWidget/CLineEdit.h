#ifndef __TKB_LIBRARY_BASEWIDGET_CLINEEDIT_H__
#define __TKB_LIBRARY_BASEWIDGET_CLINEEDIT_H__

#include <UiEvent/CEventWidgetT.h>
#include <utils_ui/commonStruct.h>
#include <UiResource/IUiResourceHandler.h>

namespace tkb
{
    class DLL_TRANS_BASEWIDGET CLineEdit : public CEventWidgetT<QLineEdit>, public IUiResourceHandler
    {
        Q_OBJECT
    public:
        CLineEdit(int nID, QWidget* parent = nullptr);
        CLineEdit(
            int nID,
            const char* const szImage,
            int nSrcImageX1,
            int nSrcImageX2,
            int nSrcImageY1,
            int nSrcImageY2,
            QWidget* parent = nullptr
        );
        virtual ~CLineEdit();

        int toInt() const;
        double toDouble() const;
        long long toLongLong() const;
        QString toString() const;

        virtual void setInt(int nValue);
        virtual void setDouble(double dValue);
        virtual void setLongLong(long long llValue);
        virtual void setString(const QString& qsText);

        void setValueType(QVariant::Type eType);
        QVariant::Type getValueType() const;

        void setTextRs(const QString& qsText);
        void setColorKey(EThemeColor eThemeColor);
        void setTextFontKey(EThemeFont eThemeFont);
        void setEmptyHintText(const QString& qsText);
        void setEmptyHintColor(EThemeColor eThemeColor);
        void setEmptyHintFont(EThemeFont eThemeFont);
        void setAutoSelectAll(bool bSelectAll);
        void setShowInvalidHint(bool bHint);

        tku::EFormatFlag numberFlag()const;
        void setNumberFormatFlag(tku::EFormatFlag eFlag);
        QString getNumberFlagText(const QString& qsText)const;
        QString getOriginalText()const;
        QRect getTipShowRect()const;

        void setShowTip(bool showTipFlag);
        void setClearFocusWhenEnterPressed(bool bClear);

    protected Q_SLOTS:
        void slotTimeout();
        void slotReturnPressed();
        void slotEditingFinished();
        void slotTextEdited(const QString& qsText);
        void slotTextChanged(const QString& qsText);
        void slotIntInvalidMinStep(int);
        void slotIntInvalidate(int, int);
        void slotDoubleInvalidMinStep(double);
        void slotDoubleInvalidate(double, double);
        void slotLongLongInvalidMinStep(long long);
        void slotLongLongInvalidate(long long, long long);

    protected:
        bool eventFilter(QObject* obj, QEvent* e);
        void paintEvent(QPaintEvent* e);
        void resizeEvent(QResizeEvent* e);
        void focusInEvent(QFocusEvent* e);
        void focusOutEvent(QFocusEvent* e);
        void keyPressEvent(QKeyEvent* e);
        void keyReleaseEvent(QKeyEvent* e);
        void mousePressEvent(QMouseEvent* e);
        void contextMenuEvent(QContextMenuEvent* e);
        void mouseMoveEvent(QMouseEvent* e);

    protected:
        virtual void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd) override;
        virtual void scaleChanged() override;
        virtual void resetLayout(QSize size);
        virtual void onEditingFinished();
        virtual bool handleEvent(int nEventID, int nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void resetSpinVisibility();
        void resetTextLeftMargin(int nLeftMargin);
        void resetTextRightMargin(int nRightMargin);

        QString formatInvalidMessage(int nBottom, int nTop) const;
        QString formatInvalidMessage(double dBottom, double dTop) const;
        QString formatInvalidMessage(long long llBottom, long long llTop) const;

        const int                      c_nID;
        tku::EFormatFlag               m_nNumberFormat;
        bool                           m_bShowTip;
        bool                           m_bAutoSelectALL;
        bool                           m_bFirstMousePress;
        bool                           m_bShowLabelBackground;
        bool                           m_bShowInvalidateTip;     // 是否显示 过滤失败 提示
        bool                           m_bClearFocusWhenEnterPressed;
        QVariant::Type                 m_eValueType;
        QRect                          m_rtTipShow;

        QString                        m_qsTip;
        QString                        m_qsEmptyHintText;

        EThemeFont                     m_textFont;
        EThemeFont                     m_hintTextFont;
        EThemeFont                     m_labelTextFont;
        EThemeColor                    m_labelTextColor;
        EThemeColor                    m_labelBackColor;
        EThemeColor                    m_hintTextColor;
        const QPixmap*                 m_pIcon;
    };
}
#endif