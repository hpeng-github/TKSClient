#include "CStrategyListPage.h"
#include "CAddStrategyDialog.h"
#include "CHpfStrategyTable.h"
#include <QtWidgets/qfiledialog.h>
#include <QWidget/BaseDialog/CMessageBox.h>
#include <QWidget/BaseWidget/CInputDialog.h>
#include <QWidget/BaseWidget/CMenu.h>
#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <Strategy/StrategyEngine/CStrategyManager.h>
#include <UiEvent/eventDef.h>
#include <UiResource/CQtAwesomeHelper.h>
#include <UiResource/CThemeDef.h>
#include <UiResource/CThemeManager.h>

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
        m_pToolbar = new tkb::CWidget(QString(), parent);
        m_pToolbar->setObjectName("strategy_list_toolbar");
        m_pToolbar->setFixedHeight(36);

        QHBoxLayout* pLayout = new QHBoxLayout(m_pToolbar);
        pLayout->setSpacing(2);
        pLayout->setContentsMargins(8, 2, 8, 2);

        m_pBtnCreate  = new tkb::CPushButton(0, m_pToolbar);
        m_pBtnCreate->setText(QStringLiteral("新建"));
        m_pBtnDelete  = new tkb::CPushButton(0, m_pToolbar);
        m_pBtnDelete->setText(QStringLiteral("删除"));
        m_pBtnImport  = new tkb::CPushButton(0, m_pToolbar);
        m_pBtnImport->setText(QStringLiteral("导入"));
        m_pBtnRun     = new tkb::CPushButton(0, m_pToolbar);
        m_pBtnRun->setText(QStringLiteral("运行"));
        m_pBtnStop    = new tkb::CPushButton(0, m_pToolbar);
        m_pBtnStop->setText(QStringLiteral("停止"));
        m_pBtnRefresh = new tkb::CPushButton(0, m_pToolbar);
        m_pBtnRefresh->setText(QStringLiteral("刷新"));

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

        connect(m_pBtnCreate,  &tkb::CPushButton::clicked, this, &CStrategyListPage::onCreateStrategy);
        connect(m_pBtnDelete,  &tkb::CPushButton::clicked, this, &CStrategyListPage::onDeleteStrategy);
        connect(m_pBtnImport,  &tkb::CPushButton::clicked, this, &CStrategyListPage::onImportStrategy);
        connect(m_pBtnRun,     &tkb::CPushButton::clicked, this, &CStrategyListPage::onRunStrategy);
        connect(m_pBtnStop,    &tkb::CPushButton::clicked, this, &CStrategyListPage::onStopStrategy);
        connect(m_pBtnRefresh, &tkb::CPushButton::clicked, this, &CStrategyListPage::onRefresh);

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

    void CStrategyListPage::setOpenEditorCallback(boost::function<void(r_int32)> fnCallback)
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
            tkb::CMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择策略"));
            return;
        }

        tkb::CMessageBox::StandardButton btn = tkb::CMessageBox::question(this,
            QStringLiteral("确认删除"),
            QStringLiteral("确定要删除选中的 %1 个策略吗?").arg(ids.size()),
            tkb::CMessageBox::Yes | tkb::CMessageBox::No);
        if (btn != tkb::CMessageBox::Yes)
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
            tkb::CMessageBox::warning(this, QStringLiteral("导入失败"), QStringLiteral("策略导入失败"));
    }

    void CStrategyListPage::onRunStrategy()
    {
        if (!m_pManager || !m_pTable)
            return;

        QList<r_int32> ids = m_pTable->selectedStrategyIDs();
        if (ids.isEmpty())
        {
            tkb::CMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择策略"));
            return;
        }

        for (r_int32 nID : ids)
        {
            QPointer<CStrategyListPage> pGuard(this);
            m_pManager->runStrategyAsync(nID,
                [pGuard](const SStrategyExecResult&) {
                    if (!pGuard) return;
                    QMetaObject::invokeMethod(pGuard.data(),
                        [pGuard]() { if (pGuard) pGuard->refreshStrategyList(); },
                        Qt::QueuedConnection);
                });
        }

        // Refresh immediately to show RUNNING status
        refreshStrategyList();
    }

    void CStrategyListPage::onStopStrategy()
    {
        if (!m_pManager || !m_pTable)
            return;

        QList<r_int32> ids = m_pTable->selectedStrategyIDs();
        if (ids.isEmpty())
        {
            tkb::CMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择策略"));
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
        QPointer<CStrategyListPage> pGuard(this);
        m_pManager->runStrategyAsync(nStrategyID,
            [pGuard](const SStrategyExecResult&) {
                if (!pGuard) return;
                QMetaObject::invokeMethod(pGuard.data(),
                    [pGuard]() { if (pGuard) pGuard->refreshStrategyList(); },
                    Qt::QueuedConnection);
            });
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

        tkb::CMenu menu(this);

        // 移动到分组
        QMenu* pMoveMenu = menu.addMenu(QStringLiteral("移动到分组"));
        QStringList groups = m_pManager->getGroups();
        for (const QString& g : groups)
        {
            QAction* pAct = pMoveMenu->addAction(g);
            connect(pAct, &QAction::triggered, this, [this, g, ids]() {
                for (r_int32 nID : ids)
                    m_pManager->moveStrategyToGroup(nID, g);
                refreshStrategyList();
            });
        }
        pMoveMenu->addSeparator();
        QAction* pNewGroupAct = pMoveMenu->addAction(QStringLiteral("新建分组..."));
        connect(pNewGroupAct, &QAction::triggered, this, [this, ids]() {
            bool bOk = false;
            QString g = tkb::CInputDialog::getText(this, QStringLiteral("新建分组"),
                QStringLiteral("分组名称:"), QLineEdit::Normal, QString(), &bOk);
            if (bOk && !g.trimmed().isEmpty())
            {
                for (r_int32 nID : ids)
                    m_pManager->moveStrategyToGroup(nID, g.trimmed());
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
                tkb::CMessageBox::StandardButton ret = tkb::CMessageBox::question(this, QStringLiteral("确认"),
                    QStringLiteral("确定删除分组 '%1'？\n该分组下的策略将移到默认分组。").arg(g));
                if (ret == tkb::CMessageBox::Yes)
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
