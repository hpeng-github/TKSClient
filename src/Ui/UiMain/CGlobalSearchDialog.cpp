#include "stdafx.h"
#include "CGlobalSearchDialog.h"
#include "CGlobalSearchView.h"

namespace tkc
{
    /**************************************************************************/
    /* class CGlobalSearchDialog                                             */
    /**************************************************************************/
    CGlobalSearchDialog::CGlobalSearchDialog(QWidget* parent /*= nullptr*/)
        : tkb::IBaseDialog(QStringLiteral("全局搜索"), QString(), parent)
        , m_pSearchView(nullptr)
    {
        // Qt::Popup: 点外部自动关闭 + 不抢主窗口焦点
        // QQuickWidget 焦点问题用 show() 非模态 + activateWindow 解决
        setWindowFlags(Qt::Popup | Qt::FramelessWindowHint);
        setFixedSize(360, 320);
        createUi();
    }

    CGlobalSearchDialog::~CGlobalSearchDialog()
    {
    }

    void CGlobalSearchDialog::createUi()
    {
        m_pSearchView = new CGlobalSearchView(this);

        QVBoxLayout* pLayout = new QVBoxLayout(this);
        pLayout->setContentsMargins(0, 0, 0, 0);
        pLayout->setSpacing(0);
        pLayout->addWidget(m_pSearchView);

        // 搜索结果信号 → accept()
        connect(m_pSearchView, &CGlobalSearchView::contractSelected, this, [this](quint64) {
            accept();
        });
        connect(m_pSearchView, &CGlobalSearchView::functionSelected, this, [this](r_int32) {
            accept();
        });
        connect(m_pSearchView, &CGlobalSearchView::closed, this, [this]() {
            reject();
        });
    }

    void CGlobalSearchDialog::setSearchText(const QString& qsText)
    {
        if (m_pSearchView)
            m_pSearchView->setSearchText(qsText);
    }

    bool CGlobalSearchDialog::isContractSelected() const
    {
        return m_pSearchView ? m_pSearchView->isContractSelected() : false;
    }

    r_uint64 CGlobalSearchDialog::selectedStockKey() const
    {
        return m_pSearchView ? m_pSearchView->selectedStockKey() : 0;
    }

    r_int32 CGlobalSearchDialog::selectedMenuID() const
    {
        return m_pSearchView ? m_pSearchView->selectedMenuID() : -1;
    }

    void CGlobalSearchDialog::showEvent(QShowEvent* e)
    {
        tkb::IBaseDialog::showEvent(e);
        // Popup 显示后激活窗口, 让 QQuickWidget 能拿到键盘焦点
        activateWindow();
        if (m_pSearchView)
        {
            // 延迟聚焦, 等窗口真正激活
            QTimer::singleShot(0, this, [this]() {
                if (m_pSearchView)
                {
                    m_pSearchView->setFocus(Qt::OtherFocusReason);
                    m_pSearchView->focusSearchInput();
                }
            });
        }
    }

    void CGlobalSearchDialog::hideEvent(QHideEvent* e)
    {
        tkb::IBaseDialog::hideEvent(e);
        // QDialog::finished 信号由 QDialog 自动发出
    }

    void CGlobalSearchDialog::positionAt(const QPoint& ptBottomRight)
    {
        // 右下角对齐: 右边贴右边缘, 底部贴传入的 y 坐标
        r_int32 nX = ptBottomRight.x() - width();
        r_int32 nY = ptBottomRight.y() - height();
        move(nX, nY);
    }

}
