#include "CTradePageBase.h"
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseWidget/CTableWidget.h>
#include <QWidget/BaseWidget/CTableWidgetItem.h>
#include <UiResource/CThemeManager.h>
#include <QtWidgets/qheaderview.h>

namespace tkc
{
    CTradePageBase::CTradePageBase(const QString& name, const QString& title, QWidget* parent)
        : tkb::CWidget(name, parent)
        , m_pLayout(nullptr)
    {
        setBackgroundColor(tkb::CLR_WIDGET_Normal);

        m_pLayout = new tkb::CWidgetList(Qt::Vertical, this);
        m_pLayout->setSpacing(0);
        m_pLayout->setMargin(32, 24, 32, 24);

        tkb::CLabel* pTitle = new tkb::CLabel(title, m_pLayout);
        QFont f = pTitle->font();
        f.setPointSize(16);
        f.setBold(true);
        pTitle->setFont(f);
        pTitle->resize(300, 30);
        m_pLayout->addFixedWidget(pTitle, tkb::WAC_MIDDLE);
        m_pLayout->addFixedSpace(20);

        setInnerStretchWidget(m_pLayout);
    }

    CTradePageBase::~CTradePageBase()
    {
    }

    void CTradePageBase::addRow(const QString& label, QWidget* pControl)
    {
        tkb::CWidget* pCard = new tkb::CWidget("trade_card", m_pLayout);
        pCard->setBackgroundColor(tkb::CLR_BasicBase);
        pCard->setRadius(6);
        pCard->setFixedHeight(52);
        pCard->resize(100, 52);

        tkb::CWidgetList* pRowLayout = new tkb::CWidgetList(Qt::Horizontal, pCard);
        pRowLayout->setSpacing(0);
        pRowLayout->setMargin(16, 0, 16, 0);

        tkb::CLabel* pLabel = new tkb::CLabel(label, pRowLayout);
        pLabel->resize(200, 52);
        pRowLayout->addFixedWidget(pLabel, tkb::WAC_MIDDLE);
        pRowLayout->addStretchSpace(1);

        pControl->setParent(pRowLayout);
        pRowLayout->addFixedWidget(pControl, tkb::WAC_MIDDLE);

        pCard->setInnerStretchWidget(pRowLayout);
        m_pLayout->addFixedWidget(pCard, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(8);
    }

    void CTradePageBase::addHeaderRow(const QStringList& columns)
    {
        tkb::CWidget* pRow = new tkb::CWidget("trade_header", m_pLayout);
        pRow->setBackgroundColor(tkb::CLR_BasicBaseDeep);
        pRow->setRadius(6);
        pRow->setFixedHeight(36);
        pRow->resize(100, 36);

        tkb::CWidgetList* pHLayout = new tkb::CWidgetList(Qt::Horizontal, pRow);
        pHLayout->setSpacing(0);
        pHLayout->setMargin(12, 0, 12, 0);

        r_int32 nColWidth = 100;
        for (r_int32 i = 0; i < columns.size(); ++i)
        {
            tkb::CLabel* pLabel = new tkb::CLabel(columns[i], pHLayout);
            QFont f = pLabel->font();
            f.setPointSize(9);
            f.setBold(true);
            pLabel->setFont(f);
            pLabel->resize(nColWidth, 36);
            pHLayout->addFixedWidget(pLabel, tkb::WAC_MIDDLE);
        }

        pRow->setInnerStretchWidget(pHLayout);
        m_pLayout->addFixedWidget(pRow, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(2);
    }

    void CTradePageBase::addDataRow(const QStringList& columns)
    {
        tkb::CWidget* pCard = new tkb::CWidget("trade_data_row", m_pLayout);
        pCard->setBackgroundColor(tkb::CLR_BasicBase);
        pCard->setRadius(6);
        pCard->setFixedHeight(40);
        pCard->resize(100, 40);

        tkb::CWidgetList* pRowLayout = new tkb::CWidgetList(Qt::Horizontal, pCard);
        pRowLayout->setSpacing(0);
        pRowLayout->setMargin(12, 0, 12, 0);

        r_int32 nColWidth = 100;
        for (r_int32 i = 0; i < columns.size(); ++i)
        {
            tkb::CLabel* pLabel = new tkb::CLabel(columns[i], pRowLayout);
            QFont f = pLabel->font();
            f.setPointSize(9);
            pLabel->setFont(f);
            pLabel->resize(nColWidth, 40);
            pRowLayout->addFixedWidget(pLabel, tkb::WAC_MIDDLE);
        }

        pCard->setInnerStretchWidget(pRowLayout);
        m_pLayout->addFixedWidget(pCard, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(4);
    }

    void CTradePageBase::addCard(const QString& title, const QString& value, const QColor& color)
    {
        tkb::CWidget* pCard = new tkb::CWidget("trade_summary_card", m_pLayout);
        pCard->setBackgroundColor(tkb::CLR_BasicBase);
        pCard->setRadius(8);
        pCard->setFixedHeight(80);
        pCard->resize(100, 80);

        tkb::CWidgetList* pCardLayout = new tkb::CWidgetList(Qt::Vertical, pCard);
        pCardLayout->setSpacing(4);
        pCardLayout->setMargin(20, 16, 20, 16);

        tkb::CLabel* pTitle = new tkb::CLabel(title, pCardLayout);
        QFont titleFont = pTitle->font();
        titleFont.setPointSize(9);
        pTitle->setFont(titleFont);
        pTitle->resize(200, 18);
        pCardLayout->addFixedWidget(pTitle, tkb::WAC_MIDDLE);

        tkb::CLabel* pValue = new tkb::CLabel(value, pCardLayout);
        QFont valFont = pValue->font();
        valFont.setPointSize(16);
        valFont.setBold(true);
        pValue->setFont(valFont);
        pValue->resize(200, 28);
        pValue->setStyleSheet(QString("color: %1;").arg(color.name()));
        pCardLayout->addFixedWidget(pValue, tkb::WAC_MIDDLE);

        pCard->setInnerStretchWidget(pCardLayout);
        m_pLayout->addFixedWidget(pCard, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(8);
    }

    void CTradePageBase::addCardRow(const QList<TradeCard>& cards)
    {
        if (cards.isEmpty()) return;

        // 外层容器: 横向排列卡片
        tkb::CWidget* pContainer = new tkb::CWidget("trade_card_row", m_pLayout);
        pContainer->setFixedHeight(90);

        tkb::CWidgetList* pHLayout = new tkb::CWidgetList(Qt::Horizontal, pContainer);
        pHLayout->setSpacing(12);
        pHLayout->setMargin(0, 0, 0, 0);

        for (const TradeCard& card : cards)
        {
            tkb::CWidget* pCard = new tkb::CWidget("trade_card_item", pHLayout);
            pCard->setBackgroundColor(tkb::CLR_BasicBase);
            pCard->setRadius(8);

            tkb::CWidgetList* pCardLayout = new tkb::CWidgetList(Qt::Vertical, pCard);
            pCardLayout->setSpacing(4);
            pCardLayout->setMargin(16, 14, 16, 14);

            tkb::CLabel* pTitle = new tkb::CLabel(card.title, pCardLayout);
            QFont titleFont = pTitle->font();
            titleFont.setPointSize(9);
            pTitle->setFont(titleFont);
            pTitle->resize(120, 18);
            pCardLayout->addFixedWidget(pTitle, tkb::WAC_MIDDLE);

            tkb::CLabel* pValue = new tkb::CLabel(card.value, pCardLayout);
            QFont valFont = pValue->font();
            valFont.setPointSize(15);
            valFont.setBold(true);
            pValue->setFont(valFont);
            pValue->resize(120, 26);
            pValue->setStyleSheet(QString("color: %1;").arg(card.color.name()));
            pCardLayout->addFixedWidget(pValue, tkb::WAC_MIDDLE);

            pCard->setInnerStretchWidget(pCardLayout);
            pHLayout->addStretchWidget(pCard, 1, tkb::WAC_FILL);
        }

        pContainer->setInnerStretchWidget(pHLayout);
        m_pLayout->addFixedWidget(pContainer, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(16);
    }

    tkb::CTableWidget* CTradePageBase::addTable(const QStringList& headers, const QList<QStringList>& rows)
    {
        tkb::CTableWidget* pTable = new tkb::CTableWidget(m_pLayout);
        pTable->setColumnCount(headers.size());
        pTable->setHorizontalHeaderLabels(headers);
        pTable->setRowCount(rows.size());

        // 主题样式
        pTable->setStyleSheet(
            "QTableWidget { background: transparent; border: none; gridline-color: #E5E7EB; }"
            "QTableWidget::item { padding: 6px 8px; color: #1F2937; }"
            "QHeaderView::section { background: #F1F5F9; color: #475569; font-size: 12px; font-weight: 600; padding: 6px 8px; border: none; border-right: 1px solid #E5E7EB; border-bottom: 1px solid #E5E7EB; }"
            "QTableWidget::item:selected { background: #DBEAFE; color: #1E40AF; }"
            "QScrollBar:vertical { background: transparent; width: 8px; }"
            "QScrollBar::handle:vertical { background: #CBD5E1; border-radius: 4px; min-height: 30px; }"
            "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
        );

        pTable->verticalHeader()->setVisible(false);
        pTable->verticalHeader()->setDefaultSectionSize(36);
        pTable->horizontalHeader()->setStretchLastSection(true);
        pTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        pTable->setSelectionMode(QAbstractItemView::SingleSelection);
        pTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        pTable->setAlternatingRowColors(true);
        pTable->setShowGrid(false);

        // 填充数据
        for (r_int32 r = 0; r < rows.size(); ++r)
        {
            for (r_int32 c = 0; c < rows[r].size() && c < headers.size(); ++c)
            {
                tkb::CTableWidgetItem* pItem = new tkb::CTableWidgetItem(rows[r][c]);
                pItem->setTextAlignment(Qt::AlignCenter);
                pTable->setItem(r, c, pItem);
            }
        }

        // 列宽: 内容自适应 + 最后一列拉伸
        pTable->resizeColumnsToContents();
        pTable->horizontalHeader()->setSectionResizeMode(headers.size() - 1, QHeaderView::Stretch);

        m_pLayout->addStretchWidget(pTable, 1, tkb::WAC_FILL);
        return pTable;
    }

    void CTradePageBase::addSpacing(r_int32 nSpace)
    {
        m_pLayout->addFixedSpace(nSpace);
    }

}
