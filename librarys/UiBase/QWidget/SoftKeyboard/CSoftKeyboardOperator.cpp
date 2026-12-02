#include "CSoftKeyboardOperator.h"
#include "CSoftKeyboardWidget.h"
#include <QWidget/BaseWidget/CLineEdit.h>

namespace tkb
{
    /************************************************************************/
    /* class CSoftKeyboardOperator                                          */
    /************************************************************************/
    CSoftKeyboardOperator::CSoftKeyboardOperator(const QString& qsName, QObject* parent /*= nullptr*/)
        : QObject(parent)
        , m_qsName(qsName)
        , m_pLineEdit(nullptr)
        , m_pSoftKeyboardWidget(nullptr)
        , m_bShowSoftKeyboard(false)
    {

    }

    CSoftKeyboardOperator::~CSoftKeyboardOperator()
    {

    }

    void CSoftKeyboardOperator::clear()
    {
        if (nullptr != m_pLineEdit)
        {
            m_pLineEdit->removeEventFilter(this);
        }
        if (nullptr != m_pSoftKeyboardWidget)
        {
            m_pSoftKeyboardWidget->removeEventFilter(this);
        }
    }

    void CSoftKeyboardOperator::setLineEdit(CLineEdit* pLineEdit)
    {
        m_pLineEdit = pLineEdit;
        if (nullptr != m_pLineEdit)
        {
            m_pLineEdit->installEventFilter(this);
            if (nullptr != m_pSoftKeyboardWidget && m_pLineEdit != m_pSoftKeyboardWidget->parentWidget())
            {
                m_pSoftKeyboardWidget->setParent(m_pLineEdit);
            }
        }
    }

    void CSoftKeyboardOperator::setSoftKeyboardWidget(ISoftKeyboardWidget* pSoftKeyboardWidget)
    {
        m_pSoftKeyboardWidget = pSoftKeyboardWidget;
        if (nullptr != m_pSoftKeyboardWidget)
        {
            m_pSoftKeyboardWidget->installEventFilter(this);
            m_pSoftKeyboardWidget->hide();
            connect(
                pSoftKeyboardWidget,
                SIGNAL(sigResetText(QString)),
                SLOT(slotResetText(QString))
            );
            connect(
                pSoftKeyboardWidget,
                SIGNAL(sigSelectText(QString)),
                SLOT(slotSelectText(QString))
            );
            connect(pSoftKeyboardWidget,
                SIGNAL(sigBackspace()),
                SLOT(slotBackspace())
            );
            if (nullptr != m_pLineEdit && m_pLineEdit != m_pSoftKeyboardWidget->parentWidget())
            {
                m_pSoftKeyboardWidget->setParent(m_pLineEdit);
            }
        }
    }

    void CSoftKeyboardOperator::showSoftKeyboardWidget()
    {
        if (nullptr != m_pSoftKeyboardWidget && nullptr != m_pLineEdit)
        {
            QPoint pt(0, m_pLineEdit->height());
            if (nullptr != m_pLineEdit)
            {
                pt = m_pLineEdit->mapToGlobal(pt);
            }
            m_pSoftKeyboardWidget->move(pt);
            m_pSoftKeyboardWidget->show();
            m_pSoftKeyboardWidget->raise();
        }
    }

    void CSoftKeyboardOperator::toggleSoftKeyboardWidget()
    {
        if (m_bShowSoftKeyboard)
        {
            hideSoftKeyboardWidget();
        }
        else
        {
            showSoftKeyboardWidget();
        }
    }

    void CSoftKeyboardOperator::hideSoftKeyboardWidget()
    {
        if (nullptr != m_pSoftKeyboardWidget)
        {
            m_pSoftKeyboardWidget->hide();
        }
    }

    void CSoftKeyboardOperator::slotBackspace()
    {
        if (nullptr != m_pLineEdit)
        {
            m_pLineEdit->backspace();
        }
    }

    void CSoftKeyboardOperator::slotResetText(QString qsText)
    {
        if (nullptr != m_pLineEdit)
        {
            m_pLineEdit->setText(qsText);
        }
    }

    void CSoftKeyboardOperator::slotSelectText(QString qsText)
    {
        if (nullptr != m_pLineEdit)
        {
            const QValidator* pValidator = m_pLineEdit->validator();
            if (nullptr != pValidator)
            {
                QString qsForTest = m_pLineEdit->text() + qsText;
                r_int32 nPos = -1;
                if (QValidator::Acceptable != pValidator->validate(qsForTest, nPos))
                {
                    return;
                }
            }
            m_pLineEdit->setText(m_pLineEdit->text() + qsText);
        }
    }

    bool CSoftKeyboardOperator::eventFilter(QObject* pObj, QEvent* pEvent)
    {
        if (pObj == m_pLineEdit)
        {
            if (QEvent::FocusOut == pEvent->type())
            {
                QWidget* pCurrentWidget = qApp->focusWidget();
                bool bIsMyChild = false;
                if (nullptr == pCurrentWidget)
                {
                    return false;
                }

                while (nullptr != pCurrentWidget)
                {
                    if (pCurrentWidget == m_pLineEdit)
                    {
                        bIsMyChild = true;
                        break;
                    }
                    pCurrentWidget = pCurrentWidget->parentWidget();
                }

                if (!bIsMyChild)
                {
                    hideSoftKeyboardWidget();
                }
            }
            if (QEvent::KeyPress == pEvent->type())
            {
                QKeyEvent* pKey = dynamic_cast<QKeyEvent*>(pEvent);
                if (Qt::Key_Enter == pKey->key() || Qt::Key_Return == pKey->key())
                {
                    m_bShowSoftKeyboard = false;
                    hideSoftKeyboardWidget();
                }
            }
        }
        if (pObj == m_pSoftKeyboardWidget)
        {
            switch (pEvent->type())
            {
            case QEvent::Show:
                m_bShowSoftKeyboard = true;
                break;
            case QEvent::Hide:
                m_bShowSoftKeyboard = false;
                break;
            case QEvent::KeyPress:
                {
                    QKeyEvent* pKey = dynamic_cast<QKeyEvent*>(pEvent);
                    if (Qt::Key_Enter == pKey->key() || Qt::Key_Return == pKey->key())
                    {
                        m_bShowSoftKeyboard = false;
                        m_pLineEdit->setFocus();
                        hideSoftKeyboardWidget();
                    }
                }
                break;
            default:
                break;
            }
        }
        return false;
    }
}