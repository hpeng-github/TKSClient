#include "CRadioButton.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    class CRadioButtonPrivate
    {
    public:
        CRadioButtonPrivate(CRadioButton* _this)
            : impl(_this)
        {}
        CRadioButton* impl;
    };

    CRadioButton::CRadioButton(QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QRadioButton>(parent)
    {
    }

    CRadioButton::CRadioButton(const QString& qsText, QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QRadioButton>(parent)
    {
        setText(qsText);
    }

    CRadioButton::~CRadioButton()
    {
    }
}
