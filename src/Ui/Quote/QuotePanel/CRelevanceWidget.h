/****************************************************************************
 *  @brief  ：股票关联品种、成分股、板块信息等
 *  @author  hxp
 *  @date   : 2025.03.23
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKC_UI_QUOTEPANEL_CRELEVANCEWIDGET_H__
#define __TKC_UI_QUOTEPANEL_CRELEVANCEWIDGET_H__

#include <QWidget/BaseWidget/CWidget.h>
#include <Quote/tks_QuoteStructs_Def.h>

namespace tkc
{
    TK_CLS_PTR_DECL(CRelevanceWidgetPrivate);

    // 前项声明
    class DLL_TRANS_QUOTEPANEL CRelevanceWidget : public tkb::CWidget
    {
        TK_CLS_IMPL_DECL(CRelevanceWidgetPrivate, tkb::CWidget);

    public:
        CRelevanceWidget(QWidget* parent = nullptr);
        virtual ~CRelevanceWidget();

        void setInstrument(const tks::CStockInstrumentDetailPtr& ptrIns);

    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual bool handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam);

        void createUi();

    }; // class CRelevanceWidget
} // namespace tkc
#endif // __TKC_UI_QUOTEPANEL_CRELEVANCEWIDGET_H__
