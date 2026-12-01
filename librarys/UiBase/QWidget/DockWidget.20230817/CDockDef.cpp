#include "CDockDef.h"
#include "CDockSplitter.h"

namespace LKB
{
    void repolishStyle(QWidget* pWidget, ERepolishChildOptions eOption)
    {
        if (!pWidget)
        {
            return;
        }
        pWidget->style()->unpolish(pWidget);
        pWidget->style()->polish(pWidget);

        if (REPolish_Ignore_Children == eOption)
        {
            return;
        }

        QList<QWidget*> childrens = pWidget->findChildren<QWidget*>(QString(),
            (REPolish_Direct_Children == eOption) ? Qt::FindDirectChildrenOnly : Qt::FindChildrenRecursively);

        for (QWidget* pChild : childrens)
        {
            pChild->style()->unpolish(pChild);
            pChild->style()->polish(pChild);
        }
    }

    void hideEmptyParentSplitters(CDockSplitter* pSplitter)
    {
        while (pSplitter && pSplitter->isVisible())
        {
            if (!pSplitter->hasVisibleContent())
            {
                pSplitter->hide();
            }
            pSplitter = findParent<CDockSplitter*>(pSplitter);
        }
    }

}