#include "ISoftKeyboardWidget.h"

namespace tkb
{
    /************************************************************************/
    /* class ISoftKeyboardWidget                                            */
    /************************************************************************/
    ISoftKeyboardWidget::ISoftKeyboardWidget(QWidget* parent /*= nullptr */)
        : CWidget("tk_softkeyboard_base", parent)
    {
        setAttribute(Qt::WA_TranslucentBackground);
        setWindowFlags(Qt::Tool | Qt::Popup | Qt::FramelessWindowHint);
    }

    ISoftKeyboardWidget::~ISoftKeyboardWidget()
    {

    }

    ESoftKeyboardType ISoftKeyboardWidget::type() const
    {
        return SKT_INVALID;
    }

    void ISoftKeyboardWidget::paintEvent(QPaintEvent* e)
    {
        CWidget::paintEvent(e);

        QPainter painter(this);
        drawBackground(&painter, rect());
    }

}