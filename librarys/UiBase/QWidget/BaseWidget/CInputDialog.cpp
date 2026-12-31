#include "CInputDialog.h"

namespace tkb
{
    QString CInputDialog::getText(QWidget* parent, const QString& qsTitle,
                                  const QString& qsLabel,
                                  QLineEdit::EchoMode echo,
                                  const QString& qsText,
                                  bool* bOk,
                                  Qt::WindowFlags flags,
                                  Qt::InputMethodHints inputMethodHints)
    {
        return QInputDialog::getText(parent, qsTitle, qsLabel, echo, qsText, bOk, flags, inputMethodHints);
    }
}
