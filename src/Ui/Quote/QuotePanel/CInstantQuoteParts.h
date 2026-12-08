/****************************************************************************
 *  @brief  ：右侧即时行情零部件
 *  @author  hxp
 *  @date   : 2025.07.12
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKC_UI_QUOTEPANEL_CINSTANTQUOTEPARTS_H__
#define __TKC_UI_QUOTEPANEL_CINSTANTQUOTEPARTS_H__

#include <QWidget/BaseWidget/CWidget.h>
#include <Quote/tks_QuoteStructs_Def.h>

namespace tkc
{
    TK_CLS_PTR_DECL(CContractBasicWidgetPrivate);
    TK_CLS_PTR_DECL(CPriceTierWidgetPrivate);

    // 合约基础信息
    class DLL_TRANS_QUOTEPANEL CContractBasicWidget : public tkb::CWidget
    {
        TK_CLS_IMPL_DECL(CContractBasicWidgetPrivate, tkb::CWidget);

    public:
        CContractBasicWidget(QWidget* parent = nullptr);
        virtual ~CContractBasicWidget();

        void setInstrument(const tks::CInstrumentDetailPtr& ptrIns);
        void refreshPrice(const tks::CStockInstrumentPricePtr& ptrPrice);
        void refreshFuturePrice(const tks::CFutureInstrumentPricePtr& ptrPrice);

        bool isDirty() const;
        void clearDirty();

    protected:
        virtual void paintEvent(QPaintEvent* e) override;

        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual bool handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam);

    private:
        bool m_bDirty;

    }; // class CContractBasicWidget


    // 行情档口
    class DLL_TRANS_QUOTEPANEL CPriceTierWidget : public tkb::CWidget
    {
        TK_CLS_IMPL_DECL(CPriceTierWidgetPrivate, tkb::CWidget);

    public:
        CPriceTierWidget(QWidget* parent = nullptr);
        virtual ~CPriceTierWidget();

        void setInstrument(const tks::CInstrumentDetailPtr& ptrIns, const std::string& strMarket);
        void refresh();       // 刷新价格数据 (策略内部按品种取价)

        bool isDirty() const;
        void clearDirty();

    protected:
        virtual void paintEvent(QPaintEvent* event) override;

        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual bool handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam);

    private:
        bool m_bDirty;

    }; // class CContractBasicWidget
} // namespace tkc
#endif // __TKC_UI_QUOTEPANEL_CINSTANTQUOTEPARTS_H__
