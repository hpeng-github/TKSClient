#include "CDockSplitter.h"
#include "CDockContainer.h"

namespace LKB
{
    /************************************************************************/
    /* class CDockSplitter                                                  */
    /************************************************************************/
    CDockSplitter::CDockSplitter(QWidget* parent /*= NULL*/)
        : CEventWidgetT<QSplitter>(parent)
    {
        setProperty("lk_cdocksplitter", QVariant(true));
        setChildrenCollapsible(false);
    }

    CDockSplitter::CDockSplitter(Qt::Orientation ott, QWidget* parent /*= NULL*/)
        : CEventWidgetT<QSplitter>(parent)
    {
        setOrientation(ott);
    }

    CDockSplitter::~CDockSplitter()
    {

    }

    QWidget* CDockSplitter::firstWidget() const
    {
        return (count() > 0) ? widget(0) : NULL;
    }

    QWidget* CDockSplitter::lastWidget() const
    {
        return (count() > 0) ? widget(count() - 1) : NULL;
    }

    bool CDockSplitter::hasVisibleContent() const
    {
        // TODO Cache or precalculate this to speed up
        for (int i = 0; i < count(); ++i)
        {
            if (!widget(i)->isHidden())
            {
                return true;
            }
        }
        return false;
    }

    bool CDockSplitter::isResizingWithContainer() const
    {
        QList<CDockContainer*> childrens = findChildren<CDockContainer*>();
        for (CDockContainer* pContainer : childrens)
        {
            if (pContainer && pContainer->isCentralConatiner())
            {
                return true;
            }
        }
        return false;
    }

}