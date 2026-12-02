/**
 *  软键盘按钮
 *
 *  @since: 2022-9-6
 */

#ifndef __TKB_LIBRARY_SOFTKEYBOARD_CSOFTKEYBOARDBUTTON_H__
#define __TKB_LIBRARY_SOFTKEYBOARD_CSOFTKEYBOARDBUTTON_H__

#include <QWidget/BaseWidget/CPushButton.h>

namespace tkb
{
    class CSoftKeyboardButton : public CPushButton
    {
    public:
        enum ESoftButtonStyle
        {
            SOFT_KEY_STYLE_NORMAL = 0,      // "backspace" "ctrl" ...
            SOFT_KEY_STYLE_LETTER,          // a - z
            SOFT_KEY_STYLE_SYMBOL,          // . , < > ...
            SOFT_KEY_STYLE_DIGIT,           // 0 - 9
        };

    public:
        CSoftKeyboardButton(r_int32 nID, const QString& qsText, QWidget* parent = nullptr);
        CSoftKeyboardButton(r_int32 nID, char c1st, char c2nd, ESoftButtonStyle nStyle, QWidget* parent = nullptr);
        virtual ~CSoftKeyboardButton();

        void setShift(bool bShifted);
        void setEchoEnable(bool bEnable);

    protected:
        void paintEvent(QPaintEvent* e);
        void mouseMoveEvent(QMouseEvent* e);
        void mouseReleaseEvent(QMouseEvent* e);

    protected:

        bool                                  m_bShifted;
        bool                                  m_bEnable;
        QFont                                 m_fntBig;
        QFont                                 m_fntNormal;
        QFont                                 m_fntSmall;
        QString                               m_qs1stKey;
        QString                               m_qs2ndKey;
        ESoftButtonStyle                      m_eStyle;
    };
}
#endif
