/**
 *  自定义背景对话框基类
 *
 */

#ifndef __TKB_LIBRARY_BASEDIALOG_IBASEDIALOG_H__
#define __TKB_LIBRARY_BASEDIALOG_IBASEDIALOG_H__

#include <UiEvent/CEventWidgetT.h>
#include <UiResource/IUiResourceHandler.h>
#include <QtWidgets/qdialog.h>

namespace tkb
{
    class DLL_TRANS_BASEDIALOG IBaseDialog : public CEventWidgetT<QDialog>, public IUiResourceHandler
    {
    public:
        IBaseDialog(
            const QString& qsTitle,
            const QString& qsIcon,
            QWidget* parent = nullptr,
            Qt::WindowFlags f = Qt::Dialog
        );
        virtual ~IBaseDialog();

    protected:
        // qt
        virtual bool event(QEvent* e) override;
        virtual void showEvent(QShowEvent* e) override;

        // ours
        virtual void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd) override;
        virtual void scaleChanged() override;
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

    };
}
#endif
