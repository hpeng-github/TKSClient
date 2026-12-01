/**
 *  软键盘按钮
 *
 *  @since: 2022-9-6
 */

#ifndef __TKB_LIBRARY_SOFTKEYBOARD_CSOFTKEYBOARDOPERATOR_H__
#define __TKB_LIBRARY_SOFTKEYBOARD_CSOFTKEYBOARDOPERATOR_H__

namespace tkb
{
    // 前项声明
    class CLineEdit;
    class ISoftKeyboardWidget;

    class CSoftKeyboardOperator : public QObject
    {
        Q_OBJECT
    public:
        CSoftKeyboardOperator(const QString& qsName, QObject* parent = nullptr);
        virtual ~CSoftKeyboardOperator();

        void clear();

        void setLineEdit(CLineEdit* pLineEdit);
        void setSoftKeyboardWidget(ISoftKeyboardWidget* pSoftKeyboardWidget);

        void showSoftKeyboardWidget();
        void toggleSoftKeyboardWidget();
        void hideSoftKeyboardWidget();

    protected Q_SLOTS:
        void slotBackspace();
        void slotResetText(QString qsText);
        void slotSelectText(QString qsText);

    protected:
        bool eventFilter(QObject* pObj, QEvent* pEvent);

    protected:
        bool                                m_bShowSoftKeyboard;
        QString                             m_qsName;
        CLineEdit*                          m_pLineEdit;
        ISoftKeyboardWidget*                m_pSoftKeyboardWidget;
    };
}

#endif
