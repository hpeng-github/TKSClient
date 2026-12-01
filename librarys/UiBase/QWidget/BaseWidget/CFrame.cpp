#include "CFrame.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    class CFramePrivate
    {
    public:
        CFramePrivate(CFrame* _this)
            : impl(_this)
            , m_bActiveed(false)
            , m_bgColor(tkb::CLR_WIDGET_Normal)

        {

        }

        CFrame*                                 impl;

        bool                                    m_bActiveed;
        tkb::EThemeColor                        m_bgColor;
    };


    /************************************************************************/
    /* class CFrame                                                         */
    /************************************************************************/
    CFrame::CFrame(QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QFrame>(parent)
    {
        impl = boost::make_shared<CFramePrivate>(this);
    }

    CFrame::~CFrame()
    {
        
    }

    bool CFrame::setActive(bool bActive, bool bForceOnActive /*= false*/)
    {
        m_bActiveed = bActive;
        return true;
    }

    void CFrame::setBackgroundColor(tkb::EThemeColor color)
    {
        impl->m_bgColor = color;
    }

    tkb::EThemeColor CFrame::backgroundColor() const
    {
        return impl->m_bgColor;
    }

    void CFrame::paintEvent(QPaintEvent* e)
    {
        QPainter painter(this);
        painter.save();
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(TK_CLR(impl->m_bgColor));
        painter.drawRect(rect());
        painter.restore();
    }

    void CFrame::resetLayout(QSize size)
    {

    }
}