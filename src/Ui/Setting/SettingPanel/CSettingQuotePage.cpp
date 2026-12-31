#include "CSettingQuotePage.h"
#include <Env/CUserSettings.h>
#include <QWidget/BaseWidget/CCheckBox.h>
#include <QWidget/BaseWidget/CComboBox.h>
#include <QWidget/BaseWidget/CLineEdit.h>
#include <QWidget/BaseWidget/CSpinBox.h>

namespace tkc
{
    // 刷新间隔配置键
    static const QString kSecQuote      = "quote";
    static const QString kKeyRefreshMs  = "refreshIntervalMs";

    CSettingQuotePage::CSettingQuotePage(QWidget* parent)
        : CSettingPageBase("setting_page_quote", "行情设置", parent)
    {
        // 行情服务器地址请在状态栏行情源设置中配置

        // ── 行情显示设置 ────────────────────────────────────────────

        // 数据刷新间隔: QSpinBox (最小1秒, 最大60秒, 默认3秒)
        tkb::CSpinBox* pRefreshSpin = new tkb::CSpinBox(this);
        pRefreshSpin->setMinimum(1);
        pRefreshSpin->setMaximum(60);
        pRefreshSpin->setSuffix(" 秒");
        pRefreshSpin->setFixedWidth(160);

        // 从 CUserSettings 加载当前值 (毫秒 → 秒)
        r_int32 nCurSec = tksc::CUserSettings::instance()->getInt(kSecQuote, kKeyRefreshMs, 3000) / 1000;
        pRefreshSpin->setValue(nCurSec);

        // 值变更 → 持久化 + 触发 settingChanged 信号 (实时生效)
        connect(pRefreshSpin, QOverload<r_int32>::of(&tkb::CSpinBox::valueChanged), this,
            [this](r_int32 nSec)
            {
                tksc::CUserSettings::instance()->setInt(kSecQuote, kKeyRefreshMs, nSec * 1000);
                tksc::CUserSettings::instance()->save();
            });

        addRow("数据刷新间隔", pRefreshSpin);

        tkb::CComboBox* pMarket = new tkb::CComboBox(302, this);
        pMarket->addItems({ "上海 A 股", "深圳 A 股", "全部 A 股" });
        pMarket->setViewWidth(160);
        addRow("默认市场", pMarket);

        addRow("显示板块信息", new tkb::CCheckBox(303, this));
        addRow("盘前盘后提醒", new tkb::CCheckBox(304, this));

        addSpacing(1);
    }
}
