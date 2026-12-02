/****************************************************************************
 *  @brief  ：K线指标切换器
 *  @author  hxp
 *  @date   : 2025.03.229
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKB_LIBRARY_KLINEWIDGET_CKLINESWITCHERWIDGET_H__
#define __TKB_LIBRARY_KLINEWIDGET_CKLINESWITCHERWIDGET_H__

#include <QWidget/BaseWidget/CWidget.h>
#include <Quote/tks_QuoteStructs_Def.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CKLineSwitcherWidgetPrivate);

    // 前项声明
    class DLL_TRANS_KLINEWIDGET CKLineSwitcherWidget : public tkb::CWidget
    {
        TK_CLS_IMPL_DECL(CKLineSwitcherWidgetPrivate, tkb::CWidget);

    public:
        CKLineSwitcherWidget(QWidget* parent = nullptr);
        virtual ~CKLineSwitcherWidget();

        void setInstrument(const tks::CStockInstrumentDetailPtr& ptrIns);

    protected:
        virtual void paintEvent(QPaintEvent* e) override;
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual bool handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam);

        void createUi();
        void addButton(r_int32 nID, const QString& qsName, bool bEnabled = true);
        void updateFavoriteButtonState(bool bInWatch);
    }; // class CKLineSwitcherWidget
} // namespace tkb
#endif // __TKB_LIBRARY_KLINEWIDGET_CKLINESWITCHERWIDGET_H__
