#include "CSplitter.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    class CSplitterPrivate
    {
    public:
        CSplitterPrivate(CSplitter* _this)
            : impl(_this)
        {}
        CSplitter* impl;
    };

    CSplitter::CSplitter(QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QSplitter>(parent)
    {
    }

    CSplitter::CSplitter(Qt::Orientation eOrientation, QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QSplitter>(parent)
    {
        setOrientation(eOrientation);
    }

    CSplitter::~CSplitter()
    {
    }
}
