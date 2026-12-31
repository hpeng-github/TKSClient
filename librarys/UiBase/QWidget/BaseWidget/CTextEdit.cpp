#include "CTextEdit.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    CTextEdit::CTextEdit(QWidget* parent)
        : CEventWidgetT<QTextEdit>(parent)
    {
    }

    CTextEdit::~CTextEdit()
    {
    }

    void CTextEdit::paintEvent(QPaintEvent* e)
    {
        CEventWidgetT<QTextEdit>::paintEvent(e);
    }
}
