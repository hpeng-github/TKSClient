#include "CStockFilterPopup.h"

#include <DataCenter/CFutureStatsCollector.h>
#include <DataCenter/CInstrumentCenter.h>
#include <DataCenter/CMarketStatsCollector.h>
#include <DataCenter/CQuotePriceCenter.h>
#include <DataCenter/CWatchlistManager.h>
#include <Quote/tks_QuoteStructs.h>
#include <UiResource/CThemeDef.h>
#include <UiResource/CThemeManager.h>
#include <QWidget/BaseTable/CHpfTable.h>
#include <QWidget/BaseTable/CHpfTableModel.h>
#include <QWidget/BaseTable/CTableDef.h>
#include <QWidget/BaseTable/CTableStruct.h>
#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <quoter/QuoteFunc.h>
#include <quoter/SecurityCategory.h>

// ── 列定义 ──
enum EStockFilterColumn
{
    IDC_SF_Code = 0,
    IDC_SF_Name,
    IDC_SF_LastPrice,
    IDC_SF_UpDownRate,
    _COUNT_IDC_SF,
};

// ── 行数据: IBaseTableData 子类 ──
class CStockFilterData : public tkb::IBaseTableData
{
public:
    QString                 m_qsCode;
    QString                 m_qsName;
    r_uint64                m_uKey = 0;
    double                  m_dLastPrice = 0;
    double                  m_dUpDownRate = 0;
    r_int32                     m_nPriceDecimals = 2;

    QString key() override
    {
        return m_qsCode;
    }

    QString getDisplayQString(r_int32 nColID) const override
    {
        switch (nColID)
        {
        case IDC_SF_Code:       return m_qsCode;
        case IDC_SF_Name:       return m_qsName;
        case IDC_SF_LastPrice:  return m_dLastPrice > 0 ? QString::number(m_dLastPrice, 'f', m_nPriceDecimals) : QStringLiteral("--");
        case IDC_SF_UpDownRate: return QString("%1%2%").arg(m_dUpDownRate >= 0 ? "+" : "").arg(m_dUpDownRate, 0, 'f', 2);
        default: return QString();
        }
    }

    tkb::EThemeColor getTextColor(r_int32 nColID) const override
    {
        switch (nColID)
        {
        case IDC_SF_Code:
            return tkb::CLR_PrimaryNormal;
        case IDC_SF_Name:
            return tkb::CLR_Quote_InstrName;
        case IDC_SF_LastPrice:
        case IDC_SF_UpDownRate:
            if (m_dUpDownRate > 0) return tkb::CLR_Price_Up;
            if (m_dUpDownRate < 0) return tkb::CLR_Price_Down;
            return tkb::CLR_Price_Flat;
        default:
            return tkb::CLR_TXT_QuoteNormal;
        }
    }

    tkb::EAligns alignFlag(r_int32 nColID) const override
    {
        switch (nColID)
        {
        case IDC_SF_Code:
        case IDC_SF_Name:
            return tkb::ALN_CENTER | tkb::ALN_VCENTER;
        default:
            return tkb::ALN_RIGHT | tkb::ALN_VCENTER;
        }
    }
};

// ── Model: 4列表格模型 ──
class CStockFilterModel : public tkb::CHpfTableModel
{
public:
    CStockFilterModel() : tkb::CHpfTableModel(Qt::DescendingOrder) {}

    r_int32 columnCount() const override { return _COUNT_IDC_SF; }

    QString columnHeader(r_int32 nColID) const override
    {
        switch (nColID)
        {
        case IDC_SF_Code:       return QStringLiteral("代码");
        case IDC_SF_Name:       return QStringLiteral("名称");
        case IDC_SF_LastPrice:  return QStringLiteral("最新价");
        case IDC_SF_UpDownRate: return QStringLiteral("涨跌幅");
        default: return QString();
        }
    }

    QVariant::Type columnType(r_int32 nColID) const override
    {
        if (nColID == IDC_SF_LastPrice || nColID == IDC_SF_UpDownRate)
            return QVariant::Double;
        return QVariant::String;
    }

    tkb::EThemeFont columnFont(r_int32 nColID) const override
    {
        return tkb::FNT_QuoteTableContent;
    }

    // 行情表格: 用行情专用色覆盖基类默认的 CLR_TABLE_*
    tkb::EThemeColor getBackgroundColor(r_int32 nRowIndex) const override
    { return (nRowIndex % 2 == 0) ? tkb::CLR_WIDGET_Quote : tkb::CLR_Quote_RowAlt; }
    tkb::EThemeColor getHoverColor() const override { return tkb::CLR_Quote_Hover; }
    tkb::EThemeColor getSelectedColor() const override { return tkb::CLR_Quote_SelectedRow; }
    tkb::EThemeColor getHeaderBackgroundColor() const override { return tkb::CLR_Quote_Strip; }

    r_int32 rowHeight() const override { return 24; }
    bool isCustomSort() const override { return true; }
    r_int32 borderWidth() const override { return 0; }
    r_int32 rowHeightWithLine() const override { return rowHeight(); }

    void clearData()
    {
        tku::WriteLock lk(m_mutex);
        m_datas.clear();
        m_allDatas.clear();
    }
};

// ── HPF 表格子类 — 暴露 protected setTableModel, 统一配色 ──
class CStockFilterTable : public tkb::CHpfTable
{
public:
    CStockFilterTable(r_int32 nID, QWidget* parent = nullptr,
        tkb::ETableFlags flags = tkb::TF_TOP_ROW_COMPLETE | tkb::TF_SHOW_PLACEHOLDER)
        : tkb::CHpfTable(nID, parent, flags)
    {
        setBackgroundColor(tkb::CLR_Quote_Canvas);
        setPartBackgroundColor(tkb::IBaseTable::TP_HEADER, tkb::CLR_Quote_Strip);
        setPartBackgroundColor(tkb::IBaseTable::TP_BODY, tkb::CLR_Quote_Canvas);
        if (m_pBodyWidgetList)
            m_pBodyWidgetList->setBackgroundColor(tkb::CLR_Quote_Canvas);
    }

    void setStockFilterModel(QSharedPointer<CStockFilterModel> pModel)
    {
        setTableModel(pModel);
    }
};

// ── StockRowData: filterStocks 返回的简单数据结构 ──
struct StockRowData
{
    QString qsCode;
    QString qsName;
    r_uint64 uKey = 0;
    double dLastPrice = 0;
    double dUpDownRate = 0;
    r_int32 nPriceDecimals = 2;
};

// ── 涨跌幅分桶 (与 CMarketStatsCollector::distBucket 逻辑一致) ──
static r_int32 computeDistBucket(double dRate, bool bLimitUp, bool bLimitDown)
{
    if (bLimitUp)    return 0;   // LmtUp
    if (bLimitDown)  return 10;  // LmtDn
    if (tku::isGreaterEqual(dRate, 9.0))  return 1; // 9%~LmtUp
    if (tku::isGreaterEqual(dRate, 5.0))  return 2; // 5~9%
    if (tku::isGreaterEqual(dRate, 3.0))  return 3; // 3~5%
    if (tku::isGreaterThanZero(dRate))    return 4; // 0~3%
    if (tku::isZero(dRate))               return 5; // Flat
    if (tku::isGreater(dRate, -3.0))      return 6; // -3~0%
    if (tku::isGreater(dRate, -5.0))      return 7; // -5~-3%
    if (tku::isGreater(dRate, -9.0))      return 8; // -9~-5%
    return 9;                    // -9%~LmtDn
}

// ── 期货涨跌幅分桶 (区间: 2%/4%/6%) ──
static r_int32 computeFutureDistBucket(double dRate, bool bLimitUp, bool bLimitDown)
{
    if (bLimitUp)    return 0;   // LmtUp
    if (bLimitDown)  return 10;  // LmtDn
    if (tku::isGreaterEqual(dRate, 6.0))  return 1; // 6%~LmtUp
    if (tku::isGreaterEqual(dRate, 4.0))  return 2; // 4~6%
    if (tku::isGreaterEqual(dRate, 2.0))  return 3; // 2~4%
    if (tku::isGreaterThanZero(dRate))    return 4; // 0~2%
    if (tku::isZero(dRate))               return 5; // Flat
    if (tku::isGreater(dRate, -2.0))      return 6; // -2~0%
    if (tku::isGreater(dRate, -4.0))      return 7; // -4~-2%
    if (tku::isGreater(dRate, -6.0))      return 8; // -6~-4%
    return 9;                    // -6%~LmtDn
}

// ── 状态匹配 ──
static bool matchStatus(r_int32 nStatus, double dRate, bool bLimitUp, bool bLimitDown)
{
    switch (nStatus)
    {
    case 0: return dRate > 0;          // 上涨
    case 1: return dRate < 0;          // 下跌
    case 2: return dRate == 0;         // 平盘
    case 3: return bLimitUp;           // 涨停
    case 4: return bLimitDown;         // 跌停
    default: return true;              // -1 = 不过滤
    }
}

// ── 桶匹配 ──
static bool matchBucket(r_int32 nBucket, double dRate, bool bLimitUp, bool bLimitDown)
{
    if (nBucket < 0) return true;      // -1 = 不过滤
    return computeDistBucket(dRate, bLimitUp, bLimitDown) == nBucket;
}

// ── 期货桶匹配 ──
static bool matchFutureBucket(r_int32 nBucket, double dRate, bool bLimitUp, bool bLimitDown)
{
    if (nBucket < 0) return true;
    return computeFutureDistBucket(dRate, bLimitUp, bLimitDown) == nBucket;
}

// ── 过滤股票: 根据条件从数据中心获取匹配的股票列表 ──
static QVector<QSharedPointer<StockRowData> > filterStocks(const tkc::StockFilterCriteria& criteria)
{
    QVector<QSharedPointer<StockRowData> > result;

    const std::vector<tkd::SegmentDef>& segs = tkd::CMarketStatsCollector::segments();
    if (criteria.nSegmentIndex < 0 || criteria.nSegmentIndex >= (r_int32)segs.size())
        return result;

    const tkd::SegmentDef& seg = segs[criteria.nSegmentIndex];
    bool bWatchlist = (criteria.nSegmentIndex == tkd::CMarketStatsCollector::WATCHLIST_SEG);

    tkd::CQuotePriceCenter* pPriceCenter = tkd::CQuotePriceCenter::instance();
    if (!pPriceCenter)
        return result;

    tkd::CInstrumentCenter* pInsCenter = tkd::CInstrumentCenter::instance();

    // 自选板块: 从 watchlist keys 遍历
    if (bWatchlist)
    {
        std::vector<r_uint64> keys = tkd::CWatchlistManager::instance()->getWatchlist();
        for (r_uint64 uKey : keys)
        {
            tks::CStockInstrumentPricePtr pPrice = pPriceCenter->getPrice(uKey);
            if (!pPrice || pPrice->m_dLastPrice <= 0)
                continue;

            double dRate = pPrice->m_dUpDownRate;
            double dLimitUp = 0, dLimitDown = 0;
            if (pInsCenter)
            {
                tks::CStockInstrumentDetailPtr pDetail = pInsCenter->getInstrument(uKey);
                if (pDetail)
                {
                    dLimitUp = pDetail->m_dLimitUpPrice;
                    dLimitDown = pDetail->m_dLimitDownPrice;
                }
            }
            // 非股票不应用涨跌停判断
            tkq::SecurityType secType(pPrice->m_stock.m_uSecurityID);
            bool bIsStock = secType.majorKind() == tkq::SecurityType::MAJOR_KIND_STOCK;
            bool bLimitUp   = bIsStock && dLimitUp > 0   && pPrice->m_dLastPrice >= dLimitUp;
            bool bLimitDown = bIsStock && dLimitDown > 0 && pPrice->m_dLastPrice <= dLimitDown;

            if (!matchBucket(criteria.nBucket, dRate, bLimitUp, bLimitDown))
                continue;
            if (!matchStatus(criteria.nStatus, dRate, bLimitUp, bLimitDown))
                continue;

            QSharedPointer<StockRowData> pRow = QSharedPointer<StockRowData>::create();
            pRow->qsCode = tkb::sToQs(pPrice->m_stock.m_strInstrumentID);
            pRow->qsName = tkb::sToQs(pPrice->m_stock.m_strInstrumentName);
            pRow->uKey   = uKey;
            pRow->dLastPrice  = pPrice->m_dLastPrice;
            pRow->dUpDownRate = dRate;
            pRow->nPriceDecimals = priceDecimals(pPrice->m_stock.m_uSecurityID);
            result.append(pRow);
        }
        return result;
    }

    // 其他板块: 按分类过滤获取合约列表
    if (!pInsCenter)
        return result;

    boost::shared_ptr<const std::vector<tks::CStockInstrumentDetailPtr> > pInstruments =
        pInsCenter->getInstrumentsByCategory(seg.filter);
    if (!pInstruments)
        return result;

    for (const tks::CStockInstrumentDetailPtr& pDetail : *pInstruments)
    {
        if (!pDetail)
            continue;

        tkq::TKSecuClass secID = pDetail->m_stock.m_uSecurityID;
        tkq::SecurityType secType(secID);

        // 全市场板块: 白名单过滤 (股票+基金+可转债+REITs)
        if (criteria.nSegmentIndex == 0)
        {
            if (!secType.isTradeable())
                continue;
        }
        // ETF 板块: 只包含 ETF
        else if (criteria.nSegmentIndex == tkd::CMarketStatsCollector::ETF_SEG)
        {
            if (!secType.isETF())
                continue;
        }
        // 可转债板块: 只包含可转债
        else if (criteria.nSegmentIndex == tkd::CMarketStatsCollector::CONV_BOND_SEG)
        {
            if (!secType.isConvBond())
                continue;
        }

        r_uint64 uKey = tkq::stockHash(pDetail->m_stock.m_strExchangeID,
                                      pDetail->m_stock.m_strInstrumentID);
        tks::CStockInstrumentPricePtr pPrice = pPriceCenter->getPrice(uKey);
        if (!pPrice || pPrice->m_dLastPrice <= 0)
            continue;

        double dRate = pPrice->m_dUpDownRate;
        double dLimitUp   = pDetail->m_dLimitUpPrice;
        double dLimitDown = pDetail->m_dLimitDownPrice;
        // 非股票不应用涨跌停判断 (secType 已在上方声明)
        bool bIsStock = secType.majorKind() == tkq::SecurityType::MAJOR_KIND_STOCK;
        bool bLimitUp   = bIsStock && dLimitUp > 0   && pPrice->m_dLastPrice >= dLimitUp;
        bool bLimitDown = bIsStock && dLimitDown > 0 && pPrice->m_dLastPrice <= dLimitDown;

        if (!matchBucket(criteria.nBucket, dRate, bLimitUp, bLimitDown))
            continue;
        if (!matchStatus(criteria.nStatus, dRate, bLimitUp, bLimitDown))
            continue;

        QSharedPointer<StockRowData> pRow = QSharedPointer<StockRowData>::create();
        pRow->qsCode = tkb::sToQs(pDetail->m_stock.m_strInstrumentID);
        pRow->qsName = tkb::sToQs(pDetail->m_stock.m_strInstrumentName);
        pRow->uKey   = uKey;
        pRow->dLastPrice  = pPrice->m_dLastPrice;
        pRow->dUpDownRate = dRate;
        pRow->nPriceDecimals = priceDecimals(pDetail->m_stock.m_uSecurityID);
        result.append(pRow);
    }

    return result;
}

// ── 过滤期货: 根据条件从数据中心获取匹配的期货列表 ──
static QVector<QSharedPointer<StockRowData> > filterFutures(const tkc::StockFilterCriteria& criteria)
{
    QVector<QSharedPointer<StockRowData> > result;

    const std::vector<tkd::SegmentDef>& segs = tkd::CFutureStatsCollector::segments();
    if (criteria.nSegmentIndex < 0 || criteria.nSegmentIndex >= (r_int32)segs.size())
        return result;

    const tkd::SegmentDef& seg = segs[criteria.nSegmentIndex];
    bool bWatchlist = (criteria.nSegmentIndex == tkd::CFutureStatsCollector::WATCHLIST_SEG);

    tkd::CQuotePriceCenter* pPriceCenter = tkd::CQuotePriceCenter::instance();
    if (!pPriceCenter)
        return result;

    tkd::CInstrumentCenter* pInsCenter = tkd::CInstrumentCenter::instance();
    if (!pInsCenter)
        return result;

    // 从板块定义提取市场过滤条件
    tkq::SecurityType segFilterType(seg.filter);
    r_uint64 nFilterMarket = segFilterType.market();

    // 自选板块: 从 watchlist keys 遍历
    if (bWatchlist)
    {
        std::vector<r_uint64> keys = tkd::CWatchlistManager::instance()->getWatchlist();
        for (r_uint64 uKey : keys)
        {
            tks::CFutureInstrumentPricePtr pPrice = pPriceCenter->getFuturePrice(uKey);
            if (!pPrice || pPrice->m_dLastPrice <= 0)
                continue;

            double dRate = pPrice->m_dUpDownRate;
            bool bLimitUp   = pPrice->m_dUpperLimitPrice > 0 && tku::isGreaterEqual(pPrice->m_dLastPrice, pPrice->m_dUpperLimitPrice);
            bool bLimitDown = pPrice->m_dLowerLimitPrice > 0 && tku::isLessEqual(pPrice->m_dLastPrice, pPrice->m_dLowerLimitPrice);
            if (dRate < 0) bLimitUp = false;
            if (dRate > 0) bLimitDown = false;

            if (!matchFutureBucket(criteria.nBucket, dRate, bLimitUp, bLimitDown))
                continue;
            if (!matchStatus(criteria.nStatus, dRate, bLimitUp, bLimitDown))
                continue;

            QSharedPointer<StockRowData> pRow = QSharedPointer<StockRowData>::create();
            pRow->qsCode = tkb::sToQs(pPrice->m_stock.m_strInstrumentID);
            pRow->qsName = tkb::sToQs(pPrice->m_stock.m_strInstrumentName);
            pRow->uKey   = uKey;
            pRow->dLastPrice  = pPrice->m_dLastPrice;
            pRow->dUpDownRate = dRate;
            result.append(pRow);
        }
        return result;
    }

    // 其他板块: 按交易所过滤获取期货合约列表
    boost::shared_ptr<const std::unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> > pFutures =
        pInsCenter->getFutureInstruments();
    if (!pFutures || pFutures->empty())
        return result;

    for (const std::pair<const r_uint64, tks::CFutureInstrumentDetailPtr>& pair : *pFutures)
    {
        const tks::CFutureInstrumentDetailPtr& pDetail = pair.second;
        if (!pDetail)
            continue;

        tkq::SecurityType secType(pDetail->m_stock.m_uSecurityID);

        // 全市场板块: 包含所有期货
        if (criteria.nSegmentIndex == 0)
        {
            // 不过滤
        }
        // 特定交易所: 匹配市场
        else if (nFilterMarket > 0)
        {
            if (secType.market() != nFilterMarket)
                continue;
        }

        r_uint64 uKey = tkq::stockHash(pDetail->m_stock.m_strExchangeID,
                                       pDetail->m_stock.m_strInstrumentID);
        tks::CFutureInstrumentPricePtr pPrice = pPriceCenter->getFuturePrice(uKey);
        if (!pPrice || pPrice->m_dLastPrice <= 0)
            continue;

        double dRate = pPrice->m_dUpDownRate;
        bool bLimitUp   = pPrice->m_dUpperLimitPrice > 0 && tku::isGreaterEqual(pPrice->m_dLastPrice, pPrice->m_dUpperLimitPrice);
        bool bLimitDown = pPrice->m_dLowerLimitPrice > 0 && tku::isLessEqual(pPrice->m_dLastPrice, pPrice->m_dLowerLimitPrice);
        if (dRate < 0) bLimitUp = false;
        if (dRate > 0) bLimitDown = false;

        if (!matchFutureBucket(criteria.nBucket, dRate, bLimitUp, bLimitDown))
            continue;
        if (!matchStatus(criteria.nStatus, dRate, bLimitUp, bLimitDown))
            continue;

        QSharedPointer<StockRowData> pRow = QSharedPointer<StockRowData>::create();
        pRow->qsCode = tkb::sToQs(pDetail->m_stock.m_strInstrumentID);
        pRow->qsName = tkb::sToQs(pDetail->m_stock.m_strInstrumentName);
        pRow->uKey   = uKey;
        pRow->dLastPrice  = pPrice->m_dLastPrice;
        pRow->dUpDownRate = dRate;
        result.append(pRow);
    }

    return result;
}

// ── 期货桶标签: 用于标题栏显示 ──
static QString futureBucketLabel(r_int32 nBucket)
{
    switch (nBucket)
    {
    case 0:  return QStringLiteral("涨停");
    case 1:  return QStringLiteral("涨幅 6%~涨停");
    case 2:  return QStringLiteral("涨幅 4~6%");
    case 3:  return QStringLiteral("涨幅 2~4%");
    case 4:  return QStringLiteral("涨幅 0~2%");
    case 5:  return QStringLiteral("平盘");
    case 6:  return QStringLiteral("跌幅 -2~0%");
    case 7:  return QStringLiteral("跌幅 -4~-2%");
    case 8:  return QStringLiteral("跌幅 -6~-4%");
    case 9:  return QStringLiteral("跌幅 -6%~跌停");
    case 10: return QStringLiteral("跌停");
    default: return QString();
    }
}

// ── 桶标签: 用于标题栏显示 ──
static QString bucketLabel(r_int32 nBucket)
{
    switch (nBucket)
    {
    case 0:  return QStringLiteral("涨停");
    case 1:  return QStringLiteral("涨幅 9%~涨停");
    case 2:  return QStringLiteral("涨幅 5~9%");
    case 3:  return QStringLiteral("涨幅 3~5%");
    case 4:  return QStringLiteral("涨幅 0~3%");
    case 5:  return QStringLiteral("平盘");
    case 6:  return QStringLiteral("跌幅 -3~0%");
    case 7:  return QStringLiteral("跌幅 -5~-3%");
    case 8:  return QStringLiteral("跌幅 -9~-5%");
    case 9:  return QStringLiteral("跌幅 -9%~跌停");
    case 10: return QStringLiteral("跌停");
    default: return QString();
    }
}

// ── 状态标签: 用于标题栏显示 ──
static QString statusLabel(r_int32 nStatus)
{
    switch (nStatus)
    {
    case 0:  return QStringLiteral("上涨");
    case 1:  return QStringLiteral("下跌");
    case 2:  return QStringLiteral("平盘");
    case 3:  return QStringLiteral("涨停");
    case 4:  return QStringLiteral("跌停");
    default: return QString();
    }
}

// ═══════════════════════════════════════════════════════════════════════
// CStockFilterPopup
// ═══════════════════════════════════════════════════════════════════════

namespace tkc
{
    static const r_int32 POPUP_W = 420;
    static const r_int32 POPUP_H = 500;
    static const r_int32 POPUP_RADIUS = 8;
    static const r_int32 TITLE_H = 36;

    CStockFilterPopup::CStockFilterPopup(const StockFilterCriteria& criteria, const QPoint& globalPos, QWidget* parent)
        : tkb::CWidget("stock_filter_popup", parent)
        , m_pTable(nullptr)
        , m_pModel(nullptr)
        , m_bEmpty(false)
        , m_criteria(criteria)
    {
        setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_DeleteOnClose);
        setFixedSize(POPUP_W, POPUP_H);

        qApp->installEventFilter(this);

        buildTitle();
        createUi();
        fillTable();

        // 定位: 尽量靠近点击点, 但限制在屏幕范围内
        QPoint pos = globalPos;
        QScreen* pScreen = QGuiApplication::screenAt(globalPos);
        if (!pScreen)
            pScreen = QGuiApplication::primaryScreen();
        if (pScreen)
        {
            QRect screenGeo = pScreen->availableGeometry();
            if (pos.x() + POPUP_W > screenGeo.right())
                pos.setX(screenGeo.right() - POPUP_W);
            if (pos.y() + POPUP_H > screenGeo.bottom())
                pos.setY(screenGeo.bottom() - POPUP_H);
            if (pos.x() < screenGeo.left())
                pos.setX(screenGeo.left());
            if (pos.y() < screenGeo.top())
                pos.setY(screenGeo.top());
        }
        move(pos);
    }

    CStockFilterPopup::~CStockFilterPopup()
    {
    }

    void CStockFilterPopup::buildTitle()
    {
        bool bFuture = (m_criteria.eDomain == tkq::TKSD_FUTURE || m_criteria.eDomain == tkq::TKSD_OPTION);
        const std::vector<tkd::SegmentDef>& segs = bFuture
            ? tkd::CFutureStatsCollector::segments() : tkd::CMarketStatsCollector::segments();
        QString segName;
        if (m_criteria.nSegmentIndex >= 0 && m_criteria.nSegmentIndex < (r_int32)segs.size())
            segName = QString::fromUtf8(segs[m_criteria.nSegmentIndex].name);
        else
            segName = QStringLiteral("未知");

        QString filterText;
        if (m_criteria.nStatus >= 0)
            filterText = statusLabel(m_criteria.nStatus);
        else if (m_criteria.nBucket >= 0)
            filterText = bFuture ? futureBucketLabel(m_criteria.nBucket) : bucketLabel(m_criteria.nBucket);

        if (filterText.isEmpty())
            m_qsTitle = segName;
        else
            m_qsTitle = segName + QStringLiteral(" · ") + filterText;
    }

    void CStockFilterPopup::createUi()
    {
        // 表格区域: 标题栏下方, 留边距
        r_int32 nMargin = 2;
        r_int32 nTableX = nMargin;
        r_int32 nTableY = TITLE_H;
        r_int32 nTableW = POPUP_W - nMargin * 2;
        r_int32 nTableH = POPUP_H - TITLE_H - nMargin;

        QSharedPointer<CStockFilterModel> pModel = QSharedPointer<CStockFilterModel>::create();
        CStockFilterTable* pTable = new CStockFilterTable(1, this);
        pTable->setStockFilterModel(pModel);
        pTable->setGeometry(nTableX, nTableY, nTableW, nTableH);
        pTable->show();

        m_pTable = pTable;
        m_pModel = pModel;
    }

    void CStockFilterPopup::fillTable()
    {
        CStockFilterTable* pTable = static_cast<CStockFilterTable*>(m_pTable);
        if (!pTable || !m_pModel)
            return;

        QSharedPointer<CStockFilterModel> pModel = qSharedPointerCast<CStockFilterModel>(m_pModel);
        pModel->clearData();

        QVector<QSharedPointer<StockRowData> > rows;
        if (m_criteria.eDomain == tkq::TKSD_FUTURE || m_criteria.eDomain == tkq::TKSD_OPTION)
            rows = filterFutures(m_criteria);
        else
            rows = filterStocks(m_criteria);

        r_int32 nCount = 0;
        for (const QSharedPointer<StockRowData>& pRow : rows)
        {
            QSharedPointer<CStockFilterData> qData = QSharedPointer<CStockFilterData>::create();
            qData->m_qsCode      = pRow->qsCode;
            qData->m_qsName      = pRow->qsName;
            qData->m_uKey        = pRow->uKey;
            qData->m_dLastPrice  = pRow->dLastPrice;
            qData->m_dUpDownRate = pRow->dUpDownRate;
            qData->m_nPriceDecimals = pRow->nPriceDecimals;
            qData->m_nAddSeq     = nCount;
            pModel->updateData(qData);
            ++nCount;
        }

        m_bEmpty = (nCount == 0);

        pTable->adjustColumnWidthOnInit();
        pTable->update();
    }

    void CStockFilterPopup::paintEvent(QPaintEvent* e)
    {
        Q_UNUSED(e);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::TextAntialiasing);

        QColor clrBg     = TK_CLR(tkb::CLR_Quote_Canvas);
        QColor clrBorder = TK_CLR(tkb::CLR_BasicBorder);
        QColor clrText   = TK_CLR(tkb::CLR_TXT_QuoteNormal);
        QColor clrLine   = TK_CLR(tkb::CLR_BasicBorder);

        // 半透明阴影 (外层略大, 透明度低)
        QRectF shadowRect(2, 2, width() - 4, height() - 4);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 80));
        p.drawRoundedRect(shadowRect, POPUP_RADIUS + 2, POPUP_RADIUS + 2);

        // 主背景 (圆角矩形)
        QRectF mainRect(1, 1, width() - 2, height() - 2);
        p.setBrush(clrBg);
        p.setPen(QPen(clrBorder, 1));
        p.drawRoundedRect(mainRect, POPUP_RADIUS, POPUP_RADIUS);

        // 标题栏文字
        QFont fontTitle = TK_FNT(tkb::FNT_QuoteTableContent);
        fontTitle.setBold(true);
        fontTitle.setPixelSize(14);
        p.setFont(fontTitle);
        p.setPen(clrText);
        p.drawText(QRect(12, 0, width() - 24, TITLE_H),
                   Qt::AlignVCenter | Qt::AlignLeft, m_qsTitle);

        // 标题与表格之间的分隔线
        p.setPen(QPen(clrLine, 1));
        p.drawLine(1, TITLE_H, width() - 2, TITLE_H);

        // 空数据提示
        if (m_bEmpty)
        {
            QFont fontHint = TK_FNT(tkb::FNT_QuoteTableContent);
            fontHint.setPointSize(12);
            QColor clrHint = TK_CLR(tkb::CLR_TXT_DetailsNormal);
            p.setFont(fontHint);
            p.setPen(clrHint);
            p.drawText(QRect(0, TITLE_H, width(), height() - TITLE_H),
                       Qt::AlignCenter, QStringLiteral("暂无数据"));
        }
    }

    void CStockFilterPopup::keyPressEvent(QKeyEvent* e)
    {
        if (e->key() == Qt::Key_Escape)
        {
            close();
            return;
        }
        QWidget::keyPressEvent(e);
    }

    bool CStockFilterPopup::eventFilter(QObject* /*obj*/, QEvent* e)
    {
        if (e->type() == QEvent::KeyPress)
        {
            // 弹窗未取得键盘焦点, 按键会送到主窗口, 这里全局拦截 Esc 关闭
            QKeyEvent* ke = static_cast<QKeyEvent*>(e);
            if (ke->key() == Qt::Key_Escape)
            {
                close();
                return true;
            }
            return false;
        }

        if (e->type() == QEvent::MouseButtonPress || e->type() == QEvent::MouseButtonDblClick)
        {
            QMouseEvent* me = static_cast<QMouseEvent*>(e);
            QPoint local = mapFromGlobal(me->globalPos());
            if (!rect().contains(local))
                close();
        }
        return false;  // 不阻断事件，让点击同时传递到下层控件
    }

} // namespace tkc
