#include "IBaseDialog.h"
#include <UiBase/UiResource/CThemeManager.h>

namespace tkb
{
    /************************************************************************/
    /* class IBaseDialog                                                    */
    /************************************************************************/
    IBaseDialog::IBaseDialog(
        const QString& qsTitle, 
        const QString& qsIcon,
        QWidget* parent /*= nullptr*/,
        Qt::WindowFlags f /*= Qt::Dialog */
    )
        : CEventWidgetT<QDialog>(parent, f)
    {
        setWindowIcon(*TK_ICON(qsIcon));
        setWindowTitle(qsTitle);
    }

    IBaseDialog::~IBaseDialog()
    {

    }

    bool IBaseDialog::event(QEvent* e)
    {
        return CEventWidgetT<QDialog>::event(e);
    }

    void IBaseDialog::showEvent(QShowEvent* e)
    {
        CEventWidgetT<QDialog>::showEvent(e);
    }

    void IBaseDialog::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {

    }

    void IBaseDialog::scaleChanged()
    {

    }

    bool IBaseDialog::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        return true;
    }

}