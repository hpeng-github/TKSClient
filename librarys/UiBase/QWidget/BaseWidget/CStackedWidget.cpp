#include "CStackedWidget.h"
#include <QtWidgets/qstackedlayout.h>

namespace tkb
{
    class CStackedWidgetPrivate
    {
    public:
        CStackedWidgetPrivate(CStackedWidget* _this)
            : impl(_this)
        {}
        CStackedWidget* impl;
    };

    CStackedWidget::CStackedWidget(QWidget* parent /*= nullptr*/)
        : CWidget("stacked_widget", parent)
    {
        m_pStackedLayout = new QStackedLayout(this);
        m_pStackedLayout->setContentsMargins(0, 0, 0, 0);
    }

    CStackedWidget::~CStackedWidget()
    {
    }

    int CStackedWidget::addWidget(QWidget* pWidget)
    {
        return m_pStackedLayout->addWidget(pWidget);
    }

    int CStackedWidget::insertWidget(int nIndex, QWidget* pWidget)
    {
        return m_pStackedLayout->insertWidget(nIndex, pWidget);
    }

    void CStackedWidget::removeWidget(QWidget* pWidget)
    {
        m_pStackedLayout->removeWidget(pWidget);
    }

    QWidget* CStackedWidget::currentWidget() const
    {
        return m_pStackedLayout->currentWidget();
    }

    int CStackedWidget::currentIndex() const
    {
        return m_pStackedLayout->currentIndex();
    }

    void CStackedWidget::setCurrentIndex(int nIndex)
    {
        m_pStackedLayout->setCurrentIndex(nIndex);
    }

    void CStackedWidget::setCurrentWidget(QWidget* pWidget)
    {
        m_pStackedLayout->setCurrentWidget(pWidget);
    }

    int CStackedWidget::count() const
    {
        return m_pStackedLayout->count();
    }

    QWidget* CStackedWidget::widget(int nIndex) const
    {
        return m_pStackedLayout->widget(nIndex);
    }
}
