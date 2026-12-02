#include "CQuoteTransactionPanel.h"
#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <UiResource/CThemeManager.h>

namespace tkc
{
    /************************************************************************/
    /* class CQuoteTransactionPanel                                        */
    /************************************************************************/
    CQuoteTransactionPanel::CQuoteTransactionPanel(QWidget* parent /*= nullptr*/)
        : tkb::IDockableWidget("成交明细", parent)
        , m_pContent(nullptr)
        , m_uCurrentKey(0)
    {
        createUi();
    }

    CQuoteTransactionPanel::~CQuoteTransactionPanel()
    {
    }

    void CQuoteTransactionPanel::setStock(r_uint64 uKey)
    {
        m_uCurrentKey = uKey;
        // TODO: 查询成交明细数据并更新显示
    }

    bool CQuoteTransactionPanel::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        return tkb::IDockableWidget::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CQuoteTransactionPanel::createUi()
    {
        // 骨架占位：后续替换为成交明细表格
        m_pContent = new tkb::CWidget("transaction_content", this);
        m_pContent->setBackgroundColor(tkb::CLR_WIDGET_Normal);

        QVBoxLayout* pLayout = new QVBoxLayout(m_pContent);
        pLayout->setContentsMargins(8, 8, 8, 8);

        tkb::CLabel* pPlaceholder = new tkb::CLabel("成交明细（待实现）", m_pContent);
        pPlaceholder->setAlignment(Qt::AlignCenter);
        pLayout->addWidget(pPlaceholder);

        setWidget(m_pContent);
    }

}
