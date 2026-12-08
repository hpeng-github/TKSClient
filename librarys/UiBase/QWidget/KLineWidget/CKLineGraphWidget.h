/****************************************************************************
 *  @brief  ：K线
 *  @author  hxp
 *  @date   : 2026.04.01
 *  @notices：
 *     - 1.0：负责K线的绘制
 ****************************************************************************/

#ifndef __TKB_LIBRARY_KLINEWIDGET_CKLINEGRAPHWIDGET_H__
#define __TKB_LIBRARY_KLINEWIDGET_CKLINEGRAPHWIDGET_H__

#include <QWidget/BaseWidget/CWidget.h>
#include <Quote/tks_QuoteStructs_Def.h>
#include <utils/Func/CTypes.h>
#include <boost/signals2.hpp>
#include "CTradingSession.h"

namespace tkb
{
    // K线显示模式
    enum EKLineMode
    {
        KLINE_MODE_TIMESHARE = 0,  // 分时
        KLINE_MODE_DAILY     = 1,  // 日线
    };

    // 前项声明
    class CKLineDataModel;
    using CKLineDataModelQtr = QSharedPointer<CKLineDataModel>;

    class DLL_TRANS_KLINEWIDGET CKLineGraphWidget : public tkb::CWidget
    {
        TK_CLS_SUP_DECL(tkb::CWidget);
    public:
        CKLineGraphWidget(QWidget* parent = nullptr);
        virtual ~CKLineGraphWidget();

        void drawPixmap();
        void setInstrument(const tks::CInstrumentDetailPtr& ptrIns);
        void setKLineMode(EKLineMode mode);
        void setVisibleBars(r_int32 n);
        void setCrossHairState(bool bVisible, const QPoint& pos);
        void setTradingSession(const CTradingSessionPtr& ptrSession);

    protected:
        virtual void paintEvent(QPaintEvent* e)override;
        virtual void resizeEvent(QResizeEvent* e)override;
        virtual void showEvent(QShowEvent* e)override;

        void drawGraph(QPainter* painter, const QRect& rt, r_int32 nPriceTick = -1);
        void drawGraphItem(QPainter* painter, const QRect& rt, r_int32 nStart, r_int32 nEnd, r_int32 nPriceTick = -1);
        void drawYAxis(QPainter* painter, const QRect& rt);
        void drawGrid(QPainter* painter, const QRect& rt);
        void drawCrossHair(QPainter* painter, const QRect& rt);
        void drawInfoBox(QPainter* painter, const QRect& rt);

    private:
        CKLineDataModelQtr                              m_qModel;
        r_uint64                                        m_uStockKey;
        QString                                         m_strExchange;
        QString                                         m_strInstrumentName;
        EKLineMode                                      m_nKLineMode;
        r_int32                                             m_nVisibleBars;  // 0=显示全部, >0=显示最近N根
        r_int32                                             m_nViewStart;    // 当前可见范围起始索引
        r_int32                                             m_nViewEnd;      // 当前可见范围结束索引
        bool                                            m_bCrossVisible;
        QPoint                                          m_crossPos;

        map<r_int32, tks::CDailyKLinePtr>               m_dailyCache;
        vector<tks::CTimeShareKLinePtr>                 m_timeShareCache;
        double                                          m_dPreClose;     // 昨收价 (切换股票时取一次, 盘中不变)
        double                                          m_dCachedHalfRange; // Y轴半幅 (只扩大不缩小)
        CTradingSessionPtr                             m_ptrSession;     // 交易会话 (分时模式坐标映射)
        QPixmap                                         m_staticPixmap;  // 静态层缓存 (背景+网格+Y轴)
        bool                                            m_bStaticDirty;  // 静态层需重建
        boost::signals2::connection                     m_dailyConn;
        boost::signals2::connection                     m_timeShareConn;
    }; // class CKLineGraphWidget
} // namespace tkb
#endif // __TKB_LIBRARY_KLINEWIDGET_CKLINEGRAPHWIDGET_H__