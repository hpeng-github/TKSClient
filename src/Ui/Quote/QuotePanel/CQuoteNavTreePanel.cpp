#include "CQuoteNavTreePanel.h"
#include <QWidget/BaseWidget/CTreeWidget.h>

namespace tkc
{
    /************************************************************************/
    /* class CQuoteNavTreePanel                                            */
    /************************************************************************/
    CQuoteNavTreePanel::CQuoteNavTreePanel(QWidget* parent /*= nullptr*/)
        : tkb::IDockableWidget("导航", parent)
        , m_pNavTree(nullptr)
    {
        createUi();
    }

    CQuoteNavTreePanel::~CQuoteNavTreePanel()
    {
    }

    bool CQuoteNavTreePanel::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        return tkb::IDockableWidget::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CQuoteNavTreePanel::createUi()
    {
        m_pNavTree = new tkb::CTreeWidget(this);
        m_pNavTree->setHeaderHidden(true);

        // 骨架树节点（后续接真实数据）
        QTreeWidgetItem* pMarketItem = new QTreeWidgetItem(m_pNavTree, QStringList() << "市场");
        {
            new QTreeWidgetItem(pMarketItem, QStringList() << "沪市A股");
            new QTreeWidgetItem(pMarketItem, QStringList() << "深市A股");
            new QTreeWidgetItem(pMarketItem, QStringList() << "创业板");
            new QTreeWidgetItem(pMarketItem, QStringList() << "科创板");
        }

        QTreeWidgetItem* pSectorItem = new QTreeWidgetItem(m_pNavTree, QStringList() << "板块");
        {
            new QTreeWidgetItem(pSectorItem, QStringList() << "行业板块");
            new QTreeWidgetItem(pSectorItem, QStringList() << "概念板块");
            new QTreeWidgetItem(pSectorItem, QStringList() << "地域板块");
        }

        QTreeWidgetItem* pWatchItem = new QTreeWidgetItem(m_pNavTree, QStringList() << "自选股");
        {
            new QTreeWidgetItem(pWatchItem, QStringList() << "自选1");
            new QTreeWidgetItem(pWatchItem, QStringList() << "自选2");
        }

        m_pNavTree->expandAll();
        setWidget(m_pNavTree);
    }

}
