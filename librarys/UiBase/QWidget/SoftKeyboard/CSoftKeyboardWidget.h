/**
 *  全按键软键盘控件
 *
 *  @since: 2022-9-6
 */

#ifndef __TKB_LIBRARY_SOFTKEYBOARD_CSOFTKEYBOARDWIDGET_H__
#define __TKB_LIBRARY_SOFTKEYBOARD_CSOFTKEYBOARDWIDGET_H__

#include "ISoftKeyboardWidget.H"
#include <QWidget/BaseWidget/CLineEdit.h>

namespace tkb
{
    // 前项声明
    class CSoftKeyboardButton;

    class CSoftKeyboardWidget : public ISoftKeyboardWidget
    {
    public:
        CSoftKeyboardWidget(QWidget* parent = nullptr);
        ~CSoftKeyboardWidget();

        ESoftKeyboardType type() const;
        void setEchoEnable(bool bEnable);

    protected:
        bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        void createUi();

        r_int32                 m_nKeyHeight;
        r_int32                 m_nKeyDefaultWidth;
        r_int32                 m_nKeyShiftWidth;
        r_int32                 m_nKeyCapsWidth;
        r_int32                 m_nKeyBackWidth;
        r_int32                 m_nHSpace;
        r_int32                 m_nVSpace;
        bool                m_bShifted;
        bool                m_bCapsLocked;

        QVector<QHBoxLayout*>              m_vLayouts;
        QVector<CSoftKeyboardButton*>         m_vKeys;
    };
}

#endif
