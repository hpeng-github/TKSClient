#include "CSpinBox.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    CSpinBox::CSpinBox(QWidget* parent)
        : CEventWidgetT<QSpinBox>(parent)
    {
    }

    CSpinBox::~CSpinBox()
    {
    }

    void CSpinBox::paintEvent(QPaintEvent* e)
    {
        CEventWidgetT<QSpinBox>::paintEvent(e);
    }
}
