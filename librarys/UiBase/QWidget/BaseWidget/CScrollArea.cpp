#include "CScrollArea.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    CScrollArea::CScrollArea(QWidget* parent)
        : CEventWidgetT<QScrollArea>(parent)
    {
    }

    CScrollArea::~CScrollArea()
    {
    }

    void CScrollArea::paintEvent(QPaintEvent* e)
    {
        CEventWidgetT<QScrollArea>::paintEvent(e);
    }
}
