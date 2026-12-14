#include "CStrategyListPage.h"
#include "CHpfStrategyTable.h"
#include "CAddStrategyDialog.h"

#include <Strategy/StrategyEngine/CStrategyManager.h>

#include <QWidget/BaseWidget/CWidgetList.h>
#include <UiResource/CThemeDef.h>
#include <UiResource/CThemeManager.h>
#include <UiResource/CQtAwesomeHelper.h>
#include <QtAwesome/QtAwesome.h>
#include <UiEvent/eventDef.h>

#include <QtWidgets/qpushbutton.h>
#include <QtWidgets/qlayout.h>
#include <QtWidgets/qfiledialog.h>
#include <QtWidgets/qmessagebox.h>
#include <QtWidgets/qinputdialog.h>
#include <QtWidgets/qmenu.h>
#include <QtCore/qfileinfo.h>

namespace tkc
{
    using namespace tkb;

    CStrategyListPage::CStrategyListPage(CStrategyManager* pManager, QWidget* parent)
        : CStrategyPageBase("strategy_list_page", "策略列表", parent)
        , m_pManager(pManager)
        , m_pToolbar(nullptr)
        , m_pTable(nullptr)
        , m_pBtnCreate(nullptr)
        , m_pBtnDelete(nullptr)
        , m_pBtnImport(nullptr)
        , m_pBtnRun(nullptr)
        , m_pBtnStop(nullptr)
        , m_pBtnRefresh(nullptr)
    {
        setupToolbar(this);
        m_pLayout->addFixedWidget(m_pToolbar, tkb::WAC_FILL);

        setupTable(this);
        m_pLayout->addStretchWidget(m_pTable, 1, tkb::WAC_FILL);

        refreshStrategyList();
    }

    CStrategyListPage::~CStrategyListPage()
    {
    }

    void CStrategyListPage::setupToolbar(QWidget* parent)
    {
        m_pToolbar = new QWidget(parent);
        m_pToolbar->setObjectName("strategy_list_toolbar");
        m_pToolbar->setFixedHeight(36);

        QHBoxLayout* pLayout = new QHBoxLayout(m_pToolbar);
        pLayout->setSpacing(2);
        pLayout->setContentsMargins(8, 2, 8, 2);

        m_pBtnCreate  = new QPushButton(QStringLiteral("新建"), m_pToolbar);
        m_pBtnDelete  = new QPushButton(QStringLiteral("删除"), m_pToolbar);
        m_pBtnImport  = new QPushButton(QStringLiteral("导入"), m_pToolbar);
        m_pBtnRun     = new QPushButton(QStringLiteral("运行"), m_pToolbar);
        m_pBtnStop    = new QPushButton(QStringLiteral("停止"), m_pToolbar);
        m_pBtnRefresh = new QPushButton(QStringLiteral("刷新"), m_pToolbar);

        m_pBtnCreate->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_plus));
        m_pBtnCreate->setIconSize(QSize(12, 12));
        m_pBtnDelete->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_trash));
        m_pBtnDelete->setIconSize(QSize(12, 12));
        m_pBtnImport->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_file_import));
        m_pBtnImport->setIconSize(QSize(12, 12));
        m_pBtnRun->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_play));
        m_pBtnRun->setIconSize(QSize(12, 12));
        m_pBtnStop->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_stop));
        m_pBtnStop->setIconSize(QSize(12, 12));
        m_pBtnRefresh->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_rotate));
        m_pBtnRefresh->setIconSize(QSize(12, 12));

        m_pBtnCreate->setCursor(Qt::PointingHandCursor);
        m_pBtnDelete->setCursor(Qt::PointingHandCursor);
        m_pBtnImport->setCursor(Qt::PointingHandCursor);
        m_pBtnRun->setCursor(Qt::PointingHandCursor);
        m_pBtnStop->setCursor(Qt::PointingHandCursor);
        m_pBtnRefresh->setCursor(Qt::PointingHandCursor);

        m_pBtnCreate->setFixedHeight(28);
        m_pBtnDelete->setFixedHeight(28);
        m_pBtnImport->setFixedHeight(28);
        m_pBtnRun->setFixedHeight(28);
        m_pBtnStop->setFixedHeight(28);
        m_pBtnRefresh->setFixedHeight(28);

        pLayout->addWidget(m_pBtnCreate);
        pLayout->addWidget(m_pBtnDelete);
        pLayout->addWidget(m_pBtnImport);
        pLayout->addSpacing(12);
        pLayout->addWidget(m_pBtnRun);
        pLayout->addWidget(m_pBtnStop);
        pLayout->addSpacing(12);
        pLayout->addWidget(m_pBtnRefresh);
        pLayout->addStretch();

        connect(m_pBtnCreate,  &QPushButton::clicked, this, &CStrategyListPage::onCreateStrategy);
        connect(m_pBtnDelete,  &QPushButton::clicked, this, &CStrategyListPage::onDeleteStrategy);
        connect(m_pBtnImport,  &QPushButton::clicked, this, &CStrategyListPage::onImportStrategy);
        connect(m_pBtnRun,     &QPushButton::clicked, this, &CStrategyListPage::onRunStrategy);
        connect(m_pBtnStop,    &QPushButton::clicked, this, &CStrategyListPage::onStopStrategy);
        connect(m_pBtnRefresh, &QPushButton::clicked, this, &CStrategyListPage::onRefresh);

        applyToolbarStyle();
    }

    void CStrategyListPage::applyToolbarStyle()
    {
        m_pToolbar->setStyleSheet(
            QString(
                "QWidget#strategy_list_toolbar { background: %1; border-bottom: 1px solid %6; }"
                "QPushButton { "
                "  color: %2; border: none; padding: 4px 8px; "
                "  border-radius: 4px; font-size: 12px;"
                "}"
                "QPushButton:hover { background: %3; }"
                "QPushButton:pressed { background: %4; }"
                "QPushButton:disabled { color: %5; }"
            ).arg(TK_CLR(CLR_Toolbar_Base).name(),
                  TK_CLR(CLR_TXT_Normal).name(),
                  TK_CLR(CLR_Button_Hover).name(),
                  TK_CLR(CLR_Button_Pressed).name(),
                  TK_CLR(CLR_TXT_DisableNormal).name(),
                  TK_CLR(CLR_BasicBorder).name())
        );
    }

    void CStrategyListPage::setupTable(QWidget* parent)
    {
        m_pTable = new CHpfStrategyTable(parent);

        connect(m_pTable, &CHpfStrategyTable::sigRunRequested,
                this, &CStrategyListPage::onRunStrategyById);
        connect(m_pTable, &CHpfStrategyTable::sigStopRequested,
                this, &CStrategyListPage::onStopStrategyById);
        connect(m_pTable, &CHpfStrategyTable::sigStrategyDoubleClicked,
                this, &CStrategyListPage::onStrategyDoubleClicked);

        // 右键菜单
        m_pTable->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(m_pTable, &QWidget::customContextMenuRequested,
                this, &CStrategyListPage::onTableContextMenu);
    }

    void CStrategyListPage::refreshStrategyList()
    {
        if (!m_pManager || !m_pTable)
            return;

        QList<SStrategyMeta> strategies = m_pManager->getAllStrategies();
        m_pTable->setStrategies(strategies);
    }

    void CStrategyListPage::setOpenEditorCallback(std::function<void(r_int32)> fnCallback)
    {
        m_fnOpenEditor = fnCallback;
    }

    bool CStrategyListPage::handleEvent(r_int32 nEventID, r_int32 nSenderID,
                                        r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        return CStrategyPageBase::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CStrategyListPage::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {
        applyToolbarStyle();
    }

    void CStrategyListPage::onCreateStrategy()
    {
        if (!m_pManager)
            return;

        QStringList groups = m_pManager->getGroups();
        CAddStrategyDialog dlg(groups, this);
        if (dlg.exec() != QDialog::Accepted)
            return;

        QString qsName = dlg.strategyName();
        if (qsName.isEmpty())
            return;

        r_int32 nID = m_pManager->createStrategy(qsName, dlg.strategyDescription(), dlg.strategyGroup());
        if (nID >= 0)
        {
            refreshStrategyList();
            if (m_fnOpenEditor)
                m_fnOpenEditor(nID);
        }
    }

    void CStrategyListPage::onDeleteStrategy()
    {
        if (!m_pManager || !m_pTable)
            return;

        QList<r_int32> ids = m_pTable->selectedStrategyIDs();
        if (ids.isEmpty())
        {
            QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择策略"));
            return;
        }

        QMessageBox::StandardButton btn = QMessageBox::question(this,
            QStringLiteral("确认删除"),
            QStringLiteral("确定要删除选中的 %1 个策略吗?").arg(ids.size()),
            QMessageBox::Yes | QMessageBox::No);
        if (btn != QMessageBox::Yes)
            return;

        for (r_int32 nID : ids)
            m_pManager->deleteStrategy(nID);

        refreshStrategyList();
    }

    void CStrategyListPage::onImportStrategy()
    {
        if (!m_pManager)
            return;

        QString qsFilePath = QFileDialog::getOpenFileName(this,
            QStringLiteral("导入策略文件"), QString(),
            QStringLiteral("Python Files (*.py);;All Files (*.*)"));
        if (qsFilePath.isEmpty())
            return;

        QFileInfo fileInfo(qsFilePath);
        QString qsName = fileInfo.baseName();

        if (m_pManager->importStrategy(qsFilePath, qsName))
            refreshStrategyList();
        else
            QMessageBox::warning(this, QStringLiteral("导入失败"), QStringLiteral("策略导入失败"));
    }

    void CStrategyListPage::onRunStrategy()
    {
        if (!m_pManager || !m_pTable)
            return;

        QList<r_int32> ids = m_pTable->selectedStrategyIDs();
        if (ids.isEmpty())
        {
            QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择策略"));
            return;
        }

        for (r_int32 nID : ids)
            m_pManager->runStrategy(nID);

        refreshStrategyList();
    }

    void CStrategyListPage::onStopStrategy()
    {
        if (!m_pManager || !m_pTable)
            return;

        QList<r_int32> ids = m_pTable->selectedStrategyIDs();
        if (ids.isEmpty())
        {
            QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择策略"));
            return;
        }

        for (r_int32 nID : ids)
            m_pManager->stopStrategy(nID);

        refreshStrategyList();
    }

    void CStrategyListPage::onRunStrategyById(r_int32 nStrategyID)
    {
        if (!m_pManager)
            return;
        m_pManager->runStrategy(nStrategyID);
        refreshStrategyList();
    }

    void CStrategyListPage::onStopStrategyById(r_int32 nStrategyID)
    {
        if (!m_pManager)
            return;
        m_pManager->stopStrategy(nStrategyID);
        refreshStrategyList();
    }

    void CStrategyListPage::onStrategyDoubleClicked(r_int32 nStrategyID)
    {
        if (nStrategyID >= 0 && m_fnOpenEditor)
            m_fnOpenEditor(nStrategyID);
    }

    void CStrategyListPage::onRefresh()
    {
        refreshStrategyList();
    }

    void CStrategyListPage::onTableContextMenu(const QPoint& pos)
    {
        if (!m_pTable || !m_pManager)
            return;

        QList<r_int32> ids = m_pTable->selectedStrategyIDs();
        if (ids.isEmpty())
            return;

        QMenu menu(this);

        // 移动到分组
        QMenu* pMoveMenu = menu.addMenu(QStringLiteral("移动到分组"));
        QStringList groups = m_pManager->getGroups();
        for (const QString& g : groups)
        {
            QAction* pAct = pMoveMenu->addAction(g);
            connect(pAct, &QAction::triggered, this, [this, g, ids]() {
                for (r_int32 id : ids)
                    m_pManager->moveStrategyToGroup(id, g);
                refreshStrategyList();
            });
        }
        pMoveMenu->addSeparator();
        QAction* pNewGroupAct = pMoveMenu->addAction(QStringLiteral("新建分组..."));
        connect(pNewGroupAct, &QAction::triggered, this, [this, ids]() {
            bool bOk = false;
            QString g = QInputDialog::getText(this, QStringLiteral("新建分组"),
                QStringLiteral("分组名称:"), QLineEdit::Normal, QString(), &bOk);
            if (bOk && !g.trimmed().isEmpty())
            {
                for (r_int32 id : ids)
                    m_pManager->moveStrategyToGroup(id, g.trimmed());
                refreshStrategyList();
            }
        });

        menu.addSeparator();

        // 删除分组
        QMenu* pDelGroupMenu = menu.addMenu(QStringLiteral("删除分组"));
        for (const QString& g : groups)
        {
            if (g == QStringLiteral("默认分组"))
                continue;
            QAction* pAct = pDelGroupMenu->addAction(g);
            connect(pAct, &QAction::triggered, this, [this, g]() {
                auto ret = QMessageBox::question(this, QStringLiteral("确认"),
                    QStringLiteral("确定删除分组 '%1'？\n该分组下的策略将移到默认分组。").arg(g));
                if (ret == QMessageBox::Yes)
                {
                    m_pManager->deleteGroup(g);
                    refreshStrategyList();
                }
            });
        }
        if (groups.size() <= 1)
            pDelGroupMenu->setEnabled(false);

        menu.addSeparator();
        QAction* pDeleteAct = menu.addAction(QStringLiteral("删除策略"));
        connect(pDeleteAct, &QAction::triggered, this, [this]() { onDeleteStrategy(); });

        menu.exec(m_pTable->viewport()->mapToGlobal(pos));
    }
}
