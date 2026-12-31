#include "CHpfStrategyTable.h"

#include <UiResource/CThemeDef.h>
#include <UiResource/CThemeManager.h>
#include <UiResource/CQtAwesomeHelper.h>
#include <QWidget/BaseTable/Delegate/CCheckBoxDelegate.h>
#include <QWidget/BaseTable/Delegate/CActionDelegate.h>
#include <QWidget/BaseWidget/CTableWidgetItem.h>
#include <QtWidgets/qheaderview.h>

namespace tkc
{
    using namespace tkb;

    /************************************************************************/
    /* class CHpfStrategyTable                                              */
    /************************************************************************/
    CHpfStrategyTable::CHpfStrategyTable(QWidget* parent)
        : CTableWidget(parent)
        , m_pCheckDelegate(nullptr)
        , m_pActionDelegate(nullptr)
    {
        setColumnCount(COL_COUNT);
        setHorizontalHeaderLabels(QStringList()
            << QStringLiteral("")           // COL_Check
            << QStringLiteral("策略名称")    // COL_Name
            << QStringLiteral("分组")       // COL_Group
            << QStringLiteral("操作")       // COL_Action
            << QStringLiteral("状态")       // COL_Status
            << QStringLiteral("最后运行")   // COL_LastRun
            << QStringLiteral("描述")       // COL_Desc
        );

        setSelectionBehavior(QAbstractItemView::SelectRows);
        setSelectionMode(QAbstractItemView::SingleSelection);
        setEditTriggers(QAbstractItemView::NoEditTriggers);
        setAlternatingRowColors(false);
        setShowGrid(false);
        verticalHeader()->setVisible(false);
        verticalHeader()->setDefaultSectionSize(36);
        horizontalHeader()->setStretchLastSection(false);

        // 列宽和缩放模式
        horizontalHeader()->setSectionResizeMode(COL_Check,   QHeaderView::Fixed);
        horizontalHeader()->setSectionResizeMode(COL_Name,    QHeaderView::Interactive);
        horizontalHeader()->setSectionResizeMode(COL_Group,   QHeaderView::Fixed);
        horizontalHeader()->setSectionResizeMode(COL_Action,  QHeaderView::Fixed);
        horizontalHeader()->setSectionResizeMode(COL_Status,  QHeaderView::Fixed);
        horizontalHeader()->setSectionResizeMode(COL_LastRun, QHeaderView::Fixed);
        horizontalHeader()->setSectionResizeMode(COL_Desc,    QHeaderView::Stretch);
        setColumnWidth(COL_Check,   40);
        setColumnWidth(COL_Name,    160);
        setColumnWidth(COL_Group,   100);
        setColumnWidth(COL_Action,  50);
        setColumnWidth(COL_Status,  80);
        setColumnWidth(COL_LastRun, 150);

        // 复选框列使用通用 CCheckBoxDelegate
        m_pCheckDelegate = new CCheckBoxDelegate(this);
        setItemDelegateForColumn(COL_Check, m_pCheckDelegate);

        // 操作列使用 CActionDelegate (运行/停止按钮, 透明背景, 无真实 QPushButton)
        m_pActionDelegate = new CActionDelegate(this);
        m_pActionDelegate->addButton(
            [this](r_int32 row) -> QIcon {
                if (row < 0 || row >= m_strategies.size()) return QIcon();
                const SStrategyMeta& meta = m_strategies[row];
                return CQtAwesomeHelper::instance()->icon(fa::fa_solid,
                    meta.m_eStatus == STRATEGY_RUNNING ? fa::fa_stop : fa::fa_play);
            },
            [this](r_int32 row) {
                if (row < 0 || row >= m_strategies.size()) return;
                const SStrategyMeta& meta = m_strategies[row];
                if (meta.m_eStatus == STRATEGY_RUNNING)
                    emit sigStopRequested(meta.m_nID);
                else
                    emit sigRunRequested(meta.m_nID);
            });
        setItemDelegateForColumn(COL_Action, m_pActionDelegate);

        // 鼠标追踪用于hover高亮
        setMouseTracking(true);

        applyThemeStyle();

        connect(this, &QTableWidget::cellDoubleClicked, this, [this](r_int32 row, r_int32) {
            if (row >= 0 && row < m_strategies.size())
                emit sigStrategyDoubleClicked(m_strategies[row].m_nID);
        });
    }

    CHpfStrategyTable::~CHpfStrategyTable()
    {
    }

    void CHpfStrategyTable::setStrategies(const QList<SStrategyMeta>& strategies)
    {
        m_strategies = strategies;
        refreshStrategyDisplay();
    }

    void CHpfStrategyTable::refreshStrategyDisplay()
    {
        setUpdatesEnabled(false);

        setRowCount(m_strategies.size());
        if (m_pCheckDelegate)
            m_pCheckDelegate->clearAll();
        setRowCount(0);

        setRowCount(m_strategies.size());

        for (r_int32 i = 0; i < m_strategies.size(); ++i)
        {
            const SStrategyMeta& meta = m_strategies[i];

            // --- COL_Check: 空item，由 CCheckBoxDelegate 绘制 ---
            tkb::CTableWidgetItem* pCheckItem = new tkb::CTableWidgetItem;
            pCheckItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
            setItem(i, COL_Check, pCheckItem);

            // --- COL_Name: 策略名称（居中） ---
            tkb::CTableWidgetItem* pNameItem = new tkb::CTableWidgetItem(meta.m_qsName);
            pNameItem->setTextAlignment(Qt::AlignCenter);
            setItem(i, COL_Name, pNameItem);

            // --- COL_Group: 分组（居中） ---
            tkb::CTableWidgetItem* pGroupItem = new tkb::CTableWidgetItem(meta.m_qsGroup);
            pGroupItem->setTextAlignment(Qt::AlignCenter);
            setItem(i, COL_Group, pGroupItem);

            // --- COL_Action: 空 item, 由 CActionDelegate 绘制图标 ---
            tkb::CTableWidgetItem* pActionItem = new tkb::CTableWidgetItem;
            pActionItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
            setItem(i, COL_Action, pActionItem);

            // --- COL_Status ---
            QString qsStatus;
            QColor clrStatus = TK_CLR(CLR_TXT_Normal);
            switch (meta.m_eStatus)
            {
            case STRATEGY_RUNNING:
                qsStatus = QStringLiteral("运行中");
                clrStatus = TK_CLR(CLR_Price_Up);
                break;
            case STRATEGY_ERROR:
                qsStatus = QStringLiteral("错误");
                clrStatus = TK_CLR(CLR_Price_Down);
                break;
            case STRATEGY_STOPPED:
            default:
                qsStatus = QStringLiteral("已停止");
                clrStatus = TK_CLR(CLR_TXT_DisableNormal);
                break;
            }
            tkb::CTableWidgetItem* pStatusItem = new tkb::CTableWidgetItem(qsStatus);
            pStatusItem->setTextAlignment(Qt::AlignCenter);
            pStatusItem->setForeground(QBrush(clrStatus));
            setItem(i, COL_Status, pStatusItem);

            // --- COL_LastRun ---
            QString qsLastRun = meta.m_dtLastRun.isValid()
                ? meta.m_dtLastRun.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))
                : QStringLiteral("--");
            tkb::CTableWidgetItem* pLastRunItem = new tkb::CTableWidgetItem(qsLastRun);
            pLastRunItem->setTextAlignment(Qt::AlignCenter);
            setItem(i, COL_LastRun, pLastRunItem);

            // --- COL_Desc ---
            setItem(i, COL_Desc, new tkb::CTableWidgetItem(meta.m_qsDescription));
        }

        applyThemeStyle();
        setUpdatesEnabled(true);
    }

    QList<r_int32> CHpfStrategyTable::selectedStrategyIDs() const
    {
        QList<r_int32> ids;
        if (!m_pCheckDelegate)
            return ids;

        for (r_int32 row : m_pCheckDelegate->checkedRows())
        {
            if (row >= 0 && row < m_strategies.size())
                ids.append(m_strategies[row].m_nID);
        }
        return ids;
    }

    void CHpfStrategyTable::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {
        applyThemeStyle();
    }

    void CHpfStrategyTable::applyThemeStyle()
    {
        setAlternatingRowColors(true);

        QString qsSheet = QString(
            "QTableWidget { background: %1; color: %2; border: none; "
            "  gridline-color: transparent; font-size: 12px; outline: none;"
            "  alternate-background-color: %7; }"
            "QTableWidget::item { padding: 4px 8px; outline: none; border: none; }"
            "QTableWidget::item:selected { background: %4; color: %2; outline: none; }"
            "QTableWidget::item:hover { background: %5; }"
            "QHeaderView::section { background: %1; color: %3; "
            "  border: none; border-bottom: 1px solid %6; padding: 8px 8px; "
            "  font-size: 12px; font-weight: normal; }"
            "QTableWidget QPushButton { border: none; border-radius: 4px; }"
            "QTableWidget QPushButton:hover { background: %5; }"
            "QTableWidget QPushButton:pressed { background: %8; }"
        ).arg(TK_CLR(CLR_WIDGET_Normal).name(),          // %1 背景
              TK_CLR(CLR_TXT_Normal).name(),              // %2 文字
              TK_CLR(CLR_TXT_DetailsNormal).name(),       // %3 表头文字(弱化)
              TK_CLR(CLR_Nav_Selected).name(),            // %4 选中背景
              TK_CLR(CLR_Button_Hover).name(),            // %5 hover背景
              TK_CLR(CLR_BasicSeparator).name(),          // %6 表头底部分隔线
              TK_CLR(CLR_TitleBar_Base).name(),           // %7 交替行背景
              TK_CLR(CLR_Button_Pressed).name());         // %8 按下背景

        setStyleSheet(qsSheet);
    }
}
