/*
 *  行情面板 - 中下关联合约列表
 *  @since：  2026-11-12
 */

#ifndef __TKC_UI_QUOTE_CQUOTERELATEDLISTPANEL_H__
#define __TKC_UI_QUOTE_CQUOTERELATEDLISTPANEL_H__

#include <QWidget/DockWidget/IDockableWidget.h>
#include <boost/signals2.hpp>

namespace tkb
{
    class CToolButton;
    class CHpfTable;
    class CHpfTableModel;
    class CStackedWidget;
}

namespace tkc
{
    class DLL_TRANS_QUOTEPANEL CQuoteRelatedListPanel : public tkb::IDockableWidget
    {
    public:
        CQuoteRelatedListPanel(QWidget* parent = nullptr);
        virtual ~CQuoteRelatedListPanel();

        void setStock(r_uint64 uKey);

    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        void createUi();
        void fillTable(r_int32 nTableIndex);

    private:
        tkb::CToolButton*                           m_pBtnEtfContracts;
        tkb::CToolButton*                           m_pBtnContractEtfs;
        tkb::CHpfTable*                             m_pEtfContractsTable;
        tkb::CHpfTable*                             m_pContractEtfsTable;
        QSharedPointer<tkb::CHpfTableModel>           m_pEtfContractsModel;
        QSharedPointer<tkb::CHpfTableModel>           m_pContractEtfsModel;
        tkb::CStackedWidget*                        m_pStackedLayout;
        r_uint64                                    m_uCurrentKey;
        boost::signals2::connection                 m_etfDataConn;
    }; // class CQuoteRelatedListPanel
} // namespace tkc
#endif // __TKC_UI_QUOTE_CQUOTERELATEDLISTPANEL_H__
