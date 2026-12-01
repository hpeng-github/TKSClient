#include "CSoftKeyboardWidget.h"
#include "CSoftKeyboardButton.h"

namespace tkb
{
    const int KEY_ID_BACKSPACE = 0;
    const int KEY_ID_SHIFT = 1;
    const int KEY_ID_CAPSLOCK = 2;
    const int KEY_ID_DIGIT = 3;

    /************************************************************************/
    /* class CSoftKeyboardWidget                                            */
    /************************************************************************/
    CSoftKeyboardWidget::CSoftKeyboardWidget(QWidget* parent /*= nullptr*/)
        : ISoftKeyboardWidget(parent)
        , m_bShifted(false)
        , m_bCapsLocked(false)
    {
        createUi();
        setMouseTracking(true);
    }

    CSoftKeyboardWidget::~CSoftKeyboardWidget()
    {

    }

    ESoftKeyboardType CSoftKeyboardWidget::type() const
    {
        return SKT_COMMON;
    }

    void CSoftKeyboardWidget::setEchoEnable(bool bEnable)
    {
        for (CSoftKeyboardButton* pBtn : m_vKeys)
        {
            if (nullptr == pBtn)
            {
                continue;
            }
            pBtn->setEchoEnable(bEnable);
        }
    }

    bool CSoftKeyboardWidget::handleEvent(int nEventID, int nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        return ISoftKeyboardWidget::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CSoftKeyboardWidget::createUi()
    {
        int nHSpace = 6;
        int nVSpace = 5;
        int nMargin = 10;
        int nKeyHeight = 30;
        int nKeyDefaultWidth = 30;
        int nKeyShiftWidth = 45;
        int nKeyCapsWidth = 75;
        int nKeyBackWidth = 75;

        const char KEYBOARD_DIGITS[11][2] =
        {
            {'1', '!'}, {'2', '@'}, {'3', '#'}, {'4', '$'}, {'5', '%'}, {'6', '^'},
            {'7', '&'}, {'8', '*'}, {'9', '('}, {'0', ')'}, {'`', '~'},
        };

        const char KEYBOARD_SYMBOLS[10][2] =
        {
            {'-', '_'}, {'=', '+'}, {'[', '{'}, {']', '}'}, {'\\', '|'},
            {';', ':'}, {'\'', '"'}, {',', '<'}, {'.', '>'}, {'/', '?'},
        };

        QVBoxLayout* pVLayout = new QVBoxLayout(this);
        pVLayout->setSpacing(0);

        {
            QHBoxLayout* pLayout = new QHBoxLayout(nullptr);
            m_vLayouts.append(pLayout);

            for (int i = 0; i < 11; ++i)
            {
                CSoftKeyboardButton* pBtn = new CSoftKeyboardButton(KEY_ID_DIGIT, KEYBOARD_DIGITS[i][0], KEYBOARD_DIGITS[i][1], CSoftKeyboardButton::SOFT_KEY_STYLE_DIGIT, this);
                pBtn->setFixedSize(nKeyDefaultWidth, nKeyHeight);
                pLayout->addWidget(pBtn);
                pLayout->addStretch();
                m_vKeys.append(pBtn);
            }

            CSoftKeyboardButton* pBtn = new CSoftKeyboardButton(KEY_ID_BACKSPACE, "Backspace", this);
            pBtn->setFixedSize(nKeyBackWidth, nKeyHeight);
            pLayout->addWidget(pBtn);
            m_vKeys.append(pBtn);

            pVLayout->addLayout(pLayout);
            pVLayout->addSpacing(nVSpace);
        }

        {
            QHBoxLayout* pLayout = new QHBoxLayout(nullptr);
            m_vLayouts.append(pLayout);
            {
                CSoftKeyboardButton* pBtn = new CSoftKeyboardButton(KEY_ID_SHIFT, "Shift", this);
                pBtn->setButtonDownStyle(CPushButton::BDS_DOWNUP);
                pBtn->setFixedSize(nKeyShiftWidth, nKeyHeight);
                pLayout->addWidget(pBtn);
                pLayout->addStretch();
                m_vKeys.append(pBtn);
            }

            for (int i = 0; i < 10; i++)
            {
                CSoftKeyboardButton* pBtn = new CSoftKeyboardButton(KEY_ID_DIGIT, KEYBOARD_SYMBOLS[i][0], KEYBOARD_SYMBOLS[i][1], CSoftKeyboardButton::SOFT_KEY_STYLE_SYMBOL, this);
                pBtn->setFixedSize(nKeyDefaultWidth, nKeyHeight);
                pLayout->addWidget(pBtn);
                pLayout->addStretch();
                m_vKeys.append(pBtn);
            }

            {
                CSoftKeyboardButton* pBtn = new CSoftKeyboardButton(KEY_ID_CAPSLOCK, "Caps Lock", this);
                pBtn->setButtonDownStyle(CPushButton::BDS_DOWNUP);
                pBtn->setFixedSize(nKeyCapsWidth, nKeyHeight);
                pLayout->addWidget(pBtn);
                m_vKeys.append(pBtn);
            }

            pVLayout->addLayout(pLayout);
            pVLayout->addSpacing(nVSpace);
        }

        {
            QHBoxLayout* pLayout = new QHBoxLayout(nullptr);
            m_vLayouts.append(pLayout);
            for (int i = 0; i < 13; i++)
            {
                CSoftKeyboardButton* pBtn = new CSoftKeyboardButton(KEY_ID_DIGIT, 'a' + i, 'A' + i, CSoftKeyboardButton::SOFT_KEY_STYLE_LETTER, this);
                pBtn->setFixedSize(nKeyDefaultWidth + 2, nKeyHeight);
                pLayout->addWidget(pBtn);
                if (i < 12)
                {
                    pLayout->addStretch();
                }
                m_vKeys.append(pBtn);
            }
            pVLayout->addLayout(pLayout);
            pVLayout->addSpacing(nVSpace);
        }

        {
            QHBoxLayout* pLayout = new QHBoxLayout(nullptr);
            m_vLayouts.append(pLayout);
            for (int i = 0; i < 13; i++)
            {
                CSoftKeyboardButton* pBtn = new CSoftKeyboardButton(KEY_ID_DIGIT, 'a' + i, 'A' + i, CSoftKeyboardButton::SOFT_KEY_STYLE_LETTER, this);
                pBtn->setFixedSize(nKeyDefaultWidth + 2, nKeyHeight);
                pLayout->addWidget(pBtn);
                if (i < 12)
                {
                    pLayout->addStretch();
                }
                m_vKeys.append(pBtn);
            }
            pVLayout->addLayout(pLayout);
        }
        setLayout(pVLayout);
        setFixedSize(nKeyDefaultWidth * 13 + nHSpace * 12 + nMargin * 2, nKeyHeight * 4 + nVSpace * 3 + nMargin * 2);
    }
}