#include "CMenu.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    CMenu::CMenu(QWidget* parent)
        : CEventWidgetT<QMenu>(parent)
    {
    }

    CMenu::CMenu(const QString& qsTitle, QWidget* parent)
        : CEventWidgetT<QMenu>(parent)
    {
        QMenu::setTitle(qsTitle);
    }

    CMenu::~CMenu()
    {
    }

    void CMenu::paintEvent(QPaintEvent* e)
    {
        CEventWidgetT<QMenu>::paintEvent(e);
    }
}
