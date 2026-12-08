/****************************************************************************
 *  @brief  ：盘口行情策略接口 — 隔离股票/期货/港股/期权的盘口逻辑
 *  @author  hxp
 *  @date   : 2026.12.07
 ****************************************************************************/

#ifndef __TKC_UI_QUOTEPANEL_IPRICETIERSTRATEGY_H__
#define __TKC_UI_QUOTEPANEL_IPRICETIERSTRATEGY_H__

#include <Quote/tks_QuoteStructs_Def.h>
#include <string>

// 前向声明, 避免环依赖
class QPainter;
class QRect;

namespace tkc
{
    /// 盘口行情策略接口 — 品种隔离的核心
    /// CPriceTierWidget 持有此接口的实例, 把品种差异逻辑委托出去
    class IPriceTierStrategy
    {
    public:
        virtual ~IPriceTierStrategy() {}

        /// 设置合约 (从 instrument detail 提取品种特有字段, 取初始价格)
        virtual void setInstrument(r_uint64 uKey, const tks::CInstrumentDetailPtr& ptrIns) = 0;

        /// 立即拉取一次最新价格并填充字段
        virtual void fetchPrice() = 0;

        /// 涨跌基准价 (期货=前结算价, 股票=昨收价)
        virtual double prevBenchmark() const = 0;

        /// 价格精度
        virtual r_int32 priceDecimals() const = 0;

        /// 绘制品种特有的统计行 (第 5~N 行, 今开/最高/最低/成交量/成交额之后的行)
        /// @param nY       起始 Y 坐标 (调用后需更新)
        /// @param rowHeight 行高
        /// @return 结束 Y 坐标
        virtual r_int32 paintStatsRows(QPainter* painter, r_int32 nY, r_int32 rowHeight,
                                       double latestPrice, double prevClose) = 0;

        /// 五档买卖盘数据 (共通, 由基类统一绘制)
        virtual void bidPrice(double out[5]) const = 0;
        virtual void bidVolume(double out[5]) const = 0;
        virtual void askPrice(double out[5]) const = 0;
        virtual void askVolume(double out[5]) const = 0;

        /// 共通行数据
        virtual double latestPrice() const = 0;
        virtual double upDown() const = 0;
        virtual double upDownRate() const = 0;
        virtual double openPrice() const = 0;
        virtual double highestPrice() const = 0;
        virtual double lowestPrice() const = 0;
        virtual double volume() const = 0;
        virtual double amount() const = 0;
        virtual double limitUpPrice() const = 0;
        virtual double limitDownPrice() const = 0;
    };

    /// 工厂: 按 market 字符串创建对应策略
    /// strMarket 为空时默认股票 (搜索对话框场景)
    IPriceTierStrategy* createPriceTierStrategy(const std::string& strMarket);

} // namespace tkc
#endif // __TKC_UI_QUOTEPANEL_IPRICETIERSTRATEGY_H__
