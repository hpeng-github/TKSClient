#include "stdafx.h"
#include "CGlobalSearchDialog.h"
#include <DataCenter/CInstrumentCenter.h>
#include <Quote/tks_QuoteStructs.h>
#include <utils/Func/commonID.h>
#include <utils_ui/qstrings.h>
#include <UiResource/CThemeManager.h>

#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QApplication>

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
        // 含多音字时组合数增加, 但股票名通常2-4字, 可控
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

    enum SearchResultType
    {
        RT_NONE = 0,
        RT_CONTRACT,
        RT_FUNCTION,
        RT_SEPARATOR
    };

    enum { COL_TYPE = 0, COL_NAME, COL_CODE, COL_MARKET, COL_COUNT };

    static const r_int32 sc_nMaxContracts = 30;
    static const r_int32 sc_nMaxFunctions = 8;

    /**************************************************************************/
    /* class CGlobalSearchDialog                                             */
    /**************************************************************************/
    CGlobalSearchDialog::CGlobalSearchDialog(QWidget* parent /*= nullptr*/)
        : QDialog(parent)
        , m_pSearchEdit(nullptr)
        , m_pResultTable(nullptr)
        , m_bContractSelected(false)
        , m_uSelectedStockKey(0)
        , m_nSelectedMenuID(-1)
        , m_bCacheDirty(true)
    {
        m_debounceTimer.setSingleShot(true);
        // Qt::Popup: 点外部自动关闭, 不阻塞主窗口 (通达信风格)
        setWindowFlags(Qt::Popup | Qt::FramelessWindowHint);
        setFixedSize(320, 280);
        createUi();
        applyStyle();

        // 合约列表变更时标记缓存失效, 下次搜索前重建
        m_instrumentsConn = tkd::CInstrumentCenter::instance()->connectInstrumentsChanged([this]() {
            m_bCacheDirty = true;
        });
    }

    CGlobalSearchDialog::~CGlobalSearchDialog()
    {
    }

    void CGlobalSearchDialog::setSearchText(const QString& qsText)
    {
        m_bContractSelected = false;
        m_uSelectedStockKey = 0;
        m_nSelectedMenuID = -1;

        if (m_pSearchEdit)
        {
            m_pSearchEdit->setText(qsText);
            m_pSearchEdit->setCursorPosition(qsText.length());
        }
    }

    bool CGlobalSearchDialog::isContractSelected() const
    {
        return m_bContractSelected;
    }

    r_uint64 CGlobalSearchDialog::selectedStockKey() const
    {
        return m_uSelectedStockKey;
    }

    r_int32 CGlobalSearchDialog::selectedMenuID() const
    {
        return m_nSelectedMenuID;
    }

    void CGlobalSearchDialog::showEvent(QShowEvent* e)
    {
        QDialog::showEvent(e);
        if (m_pSearchEdit)
        {
            m_pSearchEdit->setFocus();
            m_pSearchEdit->setCursorPosition(m_pSearchEdit->text().length());
        }
    }

    void CGlobalSearchDialog::positionAt(const QPoint& ptBottomRight)
    {
        // 右下角对齐: 右边贴右边缘, 底部贴传入的 y 坐标
        r_int32 nX = ptBottomRight.x() - width();
        r_int32 nY = ptBottomRight.y() - height();
        move(nX, nY);
    }

    void CGlobalSearchDialog::keyPressEvent(QKeyEvent* e)
    {
        r_int32 nKey = e->key();

        if (nKey == Qt::Key_Escape)
        {
            reject();
            return;
        }

        if (nKey == Qt::Key_Return || nKey == Qt::Key_Enter)
        {
            activateCurrentRow();
            return;
        }

        if (nKey == Qt::Key_Down || nKey == Qt::Key_Up)
        {
            if (m_pResultTable)
            {
                QApplication::postEvent(m_pResultTable,
                    new QKeyEvent(QEvent::KeyPress, nKey, e->modifiers(), e->text()));
                e->accept();
                return;
            }
        }

        QDialog::keyPressEvent(e);
    }

    void CGlobalSearchDialog::createUi()
    {
        QVBoxLayout* pMainLayout = new QVBoxLayout(this);
        pMainLayout->setContentsMargins(0, 0, 0, 0);
        pMainLayout->setSpacing(0);

        // ── 搜索输入框 ──
        m_pSearchEdit = new QLineEdit(this);
        m_pSearchEdit->setPlaceholderText(QStringLiteral("代码 / 名称 / 拼音 / 功能"));
        pMainLayout->addWidget(m_pSearchEdit);

        QObject::connect(m_pSearchEdit, &QLineEdit::textChanged, this, [this](const QString& qsText) {
            m_pendingText = qsText;
            // 防抖: 250ms 内连续输入只搜索最后一次
            m_debounceTimer.start(250);
        });

        QObject::connect(&m_debounceTimer, &QTimer::timeout, this, [this]() {
            if (!m_pendingText.isEmpty())
                performSearch(m_pendingText);
            else
                clearResults();
        });

        // ── 结果表格 ──
        m_pResultTable = new QTableWidget(this);
        m_pResultTable->setColumnCount(COL_COUNT);
        m_pResultTable->verticalHeader()->setVisible(false);
        m_pResultTable->horizontalHeader()->setVisible(false);  // 无表头, 更紧凑
        m_pResultTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_pResultTable->setSelectionMode(QAbstractItemView::SingleSelection);
        m_pResultTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_pResultTable->setFocusPolicy(Qt::NoFocus);
        m_pResultTable->setShowGrid(false);

        // 列宽: 类型窄, 名称撑满, 代码固定宽, 市场固定窄
        m_pResultTable->horizontalHeader()->setSectionResizeMode(COL_TYPE, QHeaderView::Fixed);
        m_pResultTable->horizontalHeader()->resizeSection(COL_TYPE, 40);
        m_pResultTable->horizontalHeader()->setSectionResizeMode(COL_NAME, QHeaderView::Stretch);
        m_pResultTable->horizontalHeader()->setSectionResizeMode(COL_CODE, QHeaderView::Fixed);
        m_pResultTable->horizontalHeader()->resizeSection(COL_CODE, 85);
        m_pResultTable->horizontalHeader()->setSectionResizeMode(COL_MARKET, QHeaderView::Fixed);
        m_pResultTable->horizontalHeader()->resizeSection(COL_MARKET, 36);

        QObject::connect(m_pResultTable, &QTableWidget::cellDoubleClicked, this, [this](r_int32 row, r_int32) {
            activateCurrentRow();
        });

        pMainLayout->addWidget(m_pResultTable, 1);
    }

    void CGlobalSearchDialog::applyStyle()
    {
        QColor clrBg       = TK_CLR(tkb::CLR_PopupBase);
        // 纯白背景下加一点灰, 和白底内容区分开
        if (clrBg.lightness() > 240)
            clrBg = QColor(245, 246, 248);

        QColor clrText     = TK_CLR(tkb::CLR_TXT_Normal);
        QColor clrSearchBg = TK_CLR(tkb::CLR_Search_Base);
        if (clrSearchBg.lightness() > 240)
            clrSearchBg = QColor(240, 241, 243);

        QColor clrSearchTx = TK_CLR(tkb::CLR_Search_Text);
        QColor clrPlaceholder = TK_CLR(tkb::CLR_Search_Placeholder);
        QColor clrHover    = TK_CLR(tkb::CLR_TABLE_HoverRow);

        // 语义色: 亮色系, 灰底上清晰可读
        QColor clrCode     = QColor(29, 121, 232);    // 亮蓝
        QColor clrName     = QColor(230, 140, 0);      // 亮金
        QColor clrMarket   = QColor(130, 130, 130);    // 中灰
        QColor clrFunction = QColor(230, 140, 0);      // 亮金

        // 边框
        QColor clrBorder(200, 200, 200);

        // 选中: 蓝色半透明, 不遮盖文字原色
        QString qsSelBg = QStringLiteral("rgba(%1,%2,%3,40)")
            .arg(clrCode.red()).arg(clrCode.green()).arg(clrCode.blue());

        setStyleSheet(QStringLiteral(
            "QDialog {"
            "  background: %1;"
            "  border: 1px solid %2;"
            "}"
            "QLineEdit {"
            "  background: %3;"
            "  color: %4;"
            "  border: none;"
            "  border-bottom: 1px solid %2;"
            "  padding: 6px 10px;"
            "  font-size: 13px;"
            "}"
            "QLineEdit:focus { border-bottom: 2px solid %5; }"
            "QTableWidget {"
            "  background: %1;"
            "  color: %6;"
            "  border: none;"
            "  outline: none;"
            "}"
            "QTableWidget::item { border: none; padding: 0px; }"
            "QTableWidget::item:hover { background: %7; }"
            "QTableWidget::item:selected { background: %8; }"
        ).arg(
            clrBg.name(),          // 1
            clrBorder.name(),      // 2
            clrSearchBg.name(),    // 3
            clrSearchTx.name(),    // 4
            clrCode.name(),        // 5
            clrText.name(),        // 6
            clrHover.name(),       // 7
            qsSelBg                // 8
        ));

        // placeholder
        if (m_pSearchEdit)
        {
            QPalette pal = m_pSearchEdit->palette();
            pal.setColor(QPalette::PlaceholderText, clrPlaceholder);
            m_pSearchEdit->setPalette(pal);
        }

        m_clrContract = clrCode;
        m_clrFunction = clrFunction;
        m_clrSeparator = clrBg;  // 分隔行用背景色, 形成留白
        m_clrText = clrText;
        m_clrCode = clrCode;
        m_clrName = clrName;
        m_clrMarket = clrMarket;
    }

    void CGlobalSearchDialog::clearResults()
    {
        if (m_pResultTable)
            m_pResultTable->setRowCount(0);
    }

    void CGlobalSearchDialog::buildPinyinCache()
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

    void CGlobalSearchDialog::performSearch(const QString& qsText)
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

        // ── 合约搜索 (使用缓存, 不再每次重算拼音) ──
        for (const SearchInstrumentCache& item : m_instrumentCache)
        {
            if (nContractCount >= sc_nMaxContracts)
                break;

            bool bMatch = item.code.contains(qsLower, Qt::CaseInsensitive)
                       || item.name.contains(qsText, Qt::CaseInsensitive)
                       || item.pinyin.contains(qsLower, Qt::CaseInsensitive);
            if (!bMatch)
                continue;

            r_int32 nRow = m_pResultTable->rowCount();
            m_pResultTable->insertRow(nRow);

            QTableWidgetItem* pTypeItem = new QTableWidgetItem(QStringLiteral("合约"));
            pTypeItem->setForeground(m_clrContract);
            pTypeItem->setData(Qt::UserRole, RT_CONTRACT);
            pTypeItem->setData(Qt::UserRole + 1, static_cast<qulonglong>(item.key));
            m_pResultTable->setItem(nRow, COL_TYPE, pTypeItem);

            QTableWidgetItem* pNameItem = new QTableWidgetItem(item.name);
            pNameItem->setForeground(m_clrName);
            m_pResultTable->setItem(nRow, COL_NAME, pNameItem);

            QTableWidgetItem* pCodeItem = new QTableWidgetItem(item.code);
            pCodeItem->setForeground(m_clrCode);
            m_pResultTable->setItem(nRow, COL_CODE, pCodeItem);

            QTableWidgetItem* pMarketItem = new QTableWidgetItem(item.exchange);
            pMarketItem->setForeground(m_clrMarket);
            m_pResultTable->setItem(nRow, COL_MARKET, pMarketItem);

            ++nContractCount;
        }

        // ── 功能搜索 ──
        for (r_int32 i = 0; i < sc_nFunctionCount; ++i)
        {
            if (nFunctionCount >= sc_nMaxFunctions)
                break;

            QString qsFuncName = QString::fromUtf8(sc_functions[i].szName);
            QString qsFuncPinyin = getPinyinInitials(qsFuncName);

            bool bMatch = qsFuncName.contains(qsText, Qt::CaseInsensitive)
                       || qsFuncPinyin.contains(qsLower, Qt::CaseInsensitive);
            if (!bMatch)
                continue;

            if (nFunctionCount == 0 && nContractCount > 0)
            {
                r_int32 nSepRow = m_pResultTable->rowCount();
                m_pResultTable->insertRow(nSepRow);
                m_pResultTable->setSpan(nSepRow, 0, 1, COL_COUNT);
                QTableWidgetItem* pSepItem = new QTableWidgetItem();
                pSepItem->setFlags(Qt::NoItemFlags);
                pSepItem->setData(Qt::UserRole, RT_SEPARATOR);
                pSepItem->setBackground(m_clrSeparator);
                m_pResultTable->setItem(nSepRow, 0, pSepItem);
                m_pResultTable->setRowHeight(nSepRow, 20);  // 留白间隔
            }

            r_int32 nRow = m_pResultTable->rowCount();
            m_pResultTable->insertRow(nRow);

            QTableWidgetItem* pTypeItem = new QTableWidgetItem(QStringLiteral("功能"));
            pTypeItem->setForeground(m_clrFunction);
            pTypeItem->setData(Qt::UserRole, RT_FUNCTION);
            pTypeItem->setData(Qt::UserRole + 1, sc_functions[i].nMenuID);
            m_pResultTable->setItem(nRow, COL_TYPE, pTypeItem);

            QTableWidgetItem* pNameItem = new QTableWidgetItem(qsFuncName);
            pNameItem->setForeground(m_clrName);
            m_pResultTable->setItem(nRow, COL_NAME, pNameItem);

            m_pResultTable->setItem(nRow, COL_CODE, new QTableWidgetItem(""));
            m_pResultTable->setItem(nRow, COL_MARKET, new QTableWidgetItem(""));

            ++nFunctionCount;
        }

        // 默认选中第一行 (跳过分隔线)
        for (r_int32 i = 0; i < m_pResultTable->rowCount(); ++i)
        {
            QTableWidgetItem* pItem = m_pResultTable->item(i, 0);
            if (pItem && pItem->data(Qt::UserRole).toInt() != RT_SEPARATOR)
            {
                m_pResultTable->selectRow(i);
                m_pResultTable->setCurrentCell(i, 0);
                break;
            }
        }
    }

    void CGlobalSearchDialog::activateCurrentRow()
    {
        if (!m_pResultTable)
        {
            reject();
            return;
        }

        r_int32 nRow = m_pResultTable->currentRow();
        if (nRow < 0)
        {
            reject();
            return;
        }

        QTableWidgetItem* pItem = m_pResultTable->item(nRow, COL_TYPE);
        if (!pItem)
        {
            reject();
            return;
        }

        r_int32 nType = pItem->data(Qt::UserRole).toInt();
        if (nType == RT_CONTRACT)
        {
            m_bContractSelected = true;
            m_uSelectedStockKey = pItem->data(Qt::UserRole + 1).toULongLong();
            accept();
        }
        else if (nType == RT_FUNCTION)
        {
            m_bContractSelected = false;
            m_nSelectedMenuID = pItem->data(Qt::UserRole + 1).toInt();
            accept();
        }
        else
        {
            reject();
        }
    }

}
