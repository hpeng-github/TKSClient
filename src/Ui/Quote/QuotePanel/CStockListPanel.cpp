#include "CStockListPanel.h"
#include "CQuoteSnapshotWidget.h"
#include <QWidget/CustomWidget/CGeneralTabControl.h>
#include <QWidget/CustomWidget/CDraggableContainer.h>

namespace tkc
{
    /************************************************************************/
    /* class CStockListPanel                                                */
    /************************************************************************/
    CStockListPanel::CStockListPanel(QWidget* parent /*= nullptr*/)
        : tkb::CWidget("stock_list_panel", parent)
        , m_pQuoteSnapshotWidget(nullptr)
    {
        createUi();
    }

    CStockListPanel::~CStockListPanel()
    {

    }

    void CStockListPanel::paintEvent(QPaintEvent* e)
    {
        tkb::CWidget::paintEvent(e);
    }

    void CStockListPanel::createUi()
    {
        tkb::CDraggableContainer* pMainLeftContainer = new tkb::CDraggableContainer(Qt::Horizontal, this);

        tkb::CGeneralTabControl* pLeftTabCtl = new tkb::CGeneralTabControl(pMainLeftContainer);
        pLeftTabCtl->setBackgroundColor(tkb::CLR_WIDGET_Quote);
        tkb::CGeneralTabPage* pQuoteSnapshot = pLeftTabCtl->createPage("行情快照", nullptr, 35, 3);

        m_pQuoteSnapshotWidget = new CQuoteSnapshotWidget(pQuoteSnapshot);
        pQuoteSnapshot->setWidget(m_pQuoteSnapshotWidget);

        pMainLeftContainer->addStretchWidget(pLeftTabCtl, 1, tkb::WAC_FILL);
        setInnerStretchWidget(pMainLeftContainer);
    }

}