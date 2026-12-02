#include "CSoftKeyboardLineEdit.h"
#include "CSoftKeyboardWidget.h"
#include "CSoftKeyboardOperator.h"
#include <QWidget/BaseWidget/CPushButton.h>

namespace tkb
{
    enum
    {
        ID_BTN_SOFTKEYBOARD = 0,
    };

    /************************************************************************/
    /* class CSoftKeyboardLineEdit                                          */
    /************************************************************************/
    CSoftKeyboardLineEdit::CSoftKeyboardLineEdit(r_int32 nID, ESoftKeyboardType eType /*= SKT_COMMON*/, QWidget* parent /*= nullptr*/)
        : CLineEdit(nID, parent)
        , m_nUnitNum(0)
        , m_eKeyboardType(eType)
        , m_pbtnLabel(nullptr)
        , m_pBtnSoftkeyboard(nullptr)
        , m_pOperator(nullptr)
        , m_pSoftKeyboardWidget(nullptr)
    {
        init();
    }

    CSoftKeyboardLineEdit::CSoftKeyboardLineEdit(r_int32 nID /*= 0*/, ESoftKeyboardType eType, QStringList lUnits /*= QStringList("")*/, QWidget* parent /*= nullptr*/)
        : CLineEdit(nID, parent)
        , m_nUnitNum(0)
        , m_lUnits(lUnits)
        , m_eKeyboardType(eType)
        , m_pbtnLabel(nullptr)
        , m_pBtnSoftkeyboard(nullptr)
        , m_pOperator(nullptr)
        , m_pSoftKeyboardWidget(nullptr)
    {
        init();
    }

    void CSoftKeyboardLineEdit::init()
    {
        setTextMargins(0, 0, 25, 0);

        switch (m_eKeyboardType)
        {
        case SKT_COMMON:
            m_pSoftKeyboardWidget = new CSoftKeyboardWidget(this);
            break;

       /* case SKT_DIGIT:
            m_pSoftKeyboardWidget = new CSoftDigitPadWidget(this);
            break;

        case SKT_AMOUNT:
            m_pSoftKeyboardWidget = new CSoftAmountPadWidget(this);
            break;

        case SKT_RATIO:
            m_pSoftKeyboardWidget = new CSoftRatioPadWidget(this);
            break;

        case SKT_CALENDAR:
            m_pSoftKeyboardWidget = new CSoftCalendarWidget(this);
            setReadOnly(true);
            break;*/

        default:
            break;
        }

        m_pOperator = new CSoftKeyboardOperator("", this);

        if (nullptr != m_pOperator && nullptr != m_pSoftKeyboardWidget)
        {
            m_pOperator->setLineEdit(this);
            m_pOperator->setSoftKeyboardWidget(m_pSoftKeyboardWidget);

            connect(m_pSoftKeyboardWidget, SIGNAL(sigFocusOut()), SLOT(slotFocusOut()));
            connect(m_pSoftKeyboardWidget, SIGNAL(sigResetText(QString)), SLOT(slotResetText(QString)));
        }

        m_pBtnSoftkeyboard = new tkb::CPushButton(ID_BTN_SOFTKEYBOARD, "img_btn_softkeyboard", this);
        if (nullptr != m_pBtnSoftkeyboard)
        {
            m_pBtnSoftkeyboard->setFocusPolicy(Qt::NoFocus);
        }

       /* m_pbtnLabel = new XP::CSmallNormalButton(ID_SOFTKEYBOARD_LINE_EDIT_BTN_LABEL, false, NBT_NORMAL, this);
        if (nullptr != m_pbtnLabel)
        {
            m_pbtnLabel->setText(m_lUnits.at(m_nUnitNum));
            m_pbtnLabel->setFocusPolicy(Qt::NoFocus);
            if (m_lUnits.at(0) == "")
            {
                m_pbtnLabel->hide();
            }
        }*/
    }

    CSoftKeyboardLineEdit::~CSoftKeyboardLineEdit()
    {
        if (nullptr != m_pOperator)
        {
            m_pOperator->clear();
        }
    }

    ESoftKeyboardType CSoftKeyboardLineEdit::type() const
    {
        if (nullptr != m_pSoftKeyboardWidget)
        {
            return m_pSoftKeyboardWidget->type();
        }
        return m_eKeyboardType;
    }

    void CSoftKeyboardLineEdit::showSoftKeyboard()
    {
        if (nullptr != m_pOperator)
        {
            m_pOperator->showSoftKeyboardWidget();
        }
    }

    void CSoftKeyboardLineEdit::setSoftKeyboardBtnImage(const QString& qsImage)
    {
        if (nullptr != m_pBtnSoftkeyboard)
        {
            m_pBtnSoftkeyboard->setImage(qsImage);
        }
        resize(size());
    }

    void CSoftKeyboardLineEdit::setUnit(QString qsUnit)
    {
        /*r_int32 n = m_lUnits.indexOf(qsUnit);
        if (-1 != n)
        {
            m_nUnitNum = n;
            m_pbtnLabel->setText(m_lUnits.at(n));
        }
        else
        {
            m_nUnitNum = 0;
            m_pbtnLabel->setText(m_lUnits.at(0));
        }*/
    }

    void CSoftKeyboardLineEdit::setEnable(bool bEnable)
    {
        setReadOnly(!bEnable);
        if (nullptr != m_pBtnSoftkeyboard)
        {
            m_pBtnSoftkeyboard->setEnabled(bEnable);
        }
    }

    void CSoftKeyboardLineEdit::setEchoEnable(bool bEnable)
    {
        CSoftKeyboardWidget* p = dynamic_cast<CSoftKeyboardWidget*>(m_pSoftKeyboardWidget);
        if (nullptr != p)
        {
            p->setEchoEnable(bEnable);
        }
    }

    QString CSoftKeyboardLineEdit::getLabelText() const
    {
        return "";
    }

    void CSoftKeyboardLineEdit::slotResetText(const QString& qsText)
    {
        emit sigSetText(qsText);
    }

    void CSoftKeyboardLineEdit::slotFocusOut()
    {
        if (nullptr != m_pOperator)
        {
            m_pOperator->hideSoftKeyboardWidget();
        }
    }

    void CSoftKeyboardLineEdit::resizeEvent(QResizeEvent* e)
    {
        QLineEdit::resizeEvent(e);

        r_int32 nYMargin = 0;
        r_int32 nXMargin = e->size().width();
        if (nullptr != m_pbtnLabel && m_pbtnLabel->isVisible())
        {
            nYMargin = (e->size().height() - m_pbtnLabel->height()) / 2;
            nXMargin = nXMargin - nYMargin - m_pbtnLabel->width();
            m_pbtnLabel->move(nXMargin, nYMargin);
        }
        if (nullptr != m_pBtnSoftkeyboard)
        {
            nYMargin = (e->size().height() - m_pBtnSoftkeyboard->height()) / 2;
            nXMargin = nXMargin - nYMargin - m_pBtnSoftkeyboard->width();
            m_pBtnSoftkeyboard->move(nXMargin, nYMargin);
        }
    }

    void CSoftKeyboardLineEdit::focusOutEvent(QFocusEvent* e)
    {
        CLineEdit::focusOutEvent(e);
    }

    bool CSoftKeyboardLineEdit::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        switch (nEventID)
        {
        default:
            return CLineEdit::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
        }
    }
}