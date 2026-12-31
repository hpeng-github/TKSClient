#ifndef __TKB_LIBRARY_BASEWIDGET_CCOMBOBOX_H__
#define __TKB_LIBRARY_BASEWIDGET_CCOMBOBOX_H__

#include <QtWidgets/qcombobox.h>
#include <QtWidgets/qlistview.h>
#include <UiEvent/CEventWidgetT.h>
#include <utils_ui/commonStruct.h>
#include <UiResource/IUiResourceHandler.h>

namespace tkb
{
    using IndexChangeCallback = boost::function<void(r_int32, QString)>;

    class DLL_TRANS_BASEWIDGET CComboBox : public CEventWidgetT<QComboBox>, public IUiResourceHandler
    {
        Q_OBJECT
    public:
        CComboBox(r_int32 nID, QWidget* parent = nullptr);
        virtual ~CComboBox();

        void hidePopup();
        void showPopup();
        void setEditable(bool bEditable);
        void setFontKey(EThemeFont eThemeFont);

        void removeView();
        void setViewWidth(r_int32 nWidth);
        void adjustViewWidthToContents();

        void setEnableDeFocusOutWhenPop(bool bEnable);
        void setIndexChangeCallbackFunc(const IndexChangeCallback& cb);

        /** 设置弹出方向: true=向上弹出(底部栏场景), false=向下(默认) */
        void setPopupUpward(bool bUpward);

    Q_SIGNALS:
        void commitData(QWidget*);

    protected Q_SLOTS:
        void slotReturnPressed();
        void slotIndexChanged(int nIndex);
        void slotIndexChanged(const QString& qsText);
        void slotItemActivated(int nIndex);
        void slotItemActivated(const QString& qsText);
        void slotEditTextChanged(const QString& qsText);
        void slotCurrentTextChanged(const QString& qsText);

    protected:
        void focusOutEvent(QFocusEvent* e);

    protected:
        void scaleChanged();
        void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd);
        void resetStyleSheet();

        const r_int32                c_nID;
        bool                     m_bDeliverFocusOut;
        bool                     m_bEnableDeFocusOutWhenPop;
        bool                     m_bPopupUpward;       // 向上弹出
        EThemeFont               m_fontKey;
        QListView*               m_pListView;
        IndexChangeCallback      m_callback;
    };

}
#endif