#include "CAiStockSelectDialog.h"
#include "CAiStockSelectTable.h"
#include <DataCenter/CWatchlistManager.h>
#include <UiResource/CThemeManager.h>
#include <UiResource/CThemeDef.h>
#include <QtWidgets/qlayout.h>
#include <QtWidgets/qframe.h>
#include <QtWidgets/qlabel.h>
#include <QtWidgets/qpushbutton.h>
#include <QtGui/qevent.h>
#include <QtGui/qpainter.h>
#include <QtGui/qpainterpath.h>

namespace tkb
{
    CAiStockSelectDialog::CAiStockSelectDialog(QWidget* parent)
        : QDialog(parent)
        , m_pTable(nullptr)
        , m_pTitle(nullptr)
        , m_bDragging(false)
    {
        setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
        setAttribute(Qt::WA_TranslucentBackground);
        setFixedSize(680, 500);

        // 内容容器 (留出边框 margin)
        QWidget* pContainer = new QWidget(this);
        pContainer->setObjectName(QStringLiteral("selectDialogContainer"));
        pContainer->setStyleSheet(QStringLiteral(
            "#selectDialogContainer { background: transparent; }"));

        QVBoxLayout* pOuter = new QVBoxLayout(this);
        pOuter->setContentsMargins(12, 12, 12, 12);  // 边框 margin
        pOuter->addWidget(pContainer);

        QVBoxLayout* pMain = new QVBoxLayout(pContainer);
        pMain->setContentsMargins(0, 0, 0, 0);
        pMain->setSpacing(0);

        // 标题栏
        m_pTitle = new QLabel(QStringLiteral("选股结果"), pContainer);
        m_pTitle->setFixedHeight(40);
        m_pTitle->setStyleSheet(QStringLiteral(
            "QLabel { color: #0F172A; font-size: 13pt; font-weight: bold;"
            "  padding-left: 18px; background: transparent; border: none; }"));
        pMain->addWidget(m_pTitle);

        // 分隔线
        QFrame* pLine = new QFrame(pContainer);
        pLine->setFixedHeight(1);
        pLine->setStyleSheet(QStringLiteral(
            "QFrame { background-color: #E2E8F0; max-height: 1px; border: none; }"));
        pMain->addWidget(pLine);

        // 选股表格
        m_pTable = new CAiStockSelectTable(9401, pContainer);
        pMain->addWidget(m_pTable, 1);

        // 底部关闭按钮
        QPushButton* pCloseBtn = new QPushButton(QStringLiteral("关闭"), pContainer);
        pCloseBtn->setCursor(Qt::PointingHandCursor);
        pCloseBtn->setFixedSize(80, 32);
        pCloseBtn->setStyleSheet(QStringLiteral(
            "QPushButton { background-color: %1; border: none;"
            " border-radius: 8px; color: %2; font-size: 13px; }"
            "QPushButton:hover { background-color: %3; }"
            "QPushButton:pressed { background-color: %4; }")
            .arg(TK_CLR(CLR_PrimaryNormal).name(),
                 TK_CLR(CLR_TXT_InvertNormal).name(),
                 TK_CLR(CLR_PrimaryHover).name(),
                 TK_CLR(CLR_PrimaryPress).name()));
        connect(pCloseBtn, &QPushButton::clicked, this, &QDialog::close);

        QHBoxLayout* pBtnLayout = new QHBoxLayout();
        pBtnLayout->setContentsMargins(18, 10, 18, 14);
        pBtnLayout->addStretch();
        pBtnLayout->addWidget(pCloseBtn);
        pMain->addLayout(pBtnLayout);

        // 转发表格信号
        connect(m_pTable, &CAiStockSelectTable::stockDoubleClicked,
                this, &CAiStockSelectDialog::stockDoubleClicked);
        connect(m_pTable, &CAiStockSelectTable::watchlistToggleRequested,
                this, &CAiStockSelectDialog::watchlistToggleRequested);

        // 直接操作自选管理器
        connect(m_pTable, &CAiStockSelectTable::watchlistToggleRequested,
                this, [](r_uint64 uKey, bool bAdd) {
            tkd::CWatchlistManager* pWl = tkd::CWatchlistManager::instance();
            if (!pWl) return;
            if (bAdd) pWl->addStock(uKey);
            else      pWl->removeStock(uKey);
        });
    }

    void CAiStockSelectDialog::setStocks(const QList<SAiStockItem>& vStocks)
    {
        if (m_pTable)
            m_pTable->loadStocks(vStocks);

        if (m_pTitle)
            m_pTitle->setText(QStringLiteral("选股结果（%1只）").arg(vStocks.size()));
    }

    /**************************************************************************/
    /* paintEvent — 渐变背景 + 圆角边框 (复刻 CCustomDialog 样式)             */
    /**************************************************************************/
    void CAiStockSelectDialog::paintEvent(QPaintEvent* /*e*/)
    {
        QPainter painter(this);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

        // 内容区域 (留出边框 margin)
        QRectF contentRect = QRectF(11.5, 11.5, width() - 23, height() - 23);

        // 圆角裁剪 (radius=12, 与行情设置一致)
        QPainterPath clipPath;
        clipPath.addRoundedRect(contentRect, 12, 12);
        painter.setClipPath(clipPath);

        // 垂直渐变背景 (#F8FAFC lighter→darker, 与行情设置一致)
        QColor bgColor(0xF8, 0xFA, 0xFC);
        QLinearGradient gradient(0, 0, 0, height());
        gradient.setColorAt(0, bgColor.lighter(118));
        gradient.setColorAt(1, bgColor.darker(112));
        painter.fillRect(rect(), gradient);

        // 取消裁剪, 绘制边框
        painter.setClipping(false);
        painter.setPen(QPen(QColor(0xD8, 0xDE, 0xE8), 1));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(contentRect, 12, 12);
    }

    void CAiStockSelectDialog::mousePressEvent(QMouseEvent* e)
    {
        // 标题栏区域可拖动 (标题栏高度 40px + 边框 margin 12px)
        if (e->button() == Qt::LeftButton && m_pTitle &&
            e->pos().y() <= 12 + 40)
        {
            m_bDragging = true;
            m_dragStart = e->globalPosition().toPoint() - frameGeometry().topLeft();
            e->accept();
        }
        else
        {
            QDialog::mousePressEvent(e);
        }
    }

    void CAiStockSelectDialog::mouseMoveEvent(QMouseEvent* e)
    {
        if (m_bDragging && (e->buttons() & Qt::LeftButton))
        {
            move(e->globalPosition().toPoint() - m_dragStart);
            e->accept();
        }
        else
        {
            QDialog::mouseMoveEvent(e);
        }
    }
}
