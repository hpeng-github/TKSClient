#ifndef __TKC_UI_STRATEGYPANEL_CADDSTRATEGYDIALOG_H__
#define __TKC_UI_STRATEGYPANEL_CADDSTRATEGYDIALOG_H__

#include <QWidget/BaseDialog/IBaseDialog.h>
#include <QWidget/BaseWidget/CLineEdit.h>
#include <QWidget/BaseWidget/CComboBox.h>
#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/BaseWidget/CLabel.h>

namespace tkc
{
    class CAddStrategyDialog : public tkb::IBaseDialog
    {
        Q_OBJECT

    public:
        CAddStrategyDialog(const QStringList& groups, QWidget* parent = nullptr);
        virtual ~CAddStrategyDialog();

        QString strategyName() const;
        QString strategyGroup() const;
        QString strategyDescription() const;

    private:
        void setupUi();
        void applyThemeStyle();

        tkb::CLineEdit*    m_pNameEdit;
        tkb::CComboBox*    m_pGroupCombo;
        tkb::CLineEdit*    m_pDescEdit;
        tkb::CPushButton*  m_pOkBtn;
        tkb::CPushButton*  m_pCancelBtn;
        QStringList        m_groups;
    };
}

#endif // __TKC_UI_STRATEGYPANEL_CADDSTRATEGYDIALOG_H__
