#include "CQuoteConfigDialog.h"
#include "CStatusBarView.h"
#include <Client/ClientManager/CClientManager.h>
#include <Client/ClientManager/CDataInitializer.h>
#include <Client/ClientManager/QuoteSourceTypes.h>
#include <Env/CUserSettings.h>
#include <QWidget/BaseWidget/CButtonGroup.h>
#include <QWidget/BaseWidget/CCheckBox.h>
#include <QWidget/BaseWidget/CFrame.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <QWidget/BaseWidget/CIconButton.h>
#include <QWidget/BaseWidget/CLineEdit.h>
#include <QWidget/BaseWidget/CListWidget.h>
#include <QWidget/BaseWidget/CListWidgetItem.h>
#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/BaseWidget/CRadioButton.h>
#include <QWidget/BaseWidget/CScrollArea.h>
#include <QWidget/BaseWidget/CTabWidget.h>
#include <QWidget/BaseWidget/CTableWidget.h>
#include <QWidget/BaseWidget/CTableWidgetItem.h>
#include <QWidget/BaseWidget/CWidget.h>
#include <UiResource/CThemeDef.h>
#include <UiResource/CThemeManager.h>
#include <QtWidgets/qformlayout.h>
#include <QtWidgets/qheaderview.h>
#include <QtWidgets/qdialog.h>

namespace tkc
{
    // 绘制交易所图标 — 每个交易所独立颜色 + 首字符徽章
    static QPixmap drawExchangeIcon(const QString& name, r_int32 nIndex, r_int32 size)
    {
        static const QColor s_colors[] = {
            QColor("#3B82F6"),  // 上交所   — 蓝
            QColor("#EF4444"),  // 深交所   — 红
            QColor("#10B981"),  // 中金所   — 绿
            QColor("#F59E0B"),  // 上期所   — 琥珀
            QColor("#8B5CF6"),  // 大商所   — 紫
            QColor("#06B6D4"),  // 郑商所   — 青
            QColor("#EC4899"),  // 能源中心 — 粉
            QColor("#84CC16"),  // 广期所   — 黄绿
            QColor("#6366F1"),  // 上交所期权 — 靛蓝
            QColor("#F97316"),  // 深交所期权 — 橙
        };
        QColor color = s_colors[nIndex % 10];

        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

        painter.setBrush(color);
        painter.setPen(Qt::NoPen);
        painter.drawRoundedRect(QRectF(0, 0, size, size), 3, 3);

        painter.setPen(QColor("#FFFFFF"));
        QFont font;
        font.setPixelSize(size - 5);
        font.setWeight(QFont::Bold);
        painter.setFont(font);
        painter.drawText(QRectF(0, 0, size, size), Qt::AlignCenter, name.left(1));
        painter.end();
        return pixmap;
    }

    static const r_int32 kDialogW = 1030;
    static const r_int32 kDialogH = 600;
    static const r_int32 kTitleH  = 56;
    static const r_int32 kLeftW   = 100;
    static const r_int32 kRightW  = 220;   // 右侧市场订阅面板宽度

    // 主题感知样式表 — 与消息面板配色保持一致
    static QString buildStyleSheet(bool bDark)
    {
        // 与 MessageDialogView.qml 对齐的色值
        const QString clrText      = bDark ? "#E2E8F0" : "#1E293B";
        const QString clrTextMuted = bDark ? "#64748B" : "#64748B";
        const QString clrHover     = bDark ? "#1E2838" : "#F1F5F9";
        const QString clrBorder    = bDark ? "#2D3748" : "#E2E8F0";
        const QString clrInputBg   = bDark ? "#161E2E" : "#FFFFFF";
        const QString clrAccent    = "#409EFF";
        const QString clrAccentBg  = bDark ? "#1A2A3A" : "#ECF5FF";
        const QString clrGrid      = bDark ? "#2D3748" : "#F1F5F9";
        const QString clrConnBg    = bDark ? "#0D2818" : "#F0FDF4";

        // 左侧菜单背景色 = 标题栏色, 与内容区区分
        const QColor* pClrSide = TK_COLOR(tkb::CLR_Dialog_TitleBar);
        QString clrSideBg = pClrSide ? pClrSide->name() : "#E8ECF1";

        QString ss = QString(R"(
            QListWidget#quote_cfg_provider_list {
                border: none; background-color: @sidebg; outline: none; padding: 8px 0px;
            }
            QListWidget#quote_cfg_provider_list::item {
                padding: 10px 16px; color: @muted; border-left: 3px solid transparent;
            }
            QListWidget#quote_cfg_provider_list::item:hover { color: @text; background-color: @hover; }
            QListWidget#quote_cfg_provider_list::item:selected {
                color: @accent; border-left: 3px solid @accent; background-color: @accentbg; font-weight: 500;
            }
            QTabWidget::pane { border: none; background-color: transparent; top: -1px; }
            QTabBar::tab {
                background: transparent; color: @muted; padding: 6px 18px;
                border: none; border-bottom: 2px solid transparent; margin-right: 4px;
            }
            QTabBar::tab:hover { color: @text; }
            QTabBar::tab:selected { color: @accent; border-bottom: 2px solid @accent; }
            QTableWidget {
                border: none; background-color: transparent; gridline-color: @grid;
                outline: none; selection-background-color: @accentbg; selection-color: @accent;
            }
            QHeaderView::section {
                background-color: transparent; color: @muted; padding: 6px 8px;
                border: none; border-bottom: 1px solid @border; font-weight: 500;
            }
            QTableWidget::item { padding: 4px 4px; }
            QLineEdit {
                border: 1px solid @border; border-radius: 6px; background-color: @inputbg;
                padding: 0px 6px; color: @text; selection-background-color: @accent;
            }
            QLineEdit:hover { border: 1px solid @border; }
            QLineEdit:focus { border: 1px solid @accent; }
            QPushButton#quote_cfg_btn_connect {
                border: 1px solid #22C55E; border-radius: 4px; background-color: @connbg; color: #16A34A; padding: 2px 6px;
            }
            QPushButton#quote_cfg_btn_connect:hover { background-color: #DCFCE7; }
            QPushButton#quote_cfg_btn_connect:pressed { background-color: #BBF7D0; }
            QPushButton#quote_cfg_btn_connect:disabled { border-color: @border; color: @muted; background-color: transparent; }
            QPushButton#quote_cfg_btn_connecting {
                border: 1px solid #F59E0B; border-radius: 4px; background-color: #FFFBEB; color: #D97706; padding: 2px 6px;
            }
            QPushButton#quote_cfg_btn_connecting:disabled { border-color: #F59E0B; color: #D97706; background-color: #FFFBEB; }
            QPushButton#quote_cfg_btn_disconnect {
                border: 1px solid #F59E0B; border-radius: 4px; background-color: #FFFBEB; color: #D97706; padding: 2px 6px;
            }
            QPushButton#quote_cfg_btn_disconnect:hover { background-color: #FEF3C7; }
            QPushButton#quote_cfg_btn_disconnect:pressed { background-color: #FDE68A; }
            QPushButton#quote_cfg_btn_edit {
                border: 1px solid @accent; border-radius: 4px; background-color: @accentbg; color: #2563EB; padding: 2px 6px;
            }
            QPushButton#quote_cfg_btn_edit:hover { background-color: @accentbg; }
            QPushButton#quote_cfg_btn_edit:pressed { background-color: @accentbg; }
            QPushButton#quote_cfg_btn_delete {
                border: 1px solid #EF4444; border-radius: 4px; background-color: #FEF2F2; color: #DC2626; padding: 2px 6px;
            }
            QPushButton#quote_cfg_btn_delete:hover { background-color: #FEE2E2; }
            QPushButton#quote_cfg_btn_delete:pressed { background-color: #FECACA; }
            QPushButton#quote_cfg_btn_add {
                border: 1px dashed @border; border-radius: 6px; background-color: transparent; color: @muted; padding: 8px 24px;
            }
            QPushButton#quote_cfg_btn_add:hover { border: 1px dashed @accent; color: @accent; background-color: @accentbg; }
            QPushButton#quote_cfg_btn_save {
                border: none; border-radius: 6px; background-color: #2563EB; color: #FFFFFF;
                font-size: 10pt; font-weight: 600; padding: 6px 16px;
            }
            QPushButton#quote_cfg_btn_save:hover { background-color: #1D4ED8; }
            QPushButton#quote_cfg_btn_save:pressed { background-color: #1E40AF; }
            QRadioButton { color: @muted; spacing: 6px; background: transparent; }
            QRadioButton::indicator { width: 14px; height: 14px; }
            QLabel { color: @muted; background: transparent; }
            QFrame#quote_cfg_sep { background-color: @border; max-height: 1px; }
            QFrame#quote_cfg_vline { background-color: @border; max-width: 1px; }
            QWidget#quote_cfg_market_status_panel { background-color: transparent; border: none; }
            QLabel#quote_cfg_market_status_title { color: @text; font-weight: 600; padding: 4px 0px 6px 0px; }
            QLabel#quote_cfg_market_dot { font-size: 11pt; }
            QLabel#quote_cfg_market_name { color: @text; font-size: 10pt; }
            QLabel#quote_cfg_market_status_text { color: @muted; font-size: 9pt; }
            QScrollArea#quote_cfg_market_scroll { background-color: transparent; border: none; }
            QWidget#quote_cfg_market_content { background-color: transparent; }
            QLabel#quote_cfg_market_grp_title { color: @text; font-weight: 700; font-size: 10pt; padding: 10px 8px 4px 8px; }
            QWidget#quote_cfg_market_row { border-radius: 4px; }
            QWidget#quote_cfg_market_row:hover { background-color: @hover; }
            QLabel#quote_cfg_market_status { font-size: 9pt; background: transparent; }
        )");

        ss.replace("@sidebg",   clrSideBg)
          .replace("@text",     clrText)
          .replace("@muted",    clrTextMuted)
          .replace("@hover",    clrHover)
          .replace("@border",   clrBorder)
          .replace("@inputbg",  clrInputBg)
          .replace("@accentbg", clrAccentBg)   // 先于 @accent 替换
          .replace("@accent",   clrAccent)
          .replace("@grid",     clrGrid)
          .replace("@connbg",   clrConnBg);
        return ss;
    }

    // 操作列按钮组：nConnState 0=未连接,1=连接中,2=已连接 (按钮文本与状态列一致)
    static QWidget* createOpWidget(r_int32 nRow, bool bCentralized, r_int32 nConnState, bool bCanConnect,
                                   std::function<void(r_int32,bool)> fnToggle,
                                   std::function<void(r_int32,bool)> fnEdit,
                                   std::function<void(r_int32,bool)> fnDelete)
    {
        tkb::CWidget* pWidget = new tkb::CWidget();
        pWidget->setBackgroundColor(tkb::CLR_NONE);
        QHBoxLayout* pLayout = new QHBoxLayout(pWidget);
        pLayout->setAlignment(Qt::AlignCenter);
        pLayout->setContentsMargins(4, 0, 4, 0);
        pLayout->setSpacing(6);

        // 按钮文本跟随真实连接状态 (不再用 active/inactive 两套状态)
        QString qsText;
        QString qsObjName;
        bool bConnEnabled = bCanConnect;
        if (nConnState == QUOTE_ONLINE) {
            qsText = QStringLiteral("断开");
            qsObjName = "quote_cfg_btn_disconnect";
        } else if (nConnState == QUOTE_PARTIAL) {
            qsText = QStringLiteral("连接中");
            qsObjName = "quote_cfg_btn_connecting";
            bConnEnabled = false;  // 连接中不可重复点击
        } else {
            qsText = QStringLiteral("连接");
            qsObjName = "quote_cfg_btn_connect";
        }

        tkb::CPushButton* pBtnConn = new tkb::CPushButton(0, nullptr);
        pBtnConn->setText(qsText);
        pBtnConn->setObjectName(qsObjName);
        pBtnConn->setFixedHeight(22);
        pBtnConn->setEnabled(bConnEnabled);

        tkb::CPushButton* pBtnEdit = new tkb::CPushButton(0, nullptr);
        pBtnEdit->setText(QStringLiteral("编辑"));
        pBtnEdit->setObjectName("quote_cfg_btn_edit");
        pBtnEdit->setFixedHeight(22);

        tkb::CPushButton* pBtnDel = new tkb::CPushButton(0, nullptr);
        pBtnDel->setText(QStringLiteral("删除"));
        pBtnDel->setObjectName("quote_cfg_btn_delete");
        pBtnDel->setFixedHeight(22);

        QObject::connect(pBtnConn, &tkb::CPushButton::clicked, pWidget, [nRow,bCentralized,fnToggle]() { fnToggle(nRow,bCentralized); });
        QObject::connect(pBtnEdit, &tkb::CPushButton::clicked, pWidget, [nRow,bCentralized,fnEdit]()   { fnEdit(nRow,bCentralized); });
        QObject::connect(pBtnDel,  &tkb::CPushButton::clicked, pWidget, [nRow,bCentralized,fnDelete]() { fnDelete(nRow,bCentralized); });

        pLayout->addWidget(pBtnConn);
        pLayout->addWidget(pBtnEdit);
        pLayout->addWidget(pBtnDel);
        return pWidget;
    }

    // 状态列: 用 item 的 text+foreground 颜色表示, 不创建 widget
    static tkb::CTableWidgetItem* createStatusItem(r_int32 nConnState)
    {
        QString qsText;
        QColor clr;
        if (nConnState == QUOTE_ONLINE)      { qsText = QStringLiteral("已连接"); clr = QColor("#22C55E"); }
        else if (nConnState == QUOTE_PARTIAL) { qsText = QStringLiteral("连接中"); clr = QColor("#F59E0B"); }
        else                       { qsText = QStringLiteral("未连接"); clr = QColor("#94A3B8"); }
        tkb::CTableWidgetItem* pItem = new tkb::CTableWidgetItem(qsText);
        pItem->setTextAlignment(Qt::AlignCenter);
        pItem->setForeground(QBrush(clr));
        return pItem;
    }

    static tkb::CTableWidgetItem* createCenteredItem(const QString& qsText)
    {
        tkb::CTableWidgetItem* pItem = new tkb::CTableWidgetItem(qsText);
        pItem->setTextAlignment(Qt::AlignCenter);
        return pItem;
    }

    /************************************************************************/
    CQuoteConfigDialog::CQuoteConfigDialog(QWidget* parent)
        : tkb::CCustomDialog(13, 0, "", 15, 38, 15, 38, parent)
        , m_pBtnClose(nullptr), m_pTitleBar(nullptr), m_pProviderList(nullptr), m_pProviderGroup(nullptr)
        , m_pModeTabs(nullptr), m_pNormalTable(nullptr), m_pCentralizedTable(nullptr)
        , m_pMarketScroll(nullptr), m_pMarketContent(nullptr), m_pBtnSaveMarkets(nullptr)
        , m_nActiveNormal(-1), m_nActiveCentralized(-1), m_nActiveProvider(tksc::QP_XUNTOU)
        , m_bSyncing(false), m_bDragging(false)
    {
        setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
        setFixedSize(kDialogW, kDialogH);
        const QColor* pClrBg = TK_COLOR(tkb::CLR_Dialog_Bg);
        setBackgroundColor(pClrBg ? *pClrBg : QColor(0xF8, 0xFA, 0xFC));
        setBorderVisible(true);
        setWindowTitle(QStringLiteral("行情源设置"));
        createUi();
        loadFromManager();

        // 连接状态: 由 net 层信号驱动, 仅刷新表格状态列 (不重建市场面板)
        QPointer<CQuoteConfigDialog> pThis(this);
        tksc::CClientManager::instance()->onQuoteConnChanged([pThis]() {
            QMetaObject::invokeMethod(pThis, [pThis]() {
                if (pThis) pThis->refreshConnectionStatus();
            }, Qt::QueuedConnection);
        });
    }

    CQuoteConfigDialog::~CQuoteConfigDialog() {}

    void CQuoteConfigDialog::createUi()
    {
        m_pBtnClose = new tkb::CIconButton(ID_BTN_CLOSE, tkb::IMG_SystemClose, "", this);
        m_pBtnClose->setFixedSize(36, 36);
        m_pBtnClose->setIconMargin(10);

        tkb::CWidget* pMain = new tkb::CWidget("quote_cfg_main", this);
        bool bDark = (TK_THEME() == tkb::MODE_ThemeNighttime);
        pMain->setBackgroundColor(tkb::CLR_Dialog_Bg);
        pMain->setStyleSheet(buildStyleSheet(bDark));

        QVBoxLayout* pRoot = new QVBoxLayout(pMain);
        pRoot->setSpacing(0);
        pRoot->setContentsMargins(0, 0, 0, 0);

        // 标题栏容器 (带背景色) — 使用对话框专用配色
        const QColor* pClrTitleTxt = TK_COLOR(tkb::CLR_Dialog_TitleText);
        QString clrTitleText = pClrTitleTxt ? pClrTitleTxt->name() : "#1E293B";

        tkb::CWidget* pTitleBar = new tkb::CWidget("quote_cfg_titlebar", pMain);
        pTitleBar->setFixedHeight(kTitleH);
        pTitleBar->setBackgroundColor(tkb::CLR_Dialog_TitleBar);
        pTitleBar->setCursor(Qt::ArrowCursor);
        pTitleBar->installEventFilter(this);
        m_pTitleBar = pTitleBar;
        QHBoxLayout* pTitleLayout = new QHBoxLayout(pTitleBar);
        pTitleLayout->setContentsMargins(20, 0, 20, 0);
        pTitleLayout->setSpacing(0);
        {
            tkb::CLabel* pTitle = new tkb::CLabel(QStringLiteral("行情源设置"), pTitleBar);
            QFont f = pTitle->font(); f.setPointSize(13); f.setBold(true);
            pTitle->setFont(f);
            pTitle->setStyleSheet(QString("color: %1; font-size: 16pt; font-weight: bold; background: transparent;").arg(clrTitleText));
            pTitleLayout->addWidget(pTitle);
            pTitleLayout->addStretch();
        }
        pRoot->addWidget(pTitleBar);

        // 分隔线
        tkb::CFrame* pSep1 = new tkb::CFrame(pMain);
        pSep1->setBackgroundColor(tkb::CLR_Dialog_Separator);
        pSep1->setFrameShape(QFrame::NoFrame);
        pSep1->setFixedHeight(1);
        pRoot->addWidget(pSep1);

        // 主体：左侧服务商列表 + 竖分隔线 + 右侧 tab
        {
            QHBoxLayout* pBodyLayout = new QHBoxLayout();
            pBodyLayout->setSpacing(0);
            pBodyLayout->setContentsMargins(0, 0, 0, 0);

            // 左侧服务商列表（切换查看）
            m_pProviderList = new tkb::CListWidget(pMain);
            m_pProviderList->setObjectName("quote_cfg_provider_list");
            m_pProviderList->setFixedWidth(kLeftW);
            m_pProviderList->setFocusPolicy(Qt::NoFocus);
            tkb::CListWidgetItem* pItemXT = new tkb::CListWidgetItem(QStringLiteral("迅投"));
            pItemXT->setData(Qt::UserRole, tksc::QP_XUNTOU);
            m_pProviderList->addItem(pItemXT);
            m_pProviderList->setCurrentRow(0);
            tkb::CListWidgetItem* pItemRes = new tkb::CListWidgetItem(QStringLiteral("预留"));
            pItemRes->setData(Qt::UserRole, 1);
            pItemRes->setFlags(pItemRes->flags() & ~Qt::ItemIsEnabled & ~Qt::ItemIsSelectable);
            m_pProviderList->addItem(pItemRes);
            QObject::connect(m_pProviderList, &tkb::CListWidget::currentRowChanged, this, [this]() { onProviderViewChanged(); });
            pBodyLayout->addWidget(m_pProviderList);

            // 淡色竖分隔线（不用很长，固定高度）
            tkb::CFrame* pVLine = new tkb::CFrame(pMain);
            pVLine->setObjectName("quote_cfg_vline");
            pVLine->setBackgroundColor(tkb::CLR_Dialog_Separator);
            pVLine->setFrameShape(QFrame::NoFrame);
            pVLine->setFixedWidth(1);
            pVLine->setMaximumHeight(360);
            pBodyLayout->addWidget(pVLine);

            // 右侧 tab
            m_pModeTabs = new tkb::CTabWidget(pMain);
            m_pModeTabs->setObjectName("quote_cfg_mode_tabs");

            // 普通行情
            {
                tkb::CWidget* pPage = new tkb::CWidget(QString(), pMain);
                pPage->setBackgroundColor(tkb::CLR_Dialog_Bg);
                QVBoxLayout* pLayout = new QVBoxLayout(pPage);
                pLayout->setContentsMargins(8, 8, 0, 0);
                pLayout->setSpacing(0);

                m_pNormalTable = new tkb::CTableWidget(0, COL_N_COUNT, pPage);
                m_pNormalTable->setObjectName("quote_cfg_normal_table");
                m_pNormalTable->setHorizontalHeaderLabels(
                    QStringList() << QStringLiteral("名称") << QStringLiteral("地址")
                                  << QStringLiteral("状态")
                                  << QStringLiteral("操作"));
                m_pNormalTable->verticalHeader()->setVisible(false);
                m_pNormalTable->verticalHeader()->setDefaultSectionSize(32);
                m_pNormalTable->horizontalHeader()->setStretchLastSection(false);
                m_pNormalTable->horizontalHeader()->setSectionResizeMode(COL_N_NAME, QHeaderView::Stretch);
                m_pNormalTable->horizontalHeader()->setSectionResizeMode(COL_N_ADDR, QHeaderView::Interactive);
                m_pNormalTable->setColumnWidth(COL_N_ADDR, 180);
                m_pNormalTable->horizontalHeader()->setSectionResizeMode(COL_N_STATUS, QHeaderView::ResizeToContents);
                m_pNormalTable->horizontalHeader()->setSectionResizeMode(COL_N_OP, QHeaderView::Interactive);
                m_pNormalTable->setColumnWidth(COL_N_OP, 180);
                m_pNormalTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
                m_pNormalTable->setSelectionBehavior(QAbstractItemView::SelectRows);
                m_pNormalTable->setFocusPolicy(Qt::NoFocus);
                pLayout->addWidget(m_pNormalTable);
                m_pBtnAddNormal = new tkb::CPushButton(0, nullptr);
                m_pBtnAddNormal->setText(QStringLiteral("+ 添加行情源"));
                m_pBtnAddNormal->setObjectName("quote_cfg_btn_add");
                m_pBtnAddNormal->setFixedHeight(34);
                m_pBtnAddNormal->setCursor(Qt::PointingHandCursor);
                QObject::connect(m_pBtnAddNormal, &tkb::CPushButton::clicked, pPage, [this](){ onAddRow(false); });
                pLayout->addWidget(m_pBtnAddNormal);
                m_pModeTabs->addTab(pPage, QStringLiteral("普通行情"));
            }

            // 集中行情
            {
                tkb::CWidget* pPage = new tkb::CWidget(QString(), pMain);
                pPage->setBackgroundColor(tkb::CLR_Dialog_Bg);
                QVBoxLayout* pLayout = new QVBoxLayout(pPage);
                pLayout->setContentsMargins(8, 8, 0, 0);
                pLayout->setSpacing(0);

                m_pCentralizedTable = new tkb::CTableWidget(0, COL_C_COUNT, pPage);
                m_pCentralizedTable->setObjectName("quote_cfg_centralized_table");
                m_pCentralizedTable->setHorizontalHeaderLabels(
                    QStringList() << QStringLiteral("名称") << QStringLiteral("地址")
                                  << QStringLiteral("用户名")
                                  << QStringLiteral("状态")
                                  << QStringLiteral("操作"));
                m_pCentralizedTable->verticalHeader()->setVisible(false);
                m_pCentralizedTable->verticalHeader()->setDefaultSectionSize(32);
                m_pCentralizedTable->horizontalHeader()->setStretchLastSection(false);
                m_pCentralizedTable->horizontalHeader()->setSectionResizeMode(COL_C_NAME, QHeaderView::Stretch);
                m_pCentralizedTable->horizontalHeader()->setSectionResizeMode(COL_C_ADDR, QHeaderView::Interactive);
                m_pCentralizedTable->setColumnWidth(COL_C_ADDR, 180);
                m_pCentralizedTable->horizontalHeader()->setSectionResizeMode(COL_C_USER, QHeaderView::Stretch);
                m_pCentralizedTable->horizontalHeader()->setSectionResizeMode(COL_C_STATUS, QHeaderView::ResizeToContents);
                m_pCentralizedTable->horizontalHeader()->setSectionResizeMode(COL_C_OP, QHeaderView::Interactive);
                m_pCentralizedTable->setColumnWidth(COL_C_OP, 180);
                m_pCentralizedTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
                m_pCentralizedTable->setSelectionBehavior(QAbstractItemView::SelectRows);
                m_pCentralizedTable->setFocusPolicy(Qt::NoFocus);
                pLayout->addWidget(m_pCentralizedTable);
                m_pBtnAddCentralized = new tkb::CPushButton(0, nullptr);
                m_pBtnAddCentralized->setText(QStringLiteral("+ 添加行情源"));
                m_pBtnAddCentralized->setObjectName("quote_cfg_btn_add");
                m_pBtnAddCentralized->setFixedHeight(34);
                m_pBtnAddCentralized->setCursor(Qt::PointingHandCursor);
                QObject::connect(m_pBtnAddCentralized, &tkb::CPushButton::clicked, pPage, [this](){ onAddRow(true); });
                pLayout->addWidget(m_pBtnAddCentralized);
                m_pModeTabs->addTab(pPage, QStringLiteral("集中行情"));
            }

            pBodyLayout->addWidget(m_pModeTabs, 1);

            // 右侧：市场订阅面板 (独立区域, 单独保存)
            {
                tkb::CFrame* pVLineR = new tkb::CFrame(pMain);
                pVLineR->setObjectName("quote_cfg_vline");
                pVLineR->setBackgroundColor(tkb::CLR_Dialog_Separator);
                pVLineR->setFrameShape(QFrame::NoFrame);
                pVLineR->setFixedWidth(1);
                pBodyLayout->addWidget(pVLineR);

                QWidget* pMktPanel = createMarketSubscriptionPanel(pMain);
                pBodyLayout->addWidget(pMktPanel);
            }

            pRoot->addLayout(pBodyLayout, 1);
        }

        // 底部分隔线
        tkb::CFrame* pSep2 = new tkb::CFrame(pMain);
        pSep2->setBackgroundColor(tkb::CLR_Dialog_Separator);
        pSep2->setFrameShape(QFrame::NoFrame);
        pSep2->setFixedHeight(1);
        pRoot->addWidget(pSep2);

        // 底部容器 (带背景色)
        tkb::CWidget* pBottomBar = new tkb::CWidget("quote_cfg_bottombar", pMain);
        pBottomBar->setFixedHeight(52);
        pBottomBar->setBackgroundColor(tkb::CLR_Dialog_TitleBar);
        QHBoxLayout* pBottom = new QHBoxLayout(pBottomBar);
        pBottom->setContentsMargins(20, 8, 20, 8);
        pBottom->setSpacing(20);

        tkb::CLabel* pLbl = new tkb::CLabel(QStringLiteral("当前服务商："), pBottomBar);
        pBottom->addWidget(pLbl);

        m_pProviderGroup = new tkb::CButtonGroup(pBottomBar);
        m_pProviderGroup->setExclusive(true);
        tkb::CRadioButton* pRadioXT = new tkb::CRadioButton(QStringLiteral("迅投"), pBottomBar);
        pRadioXT->setChecked(true);
        m_pProviderGroup->addButton(pRadioXT, tksc::QP_XUNTOU);
        pBottom->addWidget(pRadioXT);
        tkb::CRadioButton* pRadioRes = new tkb::CRadioButton(QStringLiteral("预留"), pBottomBar);
        pRadioRes->setEnabled(false);
        m_pProviderGroup->addButton(pRadioRes, 1);
        pBottom->addWidget(pRadioRes);

        // 切换激活服务商时刷新表格（非激活服务商禁用连接按钮）
        QObject::connect(m_pProviderGroup, &tkb::CButtonGroup::idToggled, this, [this](r_int32, bool) {
            r_int32 nNewProvider = m_pProviderGroup->checkedId();
            if (nNewProvider != m_nActiveProvider) {
                m_nActiveProvider = nNewProvider;
                bool bCanConnect = true; // 当前只有迅投，始终可连接
                refreshRowStates(m_pNormalTable, false, m_nActiveNormal, bCanConnect);
                refreshRowStates(m_pCentralizedTable, true, m_nActiveCentralized, bCanConnect);
            }
        });

        pBottom->addStretch();

        tkb::CPushButton* pBtnClose = new tkb::CPushButton(ID_BTN_CLOSE_BOTTOM, "", pBottomBar);
        pBtnClose->setText(QStringLiteral("关闭"));
        pBtnClose->setFixedSize(80, 32);
        pBtnClose->setRadius(8);
        pBtnClose->setButtonColor(tkb::CPushButton::CButtonColor(
            tkb::CLR_PrimaryNormal, tkb::CLR_PrimaryHover, tkb::CLR_PrimaryPress, tkb::CLR_PrimaryPress));
        pBtnClose->setTextColorKey(tkb::CPushButton::CButtonColor(
            tkb::CLR_TXT_InvertNormal, tkb::CLR_TXT_InvertNormal, tkb::CLR_TXT_InvertNormal, tkb::CLR_TXT_InvertNormal));
        pBottom->addWidget(pBtnClose);
        pRoot->addWidget(pBottomBar);
    }

    void CQuoteConfigDialog::resetLayout()
    {
        QObjectList children = this->children();
        for (QObject* obj : children) {
            QWidget* pW = qobject_cast<QWidget*>(obj);
            if (pW && pW->objectName() == "quote_cfg_main") {
                // 只覆盖圆角内容区, 留出 13px 边距让对话框背景/边框可见
                pW->setGeometry(1, 1, width()-2, height()-2);
                break;
            }
        }
        if (m_pBtnClose) { m_pBtnClose->move(width()-36-8, (kTitleH-36)/2); m_pBtnClose->raise(); }
    }

    /************************************************************************/
    void CQuoteConfigDialog::loadFromManager()
    {
        tksc::CClientManager* pMgr = tksc::CClientManager::instance();
        const std::vector<tksc::QuoteSourceItem>& vAll = pMgr->quoteSources();
        m_nActiveProvider    = pMgr->activeProvider();
        m_nActiveNormal      = pMgr->activeNormalIndex();
        m_nActiveCentralized = pMgr->activeCentralizedIndex();

        m_normalSources.clear();
        m_centralizedSources.clear();
        for (const tksc::QuoteSourceItem& item : vAll) {
            if (item.nSubMode == tksc::XTQM_CENTRALIZED) m_centralizedSources.push_back(item);
            else m_normalSources.push_back(item);
        }
        // activeCentralizedIndex 是全数组索引, 需转换为集中子集索引
        if (m_nActiveCentralized >= 0)
        {
            m_nActiveCentralized -= (r_int32)m_normalSources.size();
            // 验证转换后的子集索引是否有效（历史数据可能被旧bug写坏）
            if (m_nActiveCentralized < 0 || m_nActiveCentralized >= (r_int32)m_centralizedSources.size())
                m_nActiveCentralized = -1;
        }
        if (m_normalSources.empty()) {
            tksc::QuoteSourceItem item;
            item.eProvider = tksc::QP_XUNTOU; item.nSubMode = tksc::XTQM_NORMAL; item.strName = "主行情";
            const tksc::QuoteSourceConfig& cfg = pMgr->quoteConfig();
            item.config = cfg;
            if (item.config.strHost.empty()) { item.config.strHost = "111.202.66.195"; item.config.nPort = 50887; }
            m_normalSources.push_back(item);
            m_nActiveNormal = 0;
        }
        // bCanConnect = 当前查看的服务商 == 激活服务商
        bool bCanConnect = true; // 当前只有迅投
        fillTable(m_pNormalTable, false, m_normalSources, m_nActiveNormal, bCanConnect);
        fillTable(m_pCentralizedTable, true, m_centralizedSources, m_nActiveCentralized, bCanConnect);
    }

    void CQuoteConfigDialog::onProviderViewChanged()
    {
        // 切换查看服务商时重新加载（当前只有迅投，数据不变）
        // 未来多服务商时按 m_pProviderList->currentRow() 过滤
        saveToManager();
        loadFromManager();
    }

    void CQuoteConfigDialog::fillTable(tkb::CTableWidget* pTable, bool bCentralized,
                                       const std::vector<tksc::QuoteSourceItem>& vItems,
                                       r_int32 nActiveIdx, bool bCanConnect)
    {
        pTable->setRowCount(0);
        std::function<void(r_int32,bool)> fnToggle = [this](r_int32 r,bool c){ onToggleConnect(r,c); };
        std::function<void(r_int32,bool)> fnEdit   = [this](r_int32 r,bool c){ onEditRow(r,c); };
        std::function<void(r_int32,bool)> fnDelete = [this](r_int32 r,bool c){ onDeleteRow(r,c); };
        r_int32 nOpCol = bCentralized ? COL_C_OP : COL_N_OP;

        for (r_int32 i = 0; i < (r_int32)vItems.size(); ++i) {
            const tksc::QuoteSourceItem& item = vItems[i];
            r_int32 nRow = pTable->rowCount();
            pTable->insertRow(nRow);

            pTable->setItem(nRow, bCentralized?COL_C_NAME:COL_N_NAME,
                createCenteredItem(QString::fromStdString(item.strName)));
            // 地址与端口合并显示为 "host:port"
            QString qsAddr = QString::fromStdString(item.config.strHost)
                           + QStringLiteral(":")
                           + QString::number(item.config.nPort);
            pTable->setItem(nRow, bCentralized?COL_C_ADDR:COL_N_ADDR,
                createCenteredItem(qsAddr));
            if (bCentralized) {
                // 密码不再显示在表格列中, 存储于用户名列的 UserRole
                tkb::CTableWidgetItem* pUserItem = createCenteredItem(QString::fromStdString(item.config.strUser));
                pUserItem->setData(Qt::UserRole, QString::fromStdString(item.config.strPassword));
                pTable->setItem(nRow, COL_C_USER, pUserItem);
            }
            r_int32 nStatusCol = bCentralized ? COL_C_STATUS : COL_N_STATUS;
            pTable->setItem(nRow, nStatusCol, createStatusItem(computeRowConnState(i, bCentralized)));
            pTable->setCellWidget(nRow, nOpCol,
                createOpWidget(i, bCentralized, computeRowConnState(i, bCentralized), bCanConnect, fnToggle, fnEdit, fnDelete));
        }
        // 添加行已移到表格外部 (m_pBtnAddNormal / m_pBtnAddCentralized)
    }

    void CQuoteConfigDialog::collectTable(tkb::CTableWidget* pTable, bool bCentralized,
                                          std::vector<tksc::QuoteSourceItem>& vOut)
    {
        vOut.clear();
        r_int32 nDataRows = pTable->rowCount();
        for (r_int32 i = 0; i < nDataRows; ++i) {
            tksc::QuoteSourceItem item;
            item.eProvider = tksc::QP_XUNTOU;
            item.nSubMode = bCentralized ? tksc::XTQM_CENTRALIZED : tksc::XTQM_NORMAL;
            tkb::CTableWidgetItem* pName = static_cast<tkb::CTableWidgetItem*>(pTable->item(i, bCentralized?COL_C_NAME:COL_N_NAME));
            tkb::CTableWidgetItem* pAddr = static_cast<tkb::CTableWidgetItem*>(pTable->item(i, bCentralized?COL_C_ADDR:COL_N_ADDR));
            if (pName) item.strName = pName->text().trimmed().toStdString();
            // 地址: 解析 "host:port" 格式, 空则跳过此行
            QString qsAddr = pAddr ? pAddr->text().trimmed() : QString();
            if (qsAddr.isEmpty())
                continue;  // 地址为空的行不收集
            QString qsHost = qsAddr;
            r_int32 nPort = 50887;
            r_int32 nColon = qsAddr.lastIndexOf(':');
            if (nColon > 0) {
                qsHost = qsAddr.left(nColon).trimmed();
                r_int32 nParsed = qsAddr.mid(nColon+1).trimmed().toInt();
                if (nParsed >= 1 && nParsed <= 65535) nPort = nParsed;  // 非法端口用默认值
            }
            item.config.strHost = qsHost.toStdString();
            item.config.nPort = nPort;
            if (bCentralized) {
                tkb::CTableWidgetItem* pUser = static_cast<tkb::CTableWidgetItem*>(pTable->item(i, COL_C_USER));
                if (pUser) {
                    item.config.strUser = pUser->text().trimmed().toStdString();
                    // 密码从用户名列的 UserRole 读取 (不再有独立的密码列)
                    QString qsReal = pUser->data(Qt::UserRole).toString();
                    item.config.strPassword = qsReal.trimmed().toStdString();
                }
            }
            vOut.push_back(item);
        }
    }

    void CQuoteConfigDialog::refreshRowStates(tkb::CTableWidget* pTable, bool bCentralized,
                                              r_int32 nActiveIdx, bool bCanConnect)
    {
        r_int32 nDataRows = pTable->rowCount();
        r_int32 nOpCol = bCentralized ? COL_C_OP : COL_N_OP;
        r_int32 nStatusCol = bCentralized ? COL_C_STATUS : COL_N_STATUS;

        for (r_int32 i = 0; i < nDataRows; ++i) {
            r_int32 nConnState = computeRowConnState(i, bCentralized);
            // 更新状态列 item (text + 颜色)
            if (tkb::CTableWidgetItem* pStatusItem = static_cast<tkb::CTableWidgetItem*>(pTable->item(i, nStatusCol))) {
                QString qsText; QColor clr;
                if (nConnState == QUOTE_ONLINE)      { qsText = QStringLiteral("已连接"); clr = QColor("#22C55E"); }
                else if (nConnState == QUOTE_PARTIAL) { qsText = QStringLiteral("连接中"); clr = QColor("#F59E0B"); }
                else                       { qsText = QStringLiteral("未连接"); clr = QColor("#94A3B8"); }
                pStatusItem->setText(qsText);
                pStatusItem->setForeground(QBrush(clr));
            }
            // 更新操作列按钮 (不重建 widget)
            QWidget* pOld = pTable->cellWidget(i, nOpCol);
            if (!pOld) continue;
            QList<tkb::CPushButton*> buttons = pOld->findChildren<tkb::CPushButton*>();
            if (buttons.isEmpty()) continue;
            tkb::CPushButton* pBtnConn = buttons.first();
            if (nConnState == QUOTE_ONLINE) {
                pBtnConn->setText(QStringLiteral("断开"));
                pBtnConn->setObjectName("quote_cfg_btn_disconnect");
                pBtnConn->setEnabled(true);
            } else if (nConnState == QUOTE_PARTIAL) {
                pBtnConn->setText(QStringLiteral("连接中"));
                pBtnConn->setObjectName("quote_cfg_btn_connecting");
                pBtnConn->setEnabled(false);
            } else {
                pBtnConn->setText(QStringLiteral("连接"));
                pBtnConn->setObjectName("quote_cfg_btn_connect");
                pBtnConn->setEnabled(bCanConnect);
            }
            // 强制刷新样式 (objectName 变了需要重新 polish)
            pBtnConn->style()->unpolish(pBtnConn);
            pBtnConn->style()->polish(pBtnConn);
        }
    }

    void CQuoteConfigDialog::onAddRow(bool bCentralized)
    {
        // 弹出编辑对话框, 用户确认后才添加行
        QString strName = bCentralized ? QStringLiteral("集中行情") : QStringLiteral("新行情源");
        QString strHost = QStringLiteral("111.202.66.195");
        QString strPort = QStringLiteral("50887");
        QString strUser, strPwd;

        if (!showEditDialog(bCentralized, strName, strHost, strPort, strUser, strPwd))
            return; // 用户取消

        tkb::CTableWidget* pTable = bCentralized ? m_pCentralizedTable : m_pNormalTable;
        r_int32 nNewRow = pTable->rowCount();
        pTable->insertRow(nNewRow);
        r_int32 nOpCol = bCentralized ? COL_C_OP : COL_N_OP;
        r_int32 nStatusCol = bCentralized ? COL_C_STATUS : COL_N_STATUS;
        bool bCanConnect = true;

        pTable->setItem(nNewRow, bCentralized?COL_C_NAME:COL_N_NAME, createCenteredItem(strName));
        // 地址与端口合并显示为 "host:port"
        pTable->setItem(nNewRow, bCentralized?COL_C_ADDR:COL_N_ADDR,
            createCenteredItem(strHost + QStringLiteral(":") + strPort));
        pTable->setItem(nNewRow, nStatusCol, createStatusItem(0));
        if (bCentralized) {
            // 密码不再显示在表格列中, 存储于用户名列的 UserRole
            tkb::CTableWidgetItem* pUserItem = createCenteredItem(strUser);
            pUserItem->setData(Qt::UserRole, strPwd);
            pTable->setItem(nNewRow, COL_C_USER, pUserItem);
        }
        std::function<void(r_int32,bool)> fnToggle = [this](r_int32 r,bool c){ onToggleConnect(r,c); };
        std::function<void(r_int32,bool)> fnEdit   = [this](r_int32 r,bool c){ onEditRow(r,c); };
        std::function<void(r_int32,bool)> fnDelete = [this](r_int32 r,bool c){ onDeleteRow(r,c); };
        pTable->setCellWidget(nNewRow, nOpCol,
            createOpWidget(nNewRow, bCentralized, 0, bCanConnect, fnToggle, fnEdit, fnDelete));
        pTable->scrollToItem(pTable->item(nNewRow, bCentralized?COL_C_NAME:COL_N_NAME));
    }

    void CQuoteConfigDialog::onDeleteRow(r_int32 nRow, bool bCentralized)
    {
        tkb::CTableWidget* pTable = bCentralized ? m_pCentralizedTable : m_pNormalTable;
        r_int32 nDataRows = pTable->rowCount();
        if (nRow < 0 || nRow >= nDataRows) return;
        if (!bCentralized && nDataRows <= 1) return;
        r_int32& nActive = bCentralized ? m_nActiveCentralized : m_nActiveNormal;
        if (nRow == nActive) nActive = -1;
        else if (nRow < nActive) nActive--;
        pTable->removeRow(nRow);
        refreshRowStates(pTable, bCentralized, nActive, true);
    }

    void CQuoteConfigDialog::onEditRow(r_int32 nRow, bool bCentralized)
    {
        tkb::CTableWidget* pTable = bCentralized ? m_pCentralizedTable : m_pNormalTable;
        if (nRow < 0 || nRow >= pTable->rowCount()) return;

        // 取当前行数据
        r_int32 nName = bCentralized ? COL_C_NAME : COL_N_NAME;
        r_int32 nAddr = bCentralized ? COL_C_ADDR : COL_N_ADDR;
        QString qsName = pTable->item(nRow, nName) ? pTable->item(nRow, nName)->text() : "";
        // 解析 "host:port" 为独立字段供编辑对话框使用
        QString qsAddr = pTable->item(nRow, nAddr) ? pTable->item(nRow, nAddr)->text() : "";
        QString qsHost = qsAddr;
        QString qsPort = QStringLiteral("50887");
        r_int32 nColon = qsAddr.lastIndexOf(':');
        if (nColon > 0) {
            qsHost = qsAddr.left(nColon).trimmed();
            qsPort = qsAddr.mid(nColon+1).trimmed();
        }
        QString qsUser, qsPwd;
        if (bCentralized) {
            tkb::CTableWidgetItem* pUserItem = static_cast<tkb::CTableWidgetItem*>(pTable->item(nRow, COL_C_USER));
            if (pUserItem) {
                qsUser = pUserItem->text();
                qsPwd = pUserItem->data(Qt::UserRole).toString();
            }
        }

        if (!showEditDialog(bCentralized, qsName, qsHost, qsPort, qsUser, qsPwd))
            return;

        // 写回表格
        if (pTable->item(nRow, nName)) pTable->item(nRow, nName)->setText(qsName);
        // 合并 host:port 写回地址列
        if (pTable->item(nRow, nAddr)) pTable->item(nRow, nAddr)->setText(qsHost + QStringLiteral(":") + qsPort);
        if (bCentralized) {
            tkb::CTableWidgetItem* pUserItem = static_cast<tkb::CTableWidgetItem*>(pTable->item(nRow, COL_C_USER));
            if (pUserItem) {
                pUserItem->setText(qsUser);
                pUserItem->setData(Qt::UserRole, qsPwd);
            }
        }
    }

    bool CQuoteConfigDialog::showEditDialog(bool bCentralized,
                                            QString& strName, QString& strHost, QString& strPort,
                                            QString& strUser, QString& strPwd)
    {
        QDialog dlg(this);
        dlg.setWindowTitle(bCentralized ? QStringLiteral("集中行情源") : QStringLiteral("行情源"));
        dlg.setFixedSize(340, bCentralized ? 220 : 160);
        bool bDarkEdit = (TK_THEME() == tkb::MODE_ThemeNighttime);
        dlg.setStyleSheet(QString("QDialog { background-color: %1; }").arg(bDarkEdit ? "#0F1521" : "#F8FAFC") + buildStyleSheet(bDarkEdit));

        QVBoxLayout* pRoot = new QVBoxLayout(&dlg);
        pRoot->setContentsMargins(20, 16, 20, 16);
        pRoot->setSpacing(10);

        QFormLayout* pForm = new QFormLayout();
        pForm->setSpacing(10);
        pForm->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

        tkb::CLineEdit editName(0, &dlg);
        editName.setText(strName);
        tkb::CLineEdit editHost(0, &dlg);
        editHost.setText(strHost);
        tkb::CLineEdit editPort(0, &dlg);
        editPort.setText(strPort);
        editPort.setValidator(new QIntValidator(1, 65535, &dlg));

        pForm->addRow(QStringLiteral("名称"), &editName);
        pForm->addRow(QStringLiteral("地址"), &editHost);
        pForm->addRow(QStringLiteral("端口"), &editPort);

        tkb::CLineEdit* pEditUser = nullptr;
        tkb::CLineEdit* pEditPwd = nullptr;
        if (bCentralized) {
            pEditUser = new tkb::CLineEdit(0, &dlg);
            pEditUser->setText(strUser);
            pEditPwd = new tkb::CLineEdit(0, &dlg);
            pEditPwd->setText(strPwd);
            pEditPwd->setEchoMode(QLineEdit::Password);
            pForm->addRow(QStringLiteral("用户名"), pEditUser);
            pForm->addRow(QStringLiteral("密码"), pEditPwd);
        }
        pRoot->addLayout(pForm);

        // 按钮 (蓝色确定 + 灰色取消)
        QHBoxLayout* pBtnLayout = new QHBoxLayout();
        pBtnLayout->addStretch();

        tkb::CPushButton btnOk(0, &dlg);
        btnOk.setText(QStringLiteral("确定"));
        btnOk.setStyleSheet(
            "QPushButton { border: none; border-radius: 4px; background-color: #409EFF; "
            "color: #FFFFFF; padding: 4px 18px; }"
            "QPushButton:hover { background-color: #66B1FF; }"
            "QPushButton:pressed { background-color: #3A8EE6; }");
        btnOk.setFixedSize(72, 28);

        tkb::CPushButton btnCancel(0, &dlg);
        btnCancel.setText(QStringLiteral("取消"));
        btnCancel.setStyleSheet(QString(
            "QPushButton { border: 1px solid %1; border-radius: 4px; background-color: %2; "
            "color: %3; padding: 4px 18px; }"
            "QPushButton:hover { border-color: #94A3B8; color: %4; }"
            "QPushButton:pressed { background-color: %5; }")
            .arg(bDarkEdit ? "#2D3748" : "#CBD5E1")
            .arg(bDarkEdit ? "#161E2E" : "#FFFFFF")
            .arg(bDarkEdit ? "#64748B" : "#475569")
            .arg(bDarkEdit ? "#E2E8F0" : "#1E293B")
            .arg(bDarkEdit ? "#1E2838" : "#F1F5F9"));
        btnCancel.setFixedSize(72, 28);

        pBtnLayout->addWidget(&btnOk);
        pBtnLayout->addWidget(&btnCancel);
        pRoot->addLayout(pBtnLayout);

        QObject::connect(&btnOk, &tkb::CPushButton::clicked, &dlg, &QDialog::accept);
        QObject::connect(&btnCancel, &tkb::CPushButton::clicked, &dlg, &QDialog::reject);

        if (dlg.exec() == QDialog::Accepted)
        {
            strName = editName.text().trimmed();
            strHost = editHost.text().trimmed();
            strPort = editPort.text().trimmed();
            if (bCentralized && pEditUser && pEditPwd) {
                strUser = pEditUser->text().trimmed();
                strPwd = pEditPwd->text().trimmed();
            }
            return true;
        }
        return false;
    }

    void CQuoteConfigDialog::onToggleConnect(r_int32 nRow, bool bCentralized)
    {
        tkb::CTableWidget* pTable = bCentralized ? m_pCentralizedTable : m_pNormalTable;
        if (nRow < 0 || nRow >= pTable->rowCount()) return;
        // 结束表格编辑状态，提交未保存的单元格内容（防止读到空值崩溃）
        pTable->setCurrentCell(-1, -1);
        pTable->clearFocus();

        // 先更新激活索引（子集索引），再 saveToManager（内部转换为全数组索引）
        r_int32& nActive = bCentralized ? m_nActiveCentralized : m_nActiveNormal;
        if (nRow == nActive) nActive = -1;
        else nActive = nRow;

        saveToManager();
        tksc::CClientManager* pMgr = tksc::CClientManager::instance();
        pMgr->saveQuoteSourcesToSettings();
        // 异步重连: 避免 UI 线程与数据初始化线程竞争 quote client 内部状态
        QPointer<CQuoteConfigDialog> pGuard(this);
        QTimer::singleShot(0, this, [pMgr, pGuard]() {
            pMgr->reconnectQuote();
            if (pGuard) {
                pGuard->refreshRowStates(pGuard->m_pNormalTable, false, pGuard->m_nActiveNormal, true);
                pGuard->refreshRowStates(pGuard->m_pCentralizedTable, true, pGuard->m_nActiveCentralized, true);
            }
        });
        // 立即刷新按钮状态 (不等连接完成)
        refreshRowStates(m_pNormalTable, false, m_nActiveNormal, true);
        refreshRowStates(m_pCentralizedTable, true, m_nActiveCentralized, true);

        // 连接建立后延迟触发数据初始化（合约列表/交易日/ETF，仅需普通行情连接）
        if (nActive >= 0)
        {
            QTimer::singleShot(3000, this, []() {
                if (tksc::CClientManager::instance()->isNormalQuoteConnected())
                {
                    // 已初始化过则不重复
                    if (!tksc::CDataInitializer::instance()->isDone())
                        tksc::CDataInitializer::instance()->start();
                }
            });
        }
    }

    void CQuoteConfigDialog::saveToManager()
    {
        collectTable(m_pNormalTable, false, m_normalSources);
        collectTable(m_pCentralizedTable, true, m_centralizedSources);
        std::vector<tksc::QuoteSourceItem> vAll;
        vAll.insert(vAll.end(), m_normalSources.begin(), m_normalSources.end());
        vAll.insert(vAll.end(), m_centralizedSources.begin(), m_centralizedSources.end());
        r_int32 nActiveNormalAll = m_nActiveNormal;
        r_int32 nActiveCentralAll = (m_nActiveCentralized >= 0)
            ? m_nActiveCentralized + (r_int32)m_normalSources.size() : -1;
        r_int32 nProvider = m_pProviderGroup ? m_pProviderGroup->checkedId() : tksc::QP_XUNTOU;
        tksc::CClientManager* pMgr = tksc::CClientManager::instance();
        pMgr->setQuoteSources(vAll);
        pMgr->setActiveProvider(nProvider);
        pMgr->setActiveNormalIndex(nActiveNormalAll);
        pMgr->setActiveCentralizedIndex(nActiveCentralAll);
    }

    // ── 市场订阅面板 (右侧, 三列: 勾选/市场/状态) ──

    struct MarketRowDef { const char* name; const tku::HString* const* markets; r_int32 nMarketCount; };
    struct MarketGroup { const char* title; const char* iconPath; const MarketRowDef* rows; r_int32 nCount; };

    static const tku::HString* const s_sh_markets[] = { &MARKET_SHANGHAI };
    static const tku::HString* const s_sz_markets[] = { &MARKET_SHENZHEN };
    static const tku::HString* const s_cffex_markets[] = { &MARKET_CFFEX, &MARKET_IFO };
    static const tku::HString* const s_shfe_markets[] = { &MARKET_SHFE, &MARKET_SFO };
    static const tku::HString* const s_dce_markets[] = { &MARKET_DCE, &MARKET_DFO };
    static const tku::HString* const s_czce_markets[] = { &MARKET_CZCE };
    static const tku::HString* const s_ine_markets[] = { &MARKET_INE };
    static const tku::HString* const s_gfex_markets[] = { &MARKET_GFEX };
    static const tku::HString* const s_sho_markets[] = { &MARKET_SHO };
    static const tku::HString* const s_szo_markets[] = { &MARKET_SZO };

    static const MarketRowDef s_stockRows[] = {
        { "上交所",   s_sh_markets,  1 },
        { "深交所",   s_sz_markets,  1 },
    };
    static const MarketRowDef s_futureRows[] = {
        { "中金所",   s_cffex_markets, 2 },
        { "上期所",   s_shfe_markets,  2 },
        { "大商所",   s_dce_markets,   2 },
        { "郑商所",   s_czce_markets,  1 },
        { "能源中心", s_ine_markets,   1 },
        { "广期所",   s_gfex_markets,  1 },
    };
    static const MarketRowDef s_optionRows[] = {
        { "上交所期权", s_sho_markets, 1 },
        { "深交所期权", s_szo_markets, 1 },
    };
    static const MarketGroup s_groups[] = {
        { "股票", ":/btn_quote/image/svg/Quote/tk_img_tab_stock.svg",  s_stockRows,  2 },
        { "期货", ":/btn_quote/image/svg/Quote/tk_img_tab_future.svg", s_futureRows, 6 },
        { "期权", ":/btn_quote/image/svg/Quote/tk_img_tab_option.svg", s_optionRows, 2 },
    };

    QWidget* CQuoteConfigDialog::createMarketSubscriptionPanel(QWidget* pParent)
    {
        tkb::CWidget* pPanel = new tkb::CWidget("quote_cfg_market_panel", pParent);
        pPanel->setFixedWidth(kRightW);
        pPanel->setBackgroundColor(tkb::CLR_Dialog_Bg);

        QVBoxLayout* pLayout = new QVBoxLayout(pPanel);
        pLayout->setContentsMargins(8, 8, 8, 8);
        pLayout->setSpacing(4);

        tkb::CLabel* pTitle = new tkb::CLabel(QStringLiteral("市场订阅"), pPanel);
        pTitle->setObjectName("quote_cfg_market_title");
        pLayout->addWidget(pTitle);

        m_pMarketScroll = new tkb::CScrollArea(pPanel);
        m_pMarketScroll->setObjectName("quote_cfg_market_scroll");
        m_pMarketScroll->setWidgetResizable(true);
        m_pMarketScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_pMarketScroll->setFrameShape(QFrame::NoFrame);

        tkb::CWidget* pMarketContent = new tkb::CWidget();
        pMarketContent->setObjectName("quote_cfg_market_content");
        pMarketContent->setBackgroundColor(tkb::CLR_Dialog_Bg);
        m_pMarketContent = pMarketContent;
        QVBoxLayout* pContentLayout = new QVBoxLayout(m_pMarketContent);
        pContentLayout->setContentsMargins(0, 0, 0, 0);
        pContentLayout->setSpacing(2);

        m_pMarketScroll->setWidget(m_pMarketContent);

        m_marketItems = tksc::CUserSettings::instance()->getMarketSelection();
        refreshMarketSubscription();

        pLayout->addWidget(m_pMarketScroll, 1);
        pLayout->addSpacing(12);

        m_pBtnSaveMarkets = new tkb::CPushButton(0, pPanel);
        m_pBtnSaveMarkets->setText(QStringLiteral("保存并初始化"));
        m_pBtnSaveMarkets->setObjectName("quote_cfg_btn_save");
        m_pBtnSaveMarkets->setFixedHeight(34);
        m_pBtnSaveMarkets->setCursor(Qt::PointingHandCursor);
        QObject::connect(m_pBtnSaveMarkets, &tkb::CPushButton::clicked, pPanel, [this]() {
            saveMarketSubscription();
        });
        pLayout->addWidget(m_pBtnSaveMarkets);

        return pPanel;
    }

    void CQuoteConfigDialog::refreshMarketSubscription()
    {
        m_marketItems = tksc::CUserSettings::instance()->getMarketSelection();
        m_marketChecks.clear();

        QVBoxLayout* pContentLayout = qobject_cast<QVBoxLayout*>(m_pMarketContent->layout());
        if (pContentLayout == nullptr) return;

        QLayoutItem* pItem;
        while ((pItem = pContentLayout->takeAt(0)) != nullptr)
        {
            if (pItem->widget())
                delete pItem->widget();
            delete pItem;
        }

        r_int32 nExchangeIdx = 0;  // 全局交易所索引 (每个交易所独立图标)
        for (r_int32 g = 0; g < 3; ++g)
        {
            const MarketGroup& grp = s_groups[g];

            // 分组标题 (纯文字)
            tkb::CLabel* pHeader = new tkb::CLabel(QString::fromUtf8(grp.title), m_pMarketContent);
            pHeader->setObjectName("quote_cfg_market_grp_title");
            pContentLayout->addWidget(pHeader);

            for (r_int32 r = 0; r < grp.nCount; ++r)
            {
                const MarketRowDef& rowDef = grp.rows[r];

                bool bSelected = true;
                bool bInitialized = true;
                for (const tksc::MarketSelectionItem& item : m_marketItems)
                {
                    r_uint64 uHash = tku::hash(item.strMarket);
                    for (r_int32 m = 0; m < rowDef.nMarketCount; ++m)
                    {
                        if (rowDef.markets[m]->hash == uHash)
                        {
                            if (!item.bSelected)    bSelected = false;
                            if (!item.bInitialized) bInitialized = false;
                            break;
                        }
                    }
                }

                tkb::CWidget* pRow = new tkb::CWidget("quote_cfg_market_row", m_pMarketContent);
                pRow->setBackgroundColor(tkb::CLR_NONE);
                QHBoxLayout* pRowLayout = new QHBoxLayout(pRow);
                pRowLayout->setContentsMargins(12, 4, 12, 4);
                pRowLayout->setSpacing(8);

                tkb::CCheckBox* pChk = new tkb::CCheckBox(0, pRow);
                pChk->setFixedWidth(28);
                pChk->setChecked(bSelected);
                pRowLayout->addWidget(pChk);
                m_marketChecks.push_back(pChk);

                // 交易所独立图标 (在名称前面)
                QString qsName = QString::fromUtf8(rowDef.name);
                tkb::CLabel* pIcon = new tkb::CLabel(pRow);
                pIcon->setPixmap(drawExchangeIcon(qsName, nExchangeIdx, 16));
                pRowLayout->addWidget(pIcon);
                ++nExchangeIdx;

                tkb::CLabel* pName = new tkb::CLabel(qsName, pRow);
                pName->setObjectName("quote_cfg_market_name");
                pRowLayout->addWidget(pName);

                pRowLayout->addStretch();

                tkb::CLabel* pStatus = new tkb::CLabel(pRow);
                pStatus->setObjectName("quote_cfg_market_status");
                pStatus->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
                if (bInitialized)
                {
                    pStatus->setText(QStringLiteral("已初始化"));
                    pStatus->setStyleSheet(QStringLiteral("color: #22C55E;"));
                }
                else
                {
                    pStatus->setText(QStringLiteral("未初始化"));
                    pStatus->setStyleSheet(QStringLiteral("color: #94A3B8;"));
                }
                pRowLayout->addWidget(pStatus);

                pContentLayout->addWidget(pRow);
            }
        }

        pContentLayout->addStretch();
    }

    void CQuoteConfigDialog::saveMarketSubscription()
    {
        r_int32 nCheckIdx = 0;
        for (r_int32 g = 0; g < 3; ++g)
        {
            const MarketGroup& grp = s_groups[g];

            for (r_int32 r = 0; r < grp.nCount; ++r)
            {
                const MarketRowDef& rowDef = grp.rows[r];
                bool bChecked = false;
                if (nCheckIdx < (r_int32)m_marketChecks.size())
                    bChecked = m_marketChecks[nCheckIdx]->isChecked();
                ++nCheckIdx;

                for (tksc::MarketSelectionItem& item : m_marketItems)
                {
                    r_uint64 uHash = tku::hash(item.strMarket);
                    for (r_int32 m = 0; m < rowDef.nMarketCount; ++m)
                    {
                        if (rowDef.markets[m]->hash == uHash)
                        {
                            item.bSelected = bChecked;
                            break;
                        }
                    }
                }
            }
        }

        tksc::CUserSettings::instance()->setMarketSelection(m_marketItems);

        std::vector<std::string> vMarkets;
        for (const tksc::MarketSelectionItem& item : m_marketItems)
        {
            if (item.bSelected && !item.bInitialized)
                vMarkets.push_back(item.strMarket);
        }
        if (!vMarkets.empty())
            tksc::CDataInitializer::instance()->initializeMarkets(vMarkets);

        refreshMarketSubscription();
    }

    r_int32 CQuoteConfigDialog::computeRowConnState(r_int32 nRow, bool bCentralized)
    {
        r_int32 nActive = bCentralized ? m_nActiveCentralized : m_nActiveNormal;
        if (nRow != nActive)
            return 0;  // 非激活行

        tksc::CClientManager* pMgr = tksc::CClientManager::instance();
        if (bCentralized) {
            if (pMgr->isCentralizedQuoteConnected())
                return 2;  // 已连接
            return 1;  // 连接中
        } else {
            if (pMgr->isNormalQuoteConnected())
                return 2;  // 已连接
            return 1;  // 连接中
        }
    }

    void CQuoteConfigDialog::refreshConnectionStatus()
    {
        // 仅刷新服务器表格的连接状态列, 不重建市场订阅面板
        // (市场初始化状态由数据初始化阶段决定, 与断线重连无关)
        refreshRowStates(m_pNormalTable, false, m_nActiveNormal, true);
        refreshRowStates(m_pCentralizedTable, true, m_nActiveCentralized, true);
    }

    void CQuoteConfigDialog::onClose()
    {
        // 结束表格编辑，提交未保存内容
        if (m_pNormalTable) { m_pNormalTable->setCurrentCell(-1, -1); m_pNormalTable->clearFocus(); }
        if (m_pCentralizedTable) { m_pCentralizedTable->setCurrentCell(-1, -1); m_pCentralizedTable->clearFocus(); }
        saveToManager();
        tksc::CClientManager::instance()->saveQuoteSourcesToSettings();
        accept();
    }

    bool CQuoteConfigDialog::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        if (nEventID == tkb::EVT_PUSH_BUTTON_CLICKED)
            return handleButtonClicked(nSenderID, (r_int32)uIntParam, qsParam, pParam);
        return tkb::CCustomDialog::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    bool CQuoteConfigDialog::handleButtonClicked(r_int32 nSenderID, r_int32, QString, void*)
    {
        if (nSenderID == ID_BTN_CLOSE || nSenderID == ID_BTN_CLOSE_BOTTOM) { onClose(); return true; }
        return false;
    }

    void CQuoteConfigDialog::resizeEvent(QResizeEvent* e) { tkb::CCustomDialog::resizeEvent(e); resetLayout(); }
    void CQuoteConfigDialog::mousePressEvent(QMouseEvent* e) {
        if (e->button()==Qt::LeftButton) { m_bDragging=true; m_dragStartPoint=e->globalPos()-frameGeometry().topLeft(); e->accept(); return; }
        tkb::CCustomDialog::mousePressEvent(e);
    }
    void CQuoteConfigDialog::mouseMoveEvent(QMouseEvent* e) {
        if (m_bDragging && (e->buttons()&Qt::LeftButton)) { move(e->globalPos()-m_dragStartPoint); e->accept(); return; }
        tkb::CCustomDialog::mouseMoveEvent(e);
    }
    void CQuoteConfigDialog::mouseReleaseEvent(QMouseEvent* e) {
        if (m_bDragging) { m_bDragging=false; e->accept(); return; }
        tkb::CCustomDialog::mouseReleaseEvent(e);
    }

    bool CQuoteConfigDialog::eventFilter(QObject* obj, QEvent* e)
    {
        // 标题栏拖动: pMain 覆盖整个对话框, mousePressEvent 到不了 dialog,
        // 通过事件过滤器在标题栏容器上拦截鼠标事件实现拖动
        if (obj == m_pTitleBar) {
            if (e->type() == QEvent::MouseButtonPress) {
                QMouseEvent* me = static_cast<QMouseEvent*>(e);
                if (me->button() == Qt::LeftButton) {
                    m_bDragging = true;
                    m_dragStartPoint = me->globalPos() - frameGeometry().topLeft();
                    me->accept();
                    return true;
                }
            } else if (e->type() == QEvent::MouseMove) {
                QMouseEvent* me = static_cast<QMouseEvent*>(e);
                if (m_bDragging && (me->buttons() & Qt::LeftButton)) {
                    move(me->globalPos() - m_dragStartPoint);
                    me->accept();
                    return true;
                }
            } else if (e->type() == QEvent::MouseButtonRelease) {
                if (m_bDragging) {
                    m_bDragging = false;
                    static_cast<QMouseEvent*>(e)->accept();
                    return true;
                }
            }
        }
        return tkb::CCustomDialog::eventFilter(obj, e);
    }
}
