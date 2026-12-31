#include "stdafx.h"
#include "CGlobalSearchView.h"
#include <DataCenter/CInstrumentCenter.h>
#include <Quote/tks_QuoteStructs.h>
#include <utils/Func/commonID.h>
#include <utils_ui/qstrings.h>

#ifdef _WIN32
#include <windows.h>
#endif

namespace tkc
{
    /**************************************************************************/
    /* 拼音首字母转换                                                          */
    /**************************************************************************/
    static char getPinyinInitial(const QChar& ch)
    {
        r_uint32 uCode = ch.unicode();
        if (uCode < 0x4E00 || uCode > 0x9FA5)
        {
            QChar lower = ch.toLower();
            if (lower.isLetterOrNumber())
                return lower.toLatin1();
            return 0;
        }

#ifdef _WIN32
        wchar_t wc = ch.unicode();
        char buf[4] = {0};
        r_int32 nLen = WideCharToMultiByte(936, 0, &wc, 1, buf, 4, NULL, NULL);
        if (nLen < 2)
            return 0;

        r_uint16 uGbCode = ((r_uint8)buf[0] << 8) | (r_uint8)buf[1];
        if (uGbCode < 0xB0A1 || uGbCode > 0xD7F9)
            return 0;

        static const char sc_initials[] = "ZYXWTSRQPONMLKJHGFEDCB";
        static const r_uint16 sc_bounds[] = {
            0xD4D1, 0xD1B9, 0xCEF4, 0xCDDA, 0xCBFA, 0xC8F6, 0xC8BB, 0xC6DA,
            0xC5BF, 0xC5B5, 0xC4C3, 0xC2E8, 0xC0AC, 0xBFA6, 0xBBF7, 0xB9FF,
            0xB8C1, 0xB7A2, 0xB6EA, 0xB3EF, 0xB2C1, 0xB0C5
        };
        for (r_int32 i = 0; i < 22; ++i)
        {
            if (uGbCode >= sc_bounds[i])
                return sc_initials[i];
        }
        return 'A';
#else
        return 0;
#endif
    }

    static QString getPinyinInitials(const QString& qsText)
    {
        // 多音字特例表: Unicode码点 → 所有可能的首字母
        struct PolyphoneEntry { r_uint32 uCode; const char* initials; };
        static const PolyphoneEntry sc_polyphones[] = {
            { 0x91CD, "ZC" },  // 重: zhòng(Z) / chóng(C)  — 重庆
            { 0x957F, "CZ" },  // 长: cháng(C) / zhǎng(Z)  — 长安
            { 0x884C, "XH" },  // 行: xíng(X) / háng(H)    — 行情/银行
            { 0x85CF, "CZ" },  // 藏: cáng(C) / zàng(Z)    — 西藏
            { 0x53A6, "XS" },  // 厦: xià(X) / shà(S)      — 厦门
            { 0x671D, "CZ" },  // 朝: cháo(C) / zhāo(Z)    — 朝阳
            { 0x4F1A, "HK" },  // 会: huì(H) / kuài(K)     — 会计
            { 0x851A, "WY" },  // 蔚: wèi(W) / yù(Y)       — 蔚来
            { 0x5355, "DSC" }, // 单: dān(D) / shàn(S) / chán(C)
            { 0x7985, "CS" },  // 禅: chán(C) / shàn(S)
            { 0x5821, "BP" },  // 堡: bǎo(B) / pù(P)
            { 0x533A, "QO" },  // 区: qū(Q) / ōu(O)
            { 0x4EC7, "CQ" },  // 仇: chóu(C) / qiú(Q)
            { 0x67E5, "CZ" },  // 查: chá(C) / zhā(Z)
            { 0x89E3, "JX" },  // 解: jiě(J) / xiè(X)
            { 0x7E41, "FP" },  // 繁: fán(F) / pó(P)
            { 0x4E50, "LY" },  // 乐: lè(L) / yuè(Y)
            { 0x6821, "XJ" },  // 校: xiào(X) / jiào(J)
            { 0x4F20, "CZ" },  // 传: chuán(C) / zhuàn(Z)
            { 0x5BBF, "SX" },  // 宿: sù(S) / xiǔ(X)
            { 0x5C09, "WY" },  // 尉: wèi(W) / yù(Y)
        };
        static const r_int32 sc_polyCount = sizeof(sc_polyphones) / sizeof(sc_polyphones[0]);

        // 收集每个字符的所有可能首字母
        QVector<QString> charInitials;
        for (const QChar& ch : qsText)
        {
            r_uint32 uCode = ch.unicode();

            // 先检查多音字表
            bool bPoly = false;
            for (r_int32 i = 0; i < sc_polyCount; ++i)
            {
                if (sc_polyphones[i].uCode == uCode)
                {
                    charInitials.append(QString::fromLatin1(sc_polyphones[i].initials));
                    bPoly = true;
                    break;
                }
            }
            if (bPoly)
                continue;

            // 非多音字: 取唯一首字母
            char c = getPinyinInitial(ch);
            if (c != 0)
                charInitials.append(QString(QChar::fromLatin1(c)));
        }

        if (charInitials.isEmpty())
            return QString();

        // 生成所有可能的首字母组合 (笛卡尔积), 用空格连接
        QStringList combinations;
        combinations << QString();
        for (const QString& initials : charInitials)
        {
            QStringList newCombinations;
            for (const QString& combo : combinations)
            {
                for (const QChar& c : initials)
                    newCombinations << combo + c;
            }
            combinations = newCombinations;
        }

        return combinations.join(QChar(' '));
    }

    /**************************************************************************/
    /* 功能候选表                                                             */
    /**************************************************************************/
    struct SearchFunctionItem
    {
        const char* szName;
        r_int32         nMenuID;
    };

    static const SearchFunctionItem sc_functions[] = {
        {"行情",     tkb::G_ID_QUOTE},
        {"交易",     tkb::G_ID_TRADE},
        {"首页",     tkb::G_ID_HOME},
        {"策略",     tkb::G_ID_STATEGY},
        {"工具",     tkb::G_ID_TOOLS},
        {"设置",     tkb::G_ID_SETTING},
        {"个人中心", tkb::G_ID_PROFILE},
    };
    static const r_int32 sc_nFunctionCount = sizeof(sc_functions) / sizeof(sc_functions[0]);

    static const r_int32 sc_nMaxContracts = 30;
    static const r_int32 sc_nMaxFunctions = 8;

    /**************************************************************************/
    /* class CGlobalSearchModel                                              */
    /**************************************************************************/
    CGlobalSearchModel::CGlobalSearchModel(QObject* pParent)
        : QObject(pParent)
        , m_nSelectedRow(-1)
        , m_bCacheDirty(true)
    {
        m_debounceTimer.setSingleShot(true);

        QObject::connect(&m_debounceTimer, &QTimer::timeout, this, [this]() {
            if (!m_pendingText.isEmpty())
                doSearch(m_pendingText);
            else
                clearResults();
        });

        // 合约列表变更时标记缓存失效, 下次搜索前重建
        m_instrumentsConn = tkd::CInstrumentCenter::instance()->connectInstrumentsChanged([this]() {
            m_bCacheDirty = true;
        });
    }

    CGlobalSearchModel::~CGlobalSearchModel()
    {
    }

    QString CGlobalSearchModel::searchText() const
    {
        return m_qsSearchText;
    }

    void CGlobalSearchModel::setSearchText(const QString& qsText)
    {
        if (m_qsSearchText == qsText)
            return;
        m_qsSearchText = qsText;
        emit searchTextChanged();
    }

    QVariantList CGlobalSearchModel::results() const
    {
        return m_vResults;
    }

    r_int32 CGlobalSearchModel::selectedRow() const
    {
        return m_nSelectedRow;
    }

    void CGlobalSearchModel::performSearch(const QString& qsText)
    {
        m_pendingText = qsText;
        setSearchText(qsText);
        // 无防抖, 即刻搜索 (缓存 + 限速已足够)
        doSearch(qsText);
    }

    void CGlobalSearchModel::activateRow(r_int32 nRow)
    {
        if (nRow < 0 || nRow >= m_vResults.size())
        {
            emit closed();
            return;
        }

        QVariantMap item = m_vResults[nRow].toMap();
        QString qsType = item.value(QStringLiteral("type")).toString();

        if (qsType == QStringLiteral("合约"))
        {
            quint64 key = item.value(QStringLiteral("stockKey")).toULongLong();
            emit contractSelected(key);
        }
        else if (qsType == QStringLiteral("功能"))
        {
            r_int32 nMenuID = item.value(QStringLiteral("menuID")).toInt();
            emit functionSelected(nMenuID);
        }
        else
        {
            emit closed();
        }
    }

    void CGlobalSearchModel::selectRow(r_int32 nRow)
    {
        // 跳过分隔线
        for (r_int32 i = nRow; i < m_vResults.size(); ++i)
        {
            QVariantMap item = m_vResults[i].toMap();
            if (item.value(QStringLiteral("type")).toString() != QStringLiteral("separator"))
            {
                if (m_nSelectedRow != i)
                {
                    m_nSelectedRow = i;
                    emit selectedRowChanged();
                }
                return;
            }
        }

        // 向上找
        for (r_int32 i = nRow - 1; i >= 0; --i)
        {
            QVariantMap item = m_vResults[i].toMap();
            if (item.value(QStringLiteral("type")).toString() != QStringLiteral("separator"))
            {
                if (m_nSelectedRow != i)
                {
                    m_nSelectedRow = i;
                    emit selectedRowChanged();
                }
                return;
            }
        }
    }

    void CGlobalSearchModel::clearResults()
    {
        m_vResults.clear();
        m_nSelectedRow = -1;
        emit resultsChanged();
        emit selectedRowChanged();
    }

    void CGlobalSearchModel::buildPinyinCache()
    {
        if (!m_bCacheDirty)
            return;
        m_bCacheDirty = false;
        m_instrumentCache.clear();

        boost::shared_ptr<const unordered_map<r_uint64, tks::CStockInstrumentDetailPtr> > spInstruments =
            tkd::CInstrumentCenter::instance()->getInstruments();
        if (spInstruments)
        {
            m_instrumentCache.reserve(spInstruments->size());
            for (const std::pair<const r_uint64, tks::CStockInstrumentDetailPtr>& pair : *spInstruments)
            {
                const tks::CStockInstrumentDetailPtr& ptrIns = pair.second;
                if (!ptrIns) continue;

                SearchInstrumentCache item;
                item.code = tkb::sToQs(ptrIns->m_stock.m_strInstrumentID);
                item.name = tkb::sToQs(ptrIns->m_stock.m_strInstrumentName);
                item.pinyin = getPinyinInitials(item.name);
                item.exchange = tkb::sToQs(ptrIns->m_stock.m_strExchangeID);
                item.key = static_cast<quint64>(pair.first);
                m_instrumentCache.push_back(std::move(item));
            }
        }
    }

    void CGlobalSearchModel::doSearch(const QString& qsText)
    {
        clearResults();
        if (qsText.isEmpty())
            return;

        // 缓存失效时重建 (合约列表变更触发)
        if (m_bCacheDirty)
            buildPinyinCache();

        QString qsLower = qsText.toLower();
        r_int32 nContractCount = 0;
        r_int32 nFunctionCount = 0;

        // ── 合约搜索 (短路优化: code 命中率最高, 先判断) ──
        for (const SearchInstrumentCache& item : m_instrumentCache)
        {
            if (nContractCount >= sc_nMaxContracts)
                break;

            // 短路: code 先匹配, 命中则跳过 name/pinyin
            bool bMatch = item.code.contains(qsLower, Qt::CaseInsensitive);
            if (!bMatch)
                bMatch = item.pinyin.contains(qsLower, Qt::CaseInsensitive);
            if (!bMatch)
                bMatch = item.name.contains(qsText, Qt::CaseInsensitive);
            if (!bMatch)
                continue;

            // 只创建 QVariantMap, 用 move 避免拷贝
            QVariantMap result;
            result.insert(QStringLiteral("type"), QStringLiteral("合约"));
            result.insert(QStringLiteral("name"), item.name);
            result.insert(QStringLiteral("code"), item.code);
            result.insert(QStringLiteral("market"), item.exchange);
            result.insert(QStringLiteral("stockKey"), static_cast<qulonglong>(item.key));
            result.insert(QStringLiteral("menuID"), -1);
            m_vResults.append(std::move(result));
            ++nContractCount;
        }

        // ── 功能搜索 (拼音预计算, 不每次重算) ──
        static QVector<QPair<QString, QString>> s_funcCache; // <name, pinyin>
        if (s_funcCache.isEmpty())
        {
            for (r_int32 i = 0; i < sc_nFunctionCount; ++i)
                s_funcCache.append({ QString::fromUtf8(sc_functions[i].szName),
                                     getPinyinInitials(QString::fromUtf8(sc_functions[i].szName)) });
        }

        for (r_int32 i = 0; i < sc_nFunctionCount; ++i)
        {
            if (nFunctionCount >= sc_nMaxFunctions)
                break;

            const QString& qsFuncName = s_funcCache[i].first;
            const QString& qsFuncPinyin = s_funcCache[i].second;

            bool bMatch = qsFuncName.contains(qsText, Qt::CaseInsensitive)
                       || qsFuncPinyin.contains(qsLower, Qt::CaseInsensitive);
            if (!bMatch)
                continue;

            // 首个功能结果前插入分隔线 (仅当有合约结果时)
            if (nFunctionCount == 0 && nContractCount > 0)
            {
                QVariantMap sep;
                sep.insert(QStringLiteral("type"), QStringLiteral("separator"));
                m_vResults.append(sep);
            }

            QVariantMap result;
            result.insert(QStringLiteral("type"), QStringLiteral("功能"));
            result.insert(QStringLiteral("name"), qsFuncName);
            result.insert(QStringLiteral("code"), QString());
            result.insert(QStringLiteral("market"), QString());
            result.insert(QStringLiteral("stockKey"), 0);
            result.insert(QStringLiteral("menuID"), sc_functions[i].nMenuID);
            m_vResults.append(result);
            ++nFunctionCount;
        }

        emit resultsChanged();

        // 默认选中第一行 (跳过分隔线)
        selectRow(0);
    }

    /**************************************************************************/
    /* class CGlobalSearchView                                               */
    /**************************************************************************/
    CGlobalSearchView::CGlobalSearchView(QWidget* pParent)
        : CQmlWidget(pParent)
        , m_pSearchModel(nullptr)
        , m_bContractSelected(false)
        , m_uSelectedStockKey(0)
        , m_nSelectedMenuID(-1)
    {
        setObjectName(QStringLiteral("global_search_view"));
        setFocusPolicy(Qt::StrongFocus);

        m_pSearchModel = new CGlobalSearchModel(this);

        // 搜索结果信号 → 记录结果
        connect(m_pSearchModel, &CGlobalSearchModel::contractSelected, this,
            [this](quint64 key) {
                m_bContractSelected = true;
                m_uSelectedStockKey = key;
                emit contractSelected(key);
            });

        connect(m_pSearchModel, &CGlobalSearchModel::functionSelected, this,
            [this](r_int32 nMenuID) {
                m_bContractSelected = false;
                m_nSelectedMenuID = nMenuID;
                emit functionSelected(nMenuID);
            });

        connect(m_pSearchModel, &CGlobalSearchModel::closed, this,
            [this]() {
                emit closed();
            });

        loadQml();
    }

    CGlobalSearchView::~CGlobalSearchView()
    {
    }

    QUrl CGlobalSearchView::qmlSource() const
    {
        return QUrl(QStringLiteral("qrc:/uimain/qml/GlobalSearchView.qml"));
    }

    void CGlobalSearchView::registerContext(QQmlContext* ctx)
    {
        ctx->setContextProperty(QStringLiteral("searchModel"), m_pSearchModel);
    }

    void CGlobalSearchView::setSearchText(const QString& qsText)
    {
        m_bContractSelected = false;
        m_uSelectedStockKey = 0;
        m_nSelectedMenuID = -1;
        m_qsPendingText = qsText;

        if (m_pSearchModel)
        {
            m_pSearchModel->setSearchText(qsText);
            m_pSearchModel->performSearch(qsText);
        }

        // 同步 QML 输入框
        QObject* pRoot = rootObject();
        if (pRoot)
        {
            QMetaObject::invokeMethod(pRoot, "setSearchText",
                Q_ARG(QVariant, QVariant(qsText)));
        }
    }

    void CGlobalSearchView::focusSearchInput()
    {
        setFocus(Qt::OtherFocusReason);

        QObject* pRoot = rootObject();
        if (pRoot)
        {
            if (!m_qsPendingText.isEmpty())
            {
                QMetaObject::invokeMethod(pRoot, "setSearchText",
                    Q_ARG(QVariant, QVariant(m_qsPendingText)));
                m_qsPendingText.clear();
            }
            QMetaObject::invokeMethod(pRoot, "focusSearchInput");
        }
    }

    bool CGlobalSearchView::isContractSelected() const
    {
        return m_bContractSelected;
    }

    quint64 CGlobalSearchView::selectedStockKey() const
    {
        return m_uSelectedStockKey;
    }

    r_int32 CGlobalSearchView::selectedMenuID() const
    {
        return m_nSelectedMenuID;
    }

} // namespace tkc
