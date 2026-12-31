#ifndef __TKB_LIBRARY_BASEDIALOG_CMESSAGEBOX_H__
#define __TKB_LIBRARY_BASEDIALOG_CMESSAGEBOX_H__

#include <QWidget/BaseDialog/CCustomDialog.h>

namespace tkb
{
    class CLabel;
    class CPushButton;

    class DLL_TRANS_BASEDIALOG CMessageBox : public CCustomDialog
    {
        Q_OBJECT
    public:
        enum StandardButton
        {
            NoButton  = 0x00000000,
            Ok        = 0x00000400,
            Save      = 0x00000800,
            Discard   = 0x00001000,
            Cancel    = 0x00002000,
            Yes       = 0x00004000,
            No        = 0x00008000,
        };
        Q_DECLARE_FLAGS(StandardButtons, StandardButton)

        static StandardButton question(QWidget* parent, const QString& title,
            const QString& text, StandardButtons buttons = StandardButtons(Yes | No),
            StandardButton defaultButton = No);

        static StandardButton information(QWidget* parent, const QString& title,
            const QString& text, StandardButton defaultButton = Ok);

        static StandardButton warning(QWidget* parent, const QString& title,
            const QString& text, StandardButton defaultButton = Ok);

    private:
        CMessageBox(const QString& title, const QString& text,
            StandardButtons buttons, StandardButton defaultButton,
            QWidget* parent = nullptr);

        void setupUi(const QString& text, StandardButtons buttons, StandardButton defaultButton);
        void applyThemeStyle();
        void onButtonClicked(StandardButton btn);

        CLabel*          m_pMessageLabel;
        StandardButton   m_nResult;
    };

    Q_DECLARE_OPERATORS_FOR_FLAGS(CMessageBox::StandardButtons)
}

#endif // __TKB_LIBRARY_BASEDIALOG_CMESSAGEBOX_H__
