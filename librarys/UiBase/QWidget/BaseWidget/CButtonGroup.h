/*
 *  CButtonGroup — QButtonGroup 的 UiBase 封装
 *  非可视工具类，用于按钮互斥选择编组
 *
 *  @since: 2026-12-21
 */

#ifndef __TKB_LIBRARY_BASEWIDGET_CBUTTONGROUP_H__
#define __TKB_LIBRARY_BASEWIDGET_CBUTTONGROUP_H__

#include <QtWidgets/qbuttongroup.h>

namespace tkb
{
    class DLL_TRANS_BASEWIDGET CButtonGroup : public QButtonGroup
    {
        Q_OBJECT
    public:
        explicit CButtonGroup(QObject* parent = nullptr);
        virtual ~CButtonGroup();
    };
}

#endif // __TKB_LIBRARY_BASEWIDGET_CBUTTONGROUP_H__
