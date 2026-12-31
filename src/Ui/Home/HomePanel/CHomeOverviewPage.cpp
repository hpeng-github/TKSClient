#include "CHomeOverviewPage.h"
#include "CMarketDistTable.h"
#include "CMarketIndexBar.h"
#include "CMarketSegmentTable.h"
#include <Client/ClientManager/CClientManager.h>
#include <DataCenter/CFutureStatsCollector.h>
#include <DataCenter/CInstrumentCenter.h>
#include <DataCenter/CMarketStatsCollector.h>
#include <DataCenter/CQuotePriceCenter.h>
#include <Quote/tks_QuoteStructs.h>
#include <UiResource/CQtAwesomeHelper.h>
#include <QWidget/BaseWidget/CToolButton.h>
#include <QWidget/BaseWidget/CWidget.h>
#include <UiResource/CThemeDef.h>
#include <UiResource/CThemeManager.h>
#include <quoter/SecurityCategory.h>

namespace tkc
{
    // 下划线 tab 按钮 — 选中蓝字+2px蓝线下划线, 未选中灰字
    class CMarketTypeTabButton : public tkb::CToolButton
    {
    public:
        CMarketTypeTabButton(const QString& qsText, QWidget* parent) : CToolButton(0, parent)
        {
            setText(qsText);
            setAutoRaise(true);
            setToolButtonStyle(Qt::ToolButtonTextOnly);
            setFixedHeight(32);
            setFixedWidth(56);
            setCheckable(true);
            setCursor(Qt::PointingHandCursor);
        }
    protected:
        void paintEvent(QPaintEvent*) override
        {
            QPainter p(this);
            p.setRenderHint(QPainter::TextAntialiasing);
            p.fillRect(rect(), Qt::transparent);

            bool bChecked = isChecked();
            QColor clrText = bChecked ? QColor("#3B82F6") : QColor("#8B8FA3");

            QFont font = this->font();
            font.setPointSize(11);
            font.setWeight(bChecked ? QFont::DemiBold : QFont::Normal);
            p.setFont(font);
            p.setPen(clrText);

            QFontMetrics fm(font);
            r_int32 nTextY = (height() - 2 - fm.height()) / 2 + fm.ascent();
            r_int32 nTextX = (width() - fm.horizontalAdvance(text())) / 2;
            p.drawText(nTextX, nTextY, text());

            if (bChecked)
            {
                p.fillRect(QRect(0, height() - 2, width(), 2), QColor("#3B82F6"));
            }
        }
    };
    static IndexEntry s_indexEntries[] = {
        { "SH", "000001", "上证指数", 0, 0 },
        { "SZ", "399001", "深证成指", 0, 0 },
        { "SZ", "399006", "创业板指", 0, 0 },
        { "SH", "000688", "科创50",  0, 0 },
        { "SH", "000300", "沪深300", 0, 0 },
    };
    static const r_int32 s_nIndexCount = sizeof(s_indexEntries) / sizeof(s_indexEntries[0]);

    // 期货指数 (假数据, basePrice > 0 表示使用假数据模式)
    static IndexEntry s_futureIndexEntries[] = {
        { "IF", "IF主力",  "沪深300期货", 0, 3850.0 },
        { "IF", "IH主力",  "上证50期货",  0, 2580.0 },
        { "SF", "CU主力",  "沪铜主力",    0, 68500.0 },
        { "SF", "RB主力",  "螺纹钢主力",  0, 3685.0 },
        { "DF", "I主力",   "铁矿石主力",  0, 865.0 },
        { "INE","SC主力",  "原油主力",    0, 625.0 },
    };
    static const r_int32 s_nFutureIndexCount = sizeof(s_futureIndexEntries) / sizeof(s_futureIndexEntries[0]);

    // 期货板块名称 (与 CFutureStatsCollector::segments() 对应: 全市场/中金所/上期所/大商所/郑商所/能源中心/广期所/自选)
    static const QStringList s_futureSegNames = {
        QStringLiteral("全市场"), QStringLiteral("中金所"), QStringLiteral("上期所"),
        QStringLiteral("大商所"), QStringLiteral("郑商所"), QStringLiteral("能源中心"),
        QStringLiteral("广期所"), QStringLiteral("自选"),
    };

    CHomeOverviewPage::CHomeOverviewPage(QWidget* parent)
        : CHomePageBase("home_page_overview", QStringLiteral("市场统计"), parent)
        , m_pTimer(nullptr)
        , m_pIndexBar(nullptr)
        , m_pSegmentTable(nullptr)
        , m_pDistTable(nullptr)
        , m_pBtnStock(nullptr)
        , m_pBtnFuture(nullptr)
        , m_pBtnOption(nullptr)
    {
        // ── 顶部: 市场类型切换 (下划线 tab 样式) ──
        tkb::CWidget* pTypeBar = new tkb::CWidget(QString(), this);
        QHBoxLayout* pTypeLayout = new QHBoxLayout(pTypeBar);
        pTypeLayout->setContentsMargins(0, 0, 0, 0);
        pTypeLayout->setSpacing(2);

        m_pBtnStock  = new CMarketTypeTabButton(QStringLiteral("股票"), pTypeBar);
        m_pBtnFuture = new CMarketTypeTabButton(QStringLiteral("期货"), pTypeBar);
        m_pBtnOption = new CMarketTypeTabButton(QStringLiteral("期权"), pTypeBar);

        for (tkb::CToolButton* pBtn : { m_pBtnStock, m_pBtnFuture, m_pBtnOption })
        {
            pBtn->setAutoExclusive(true);
            pTypeLayout->addWidget(pBtn);
        }
        m_pBtnStock->setChecked(true);
        pTypeLayout->addStretch();
        addWidget(pTypeBar, 36);

        // 切换信号
        QObject::connect(m_pBtnStock, &tkb::CToolButton::clicked, this, [this]() {
            tksc::CClientManager::instance()->setSecurityDomain(tkq::TKSD_EQUITY);
        });
        QObject::connect(m_pBtnFuture, &tkb::CToolButton::clicked, this, [this]() {
            tksc::CClientManager::instance()->setSecurityDomain(tkq::TKSD_FUTURE);
        });
        QObject::connect(m_pBtnOption, &tkb::CToolButton::clicked, this, [this]() {
            tksc::CClientManager::instance()->setSecurityDomain(tkq::TKSD_OPTION);
        });

        // 订阅全局市场类型变更
        tksc::CClientManager::instance()->connectSecurityDomainChanged([this]() { onSecurityDomainChanged(); });

        // ── 顶部: 指数卡片 ──
        addSectionTitle(QStringLiteral("市场指数"), QColor("#4A90D9"), fa::fa_arrow_trend_up);
        m_pIndexBar = new CMarketIndexBar(this);
        QList<IndexEntry> entries;
        for (r_int32 i = 0; i < s_nIndexCount; ++i)
            entries << s_indexEntries[i];
        m_pIndexBar->setIndices(entries);
        addWidget(m_pIndexBar, 90);

        addSpacing(16);

        // ── 涨跌统计表 (含自选行) ──
        addSectionTitle(QStringLiteral("涨跌统计"), QColor("#E74C3C"), fa::fa_chart_column);
        m_pSegmentTable = new CMarketSegmentTable(this);
        addWidget(m_pSegmentTable, 310);

        addSpacing(16);

        // ── 涨幅分布 (含自选列) ──
        addSectionTitle(QStringLiteral("涨跌幅分布"), QColor("#1ABC9C"), fa::fa_chart_simple);
        m_pDistTable = new CMarketDistTable(this);
        addWidget(m_pDistTable, 310);

        // ── 3s 定时器刷新 (showEvent 启动, hideEvent 暂停) ──
        m_pTimer = new QTimer(this);
        m_pTimer->setInterval(3000);
        QObject::connect(m_pTimer, &QTimer::timeout, this, &CHomeOverviewPage::refreshDisplay);
    }

    CHomeOverviewPage::~CHomeOverviewPage()
    {
        if (m_pTimer) m_pTimer->stop();
    }

    // 期货主力合约品种定义 (交易所, 品种前缀, 显示名)
    struct FutureIndexDef { const char* exchange; const char* prefix; const char* name; };
    static const FutureIndexDef s_futureIdxDefs[] = {
        { "IF", "IF", "沪深300期货" },
        { "IF", "IH", "上证50期货" },
        { "SF", "CU", "沪铜主力" },
        { "SF", "RB", "螺纹钢主力" },
        { "DF", "I",  "铁矿石主力" },
        { "INE","SC", "原油主力" },
    };
    static const r_int32 s_nFutureIdxDefCount = sizeof(s_futureIdxDefs) / sizeof(s_futureIdxDefs[0]);

    void CHomeOverviewPage::setupFutureIndices()
    {
        if (!m_pIndexBar)
            return;

        // 从合约中心查找主力合约
        boost::shared_ptr<const std::unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> > pFutures =
            tkd::CInstrumentCenter::instance()->getFutureInstruments();
        if (!pFutures || pFutures->empty())
        {
            // 合约列表尚未到达, 清空指数条目
            m_pIndexBar->setIndices(QList<IndexEntry>());
            return;
        }

        // 品种前缀 → 主力合约信息
        struct MainContractInfo { QString exchange; QString code; QString name; };
        std::unordered_map<std::string, MainContractInfo> found;

        for (const std::pair<const r_uint64, tks::CFutureInstrumentDetailPtr>& pair : *pFutures)
        {
            const tks::CFutureInstrumentDetailPtr& pDetail = pair.second;
            if (!pDetail || pDetail->m_nMainContract != 1)
                continue;

            std::string strExch = pDetail->m_stock.m_strExchangeID;
            std::string strCode = pDetail->m_stock.m_strInstrumentID;

            // 匹配品种前缀 (前缀后必须跟数字)
            for (r_int32 i = 0; i < s_nFutureIdxDefCount; ++i)
            {
                std::string sPrefix = s_futureIdxDefs[i].prefix;
                std::string sExch = s_futureIdxDefs[i].exchange;
                if (strExch != sExch)
                    continue;
                if (strCode.size() <= sPrefix.size() || strCode.substr(0, sPrefix.size()) != sPrefix)
                    continue;
                // 前缀后必须是数字
                if (strCode[sPrefix.size()] < '0' || strCode[sPrefix.size()] > '9')
                    continue;
                // 找到主力合约, 记录 (取第一个匹配的)
                std::string key = sExch + "_" + sPrefix;
                if (found.find(key) == found.end())
                {
                    found[key] = MainContractInfo{
                        QString::fromLatin1(sExch.c_str()),
                        QString::fromLatin1(strCode.c_str()),
                        QString::fromUtf8(s_futureIdxDefs[i].name)
                    };
                }
                break;
            }
        }

        // 构建 IndexEntry 列表
        QList<IndexEntry> entries;
        for (r_int32 i = 0; i < s_nFutureIdxDefCount; ++i)
        {
            std::string key = std::string(s_futureIdxDefs[i].exchange) + "_" + s_futureIdxDefs[i].prefix;
            std::unordered_map<std::string, MainContractInfo>::iterator it = found.find(key);
            if (it != found.end())
            {
                // 使用真实合约代码
                // 注意: IndexEntry 用 const char*, 需要持久存储
                // 用 static 缓存避免悬垂指针
                static QList<QByteArray> s_codeCache;
                static QList<QByteArray> s_nameCache;
                static QList<QByteArray> s_exchCache;
                s_exchCache << it->second.exchange.toLatin1();
                s_codeCache << it->second.code.toLatin1();
                s_nameCache << it->second.name.toUtf8();
                IndexEntry entry;
                entry.exchange = s_exchCache.last().constData();
                entry.code = s_codeCache.last().constData();
                entry.name = s_nameCache.last().constData();
                entry.key = 0;
                entry.basePrice = 0;  // 真实数据模式
                entries << entry;
            }
        }

        m_pIndexBar->setIndices(entries);
    }

    void CHomeOverviewPage::onSecurityDomainChanged()
    {
        tkq::ESecurityDomain eType = tksc::CClientManager::instance()->getSecurityDomain();
        switch (eType)
        {
        case tkq::TKSD_EQUITY:
            m_pBtnStock->setChecked(true);
            // 切换到股票指数
            if (m_pIndexBar)
            {
                m_pIndexBar->setFakeMode(false);
                m_pIndexBar->setFutureMode(false);
                QList<IndexEntry> entries;
                for (r_int32 i = 0; i < s_nIndexCount; ++i)
                    entries << s_indexEntries[i];
                m_pIndexBar->setIndices(entries);
            }
            // 恢复股票板块定义和图标
            if (m_pSegmentTable)
            {
                m_pSegmentTable->setSegmentDefs(tkd::CMarketStatsCollector::segments());
                m_pSegmentTable->setDomain(tkq::TKSD_EQUITY);
                m_pSegmentTable->setCustomNames(QStringList());
            }
            if (m_pDistTable)
            {
                m_pDistTable->setSegmentDefs(tkd::CMarketStatsCollector::segments());
                m_pDistTable->setDomain(tkq::TKSD_EQUITY);
                m_pDistTable->setCustomNames(QStringList());
            }
            break;
        case tkq::TKSD_FUTURE:
            m_pBtnFuture->setChecked(true);
            // 切换到期货指数 (真实数据模式)
            if (m_pIndexBar)
            {
                m_pIndexBar->setFakeMode(false);
                m_pIndexBar->setFutureMode(true);
                setupFutureIndices();
            }
            // 设置期货板块定义和图标
            if (m_pSegmentTable)
            {
                m_pSegmentTable->setSegmentDefs(tkd::CFutureStatsCollector::segments());
                m_pSegmentTable->setDomain(tkq::TKSD_FUTURE);
                m_pSegmentTable->setCustomNames(s_futureSegNames);
            }
            if (m_pDistTable)
            {
                m_pDistTable->setSegmentDefs(tkd::CFutureStatsCollector::segments());
                m_pDistTable->setDomain(tkq::TKSD_FUTURE);
                m_pDistTable->setCustomNames(s_futureSegNames);
            }
            break;
        case tkq::TKSD_OPTION:
            m_pBtnOption->setChecked(true);
            // 期权使用假数据模式 (复用期货指数)
            if (m_pIndexBar)
            {
                m_pIndexBar->setFakeMode(true);
                m_pIndexBar->setFutureMode(false);
                QList<IndexEntry> entries;
                for (r_int32 i = 0; i < s_nFutureIndexCount; ++i)
                    entries << s_futureIndexEntries[i];
                m_pIndexBar->setIndices(entries);
            }
            if (m_pSegmentTable)
            {
                m_pSegmentTable->setSegmentDefs(tkd::CFutureStatsCollector::segments());
                m_pSegmentTable->setDomain(tkq::TKSD_OPTION);
                m_pSegmentTable->setCustomNames(s_futureSegNames);
            }
            if (m_pDistTable)
            {
                m_pDistTable->setSegmentDefs(tkd::CFutureStatsCollector::segments());
                m_pDistTable->setDomain(tkq::TKSD_OPTION);
                m_pDistTable->setCustomNames(s_futureSegNames);
            }
            break;
        }
        refreshDisplay();
    }

    void CHomeOverviewPage::showEvent(QShowEvent* e)
    {
        // 变为可见时恢复定时器 + 立即刷新一次
        if (m_pTimer && !m_pTimer->isActive())
            m_pTimer->start();
        refreshDisplay();
        QWidget::showEvent(e);
    }

    void CHomeOverviewPage::hideEvent(QHideEvent* e)
    {
        // 不可见时暂停定时器, 避免无意义的数据拉取和重绘
        if (m_pTimer)
            m_pTimer->stop();
        QWidget::hideEvent(e);
    }

    void CHomeOverviewPage::refreshDisplay()
    {
        if (!isVisible())
            return;

        // 指数卡片
        if (m_pIndexBar)
        {
            // 期货模式: 定期刷新主力合约 (合约可能延迟到达)
            tkq::ESecurityDomain eType0 = tksc::CClientManager::instance()->getSecurityDomain();
            if (eType0 == tkq::TKSD_FUTURE)
                setupFutureIndices();
            m_pIndexBar->refreshData();
        }

        // 板块统计 — 按市场类型切换数据源
        tkq::ESecurityDomain eType = tksc::CClientManager::instance()->getSecurityDomain();
        if (eType == tkq::TKSD_FUTURE || eType == tkq::TKSD_OPTION)
        {
            // 期货/期权: 使用真实期货统计
            const std::vector<tkd::MarketStats>& segStats = tkd::CFutureStatsCollector::instance()->getSegmentStats();
            if (m_pSegmentTable)
                m_pSegmentTable->setSegmentStats(segStats);
            if (m_pDistTable)
                m_pDistTable->setSegmentStats(segStats);
        }
        else
        {
            // 股票: 使用真实统计 (含自选增量, collector 已含 segment[5]=自选)
            const std::vector<tkd::MarketStats>& segStats = tkd::CMarketStatsCollector::instance()->getSegmentStats();
            if (m_pSegmentTable)
                m_pSegmentTable->setSegmentStats(segStats);
            if (m_pDistTable)
                m_pDistTable->setSegmentStats(segStats);
        }
    }
}
