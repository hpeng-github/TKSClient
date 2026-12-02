#include "CPushButtonGroup.h"
#include <UiBase/UiResource/CThemeManager.h>
#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/BaseWidget/CToolButton.h>
#include <QWidget/BaseWidget/CIconButton.h>

namespace tkb
{
    /************************************************************************/
    /* class CPushButtonGroupPrivate                                        */
    /************************************************************************/
    class CPushButtonGroupPrivate
    {
    public:
        CPushButtonGroupPrivate(CPushButtonGroup* _this)
            : impl(_this)
            , m_bDrawBackground(false)
            , m_pBgColor(nullptr)
        {

        }

        CPushButtonGroup*                 impl;
        bool                              m_bDrawBackground;
        const QColor*                     m_pBgColor;
    };


    /************************************************************************/
    /* class CPushButtonGroup                                               */
    /************************************************************************/
    CPushButtonGroup::CPushButtonGroup(Qt::Orientation ott, r_int32 nSpace, QWidget* parent /*= nullptr*/)
        : Super(ott, parent)
    {
        impl = boost::make_shared<CPushButtonGroupPrivate>(this);
        setMargin(0, 0, 0, 0);
        setSpacing(nSpace);
    }

    CPushButtonGroup::CPushButtonGroup(
        Qt::Orientation ott, r_int32 nSpace, const char* const qsImageFileName,
        r_int32 nXSplit1, r_int32 nXSplit2, r_int32 nYSplit1, r_int32 nYSplit2,
        QWidget* parent
    )
        : CWidgetList(ott, qsImageFileName, nXSplit1, nXSplit2, nYSplit1, nYSplit2, parent)
    {
        impl = boost::make_shared<CPushButtonGroupPrivate>(this);
        setMargin(0, 0, 0, 0);
        setSpacing(nSpace);
    }

    CPushButtonGroup::CPushButtonGroup(Qt::Orientation ott, r_int32 nSpace, EThemeColor backgroundColorKey, QWidget* parent /*= nullptr*/)
        : CWidgetList(ott, parent)
    {
        impl = boost::make_shared<CPushButtonGroupPrivate>(this);
        impl->m_pBgColor = TK_COLOR(backgroundColorKey);

        setMargin(0, 0, 0, 0);
        setSpacing(nSpace);
    }

    void CPushButtonGroup::addPushButton(CPushButton* pBtn, bool bStretch)
    {
        if (nullptr != pBtn)
        {
            pBtn->setButtonDownStyle(CPushButton::BDS_DOWN);

            if (bStretch){
                addStretchWidget(pBtn, 1, WAC_FILL);
            } else {
                addFixedWidget(pBtn, WAC_FILL);
            }
        }
    }

    void CPushButtonGroup::addToolButton(CToolButton* pBtn, bool bStretch /*= true*/)
    {
        if (nullptr != pBtn)
        {
            if (bStretch) {
                addStretchWidget(pBtn, 1, WAC_FILL);
            }
            else {
                addFixedWidget(pBtn, WAC_FILL);
            }
        }
    }

    void CPushButtonGroup::addSvgPushButton(CIconButton* pBtn, bool bStretch /*= true*/)
    {
        if (nullptr != pBtn)
        {
            pBtn->setButtonDownStyle(CPushButton::BDS_DOWN);

            if (bStretch) {
                addStretchWidget(pBtn, 1, WAC_FILL);
            }
            else {
                addFixedWidget(pBtn, WAC_FILL);
            }
        }
    }

    void CPushButtonGroup::setCheckedByID(r_int32 nID)
    {
        for (r_int32 nIndex = 0; nIndex < count(); ++nIndex)
        {
            CPushButton* pBtn = dynamic_cast<CPushButton*>(widgetAt(nIndex));
            if (nullptr != pBtn)
            {
                pBtn->setChecked(nID == pBtn->id());
                if (nID == pBtn->id())
                {
                    pBtn->raise();
                }
            }
        }
    }

    void CPushButtonGroup::setVisibleByID(r_int32 nID, bool bVisible)
    {
        for (r_int32 nIndex = 0; nIndex < count(); ++nIndex)
        {
            CPushButton* pBtn = dynamic_cast<CPushButton*>(widgetAt(nIndex));
            if (nullptr != pBtn && nID == pBtn->id())
            {
                setWidgetVisible(pBtn, bVisible);
            }
        }
    }

    r_int32 CPushButtonGroup::checkedButton() const
    {
        for (r_int32 nIndex = 0; nIndex < count(); ++nIndex)
        {
            const CPushButton* pBtn = dynamic_cast<const CPushButton*>(widgetAtConst(nIndex));
            if (nullptr != pBtn && pBtn->isChecked())
            {
                return pBtn->id();
            }
        }
        return -1;
    }

    void CPushButtonGroup::setBackgroundColorKey(EThemeColor eThemeColor)
    {
        impl->m_pBgColor = TK_COLOR(eThemeColor);
        update();
    }

    void CPushButtonGroup::paintEvent(QPaintEvent* e)
    {
        CWidgetList::paintEvent(e);
        if (impl->m_bDrawBackground)
        {
            QPainter painter(this);
            painter.fillRect(this->rect(), *impl->m_pBgColor);
        }
    }

    bool CPushButtonGroup::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        switch (nEventID)
        {
        case EVT_PUSH_BUTTON_CLICKED:
            {
                for (r_int32 nIndex = 0; nIndex < count(); ++nIndex)
                {
                    CPushButton* pBtn = dynamic_cast<CPushButton*>(widgetAt(nIndex));
                    if (nullptr != pBtn && nSenderID != pBtn->id())
                    {
                        pBtn->setChecked(false);
                    }
                }

                CPushButton* pBtn = static_cast<CPushButton*>(pParam);
                if (nullptr != pBtn) 
                {
                    pBtn->raise();
                }
            }
            return false;

        default:
            return CWidgetList::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
        }
    }
}
