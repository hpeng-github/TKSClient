#include "keyboardFunc.h"

namespace tkb
{
    bool isKeyReturn(QKeyEvent* e)
    {
        if (nullptr == e)
        {
            return false;
        }

        return (Qt::Key_Return == e->key() || Qt::Key_Enter == e->key())
            || (Qt::Key_ScreenSaver == e->key() && (e->modifiers() & Qt::KeypadModifier));
    }

}