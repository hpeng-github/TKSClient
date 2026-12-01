#include "CToolButton.h"

namespace tkb
{
    /************************************************************************/
    /* class CToolButton                                                 */
    /************************************************************************/
    CToolButton::CToolButton(int nID, QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QToolButton>(parent)
        , c_nID(nID)
    {

    }

    CToolButton::CToolButton(int nID, const QString& qsSvgFile, QWidget* parent /*= nullptr*/)
        : CToolButton(nID, parent)
    {
        setIcon(QIcon(qsSvgFile));
        setIconSize(QSize(48, 48));
    }

    CToolButton::~CToolButton()
    {

    }

}