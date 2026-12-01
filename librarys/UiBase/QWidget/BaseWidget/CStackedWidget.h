/*
 *  CStackedWidget — QStackedLayout 的 UiBase 封装
 *  提供 CEventDeliverer 事件传递能力，业务面板不直接用 QStackedLayout
 *
 *  @since: 2026-11-13
 */

#ifndef __TKB_LIBRARY_BASEWIDGET_CSTACKEDWIDGET_H__
#define __TKB_LIBRARY_BASEWIDGET_CSTACKEDWIDGET_H__

#include <QWidget/BaseWidget/CWidget.h>

class QStackedLayout;

namespace tkb
{
    TK_CLS_PTR_DECL(CStackedWidgetPrivate)

    class DLL_TRANS_BASEWIDGET CStackedWidget : public CWidget
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CStackedWidgetPrivate, CWidget)
    public:
        explicit CStackedWidget(QWidget* parent = nullptr);
        virtual ~CStackedWidget();

        int addWidget(QWidget* pWidget);
        int insertWidget(int nIndex, QWidget* pWidget);
        void removeWidget(QWidget* pWidget);

        QWidget* currentWidget() const;
        int currentIndex() const;
        void setCurrentIndex(int nIndex);
        void setCurrentWidget(QWidget* pWidget);

        int count() const;
        QWidget* widget(int nIndex) const;

    private:
        QStackedLayout*                             m_pStackedLayout;
    };
}

#endif // __TKB_LIBRARY_BASEWIDGET_CSTACKEDWIDGET_H__
