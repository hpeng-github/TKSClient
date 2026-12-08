/****************************************************************************
 *  @brief  ：K线小窗口
 *  @author  hxp
 *  @date   : 2025.03.23
 *  @notices：
 *     - 1.0：纵坐标
 *     - 2.0：走势图
 ****************************************************************************/

#ifndef __TKB_LIBRARY_KLINEWIDGET_CKLINEWIDGET_H__
#define __TKB_LIBRARY_KLINEWIDGET_CKLINEWIDGET_H__

#include <QWidget/BaseWidget/CWidget.h>
#include <Quote/tks_QuoteStructs_Def.h>
#include "CKLineGraphWidget.h"
#include "CTradingSession.h"

namespace tkb
{
    TK_CLS_PTR_DECL(CKLineWidgetPrivate);

    // 前项声明

    class DLL_TRANS_KLINEWIDGET CKLineWidget : public tkb::CWidget
    {
        TK_CLS_IMPL_DECL(CKLineWidgetPrivate, tkb::CWidget);
    public:
        CKLineWidget(QWidget* parent = nullptr);
        virtual ~CKLineWidget();

        void setInstrument(const tks::CInstrumentDetailPtr& ptrIns);
        void setKLineMode(EKLineMode mode);
        void setVisibleBars(r_int32 n);
        void setTradingSession(const CTradingSessionPtr& ptrSession);

    protected:
        virtual void paintEvent(QPaintEvent* e) override;
        virtual void resizeEvent(QResizeEvent* e) override;
        virtual void mouseDoubleClickEvent(QMouseEvent* e) override;
        virtual void leaveEvent(QEvent* e) override;
        virtual void wheelEvent(QWheelEvent* e) override;
        virtual bool eventFilter(QObject* obj, QEvent* event) override;

        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual bool handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam);

        void createUi();
        void updateCrosshair();
    }; // class CKLineWidget
} // namespace tkb
#endif // __TKB_LIBRARY_KLINEWIDGET_CKLINEWIDGET_H__
