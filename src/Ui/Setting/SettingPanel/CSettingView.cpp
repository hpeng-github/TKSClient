/**
 *  @file    CSettingView.cpp
 *  @brief   设置页面 QML 视图实现
 *  @author  hxp
 *  @since   2026-12-21
 *
 *  重构说明（2026-12-21）：
 *    - 由 CWidget 自绘改为 QML 声明式渲染
 *    - 6 个页面数据通过 CSettingModel 暴露到 QML context
 *    - 行控件值变更由 QML → settingModel.onRowValueChanged → C++ 处理
 *    - 行情页刷新间隔实时写入 CUserSettings
 */

#include "CSettingView.h"
#include <Env/CUserSettings.h>

using namespace tkb;

namespace tkc
{
    // 行情刷新间隔配置键
    static const QString kSecQuote     = "quote";
    static const QString kKeyRefreshMs = "refreshIntervalMs";

    /************************************************************************/
    /* class CSettingModel                                                  */
    /************************************************************************/
    CSettingModel::CSettingModel(ESettingPageType ePage, QObject* pParent)
        : QObject(pParent)
        , m_ePage(ePage)
    {
        buildPage();
    }

    CSettingModel::~CSettingModel()
    {
    }

    /************************************************************************/
    /* QML 属性                                                             */
    /************************************************************************/
    QString CSettingModel::pageTitle() const
    {
        return m_qsTitle;
    }

    QVariantList CSettingModel::rows() const
    {
        QVariantList vList;
        for (r_int32 nIndex = 0; nIndex < m_vRows.size(); ++nIndex)
        {
            const SRow& row = m_vRows[nIndex];
            QVariantMap map;
            map[QStringLiteral("type")]       = row.qsType;
            map[QStringLiteral("label")]      = row.qsLabel;
            map[QStringLiteral("value")]      = row.vValue;
            map[QStringLiteral("options")]    = QVariant::fromValue(row.vOptions);
            map[QStringLiteral("controlId")]  = row.nControlId;
            map[QStringLiteral("min")]        = row.nMin;
            map[QStringLiteral("max")]        = row.nMax;
            map[QStringLiteral("suffix")]     = row.qsSuffix;
            vList.append(map);
        }
        return vList;
    }

    bool CSettingModel::isAboutPage() const
    {
        return m_ePage == SETTING_PAGE_ABOUT;
    }

    /************************************************************************/
    /* 外部接口                                                             */
    /************************************************************************/
    void CSettingModel::setPageType(ESettingPageType ePage)
    {
        if (m_ePage == ePage)
            return;
        m_ePage = ePage;
        buildPage();
        emit pageChanged();
    }

    void CSettingModel::applySettings()
    {
        // 目前各页面值变更已实时处理（如刷新间隔），暂存即实时
        // 若后续引入延迟应用机制，可在此统一写入 CUserSettings
    }

    void CSettingModel::reloadStaging()
    {
        // 行情页：重新从 CUserSettings 加载刷新间隔
        if (m_ePage == SETTING_PAGE_QUOTE && !m_vRows.isEmpty())
        {
            r_int32 nCurSec = tksc::CUserSettings::instance()->getInt(kSecQuote, kKeyRefreshMs, 3000) / 1000;
            if (nCurSec < 1) nCurSec = 1;
            if (nCurSec > 60) nCurSec = 60;
            m_vRows[0].vValue = nCurSec;
            emit pageChanged();
        }
    }

    /************************************************************************/
    /* QML 可调用                                                           */
    /************************************************************************/
    void CSettingModel::onRowValueChanged(int nRow, const QVariant& value)
    {
        if (nRow < 0 || nRow >= m_vRows.size())
            return;

        m_vRows[nRow].vValue = value;

        // 行情页刷新间隔 → 实时持久化
        if (m_ePage == SETTING_PAGE_QUOTE && nRow == 0)
        {
            r_int32 nSec = value.toInt();
            if (nSec < 1) nSec = 1;
            if (nSec > 60) nSec = 60;
            tksc::CUserSettings::instance()->setInt(kSecQuote, kKeyRefreshMs, nSec * 1000);
            tksc::CUserSettings::instance()->save();
        }

        // 更新 QML 端值
        emit pageChanged();
    }

    /************************************************************************/
    /* 页面构建                                                             */
    /************************************************************************/
    void CSettingModel::buildPage()
    {
        m_vRows.clear();
        m_qsTitle.clear();

        switch (m_ePage)
        {
        case SETTING_PAGE_GENERAL:    buildGeneralPage();    break;
        case SETTING_PAGE_APPEARANCE: buildAppearancePage(); break;
        case SETTING_PAGE_QUOTE:      buildQuotePage();      break;
        case SETTING_PAGE_TRADE:      buildTradePage();      break;
        case SETTING_PAGE_SHORTCUT:   buildShortcutPage();   break;
        case SETTING_PAGE_ABOUT:      buildAboutPage();      break;
        }
    }

    void CSettingModel::buildGeneralPage()
    {
        m_qsTitle = QStringLiteral("通用设置");

        m_vRows.append(SRow{ QStringLiteral("checkbox"), QStringLiteral("启动时打开上次页面"), false, {}, 101, 0, 0, {} });
        m_vRows.append(SRow{ QStringLiteral("checkbox"), QStringLiteral("关闭时最小化到托盘"), false, {}, 102, 0, 0, {} });
        m_vRows.append(SRow{ QStringLiteral("checkbox"), QStringLiteral("自动检查更新"),       false, {}, 103, 0, 0, {} });
        m_vRows.append(SRow{ QStringLiteral("combobox"), QStringLiteral("界面语言"), 0,
            { QStringLiteral("简体中文"), QStringLiteral("English") }, 104, 0, 0, {} });
    }

    void CSettingModel::buildAppearancePage()
    {
        m_qsTitle = QStringLiteral("外观设置");

        m_vRows.append(SRow{ QStringLiteral("combobox"), QStringLiteral("主题模式"), 0,
            { QStringLiteral("浅色"), QStringLiteral("深色"), QStringLiteral("跟随系统") }, 201, 0, 0, {} });
        m_vRows.append(SRow{ QStringLiteral("combobox"), QStringLiteral("字体大小"), 1,
            { QStringLiteral("小"), QStringLiteral("中"), QStringLiteral("大") }, 202, 0, 0, {} });
        m_vRows.append(SRow{ QStringLiteral("combobox"), QStringLiteral("涨跌色方案"), 0,
            { QStringLiteral("红涨绿跌 (A股)"), QStringLiteral("绿涨红跌 (美股)") }, 203, 0, 0, {} });
        m_vRows.append(SRow{ QStringLiteral("checkbox"), QStringLiteral("显示 K 线网格线"), false, {}, 204, 0, 0, {} });
    }

    void CSettingModel::buildQuotePage()
    {
        m_qsTitle = QStringLiteral("行情设置");

        // 数据刷新间隔: 从 CUserSettings 加载当前值 (毫秒 → 秒)
        r_int32 nCurSec = tksc::CUserSettings::instance()->getInt(kSecQuote, kKeyRefreshMs, 3000) / 1000;
        if (nCurSec < 1) nCurSec = 1;
        if (nCurSec > 60) nCurSec = 60;

        m_vRows.append(SRow{ QStringLiteral("spinbox"), QStringLiteral("数据刷新间隔"), nCurSec, {}, 301, 1, 60, QStringLiteral(" 秒") });
        m_vRows.append(SRow{ QStringLiteral("combobox"), QStringLiteral("默认市场"), 0,
            { QStringLiteral("上海 A 股"), QStringLiteral("深圳 A 股"), QStringLiteral("全部 A 股") }, 302, 0, 0, {} });
        m_vRows.append(SRow{ QStringLiteral("checkbox"), QStringLiteral("显示板块信息"), false, {}, 303, 0, 0, {} });
        m_vRows.append(SRow{ QStringLiteral("checkbox"), QStringLiteral("盘前盘后提醒"), false, {}, 304, 0, 0, {} });
    }

    void CSettingModel::buildTradePage()
    {
        m_qsTitle = QStringLiteral("交易设置");

        m_vRows.append(SRow{ QStringLiteral("checkbox"), QStringLiteral("委托前确认"), false, {}, 401, 0, 0, {} });
        m_vRows.append(SRow{ QStringLiteral("checkbox"), QStringLiteral("风险提示"),   false, {}, 402, 0, 0, {} });
        m_vRows.append(SRow{ QStringLiteral("combobox"), QStringLiteral("委托超时"), 0,
            { QStringLiteral("30 秒"), QStringLiteral("60 秒"), QStringLiteral("120 秒") }, 403, 0, 0, {} });
        m_vRows.append(SRow{ QStringLiteral("checkbox"), QStringLiteral("自动撤单"),   false, {}, 404, 0, 0, {} });
    }

    void CSettingModel::buildShortcutPage()
    {
        m_qsTitle = QStringLiteral("快捷键");

        m_vRows.append(SRow{ QStringLiteral("label"), QStringLiteral("切换到行情"), QStringLiteral("Ctrl + Q"), {}, 0, 0, 0, {} });
        m_vRows.append(SRow{ QStringLiteral("label"), QStringLiteral("切换到交易"), QStringLiteral("Ctrl + T"), {}, 0, 0, 0, {} });
        m_vRows.append(SRow{ QStringLiteral("label"), QStringLiteral("切换到首页"), QStringLiteral("Ctrl + H"), {}, 0, 0, 0, {} });
        m_vRows.append(SRow{ QStringLiteral("label"), QStringLiteral("搜索"),       QStringLiteral("Ctrl + F"), {}, 0, 0, 0, {} });
    }

    void CSettingModel::buildAboutPage()
    {
        m_qsTitle = QStringLiteral("关于");

        m_vRows.append(SRow{ QStringLiteral("card"), QStringLiteral("TradeKScope"), QStringLiteral("版本: 1.0.0"), {}, 0, 0, 0, {} });
    }

    /************************************************************************/
    /* class CSettingView                                                   */
    /************************************************************************/
    CSettingView::CSettingView(ESettingPageType ePage, QWidget* pParent)
        : CQmlWidget(pParent)
        , m_pSettingModel(nullptr)
    {
        setObjectName(QStringLiteral("setting_view_") + QString::number((int)ePage));

        m_pSettingModel = new CSettingModel(ePage, this);

        loadQml();
    }

    CSettingView::~CSettingView()
    {
    }

    QUrl CSettingView::qmlSource() const
    {
        return QUrl(QStringLiteral("qrc:/setting/qml/SettingView.qml"));
    }

    void CSettingView::registerContext(QQmlContext* ctx)
    {
        ctx->setContextProperty(QStringLiteral("settingModel"), m_pSettingModel);
    }

    void CSettingView::applySettings()
    {
        if (m_pSettingModel)
            m_pSettingModel->applySettings();
    }

    void CSettingView::reloadStaging()
    {
        if (m_pSettingModel)
            m_pSettingModel->reloadStaging();
    }

} // namespace tkc
