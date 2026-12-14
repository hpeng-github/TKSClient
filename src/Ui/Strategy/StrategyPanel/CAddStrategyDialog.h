#ifndef __TKC_UI_STRATEGYPANEL_CADDSTRATEGYDIALOG_H__
#define __TKC_UI_STRATEGYPANEL_CADDSTRATEGYDIALOG_H__

#include <QtWidgets/qdialog.h>

class QLineEdit;
class QComboBox;
class QPushButton;

namespace tkc
{
    class CAddStrategyDialog : public QDialog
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

        QLineEdit*    m_pNameEdit;
        QComboBox*    m_pGroupCombo;
        QLineEdit*    m_pDescEdit;
        QPushButton*  m_pOkBtn;
        QPushButton*  m_pCancelBtn;
        QStringList   m_groups;
    };
}

#endif // __TKC_UI_STRATEGYPANEL_CADDSTRATEGYDIALOG_H__
