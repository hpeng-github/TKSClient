#include "stdafx_ui.h"
#include "CMessageDialog.h"
#include "CStatusBarManager.h"
#include <UiResource/CThemeDef.h>
#include <UiResource/CThemeManager.h>
#include <QWidget/BaseWidget/CPushButton.h>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPushButton>
#include <QButtonGroup>
#include <QClipboard>
#include <QApplication>
#include <QMouseEvent>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

namespace tkc
{
    static const r_int32 kDialogW = 700;
    static const r_int32 kDialogH = 500;
    static const r_int32 kTitleH  = 40;

    static const char* kszStyleSheet = R"(
        QListWidget#msg_list {
            border: 1px solid #E2E8F0; border-radius: 6px; background-color: #FFFFFF;
            outline: none; padding: 4px;
        }
        QListWidget#msg_list::item {
            padding: 6px 10px; border-bottom: 1px solid #F1F5F9;
        }
        QListWidget#msg_list::item:hover { background-color: #F8FAFC; }
        QListWidget#msg_list::item:selected { background-color: #ECF5FF; color: #409EFF; }
        QPushButton#msg_filter_btn {
            padding: 6px 16px; border: none; border-radius: 0px;
            border-bottom: 2px solid transparent;
            background-color: transparent; color: #64748B; font-size: 9pt; min-width: 50px;
        }
        QPushButton#msg_filter_btn:hover { color: #409EFF; }
        QPushButton#msg_filter_btn:checked {
            color: #409EFF; font-weight: 600;
            border-bottom: 2px solid #409EFF;
        }
        QPushButton#msg_action_btn {
            padding: 6px 16px; border: 1px solid #E2E8F0; border-radius: 6px;
            background-color: transparent; color: #475569; font-size: 9pt;
        }
        QPushButton#msg_action_btn:hover { border-color: #409EFF; color: #409EFF; }
    )";

    CMessageDialog::CMessageDialog(QWidget* parent)
        : tkb::CCustomDialog(13, 0, "", 15, 38, 15, 38, parent)
        , m_pBtnClose(nullptr), m_pList(nullptr), m_pFilterGroup(nullptr)
        , m_nFilter(-1), m_bDragging(false)
    {
        setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
        setFixedSize(kDialogW, kDialogH);
        setBackgroundColor(QColor(0xF8, 0xFA, 0xFC));
        setBorderVisible(true);
        setWindowTitle(QStringLiteral("消息中心"));
        createUi();
    }

    CMessageDialog::~CMessageDialog() {}

    void CMessageDialog::createUi()
    {
        m_pBtnClose = new tkb::CPushButton(ID_BTN_CLOSE,
            ":/dialog_login/image/svg/button/dialog/tk_img_dialog_close.svg", this);
        m_pBtnClose->setFixedSize(28, 28);

        QWidget* pMain = new QWidget(this);
        pMain->setObjectName("msg_main");
        pMain->setStyleSheet(QString("QWidget#msg_main { background: transparent; }") + kszStyleSheet);

        QVBoxLayout* pRoot = new QVBoxLayout(pMain);
        pRoot->setSpacing(8);
        pRoot->setContentsMargins(20, 0, 20, 16);

        // 标题
        {
            QLabel* pTitle = new QLabel(QStringLiteral("消息中心"), pMain);
            QFont f = pTitle->font(); f.setPointSize(13); f.setBold(true);
            pTitle->setFont(f);
            pTitle->setStyleSheet("color: #0F172A; font-size: 13pt; font-weight: bold; background: transparent;");
            pTitle->setFixedHeight(kTitleH);
            pRoot->addWidget(pTitle);
        }

        // 分类筛选栏 (tab 下划线样式)
        {
            QHBoxLayout* pFilter = new QHBoxLayout();
            pFilter->setSpacing(0);
            pFilter->setContentsMargins(0, 0, 0, 0);

            m_pFilterGroup = new QButtonGroup(pMain);
            m_pFilterGroup->setExclusive(true);

            struct FilterTab { r_int32 id; QString label; };
            FilterTab tabs[] = {
                { ID_FILTER_ALL,   QStringLiteral("全部") },
                { ID_FILTER_INIT,  QStringLiteral("初始化") },
                { ID_FILTER_QUOTE, QStringLiteral("行情") },
                { ID_FILTER_TRADE, QStringLiteral("交易") },
                { ID_FILTER_SYSTEM,QStringLiteral("系统") },
            };
            for (const FilterTab& tab : tabs)
            {
                QPushButton* pBtn = new QPushButton(tab.label, pMain);
                pBtn->setObjectName("msg_filter_btn");
                pBtn->setCheckable(true);
                pBtn->setCursor(Qt::PointingHandCursor);
                if (tab.id == ID_FILTER_ALL) pBtn->setChecked(true);
                m_pFilterGroup->addButton(pBtn, tab.id);
                pFilter->addWidget(pBtn);
            }
            pFilter->addStretch();
            pRoot->addLayout(pFilter);

            QObject::connect(m_pFilterGroup, QOverload<QAbstractButton*, bool>::of(&QButtonGroup::buttonToggled),
                this, [this](QAbstractButton* pBtn, bool bChecked) {
                    if (bChecked) onFilterChanged(m_pFilterGroup->id(pBtn));
                });
        }

        // 消息列表
        {
            m_pList = new QListWidget(pMain);
            m_pList->setObjectName("msg_list");
            m_pList->setAlternatingRowColors(false);
            m_pList->setSelectionMode(QAbstractItemView::SingleSelection);
            m_pList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
            m_pList->setContextMenuPolicy(Qt::CustomContextMenu);
            pRoot->addWidget(m_pList, 1);

            QObject::connect(m_pList, &QListWidget::customContextMenuRequested,
                this, [this](const QPoint& pos) {
                    QListWidgetItem* pItem = m_pList->itemAt(pos);
                    if (!pItem) return;
                    QMenu menu(this);
                    QAction* pCopy = menu.addAction(QStringLiteral("复制"));
                    QAction* pSel = menu.exec(m_pList->mapToGlobal(pos));
                    if (pSel == pCopy)
                        QApplication::clipboard()->setText(pItem->text());
                });
        }

        // 分隔线
        {
            QFrame* pLine = new QFrame(pMain);
            pLine->setFrameShape(QFrame::HLine);
            pLine->setStyleSheet("color: #E2E8F0; background: transparent;");
            pLine->setFixedHeight(1);
            pRoot->addWidget(pLine);
        }

        // 底部按钮栏
        {
            QHBoxLayout* pBottom = new QHBoxLayout();
            pBottom->setSpacing(8);
            pBottom->setContentsMargins(0, 0, 0, 0);

            QPushButton* pCopyAll = new QPushButton(QStringLiteral("复制全部"), pMain);
            pCopyAll->setObjectName("msg_action_btn");
            pCopyAll->setCursor(Qt::PointingHandCursor);
            QObject::connect(pCopyAll, &QPushButton::clicked, this, [this]() { copyAll(); });
            pBottom->addWidget(pCopyAll);

            QPushButton* pClear = new QPushButton(QStringLiteral("清空"), pMain);
            pClear->setObjectName("msg_action_btn");
            pClear->setCursor(Qt::PointingHandCursor);
            QObject::connect(pClear, &QPushButton::clicked, this, [this]() { clearAll(); });
            pBottom->addWidget(pClear);

            pBottom->addStretch();

            QPushButton* pClose = new QPushButton(QStringLiteral("关闭"), pMain);
            pClose->setObjectName("msg_action_btn");
            pClose->setCursor(Qt::PointingHandCursor);
            pClose->setStyleSheet(
                "padding: 6px 20px; border: none; border-radius: 6px;"
                "background-color: #409EFF; color: #FFFFFF; font-size: 9pt;"
            );
            QObject::connect(pClose, &QPushButton::clicked, this, [this]() { accept(); });
            pBottom->addWidget(pClose);

            pRoot->addLayout(pBottom);
        }
    }

    void CMessageDialog::resetLayout()
    {
        QObjectList children = this->children();
        for (QObject* obj : children) {
            QWidget* pW = qobject_cast<QWidget*>(obj);
            if (pW && pW->objectName() == "msg_main") { pW->setGeometry(0, 0, width(), height()); break; }
        }
        if (m_pBtnClose) { m_pBtnClose->move(width() - 34, 6); m_pBtnClose->raise(); }
    }

    void CMessageDialog::setNotifications(const QList<NotificationItem>& notifications)
    {
        m_notifications = notifications;
        rebuildList();
    }

    QString CMessageDialog::categoryLabel(r_int32 category)
    {
        switch (category)
        {
        case tksc::MSG_CAT_INIT:   return QStringLiteral("初始化");
        case tksc::MSG_CAT_QUOTE:  return QStringLiteral("行情");
        case tksc::MSG_CAT_TRADE:  return QStringLiteral("交易");
        case tksc::MSG_CAT_SYSTEM: return QStringLiteral("系统");
        default:                   return QStringLiteral("提示");
        }
    }

    QColor CMessageDialog::categoryColor(r_int32 category)
    {
        switch (category)
        {
        case tksc::MSG_CAT_INIT:   return QColor(0x33, 0x66, 0x99);
        case tksc::MSG_CAT_QUOTE:  return QColor(0x80, 0x68, 0xA0);
        case tksc::MSG_CAT_TRADE:  return QColor(0x2D, 0x8C, 0x5F);
        case tksc::MSG_CAT_SYSTEM: return QColor(0x64, 0x74, 0x8B);
        default:                   return QColor(0x64, 0x74, 0x8B);
        }
    }

    QColor CMessageDialog::severityColor(r_int32 severity)
    {
        if (severity == NOTIF_SEVERITY_ERROR) return TK_CLR(tkb::CLR_StatusDanger);
        if (severity == NOTIF_SEVERITY_WARN)  return TK_CLR(tkb::CLR_PrimaryNormal);
        return QColor(0xCB, 0xD5, 0xE1);
    }

    QString CMessageDialog::formatItem(const NotificationItem& item)
    {
        return QStringLiteral("[%1] [%2] %3")
            .arg(item.time.toString("HH:mm:ss"))
            .arg(categoryLabel(item.category))
            .arg(item.text);
    }

    void CMessageDialog::onFilterChanged(int nFilter)
    {
        // ID_FILTER_ALL=100, ID_FILTER_INIT=101, ...
        if (nFilter == ID_FILTER_ALL) m_nFilter = -1;
        else m_nFilter = nFilter - ID_FILTER_ALL - 1;  // 0=init, 1=quote, 2=trade, 3=system
        rebuildList();
    }

    void CMessageDialog::rebuildList()
    {
        m_pList->clear();
        for (r_int32 i = m_notifications.size() - 1; i >= 0; --i)
        {
            const NotificationItem& item = m_notifications[i];
            if (m_nFilter >= 0 && item.category != m_nFilter)
                continue;

            QListWidgetItem* pItem = new QListWidgetItem();
            pItem->setText(formatItem(item));

            // 严重度圆点图标
            QColor dotClr = severityColor(item.severity);
            QPixmap pix(10, 10);
            pix.fill(Qt::transparent);
            {
                QPainter pp(&pix);
                pp.setRenderHint(QPainter::Antialiasing);
                pp.setBrush(dotClr);
                pp.setPen(Qt::NoPen);
                pp.drawRoundedRect(0, 0, 10, 10, 2, 2);
            }
            pItem->setIcon(QIcon(pix));
            pItem->setToolTip(item.time.toString("yyyy-MM-dd HH:mm:ss"));

            // 分类着色
            QColor catClr = categoryColor(item.category);
            pItem->setForeground(catClr);

            m_pList->addItem(pItem);
        }
        if (m_pList->count() > 0)
            m_pList->setCurrentRow(0);
    }

    void CMessageDialog::copyAll()
    {
        QStringList lines;
        for (r_int32 i = m_notifications.size() - 1; i >= 0; --i)
        {
            const NotificationItem& item = m_notifications[i];
            if (m_nFilter >= 0 && item.category != m_nFilter)
                continue;
            lines << QStringLiteral("[%1] [%2] %3")
                .arg(item.time.toString("yyyy-MM-dd HH:mm:ss"))
                .arg(categoryLabel(item.category))
                .arg(item.text);
        }
        QApplication::clipboard()->setText(lines.join("\n"));
    }

    void CMessageDialog::clearAll()
    {
        m_notifications.clear();
        m_pList->clear();
    }

    bool CMessageDialog::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        if (nEventID == tkb::EVT_PUSH_BUTTON_CLICKED)
            return handleButtonClicked(nSenderID, (r_int32)uIntParam, qsParam, pParam);
        return tkb::CCustomDialog::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    bool CMessageDialog::handleButtonClicked(r_int32 nSenderID, r_int32, QString, void*)
    {
        if (nSenderID == ID_BTN_CLOSE) { accept(); return true; }
        return false;
    }

    void CMessageDialog::paintEvent(QPaintEvent* e) { tkb::CCustomDialog::paintEvent(e); }
    void CMessageDialog::resizeEvent(QResizeEvent* e) { tkb::CCustomDialog::resizeEvent(e); resetLayout(); }
    void CMessageDialog::mousePressEvent(QMouseEvent* e) {
        if (e->button() == Qt::LeftButton) { m_bDragging = true; m_dragStartPoint = e->globalPos() - frameGeometry().topLeft(); e->accept(); return; }
        tkb::CCustomDialog::mousePressEvent(e);
    }
    void CMessageDialog::mouseMoveEvent(QMouseEvent* e) {
        if (m_bDragging && (e->buttons() & Qt::LeftButton)) { move(e->globalPos() - m_dragStartPoint); e->accept(); return; }
        tkb::CCustomDialog::mouseMoveEvent(e);
    }
    void CMessageDialog::mouseReleaseEvent(QMouseEvent* e) {
        if (m_bDragging) { m_bDragging = false; e->accept(); return; }
        tkb::CCustomDialog::mouseReleaseEvent(e);
    }
}
