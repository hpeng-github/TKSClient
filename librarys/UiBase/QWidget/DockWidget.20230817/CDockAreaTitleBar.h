#ifndef __LKB_LIBRARY_CUSTOMWIDGET_CDOCKAREATITLEBAR_H__
#define __LKB_LIBRARY_CUSTOMWIDGET_CDOCKAREATITLEBAR_H__

#include "CDockDef.h"
#include <QWidget/BaseWidget/CFrame.h>

namespace LKB
{
    // 前项声明
    class CDockFrame;
    class IDockWidget;
    class CDockAreaTabBar;

    class DLL_TRANS_DOCKWIDGET CDockAreaTitleBar : public CFrame
    {
        Q_OBJECT
    public:
        CDockAreaTitleBar(CDockFrame* parent = NULL);
        virtual ~CDockAreaTitleBar();

    };
}
#endif