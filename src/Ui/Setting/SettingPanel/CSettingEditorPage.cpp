#include "CSettingEditorPage.h"
#include <Ui/Strategy/StrategyPanel/CCodeEditor.h>
#include <Ui/Strategy/StrategyPanel/CPythonHighlighter.h>
#include <UiResource/CCodeColorScheme.h>
#include <Env/CUserSettings.h>
#include <UiResource/CThemeManager.h>
#include <UiResource/CThemeDef.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/BaseWidget/CComboBox.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/CustomWidget/CColorPickerPopup.h>

#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/BaseWidget/CListWidget.h>
#include <QWidget/BaseWidget/CListWidgetItem.h>
#include <functional>

namespace tkc
{
    static const QString kSecEditor      = "strategy/editor";
    static const QString kKeyColorScheme = "colorScheme";
    static const QString kKeyFontFamily  = "fontFamily";
    static const QString kKeyFontSize    = "fontSize";

    // ── 多套预览代码 (精简完整, 覆盖所有语法元素) ──
    struct PreviewSample { const char* label; const char* code; };
    static const PreviewSample kPreviewSamples[] = {
        {
            "Python",
            "# 策略示例\n"
            "import tks\n"
            "from datetime import datetime\n"
            "\n"
            "MAX_POS = 10  # 最大持仓\n"
            "RATIO = 0.618\n"
            "\n"
            "class MAStrategy(Strategy):\n"
            "    \"\"\"双均线交叉策略\"\"\"\n"
            "    def __init__(self, fast=5, slow=20):\n"
            "        self.fast = fast\n"
            "        self.slow = slow\n"
            "\n"
            "    def on_bar(self, bar):\n"
            "        price = bar.close\n"
            "        if price > 0 and price < MAX_POS:\n"
            "            return True\n"
            "        elif not price:\n"
            "            return False\n"
            "        return None\n"
            "\n"
            "    def calc(self, values):\n"
            "        total = sum(values)\n"
            "        if not total or len(values) == 0:\n"
            "            return 0\n"
            "        return round(total / len(values), 4)\n"
            "\n"
            "    def run(self, bars):\n"
            "        try:\n"
            "            for bar in bars:\n"
            "                with tks.context(bar) as ctx:\n"
            "                    yield self.on_bar(bar)\n"
            "        except Exception:\n"
            "            raise\n"
            "\n"
            "ma = MAStrategy(5, 20)\n"
            "print(f\"上限: {MAX_POS}, 比例: {RATIO}\")\n"
        },
        {
            "JavaScript",
            "// 策略示例\n"
            "import { Client } from 'tks';\n"
            "\n"
            "const MAX_POS = 10;\n"
            "const RATIO = 0.618;\n"
            "\n"
            "class MAStrategy extends Strategy {\n"
            "    constructor(fast = 5, slow = 20) {\n"
            "        super();\n"
            "        this.fast = fast;\n"
            "        this.slow = slow;\n"
            "    }\n"
            "\n"
            "    onBar(bar) {\n"
            "        const price = bar.close;\n"
            "        if (price > 0 && price < MAX_POS) {\n"
            "            return true;\n"
            "        } else if (!price) {\n"
            "            return false;\n"
            "        }\n"
            "        return null;\n"
            "    }\n"
            "\n"
            "    calc(values) {\n"
            "        const total = values.reduce((a, b) => a + b, 0);\n"
            "        if (!total || values.length === 0) return 0;\n"
            "        return Math.round(total / values.length, 4);\n"
            "    }\n"
            "\n"
            "    *run(bars) {\n"
            "        try {\n"
            "            for (const bar of bars) {\n"
            "                yield this.onBar(bar);\n"
            "            }\n"
            "        } catch (e) {\n"
            "            throw e;\n"
            "        }\n"
            "    }\n"
            "}\n"
            "\n"
            "const ma = new MAStrategy(5, 20);\n"
            "console.log(`上限: ${MAX_POS}, 比例: ${RATIO}`);\n"
        },
        {
            "JSON",
            "{\n"
            "    \"name\": \"MAStrategy\",\n"
            "    \"params\": {\n"
            "        \"fast\": 5,\n"
            "        \"slow\": 20,\n"
            "        \"ratio\": 0.618\n"
            "    },\n"
            "    \"symbols\": [\"IF2401\", \"IC2401\", \"IH2401\"],\n"
            "    \"maxPositions\": 10,\n"
            "    \"enabled\": true,\n"
            "    \"description\": \"双均线交叉策略\"\n"
            "}\n"
        },
    };
    static constexpr r_int32 kPreviewCount = sizeof(kPreviewSamples) / sizeof(kPreviewSamples[0]);

    // ── 语法元素提示 (与 syntaxElementKeys 顺序一致) ──
    static const char* kElementHints[] = {
        "def, class, import, if, for, return, ...",
        "print, len, range, True, False, None",
        "# 注释内容",
        "10, 0.618, 42",
        "def 后的函数名",
        "\"text\", '''docstring'''"
    };

    // ── 辅助: 颜色 key → SCodeColors 成员的映射 ──
    static QColor fgColorByKey(const SCodeColors& c, const QString& key)
    {
        if (key == "editorBg")      return c.editorBg;
        if (key == "editorText")    return c.editorText;
        if (key == "selectionBg")   return c.selectionBg;
        if (key == "lineNumberBg")  return c.lineNumberBg;
        if (key == "lineNumberFg")  return c.lineNumberFg;
        if (key == "lineNumberCur") return c.lineNumberCur;
        if (key == "currentLine")   return c.currentLine;
        if (key == "keyword")       return c.keyword;
        if (key == "builtin")       return c.builtin;
        if (key == "comment")       return c.comment;
        if (key == "number")        return c.number;
        if (key == "funcName")      return c.funcName;
        if (key == "string")        return c.string;
        return QColor();
    }

    // ── 颜色按钮样式 ──
    static QString colorBtnStyle(const QColor& c)
    {
        if (c.isValid())
            return QString("QPushButton { background: %1; border: 1px solid %2; border-radius: 3px; }")
                .arg(c.name(), TK_CLR(tkb::CLR_BasicBorder).name());
        return QString("QPushButton { background: %1; border: 1px solid %2; border-radius: 3px; }")
            .arg(TK_CLR(tkb::CLR_BasicBase).name(), TK_CLR(tkb::CLR_BasicBorder).name());
    }

    // ── 切换按钮 (B/I/U) 样式 ── 选中时用浅色主色调, 非深色
    static QString toggleBtnStyle(bool checked)
    {
        QColor primary = TK_CLR(tkb::CLR_PrimaryNormal);
        QString rgb = QString("%1,%2,%3").arg(primary.red()).arg(primary.green()).arg(primary.blue());
        if (checked)
            return QString("QPushButton { background: rgba(%1,31); color: rgba(%1,230);"
                           " border: 1px solid rgba(%1,102); border-radius: 4px;"
                           " font-weight: bold; min-width: 32px; min-height: 26px; }")
                .arg(rgb);
        return QString("QPushButton { background: %1; color: %2; border: 1px solid %3; border-radius: 4px;"
                       " font-weight: bold; min-width: 32px; min-height: 26px; }")
            .arg(TK_CLR(tkb::CLR_BasicBase).name(),
                 TK_CLR(tkb::CLR_TXT_Normal).name(),
                 TK_CLR(tkb::CLR_BasicBorder).name());
    }

    // ══════════════════════════════════════════════════════════════
    //  构造
    // ══════════════════════════════════════════════════════════════

    CSettingEditorPage::CSettingEditorPage(QWidget* parent)
        : CSettingPageBase("setting_editor_page", QStringLiteral("编辑器设置"), parent)
        , m_pLangCombo(nullptr)
        , m_pSchemeCombo(nullptr)
        , m_pRestoreBtn(nullptr)
        , m_pFontCombo(nullptr)
        , m_pSizeCombo(nullptr)
        , m_pElementList(nullptr)
        , m_pElementNameLabel(nullptr)
        , m_pElementHintLabel(nullptr)
        , m_pBoldBtn(nullptr)
        , m_pItalicBtn(nullptr)
        , m_pUnderlineBtn(nullptr)
        , m_pFgColorBtn(nullptr)
        , m_pBgColorBtn(nullptr)
        , m_pPreview(nullptr)
        , m_pPreviewHL(nullptr)
        , m_pColorPopup(nullptr)
        , m_bEditingBg(false)
    {
        m_staging = tksc::CUserSettings::instance()->getSection(kSecEditor);

        // ── 适用语言 ──
        m_pLangCombo = new tkb::CComboBox(301, m_pLayout);
        m_pLangCombo->setViewWidth(200);
        m_pLangCombo->resize(200, 30);
        for (r_int32 i = 0; i < kPreviewCount; ++i)
            m_pLangCombo->addItem(QString::fromUtf8(kPreviewSamples[i].label));
        m_pLangCombo->setCurrentIndex(0);
        addRow(QStringLiteral("适用语言"), m_pLangCombo);

        // ── 配色方案 + 恢复默认 ──
        m_pSchemeCombo = new tkb::CComboBox(302, m_pLayout);
        m_pSchemeCombo->setViewWidth(200);
        m_pSchemeCombo->resize(200, 30);
        {
            QStringList schemeNames = CCodeColorScheme::names();
            QStringList schemeLabels = CCodeColorScheme::labels();
            for (r_int32 i = 0; i < schemeNames.size(); ++i)
                m_pSchemeCombo->addItem(schemeLabels[i], schemeNames[i]);
            QString curScheme = stagingGet(kKeyColorScheme, QStringLiteral("auto"));
            r_int32 idx = schemeNames.indexOf(curScheme);
            m_pSchemeCombo->setCurrentIndex(idx >= 0 ? idx : 0);
        }

        m_pRestoreBtn = new tkb::CPushButton(0, m_pLayout);
        m_pRestoreBtn->setText(QStringLiteral("恢复默认"));
        m_pRestoreBtn->setCursor(Qt::PointingHandCursor);
        m_pRestoreBtn->setFixedHeight(28);
        m_pRestoreBtn->resize(80, 28);
        m_pRestoreBtn->setStyleSheet(QString(
            "QPushButton { background: %1; color: %2; border: 1px solid %3;"
            " border-radius: 4px; padding: 0 10px; font-size: 12px; }"
            "QPushButton:hover { border-color: %4; color: %4; }")
            .arg(TK_CLR(tkb::CLR_BasicBase).name(),
                 TK_CLR(tkb::CLR_TXT_Normal).name(),
                 TK_CLR(tkb::CLR_BasicBorder).name(),
                 TK_CLR(tkb::CLR_PrimaryNormal).name()));

        addRow(QStringLiteral("配色方案"), QList<QWidget*>{m_pSchemeCombo, m_pRestoreBtn});

        // ── 下方: 左预览 + 右自定义配置 (占满剩余空间) ──
        m_pLayout->addFixedSpace(8);
        buildSplitArea();

        // ════ 信号连接 ════
        connect(m_pLangCombo, QOverload<r_int32>::of(&tkb::CComboBox::currentIndexChanged), this, &CSettingEditorPage::onLanguageChanged);
        connect(m_pSchemeCombo, QOverload<r_int32>::of(&tkb::CComboBox::currentIndexChanged), this, &CSettingEditorPage::onSchemeChanged);
        connect(m_pRestoreBtn, &tkb::CPushButton::clicked, this, &CSettingEditorPage::onRestoreDefault);

        // 初始状态
        updateStyleControls();
        updateColorButtons();
        updatePreview();
    }

    CSettingEditorPage::~CSettingEditorPage() {}

    // ══════════════════════════════════════════════════════════════
    //  下方分栏: 左侧预览 + 右侧自定义配置 (占满剩余空间)
    // ══════════════════════════════════════════════════════════════

    void CSettingEditorPage::buildSplitArea()
    {
        // ── 容器 (stretch — 填充页面剩余高度) ──
        tkb::CWidget* pContainer = new tkb::CWidget("split_area", m_pLayout);
        pContainer->setBackgroundColor(tkb::CLR_BasicBase);
        pContainer->setRadius(6);
        pContainer->resize(100, 400);

        tkb::CWidgetList* pHL = new tkb::CWidgetList(Qt::Horizontal, pContainer);
        pHL->setSpacing(0);
        pHL->setMargin(0, 0, 0, 0);

        // ════ 左侧: 预览编辑器 (stretch) ════
        m_pPreview = new CCodeEditor(pContainer);
        m_pPreview->setReadOnly(true);
        m_pPreview->setPlainText(QString::fromUtf8(kPreviewSamples[0].code));
        m_pPreviewHL = new CPythonHighlighter(m_pPreview->document());
        pHL->addStretchWidget(m_pPreview, 1, tkb::WAC_FILL);

        // 竖直分隔线
        tkb::CWidget* pSep = new tkb::CWidget("split_sep", pContainer);
        pSep->setFixedWidth(1);
        pSep->setBackgroundColor(tkb::CLR_BasicBorder);
        pSep->resize(1, 100);
        pHL->addFixedWidget(pSep, tkb::WAC_FILL);

        // ════ 右侧: 自定义配置面板 (固定宽度 360px) ════
        tkb::CWidget* pRight = new tkb::CWidget("config_panel", pContainer);
        pRight->setFixedWidth(400);
        pRight->resize(400, 100);

        tkb::CWidgetList* pRightVL = new tkb::CWidgetList(Qt::Vertical, pRight);
        pRightVL->setSpacing(0);
        pRightVL->setMargin(12, 12, 12, 12);

        // ── 字体行 ──
        {
            tkb::CWidgetList* pFontRow = new tkb::CWidgetList(Qt::Horizontal, pRight);
            pFontRow->setSpacing(6);
            pFontRow->setMargin(0, 0, 0, 0);

            tkb::CLabel* pFontLbl = new tkb::CLabel(QStringLiteral("字体"), pRight);
            QFont lblFont = pFontLbl->font(); lblFont.setPointSize(10);
            pFontLbl->setFont(lblFont);
            pFontLbl->resize(30, 30);
            pFontRow->addFixedWidget(pFontLbl, tkb::WAC_MIDDLE);

            m_pFontCombo = new tkb::CComboBox(303, pRight);
            m_pFontCombo->setViewWidth(200);
            m_pFontCombo->setFixedWidth(180);
            m_pFontCombo->resize(180, 30);
            {
                QFontDatabase db;
                QString curFont = stagingGet(kKeyFontFamily, QStringLiteral("Consolas"));
                r_int32 curIdx = 0;
                const QStringList families = db.families();
                for (r_int32 i = 0; i < families.size(); ++i)
                {
                    const QString& fam = families[i];
                    if (QFontInfo(QFont(fam)).fixedPitch())
                    {
                        m_pFontCombo->addItem(fam);
                        if (fam == curFont) curIdx = m_pFontCombo->count() - 1;
                    }
                }
                m_pFontCombo->setCurrentIndex(curIdx);
            }
            pFontRow->addFixedWidget(m_pFontCombo, tkb::WAC_MIDDLE);

            tkb::CLabel* pSizeLbl = new tkb::CLabel(QStringLiteral("字号"), pRight);
            pSizeLbl->setFont(lblFont);
            pSizeLbl->resize(24, 30);
            pFontRow->addFixedWidget(pSizeLbl, tkb::WAC_MIDDLE);

            m_pSizeCombo = new tkb::CComboBox(304, pRight);
            m_pSizeCombo->setViewWidth(70);
            m_pSizeCombo->setFixedWidth(72);
            m_pSizeCombo->resize(72, 30);
            {
                r_int32 curSize = stagingGet(kKeyFontSize, "10").toInt();
                r_int32 curIdx = 0;
                for (r_int32 s = 8; s <= 24; ++s)
                {
                    m_pSizeCombo->addItem(QString::number(s));
                    if (s == curSize) curIdx = m_pSizeCombo->count() - 1;
                }
                m_pSizeCombo->setCurrentIndex(curIdx);
            }
            pFontRow->addFixedWidget(m_pSizeCombo, tkb::WAC_MIDDLE);
            pFontRow->addStretchSpace(1);
            pFontRow->resize(100, 30);
            pRightVL->addFixedWidget(pFontRow, tkb::WAC_FILL);
            pRightVL->addFixedSpace(8);

            connect(m_pFontCombo, QOverload<r_int32>::of(&tkb::CComboBox::currentIndexChanged), this, &CSettingEditorPage::onFontChanged);
            connect(m_pSizeCombo, QOverload<r_int32>::of(&tkb::CComboBox::currentIndexChanged), this, &CSettingEditorPage::onFontChanged);
        }

        // ── 元素面板 (stretch — 填充右侧剩余高度) ──
        {
            tkb::CWidget* pPanel = new tkb::CWidget("element_panel", pRight);
            pPanel->resize(100, 200);

            tkb::CWidgetList* pElemHL = new tkb::CWidgetList(Qt::Horizontal, pPanel);
            pElemHL->setSpacing(0);
            pElemHL->setMargin(0, 0, 0, 0);

            // 左: 语法元素列表 (VS 风格)
            m_pElementList = new tkb::CListWidget(pPanel);
            m_pElementList->setFixedWidth(120);
            m_pElementList->resize(120, 200);
            QStringList elemLabels = CCodeColorScheme::syntaxElementLabels();
            for (const QString& label : elemLabels)
            {
                tkb::CListWidgetItem* item = new tkb::CListWidgetItem(label, m_pElementList);
                item->setSizeHint(QSize(120, 28));
            }
            m_pElementList->setCurrentRow(0);
            {
                QColor primary = TK_CLR(tkb::CLR_PrimaryNormal);
                QString rgb = QString("%1,%2,%3").arg(primary.red()).arg(primary.green()).arg(primary.blue());
                m_pElementList->setStyleSheet(QString(
                    "QListWidget { background: transparent; border: none;"
                    " color: %1; font-size: 12px; outline: none; }"
                    "QListWidget::item { padding: 4px 8px; border: none;"
                    " border-left: 2px solid transparent; }"
                    "QListWidget::item:selected { background: rgba(%2,31);"
                    " border-left: 2px solid rgba(%2,180); color: %1; }"
                    "QListWidget::item:hover { background: %3; }")
                    .arg(TK_CLR(tkb::CLR_TXT_Normal).name(),
                         rgb,
                         TK_CLR(tkb::CLR_BasicHover).name()));
            }
            pElemHL->addFixedWidget(m_pElementList, tkb::WAC_FILL);
            pElemHL->addFixedSpace(6);

            // 右: 样式配置
            tkb::CWidget* pStyle = new tkb::CWidget("style_panel", pPanel);
            pStyle->setBackgroundColor(tkb::CLR_BasicBase);
            pStyle->setRadius(4);
            pStyle->resize(100, 200);

            tkb::CWidgetList* pStyleVL = new tkb::CWidgetList(Qt::Vertical, pStyle);
            pStyleVL->setSpacing(0);
            pStyleVL->setMargin(10, 10, 10, 10);

            // 元素名称
            m_pElementNameLabel = new tkb::CLabel(QStringLiteral("关键字"), pStyle);
            QFont nameFont = m_pElementNameLabel->font();
            nameFont.setPointSize(11); nameFont.setBold(true);
            m_pElementNameLabel->setFont(nameFont);
            m_pElementNameLabel->resize(200, 22);
            pStyleVL->addFixedWidget(m_pElementNameLabel, tkb::WAC_FORWARD);

            // 元素提示 (显示该元素覆盖的语法示例)
            m_pElementHintLabel = new tkb::CLabel(
                QString::fromUtf8(kElementHints[0]), pStyle);
            QFont hintFont = m_pElementHintLabel->font();
            hintFont.setPointSize(9);
            m_pElementHintLabel->setFont(hintFont);
            m_pElementHintLabel->resize(200, 18);
            pStyleVL->addFixedWidget(m_pElementHintLabel, tkb::WAC_FORWARD);
            pStyleVL->addFixedSpace(10);

            // B / I / U
            tkb::CWidgetList* pToggleRow = new tkb::CWidgetList(Qt::Horizontal, pStyle);
            pToggleRow->setSpacing(6);
            pToggleRow->setMargin(0, 0, 0, 0);

            m_pBoldBtn = new tkb::CPushButton(0, pStyle);
            m_pBoldBtn->setText(QStringLiteral("B"));
            m_pBoldBtn->setCheckable(true);
            m_pBoldBtn->setCursor(Qt::PointingHandCursor);
            m_pBoldBtn->resize(32, 26);
            pToggleRow->addFixedWidget(m_pBoldBtn, tkb::WAC_FORWARD);

            m_pItalicBtn = new tkb::CPushButton(0, pStyle);
            m_pItalicBtn->setText(QStringLiteral("I"));
            m_pItalicBtn->setCheckable(true);
            m_pItalicBtn->setCursor(Qt::PointingHandCursor);
            QFont itFont = m_pItalicBtn->font(); itFont.setItalic(true);
            m_pItalicBtn->setFont(itFont);
            m_pItalicBtn->resize(32, 26);
            pToggleRow->addFixedWidget(m_pItalicBtn, tkb::WAC_FORWARD);

            m_pUnderlineBtn = new tkb::CPushButton(0, pStyle);
            m_pUnderlineBtn->setText(QStringLiteral("U"));
            m_pUnderlineBtn->setCheckable(true);
            m_pUnderlineBtn->setCursor(Qt::PointingHandCursor);
            QFont ulFont = m_pUnderlineBtn->font(); ulFont.setUnderline(true);
            m_pUnderlineBtn->setFont(ulFont);
            m_pUnderlineBtn->resize(32, 26);
            pToggleRow->addFixedWidget(m_pUnderlineBtn, tkb::WAC_FORWARD);

            pToggleRow->addStretchSpace(1);
            pToggleRow->resize(100, 26);
            pStyleVL->addFixedWidget(pToggleRow, tkb::WAC_FILL);
            pStyleVL->addFixedSpace(10);

            // 前景色
            tkb::CWidgetList* pFgRow = new tkb::CWidgetList(Qt::Horizontal, pStyle);
            pFgRow->setSpacing(6);
            pFgRow->setMargin(0, 0, 0, 0);

            tkb::CLabel* pFgLbl = new tkb::CLabel(QStringLiteral("前景色"), pStyle);
            QFont fgFont = pFgLbl->font(); fgFont.setPointSize(10);
            pFgLbl->setFont(fgFont);
            pFgLbl->resize(48, 26);
            pFgRow->addFixedWidget(pFgLbl, tkb::WAC_MIDDLE);

            m_pFgColorBtn = new tkb::CPushButton(0, pStyle);
            m_pFgColorBtn->setFixedSize(40, 22);
            m_pFgColorBtn->resize(40, 22);
            m_pFgColorBtn->setCursor(Qt::PointingHandCursor);
            pFgRow->addFixedWidget(m_pFgColorBtn, tkb::WAC_MIDDLE);
            pFgRow->addStretchSpace(1);
            pFgRow->resize(100, 26);
            pStyleVL->addFixedWidget(pFgRow, tkb::WAC_FILL);
            pStyleVL->addFixedSpace(6);

            // 背景色
            tkb::CWidgetList* pBgRow = new tkb::CWidgetList(Qt::Horizontal, pStyle);
            pBgRow->setSpacing(6);
            pBgRow->setMargin(0, 0, 0, 0);

            tkb::CLabel* pBgLbl = new tkb::CLabel(QStringLiteral("背景色"), pStyle);
            pBgLbl->setFont(fgFont);
            pBgLbl->resize(48, 26);
            pBgRow->addFixedWidget(pBgLbl, tkb::WAC_MIDDLE);

            m_pBgColorBtn = new tkb::CPushButton(0, pStyle);
            m_pBgColorBtn->setFixedSize(40, 22);
            m_pBgColorBtn->resize(40, 22);
            m_pBgColorBtn->setCursor(Qt::PointingHandCursor);
            pBgRow->addFixedWidget(m_pBgColorBtn, tkb::WAC_MIDDLE);
            pBgRow->addStretchSpace(1);
            pBgRow->resize(100, 26);
            pStyleVL->addFixedWidget(pBgRow, tkb::WAC_FILL);

            // 底部弹性空间, 把控件推到顶部
            pStyleVL->addStretchSpace(1);

            pStyle->setInnerStretchWidget(pStyleVL);
            pElemHL->addStretchWidget(pStyle, 1, tkb::WAC_FILL);

            pPanel->setInnerStretchWidget(pElemHL);
            pRightVL->addStretchWidget(pPanel, 1, tkb::WAC_FILL);

            connect(m_pElementList, &tkb::CListWidget::currentRowChanged, this, &CSettingEditorPage::onElementSelected);
            connect(m_pBoldBtn, &tkb::CPushButton::toggled, this, &CSettingEditorPage::onStyleToggled);
            connect(m_pItalicBtn, &tkb::CPushButton::toggled, this, &CSettingEditorPage::onStyleToggled);
            connect(m_pUnderlineBtn, &tkb::CPushButton::toggled, this, &CSettingEditorPage::onStyleToggled);
            connect(m_pFgColorBtn, &tkb::CPushButton::clicked, this, &CSettingEditorPage::onFgColorClicked);
            connect(m_pBgColorBtn, &tkb::CPushButton::clicked, this, &CSettingEditorPage::onBgColorClicked);
        }

        pRight->setInnerStretchWidget(pRightVL);
        pHL->addFixedWidget(pRight, tkb::WAC_FILL);

        pContainer->setInnerStretchWidget(pHL);
        m_pLayout->addStretchWidget(pContainer, 1, tkb::WAC_FILL);
    }

    // ══════════════════════════════════════════════════════════════
    //  Slots
    // ══════════════════════════════════════════════════════════════

    void CSettingEditorPage::onLanguageChanged()
    {
        r_int32 idx = m_pLangCombo ? m_pLangCombo->currentIndex() : 0;
        if (idx < 0 || idx >= kPreviewCount) idx = 0;
        if (m_pPreview)
            m_pPreview->setPlainText(QString::fromUtf8(kPreviewSamples[idx].code));
    }

    void CSettingEditorPage::onSchemeChanged()
    {
        QString scheme = m_pSchemeCombo->currentData().toString();
        stagingSet(kKeyColorScheme, scheme);
        // 每个方案都可在基础上自定义 — 不清除覆盖, 仅刷新显示
        updateStyleControls();
        updateColorButtons();
        updatePreview();
    }

    void CSettingEditorPage::onRestoreDefault()
    {
        stagingSet(kKeyColorScheme, QStringLiteral("auto"));
        stagingRemove(kKeyFontFamily);
        stagingRemove(kKeyFontSize);

        QStringList colorKeys = CCodeColorScheme::colorItemKeys();
        for (const QString& k : colorKeys)
        {
            stagingRemove(QString("color/%1").arg(k));
            stagingRemove(QString("bgColor/%1").arg(k));
        }
        QStringList elemKeys = CCodeColorScheme::syntaxElementKeys();
        for (const QString& k : elemKeys)
        {
            stagingRemove(QString("style/%1/bold").arg(k));
            stagingRemove(QString("style/%1/italic").arg(k));
            stagingRemove(QString("style/%1/underline").arg(k));
        }

        // 刷新 UI 控件
        QStringList schemeNames = CCodeColorScheme::names();
        r_int32 idx = schemeNames.indexOf(QStringLiteral("auto"));
        m_pSchemeCombo->setCurrentIndex(idx >= 0 ? idx : 0);

        QString curFont = stagingGet(kKeyFontFamily, QStringLiteral("Consolas"));
        r_int32 fontIdx = m_pFontCombo->findText(curFont);
        m_pFontCombo->setCurrentIndex(fontIdx >= 0 ? fontIdx : 0);

        r_int32 curSize = stagingGet(kKeyFontSize, "10").toInt();
        r_int32 sizeIdx = m_pSizeCombo->findText(QString::number(curSize));
        m_pSizeCombo->setCurrentIndex(sizeIdx >= 0 ? sizeIdx : 0);

        updateStyleControls();
        updateColorButtons();
        updatePreview();
    }

    void CSettingEditorPage::onFontChanged()
    {
        stagingSet(kKeyFontFamily, m_pFontCombo->currentText());
        stagingSet(kKeyFontSize, m_pSizeCombo->currentText());
        updatePreview();
    }

    void CSettingEditorPage::onElementSelected()
    {
        updateStyleControls();
        updateColorButtons();
    }

    void CSettingEditorPage::onStyleToggled()
    {
        QStringList elemKeys = CCodeColorScheme::syntaxElementKeys();
        r_int32 idx = m_pElementList ? m_pElementList->currentRow() : -1;
        if (idx < 0 || idx >= elemKeys.size()) return;
        QString elem = elemKeys[idx];

        stagingSet(QString("style/%1/bold").arg(elem),      m_pBoldBtn->isChecked() ? "1" : "0");
        stagingSet(QString("style/%1/italic").arg(elem),    m_pItalicBtn->isChecked() ? "1" : "0");
        stagingSet(QString("style/%1/underline").arg(elem), m_pUnderlineBtn->isChecked() ? "1" : "0");

        m_pBoldBtn->setStyleSheet(toggleBtnStyle(m_pBoldBtn->isChecked()));
        m_pItalicBtn->setStyleSheet(toggleBtnStyle(m_pItalicBtn->isChecked()));
        m_pUnderlineBtn->setStyleSheet(toggleBtnStyle(m_pUnderlineBtn->isChecked()));

        updatePreview();
    }

    void CSettingEditorPage::onFgColorClicked()
    {
        showColorPicker(m_pFgColorBtn, false);
    }

    void CSettingEditorPage::onBgColorClicked()
    {
        showColorPicker(m_pBgColorBtn, true);
    }

    void CSettingEditorPage::onColorPicked(const QColor& color)
    {
        QStringList elemKeys = CCodeColorScheme::syntaxElementKeys();
        r_int32 idx = m_pElementList ? m_pElementList->currentRow() : -1;
        if (idx < 0 || idx >= elemKeys.size()) return;
        QString elem = elemKeys[idx];

        if (m_bEditingBg)
            stagingSet(QString("bgColor/%1").arg(elem), color.isValid() ? color.name() : QString());
        else
            stagingSet(QString("color/%1").arg(elem), color.name());

        updateColorButtons();
        updatePreview();
    }

    void CSettingEditorPage::onTransparentPicked()
    {
        QStringList elemKeys = CCodeColorScheme::syntaxElementKeys();
        r_int32 idx = m_pElementList ? m_pElementList->currentRow() : -1;
        if (idx < 0 || idx >= elemKeys.size()) return;
        QString elem = elemKeys[idx];

        if (m_bEditingBg)
            stagingSet(QString("bgColor/%1").arg(elem), QString());

        updateColorButtons();
        updatePreview();
    }

    // ══════════════════════════════════════════════════════════════
    //  UI 更新
    // ══════════════════════════════════════════════════════════════

    void CSettingEditorPage::updateStyleControls()
    {
        if (!m_pElementList || !m_pBoldBtn) return;
        QStringList elemKeys = CCodeColorScheme::syntaxElementKeys();
        QStringList elemLabels = CCodeColorScheme::syntaxElementLabels();
        r_int32 idx = m_pElementList->currentRow();
        if (idx < 0 || idx >= elemKeys.size()) return;
        QString elem = elemKeys[idx];

        if (m_pElementNameLabel)
            m_pElementNameLabel->setText(elemLabels[idx]);

        if (m_pElementHintLabel)
            m_pElementHintLabel->setText(QString::fromUtf8(kElementHints[idx]));

        m_pBoldBtn->setChecked(getElemStyle(elem, "bold"));
        m_pItalicBtn->setChecked(getElemStyle(elem, "italic"));
        m_pUnderlineBtn->setChecked(getElemStyle(elem, "underline"));

        m_pBoldBtn->setStyleSheet(toggleBtnStyle(m_pBoldBtn->isChecked()));
        m_pItalicBtn->setStyleSheet(toggleBtnStyle(m_pItalicBtn->isChecked()));
        m_pUnderlineBtn->setStyleSheet(toggleBtnStyle(m_pUnderlineBtn->isChecked()));
    }

    void CSettingEditorPage::updateColorButtons()
    {
        if (!m_pElementList || !m_pFgColorBtn) return;
        QStringList elemKeys = CCodeColorScheme::syntaxElementKeys();
        r_int32 idx = m_pElementList->currentRow();
        if (idx < 0 || idx >= elemKeys.size()) return;
        QString elem = elemKeys[idx];

        QColor fg = getElemFgColor(elem);
        QColor bg = getElemBgColor(elem);

        m_pFgColorBtn->setStyleSheet(colorBtnStyle(fg));
        m_pBgColorBtn->setStyleSheet(colorBtnStyle(bg));
    }

    void CSettingEditorPage::updatePreview()
    {
        if (!m_pPreview || !m_pPreviewHL) return;
        SCodeColors colors = resolveColorsFromStaging();
        m_pPreview->applyColors(colors);
        m_pPreviewHL->applyColors(colors);
        m_pPreview->applyFont(colors.fontFamily, colors.fontSize);
    }

    // ══════════════════════════════════════════════════════════════
    //  颜色选择器
    // ══════════════════════════════════════════════════════════════

    void CSettingEditorPage::showColorPicker(tkb::CPushButton* btn, bool isBackground)
    {
        if (!m_pElementList) return;
        QStringList elemKeys = CCodeColorScheme::syntaxElementKeys();
        r_int32 idx = m_pElementList->currentRow();
        if (idx < 0 || idx >= elemKeys.size()) return;

        m_bEditingBg = isBackground;
        QColor cur = isBackground ? getElemBgColor(elemKeys[idx]) : getElemFgColor(elemKeys[idx]);

        if (!m_pColorPopup)
        {
            m_pColorPopup = new tkb::CColorPickerPopup(this);
            connect(m_pColorPopup, &tkb::CColorPickerPopup::colorSelected,
                    this, &CSettingEditorPage::onColorPicked);
            connect(m_pColorPopup, &tkb::CColorPickerPopup::transparentSelected,
                    this, &CSettingEditorPage::onTransparentPicked);
        }

        m_pColorPopup->setAllowTransparent(isBackground);
        m_pColorPopup->setCurrentColor(cur.isValid() ? cur : QColor(Qt::black));
        QPoint globalPos = btn->mapToGlobal(QPoint(0, btn->height()));
        m_pColorPopup->popupAt(globalPos);
    }

    // ══════════════════════════════════════════════════════════════
    //  Staging 辅助
    // ══════════════════════════════════════════════════════════════

    QString CSettingEditorPage::stagingGet(const QString& key, const QString& def) const
    {
        QJsonValue v = m_staging.value(key);
        if (v.isString()) return v.toString();
        if (v.isDouble())  return QString::number(v.toInt());  // fontSize 等数字字段
        return def;
    }

    void CSettingEditorPage::stagingSet(const QString& key, const QString& val)
    {
        m_staging[key] = val;
    }

    void CSettingEditorPage::stagingRemove(const QString& key)
    {
        m_staging.remove(key);
    }

    SCodeColors CSettingEditorPage::resolveColorsFromStaging() const
    {
        QString scheme = stagingGet(kKeyColorScheme, QStringLiteral("auto"));
        SCodeColors colors = CCodeColorScheme::resolve(
            CCodeColorScheme::fromName(scheme), TK_THEME());

        std::function<QColor(const QString&)> readColor = [this](const QString& key) -> QColor {
            QString hex = stagingGet(key);
            if (hex.isEmpty()) return QColor();
            QColor c(hex);
            return c.isValid() ? c : QColor();
        };

        std::function<void(QColor&, const QString&)> applyFg = [&readColor](QColor& target, const QString& key) {
            QColor c = readColor(QString("color/%1").arg(key));
            if (c.isValid()) target = c;
        };
        std::function<void(QColor&, const QString&)> applyBg = [&readColor](QColor& target, const QString& key) {
            QColor c = readColor(QString("bgColor/%1").arg(key));
            target = c;
        };

        applyFg(colors.editorBg,      "editorBg");
        applyFg(colors.editorText,    "editorText");
        applyFg(colors.selectionBg,   "selectionBg");
        applyFg(colors.lineNumberBg,  "lineNumberBg");
        applyFg(colors.lineNumberFg,  "lineNumberFg");
        applyFg(colors.lineNumberCur, "lineNumberCur");
        applyFg(colors.currentLine,   "currentLine");
        applyFg(colors.keyword,       "keyword");
        applyFg(colors.builtin,       "builtin");
        applyFg(colors.comment,       "comment");
        applyFg(colors.number,        "number");
        applyFg(colors.funcName,      "funcName");
        applyFg(colors.string,        "string");

        applyBg(colors.keywordBg,  "keyword");
        applyBg(colors.builtinBg,  "builtin");
        applyBg(colors.commentBg,  "comment");
        applyBg(colors.numberBg,   "number");
        applyBg(colors.funcNameBg, "funcName");
        applyBg(colors.stringBg,   "string");

        QString fam = stagingGet(kKeyFontFamily);
        if (!fam.isEmpty()) colors.fontFamily = fam;
        QString sz = stagingGet(kKeyFontSize);
        bool ok = false;
        r_int32 nSize = sz.toInt(&ok);
        if (ok && nSize > 0) colors.fontSize = nSize;

        std::function<void(SElementFontStyle&, const QString&)> applyStyle = [this](SElementFontStyle& style, const QString& elem) {
            QString b = stagingGet(QString("style/%1/bold").arg(elem));
            if (!b.isEmpty()) style.bold = (b == "1");
            QString i = stagingGet(QString("style/%1/italic").arg(elem));
            if (!i.isEmpty()) style.italic = (i == "1");
            QString u = stagingGet(QString("style/%1/underline").arg(elem));
            if (!u.isEmpty()) style.underline = (u == "1");
        };
        applyStyle(colors.keywordFont,  "keyword");
        applyStyle(colors.builtinFont,  "builtin");
        applyStyle(colors.commentFont,  "comment");
        applyStyle(colors.numberFont,   "number");
        applyStyle(colors.funcNameFont, "funcName");
        applyStyle(colors.stringFont,   "string");

        return colors;
    }

    QColor CSettingEditorPage::getElemFgColor(const QString& elem) const
    {
        QString hex = stagingGet(QString("color/%1").arg(elem));
        if (!hex.isEmpty())
        {
            QColor c(hex);
            if (c.isValid()) return c;
        }
        SCodeColors colors = resolveColorsFromStaging();
        return fgColorByKey(colors, elem);
    }

    QColor CSettingEditorPage::getElemBgColor(const QString& elem) const
    {
        QString hex = stagingGet(QString("bgColor/%1").arg(elem));
        if (!hex.isEmpty())
        {
            QColor c(hex);
            if (c.isValid()) return c;
        }
        SCodeColors colors = resolveColorsFromStaging();
        if (elem == "keyword")  return colors.keywordBg;
        if (elem == "builtin")  return colors.builtinBg;
        if (elem == "comment")  return colors.commentBg;
        if (elem == "number")   return colors.numberBg;
        if (elem == "funcName") return colors.funcNameBg;
        if (elem == "string")   return colors.stringBg;
        return QColor();
    }

    bool CSettingEditorPage::getElemStyle(const QString& elem, const QString& attr) const
    {
        QString v = stagingGet(QString("style/%1/%2").arg(elem, attr));
        if (!v.isEmpty()) return (v == "1");
        SCodeColors colors = resolveColorsFromStaging();
        if (elem == "keyword")  return attr == "bold"      ? colors.keywordFont.bold      : attr == "italic" ? colors.keywordFont.italic    : colors.keywordFont.underline;
        if (elem == "builtin")  return attr == "bold"      ? colors.builtinFont.bold      : attr == "italic" ? colors.builtinFont.italic    : colors.builtinFont.underline;
        if (elem == "comment")  return attr == "bold"      ? colors.commentFont.bold      : attr == "italic" ? colors.commentFont.italic    : colors.commentFont.underline;
        if (elem == "number")   return attr == "bold"      ? colors.numberFont.bold       : attr == "italic" ? colors.numberFont.italic     : colors.numberFont.underline;
        if (elem == "funcName") return attr == "bold"      ? colors.funcNameFont.bold     : attr == "italic" ? colors.funcNameFont.italic   : colors.funcNameFont.underline;
        if (elem == "string")   return attr == "bold"      ? colors.stringFont.bold       : attr == "italic" ? colors.stringFont.italic     : colors.stringFont.underline;
        return false;
    }

    void CSettingEditorPage::loadFromSettings()
    {
        m_staging = tksc::CUserSettings::instance()->getSection(kSecEditor);
    }

    // ══════════════════════════════════════════════════════════════
    //  applySettings / reloadStaging
    // ══════════════════════════════════════════════════════════════

    void CSettingEditorPage::applySettings()
    {
        QJsonObject section;
        section[kKeyColorScheme] = stagingGet(kKeyColorScheme, QStringLiteral("auto"));
        section[kKeyFontFamily]  = stagingGet(kKeyFontFamily, QStringLiteral("Consolas"));
        section[kKeyFontSize]    = stagingGet(kKeyFontSize, "10").toInt();

        QStringList colorKeys = CCodeColorScheme::colorItemKeys();
        for (const QString& k : colorKeys)
        {
            section[QString("color/%1").arg(k)]   = stagingGet(QString("color/%1").arg(k));
            section[QString("bgColor/%1").arg(k)] = stagingGet(QString("bgColor/%1").arg(k));
        }
        QStringList elemKeys = CCodeColorScheme::syntaxElementKeys();
        for (const QString& k : elemKeys)
        {
            section[QString("style/%1/bold").arg(k)]      = stagingGet(QString("style/%1/bold").arg(k));
            section[QString("style/%1/italic").arg(k)]    = stagingGet(QString("style/%1/italic").arg(k));
            section[QString("style/%1/underline").arg(k)] = stagingGet(QString("style/%1/underline").arg(k));
        }

        tksc::CUserSettings* us = tksc::CUserSettings::instance();
        us->setSection(kSecEditor, section);
        us->save();
    }

    void CSettingEditorPage::reloadStaging()
    {
        loadFromSettings();

        QStringList schemeNames = CCodeColorScheme::names();
        QString curScheme = stagingGet(kKeyColorScheme, QStringLiteral("auto"));
        r_int32 idx = schemeNames.indexOf(curScheme);
        m_pSchemeCombo->setCurrentIndex(idx >= 0 ? idx : 0);

        QString curFont = stagingGet(kKeyFontFamily, QStringLiteral("Consolas"));
        r_int32 fontIdx = m_pFontCombo->findText(curFont);
        m_pFontCombo->setCurrentIndex(fontIdx >= 0 ? fontIdx : 0);

        r_int32 curSize = stagingGet(kKeyFontSize, "10").toInt();
        r_int32 sizeIdx = m_pSizeCombo->findText(QString::number(curSize));
        m_pSizeCombo->setCurrentIndex(sizeIdx >= 0 ? sizeIdx : 0);

        updateStyleControls();
        updateColorButtons();
        updatePreview();
    }
}
