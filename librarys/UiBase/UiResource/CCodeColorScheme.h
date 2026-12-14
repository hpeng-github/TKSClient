#pragma once

#include <QtGui/qcolor.h>
#include <QtCore/qstring.h>
#include <QtCore/qstringlist.h>
#include <UiResource/CThemeDef.h>

namespace tkc
{
    /// 配色方案枚举 — 用数组索引查找, O(1)
    enum ECodeColorScheme
    {
        SCHEME_Auto        = 0,
        SCHEME_VA_Dark,
        SCHEME_VA_Light,
        SCHEME_VSCode_Dark,
        SCHEME_VSCode_Light,
        SCHEME_Darcula,
        SCHEME_Monokai,
        SCHEME_OneDark,
        SCHEME_Dracula,
        SCHEME_Nord,
        SCHEME_GitHub_Dark,
        SCHEME_Custom,
        SCHEME_Count
    };

    /// 单个语法元素的字体样式
    struct DLL_TRANS_UIRESOURCE SElementFontStyle
    {
        bool bold      = false;
        bool italic    = false;
        bool underline = false;
    };

    /// 编辑器配色方案 — 包含编辑器基础色 + 语法高亮色 + 字体配置
    struct DLL_TRANS_UIRESOURCE SCodeColors
    {
        QColor editorBg;        // 编辑器背景
        QColor editorText;      // 默认文本
        QColor selectionBg;     // 选中背景
        QColor lineNumberBg;    // 行号区背景
        QColor lineNumberFg;    // 行号文字
        QColor lineNumberCur;   // 当前行号
        QColor currentLine;     // 当前行高亮

        // 语法高亮前景色
        QColor keyword;         // 关键字
        QColor builtin;         // 内置函数/常量
        QColor comment;         // 注释
        QColor number;          // 数字
        QColor funcName;        // 函数名
        QColor string;          // 字符串

        // 语法高亮背景色 (无效 = 透明)
        QColor keywordBg;
        QColor builtinBg;
        QColor commentBg;
        QColor numberBg;
        QColor funcNameBg;
        QColor stringBg;

        // 字体配置
        QString fontFamily = QStringLiteral("Consolas");
        int     fontSize   = 10;

        // 语法元素字体样式 (默认: 关键字粗体, 注释斜体)
        SElementFontStyle keywordFont  = {true,  false, false};
        SElementFontStyle builtinFont;
        SElementFontStyle commentFont  = {false, true,  false};
        SElementFontStyle numberFont;
        SElementFontStyle funcNameFont = {true,  false, false};
        SElementFontStyle stringFont;
    };

    /// 内置知名编辑器主题配色方案
    class DLL_TRANS_UIRESOURCE CCodeColorScheme
    {
    public:
        // ── 枚举 ↔ 字符串转换 ──

        /// 方案名字符串 → 枚举 (未识别返回 SCHEME_Auto)
        static ECodeColorScheme fromName(const QString& name);

        /// 枚举 → 方案名字符串
        static QString toName(ECodeColorScheme scheme);

        // ── 配色查找 (O(1) 数组索引) ──

        /// 按枚举取配色 (SCHEME_Custom 返回 va_dark/va_light 由 resolve 处理)
        static const SCodeColors& get(ECodeColorScheme scheme);

        /// auto/custom 方案根据 app 主题解析为实际深/浅方案; 其余直接返回
        static const SCodeColors& resolve(ECodeColorScheme scheme, tkb::EThemeMode mode);

        // ── 列表/标签 ──

        /// 所有可选方案名 (含 "custom"), 与枚举顺序一致
        static QStringList names();

        /// 方案的中文显示名 (与 names() 一一对应)
        static QStringList labels();

        /// 所有可调颜色项的 key 名 (用于 CUserSettings color/xxx)
        static QStringList colorItemKeys();

        /// 所有可调颜色项的中文显示名 (与 colorItemKeys 一一对应)
        static QStringList colorItemLabels();

        /// 仅语法元素 key (keyword/builtin/comment/number/funcName/string)
        static QStringList syntaxElementKeys();

        /// 仅语法元素中文显示名
        static QStringList syntaxElementLabels();
    };
}
