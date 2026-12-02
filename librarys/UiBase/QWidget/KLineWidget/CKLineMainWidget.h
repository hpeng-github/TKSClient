/****************************************************************************
 *  @brief  ：K线主界面
 *  @author  hxp
 *  @date   : 2025.03.23
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKB_LIBRARY_KLINEWIDGET_CKLINEMAINWIDGET_H__
#define __TKB_LIBRARY_KLINEWIDGET_CKLINEMAINWIDGET_H__

#include <QWidget/BaseWidget/CWidget.h>
#include <Quote/tks_QuoteStructs_Def.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CKLineMainWidgetPrivate);

    // 前项声明
    class DLL_TRANS_KLINEWIDGET CKLineMainWidget : public tkb::CWidget
    {
        TK_CLS_IMPL_DECL(CKLineMainWidgetPrivate, tkb::CWidget);

    public:
        CKLineMainWidget(QWidget* parent = nullptr);
        virtual ~CKLineMainWidget();

        void setInstrument(const tks::CStockInstrumentDetailPtr& ptrIns);

    protected:
        virtual void paintEvent(QPaintEvent* e) override;
        virtual void resizeEvent(QResizeEvent* e) override;
        virtual void wheelEvent(QWheelEvent* e) override;

        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual bool handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam);

        void createUi();
    }; // class CKLineMainWidget
} // namespace tkb
#endif // __TKB_LIBRARY_KLINEWIDGET_CKLINEMAINWIDGET_H__
