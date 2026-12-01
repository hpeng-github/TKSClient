#include "CSystemButtonBar.h"
#include <QWidget/BaseWidget/CIconButton.h>
#include <QWidget/BaseWidget/CWidgetList.h>

namespace tkb
{
    /************************************************************************/
    /* class CSystemButtonBarPrivate                                        */
    /************************************************************************/
    class CSystemButtonBarPrivate
    {
    public:
        CSystemButtonBarPrivate(CSystemButtonBar* _this)
            : impl(_this)
            , m_btnFalgs(ID_BtnNone)
        {

        }

        CSystemButtonBar*                           impl;
        SystemButtonFlags                           m_btnFalgs;
        QMap<SystemButton, tkb::CIconButton*>       m_buttons;
    };


    /************************************************************************/
    /* class CSystemButtonBar                                               */
    /************************************************************************/
    CSystemButtonBar::CSystemButtonBar(SystemButtonFlags btnFalgs, QWidget* parent /*= nullptr*/)
        : Super("system_button_bar", parent)
    {
        impl = boost::make_shared<CSystemButtonBarPrivate>(this);
        impl->m_btnFalgs = btnFalgs;
        createButtons();
    }

    CSystemButtonBar::~CSystemButtonBar()
    {

    }

    void CSystemButtonBar::setMaximized(bool bMaximized)
    {
        CIconButton* pBtn = impl->m_buttons.value(ID_BtnMaximize);
        if (pBtn)
        {
            pBtn->setImage(bMaximized ? IMG_SystemMaximize : IMG_SystemRestore);
        }
    }

    void CSystemButtonBar::createButtons()
    {
        CWidgetList* pMainWidgetList = new CWidgetList(Qt::Horizontal, this);
        {
            pMainWidgetList->setSpacing(0);
            pMainWidgetList->setMargin(0, 0, 0, 0);

            pMainWidgetList->addStretchSpace(1);

            tkb::CPushButton::CButtonColor btnColor(tkb::CLR_WIDGET_MainMenu, tkb::CLR_BasicHover, tkb::CLR_BasicPress, tkb::CLR_BasicDisable);
            tkb::CPushButton::CButtonColor txtColor(tkb::CLR_BasicBase, tkb::CLR_BasicHover, tkb::CLR_BasicPress, tkb::CLR_BasicDisable);
            if (impl->m_btnFalgs.testFlag(ID_BtnThemeChange))
            {
                CIconButton* pBtn = new CIconButton(ID_BTN_WINDOW_THEME_CHANGE_BW, IMG_SystemThemeChange, "", this);
                pBtn->setIconMargin(13);
                pBtn->setFixedSize(40, 30);
                pBtn->setTextFontKey(tkb::FNT_Normal);
                pBtn->setButtonColor(btnColor);
                pBtn->setTextColorKey(txtColor);
                impl->m_buttons[ID_BtnThemeChange] = pBtn;
                pMainWidgetList->addFixedWidget(pBtn, WAC_FILL);
            }

            if (impl->m_btnFalgs.testFlag(ID_BtnMinimize))
            {
                CIconButton* pBtn = new CIconButton(ID_BTN_WINDOW_MINIMIZE, IMG_SystemMinimize, "", this);
                pBtn->setIconMargin(13);
                pBtn->setFixedSize(40, 30);
                pBtn->setTextFontKey(tkb::FNT_Normal);
                pBtn->setButtonColor(btnColor);
                pBtn->setTextColorKey(txtColor);
                impl->m_buttons[ID_BtnMinimize] = pBtn;
                pMainWidgetList->addFixedWidget(pBtn, WAC_FILL);
            }

            if (impl->m_btnFalgs.testFlag(ID_BtnMaximize))
            {
                CIconButton* pBtn = new CIconButton(ID_BTN_WINDOW_MAXIMIZE, IMG_SystemMaximize, "", this);
                pBtn->setIconMargin(13);
                pBtn->setFixedSize(40, 30);
                pBtn->setTextFontKey(tkb::FNT_Normal);
                pBtn->setButtonColor(btnColor);
                pBtn->setTextColorKey(txtColor);
                impl->m_buttons[ID_BtnMaximize] = pBtn;
                pMainWidgetList->addFixedWidget(pBtn, WAC_FILL);
            }

            if (impl->m_btnFalgs.testFlag(ID_BtnClose))
            {
                CIconButton* pBtn = new CIconButton(ID_BTN_WINDOW_CLOSE, IMG_SystemClose, "", this);
                pBtn->setIconMargin(13);
                pBtn->setFixedSize(40, 30);
                pBtn->setTextFontKey(tkb::FNT_Normal);
                pBtn->setButtonColor(btnColor);
                pBtn->setTextColorKey(txtColor);
                impl->m_buttons[ID_BtnClose] = pBtn;
                pMainWidgetList->addFixedWidget(pBtn, WAC_FILL);
            }
        }
        setFixedWidth(160);
        setInnerStretchWidget(pMainWidgetList);
    }

    void CSystemButtonBar::paintEvent(QPaintEvent* e)
    {
        QPainter painter(this);
        painter.save();
        painter.setRenderHints(QPainter::Antialiasing);

        painter.setPen(Qt::NoPen);
        painter.setBrush(Qt::transparent);
        painter.drawRoundedRect(rect(), 5, 5);
        painter.restore();
    }
}