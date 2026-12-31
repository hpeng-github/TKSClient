#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CELIDINGLABEL_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CELIDINGLABEL_H__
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

#include <QtWidgets/qlabel.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CElidingLabelPrivate)

    class DLL_TRANS_DOCKWIDGET CElidingLabel : public QLabel
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CElidingLabelPrivate, QLabel)

    public:
        CElidingLabel(QWidget* parent = nullptr, Qt::WindowFlags f = Qt::WindowFlags());
        CElidingLabel(const QString& qsText, QWidget* parent = nullptr, Qt::WindowFlags f = Qt::WindowFlags());
        virtual ~CElidingLabel();

        virtual QSize minimumSizeHint() const override;
        virtual QSize sizeHint() const override;

        QString text() const;
        void setText(const QString& qsText);

        Qt::TextElideMode elideMode() const;
        void setElideMode(Qt::TextElideMode mode);

        bool isElided() const;

    Q_SIGNALS:
        void sigClicked();
        void sigDoubleClicked();
        void sigElidedChanged(bool elided);

    protected:
        virtual void resizeEvent(QResizeEvent* e) override;
        virtual void mouseReleaseEvent(QMouseEvent* e) override;
        virtual void mouseDoubleClickEvent(QMouseEvent* e) override;

    }; //class CElidingLabel

} // namespace tkb

#endif // __TKB_LIBRARY_CUSTOMWIDGET_CELIDINGLABEL_H__
