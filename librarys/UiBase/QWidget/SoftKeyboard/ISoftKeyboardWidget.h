/**
 *  软键盘控件基类
 *
 *  @since: 2022-9-4
 */

#ifndef __TKB_LIBRARY_SOFTKEYBOARD_ISOFTKEYBOARDWIDGET_H__
#define __TKB_LIBRARY_SOFTKEYBOARD_ISOFTKEYBOARDWIDGET_H__

#include <QWidget/BaseWidget/CWidget.h>
#include <UiResource/IBackgroundPainter.h>

namespace tkb
{
    class CJiuGongImage;

    enum ESoftKeyboardType
    {
        SKT_INVALID = -1,
        SKT_COMMON,      // 通用 
        SKT_DIGIT,
        SKT_AMOUNT,
        SKT_RATIO,
        SKT_CALENDAR,
    };

    enum ECalendarType
    {
        ECLT_DATE = 0x001,
        ECLT_TIME_24HOUR = 0x002,
    };

    enum EDateType
    {
        DATE_LIMIT,
        DATE_UNLIMIT,
        DATE_CURRENT,
    };

    class ISoftKeyboardWidget : public CWidget, public IJiuGongPainter
    {
        Q_OBJECT
    public:
        ISoftKeyboardWidget(QWidget* parent = nullptr);
        virtual ~ISoftKeyboardWidget();

        virtual ESoftKeyboardType type() const = 0;

    Q_SIGNALS:
        void sigFocusOut();
        void sigBackspace();
        void sigResetText(QString);
        void sigSelectText(QString);

    protected:
        void paintEvent(QPaintEvent* e);
    };
}

#endif
