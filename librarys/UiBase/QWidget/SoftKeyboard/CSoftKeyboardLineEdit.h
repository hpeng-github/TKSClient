/**
 *  带软键盘输入功能的文本框
 *
 *  @since: 2022-9-4
 */

#ifndef __TKB_LIBRARY_SOFTKEYBOARD_CSOFTKEYBOARDLINEEDIT_H__
#define __TKB_LIBRARY_SOFTKEYBOARD_CSOFTKEYBOARDLINEEDIT_H__

#include "ISoftKeyboardWidget.H"
#include <QWidget/BaseWidget/CLineEdit.h>

namespace tkb
{
    // 前项声明
    class CPushButton;
    class CSoftKeyboardOperator;

    class DLL_TRANS_SOFTKEYBOARD CSoftKeyboardLineEdit : public CLineEdit
    {
        Q_OBJECT
    public:
        CSoftKeyboardLineEdit(r_int32 nID, ESoftKeyboardType eType = SKT_COMMON, QWidget* parent = nullptr);
        CSoftKeyboardLineEdit(r_int32 nID, ESoftKeyboardType eType = SKT_COMMON, QStringList lUnits = QStringList(""), QWidget* parent = nullptr);
        virtual ~CSoftKeyboardLineEdit();

        virtual ESoftKeyboardType type() const;

        void showSoftKeyboard();
        void setSoftKeyboardBtnImage(const QString& qsImage);

        void setUnit(QString qsUnit);
        void setEnable(bool bEnable);
        void setEchoEnable(bool bEnable);

        QString getLabelText() const;

    Q_SIGNALS:
        void sigSetText(const QString& qsText);

    protected Q_SLOTS:
        void slotFocusOut();
        void slotResetText(const QString& qsText);

    protected:
        virtual void resizeEvent(QResizeEvent* e) override;
        virtual void focusOutEvent(QFocusEvent* e) override;

    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void init();

        r_int32                                       m_nUnitNum;
        ESoftKeyboardType                         m_eKeyboardType;
        QStringList                               m_lUnits;
        CPushButton*                              m_pBtnSoftkeyboard;
        CPushButton*                              m_pbtnLabel;
        ISoftKeyboardWidget*                      m_pSoftKeyboardWidget;
        CSoftKeyboardOperator*                    m_pOperator;
    };
}

#endif
