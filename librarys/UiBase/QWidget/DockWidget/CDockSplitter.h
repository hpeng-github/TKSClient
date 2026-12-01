#ifndef __TKB_LIBRARY_DOCKWIDGET_CDOCKSPLITTER_H__
#define __TKB_LIBRARY_DOCKWIDGET_CDOCKSPLITTER_H__
/*******************************************************************************
** Qt Advanced Docking System
** Copyright (C) 2017 Uwe Kindler
**
** This library is free software; you can redistribute it and/or
** modify it under the terms of the GNU Lesser General Public
** License as published by the Free Software Foundation; either
** version 2.1 of the License, or (at your option) any later version.
**
** This library is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
** Lesser General Public License for more details.
**
** You should have received a copy of the GNU Lesser General Public
** License along with this library; If not, see <http://www.gnu.org/licenses/>.
******************************************************************************/

#include <QtWidgets/qsplitter.h>
#include <UiEvent/CEventDeliverer.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CDockSplitterPrivate)

    // 继承 QSplitter + CEventDeliverer，参与 deliverEvent 链但不引入 CEventWidgetT 的布局开销
    class DLL_TRANS_DOCKWIDGET CDockSplitter : public QSplitter, public CEventDeliverer
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CDockSplitterPrivate, QSplitter)
    public:
        CDockSplitter(QWidget* parent = nullptr);
        CDockSplitter(Qt::Orientation orientation, QWidget* parent = nullptr);
        virtual ~CDockSplitter();

        bool hasVisibleContent() const;
        bool isResizingWithContainer() const;

        QWidget* firstWidget() const;
        QWidget* lastWidget() const;

    protected:
        // 拦截 ParentChange，更新 m_pParentDeliverer
        virtual bool event(QEvent* e) override
        {
            if (e->type() == QEvent::ParentChange)
                m_pParentDeliverer = castEventDeliverer(parentWidget());
            return QSplitter::event(e);
        }
    }; // class CDockSplitter

} // namespace tkb
#endif // __TKB_LIBRARY_DOCKWIDGET_CDOCKSPLITTER_H__
