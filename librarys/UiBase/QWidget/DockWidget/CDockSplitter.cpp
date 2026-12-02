#include "CDockSplitter.h"

#include <QDebug>
#include <QChildEvent>
#include <QVariant>
#include "CDockArea.h"

namespace tkb
{
    /************************************************************************/
    /* class CDockSplitterPrivate                                           */
    /************************************************************************/
    class CDockSplitterPrivate
    {
    public:
        CDockSplitterPrivate(CDockSplitter* _this)
            : impl(_this)
            , m_nVisibleContentCount(0)
        {

        }

        CDockSplitter*                          impl;
        r_int32                                     m_nVisibleContentCount;
    };


    /************************************************************************/
    /* class CDockSplitter                                                  */
    /************************************************************************/
    CDockSplitter::CDockSplitter(QWidget* parent)
        : QSplitter(parent)
        , CEventDeliverer(castEventDeliverer(parent))
    {
        impl = boost::make_shared<CDockSplitterPrivate>(this);
        setProperty("docksplitter", QVariant(true));
        setChildrenCollapsible(false);
    }

    CDockSplitter::CDockSplitter(Qt::Orientation orientation, QWidget* parent)
        : QSplitter(orientation, parent)
        , CEventDeliverer(castEventDeliverer(parent))
    {
        impl = boost::make_shared<CDockSplitterPrivate>(this);
        setProperty("docksplitter", QVariant(true));
        setChildrenCollapsible(false);
    }

    CDockSplitter::~CDockSplitter()
    {

    }

    bool CDockSplitter::hasVisibleContent() const
    {
        // TODO Cache or precalculate this to speed up
        for (r_int32 i = 0; i < count(); ++i)
        {
            if (!widget(i)->isHidden())
            {
                return true;
            }
        }

        return false;
    }

    QWidget* CDockSplitter::firstWidget() const
    {
        return (count() > 0) ? widget(0) : nullptr;
    }

    QWidget* CDockSplitter::lastWidget() const
    {
        return (count() > 0) ? widget(count() - 1) : nullptr;
    }

    bool CDockSplitter::isResizingWithContainer() const
    {
        for (CDockArea* pDockArea : findChildren<CDockArea*>())
        {
            if (pDockArea
                && pDockArea->isCentralWidgetArea())
            {
                return true;
            }
        }

        return false;
    }

} // namespace tkb
// EOF CDockSplitter.cpp
