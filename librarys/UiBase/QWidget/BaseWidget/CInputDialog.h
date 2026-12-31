/*
 *  CInputDialog — QInputDialog 静态方法的 UiBase 封装
 *  业务代码不直接调用 QInputDialog::getText()
 *
 *  @since: 2026-12-21
 */

#ifndef __TKB_LIBRARY_BASEWIDGET_CINPUTDIALOG_H__
#define __TKB_LIBRARY_BASEWIDGET_CINPUTDIALOG_H__

#include <UiEvent/CEventWidgetT.h>
#include <UiResource/IUiResourceHandler.h>
#include <QtWidgets/qinputdialog.h>

namespace tkb
{
    class DLL_TRANS_BASEWIDGET CInputDialog
    {
    public:
        static QString getText(QWidget* parent, const QString& qsTitle,
                               const QString& qsLabel,
                               QLineEdit::EchoMode echo = QLineEdit::Normal,
                               const QString& qsText = QString(),
                               bool* bOk = nullptr,
                               Qt::WindowFlags flags = Qt::WindowFlags(),
                               Qt::InputMethodHints inputMethodHints = Qt::ImhNone);
    };
}

#endif // __TKB_LIBRARY_BASEWIDGET_CINPUTDIALOG_H__
