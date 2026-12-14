#include "CCodeColorScheme.h"

namespace tkc
{
    // ── 方案数据: 用数组索引, O(1) 查找 ──
    // 索引与 ECodeColorScheme 枚举一一对应
    // SCHEME_Auto 和 SCHEME_Custom 在数组中放占位 (resolve 时替换为实际方案)

    // ── Visual Assist Dark ──
    static const SCodeColors s_vaDark = {
        QColor(0x1E, 0x1E, 0x1E),   // editorBg
        QColor(0xDC, 0xDC, 0xDC),   // editorText
        QColor(0x26, 0x4F, 0x78),   // selectionBg
        QColor(0x1E, 0x1E, 0x1E),   // lineNumberBg
        QColor(0x2B, 0x91, 0xAF),   // lineNumberFg  teal
        QColor(0xDC, 0xDC, 0xDC),   // lineNumberCur
        QColor(0x0F, 0x0F, 0x0F),   // currentLine   subtle
        QColor(0x56, 0x9C, 0xD6),   // keyword    blue
        QColor(0x4E, 0xC9, 0xB0),   // builtin    teal (types/classes)
        QColor(0x57, 0xA6, 0x4A),   // comment    green
        QColor(0xB5, 0xCE, 0xA8),   // number     light green
        QColor(0xFF, 0xC6, 0xA8),   // funcName   peach/gold
        QColor(0xD6, 0x9D, 0x85),   // string     warm orange
    };

    // ── Visual Assist Light ──
    static const SCodeColors s_vaLight = {
        QColor(0xFF, 0xFF, 0xFF),   // editorBg
        QColor(0x00, 0x00, 0x00),   // editorText
        QColor(0xAD, 0xD6, 0xFF),   // selectionBg
        QColor(0xF3, 0xF3, 0xF3),   // lineNumberBg
        QColor(0x2B, 0x91, 0xAF),   // lineNumberFg  teal
        QColor(0x00, 0x00, 0x00),   // lineNumberCur
        QColor(0xF0, 0xF0, 0xF0),   // currentLine
        QColor(0x00, 0x00, 0xFF),   // keyword    blue
        QColor(0x2B, 0x91, 0xAF),   // builtin    teal
        QColor(0x00, 0x80, 0x00),   // comment    green
        QColor(0x09, 0x88, 0x58),   // number     dark green
        QColor(0xFF, 0xC6, 0xA8),   // funcName   peach/gold
        QColor(0xA3, 0x15, 0x15),   // string     dark red
    };

    // ── VS Code Dark+ ──
    static const SCodeColors s_vscodeDark = {
        QColor(0x1E, 0x1E, 0x1E),   // editorBg
        QColor(0xD4, 0xD4, 0xD4),   // editorText
        QColor(0x09, 0x47, 0x7A),   // selectionBg
        QColor(0x1E, 0x1E, 0x1E),   // lineNumberBg
        QColor(0x85, 0x85, 0x85),   // lineNumberFg
        QColor(0xC6, 0xC6, 0xC6),   // lineNumberCur
        QColor(0x2A, 0x2D, 0x2E),   // currentLine
        QColor(0x56, 0x9C, 0xD6),   // keyword    blue
        QColor(0x4E, 0xC9, 0xB0),   // builtin    teal
        QColor(0x6A, 0x99, 0x55),   // comment    green
        QColor(0xB5, 0xCE, 0xA8),   // number     light green
        QColor(0xDC, 0xDC, 0xAA),   // funcName   yellow
        QColor(0xCE, 0x91, 0x78),   // string     orange
    };

    // ── VS Code Light+ ──
    static const SCodeColors s_vscodeLight = {
        QColor(0xFF, 0xFF, 0xFF),   // editorBg
        QColor(0x00, 0x00, 0x00),   // editorText
        QColor(0xC6, 0xE2, 0xFF),   // selectionBg
        QColor(0xF3, 0xF3, 0xF3),   // lineNumberBg
        QColor(0x9A, 0x9A, 0x9A),   // lineNumberFg
        QColor(0x33, 0x33, 0x33),   // lineNumberCur
        QColor(0xF5, 0xF5, 0xF5),   // currentLine
        QColor(0x00, 0x00, 0xFF),   // keyword    blue
        QColor(0x26, 0x7F, 0x99),   // builtin    teal
        QColor(0x00, 0x80, 0x00),   // comment    green
        QColor(0x09, 0x88, 0x58),   // number     dark green
        QColor(0x79, 0x50, 0x00),   // funcName   brown
        QColor(0xA3, 0x15, 0x15),   // string     dark red
    };

    // ── PyCharm Darcula ──
    static const SCodeColors s_darcula = {
        QColor(0x2B, 0x2B, 0x2B),   // editorBg
        QColor(0xA9, 0xB7, 0xC6),   // editorText
        QColor(0x21, 0x42, 0x22),   // selectionBg
        QColor(0x31, 0x31, 0x31),   // lineNumberBg
        QColor(0x60, 0x63, 0x63),   // lineNumberFg
        QColor(0xA9, 0xB7, 0xC6),   // lineNumberCur
        QColor(0x33, 0x33, 0x33),   // currentLine
        QColor(0xCC, 0x78, 0x32),   // keyword    orange
        QColor(0x98, 0x76, 0xAA),   // builtin    purple
        QColor(0x80, 0x80, 0x80),   // comment    gray
        QColor(0x68, 0x97, 0x57),   // number     green
        QColor(0xFF, 0xC6, 0x6D),   // funcName   yellow
        QColor(0x6A, 0x87, 0x59),   // string     green
    };

    // ── Monokai ──
    static const SCodeColors s_monokai = {
        QColor(0x27, 0x28, 0x22),   // editorBg
        QColor(0xF8, 0xF8, 0xF2),   // editorText
        QColor(0x49, 0x48, 0x3E),   // selectionBg
        QColor(0x27, 0x28, 0x22),   // lineNumberBg
        QColor(0x90, 0x90, 0x80),   // lineNumberFg
        QColor(0xF8, 0xF8, 0xF2),   // lineNumberCur
        QColor(0x3E, 0x3D, 0x32),   // currentLine
        QColor(0xF9, 0x26, 0x72),   // keyword    pink
        QColor(0x66, 0xD9, 0xEF),   // builtin    cyan
        QColor(0x75, 0x71, 0x5E),   // comment    gray
        QColor(0xAE, 0x81, 0xFF),   // number     purple
        QColor(0xA6, 0xE2, 0x2E),   // funcName   green
        QColor(0xE6, 0xDB, 0x74),   // string     yellow
    };

    // ── One Dark (Atom) ──
    static const SCodeColors s_oneDark = {
        QColor(0x28, 0x2C, 0x34),   // editorBg
        QColor(0xAB, 0xB2, 0xBF),   // editorText
        QColor(0x39, 0x3F, 0x4A),   // selectionBg
        QColor(0x28, 0x2C, 0x34),   // lineNumberBg
        QColor(0x4B, 0x55, 0x66),   // lineNumberFg
        QColor(0xAB, 0xB2, 0xBF),   // lineNumberCur
        QColor(0x2C, 0x31, 0x3C),   // currentLine
        QColor(0xC6, 0x78, 0xDD),   // keyword    purple
        QColor(0x61, 0xAF, 0xEF),   // builtin    blue
        QColor(0x7F, 0x84, 0x8B),   // comment    gray
        QColor(0xD1, 0x9A, 0x66),   // number     orange
        QColor(0x61, 0xAF, 0xEF),   // funcName   blue
        QColor(0x98, 0xC3, 0x79),   // string     green
    };

    // ── Dracula ──
    static const SCodeColors s_dracula = {
        QColor(0x28, 0x2A, 0x36),   // editorBg
        QColor(0xF8, 0xF8, 0xF2),   // editorText
        QColor(0x44, 0x47, 0x5A),   // selectionBg
        QColor(0x28, 0x2A, 0x36),   // lineNumberBg
        QColor(0x62, 0x72, 0xA4),   // lineNumberFg
        QColor(0xF8, 0xF8, 0xF2),   // lineNumberCur
        QColor(0x32, 0x33, 0x44),   // currentLine
        QColor(0xFF, 0x79, 0xC6),   // keyword    pink
        QColor(0x8B, 0xE9, 0xFD),   // builtin    cyan
        QColor(0x62, 0x72, 0xA4),   // comment    blue-gray
        QColor(0xBD, 0x93, 0xF9),   // number     purple
        QColor(0x50, 0xFA, 0x7B),   // funcName   green
        QColor(0xF1, 0xFA, 0x8C),   // string     yellow
    };

    // ── Nord ──
    static const SCodeColors s_nord = {
        QColor(0x2E, 0x34, 0x40),   // editorBg
        QColor(0xD8, 0xDE, 0xE9),   // editorText
        QColor(0x43, 0x4C, 0x5E),   // selectionBg
        QColor(0x2E, 0x34, 0x40),   // lineNumberBg
        QColor(0x4C, 0x56, 0x6A),   // lineNumberFg
        QColor(0xD8, 0xDE, 0xE9),   // lineNumberCur
        QColor(0x33, 0x39, 0x46),   // currentLine
        QColor(0x81, 0xA1, 0xC1),   // keyword    frost blue
        QColor(0x88, 0xC0, 0xD0),   // builtin    light cyan
        QColor(0x61, 0x6E, 0x88),   // comment    snow storm
        QColor(0xB4, 0x8E, 0xAD),   // number     purple
        QColor(0x8F, 0xBC, 0xBB),   // funcName   teal
        QColor(0xA3, 0xBE, 0x8C),   // string     green
    };

    // ── GitHub Dark ──
    static const SCodeColors s_githubDark = {
        QColor(0x0D, 0x11, 0x17),   // editorBg
        QColor(0xC9, 0xD1, 0xD9),   // editorText
        QColor(0x1F, 0x6F, 0xEB),   // selectionBg
        QColor(0x0D, 0x11, 0x17),   // lineNumberBg
        QColor(0x6E, 0x76, 0x81),   // lineNumberFg
        QColor(0xC9, 0xD1, 0xD9),   // lineNumberCur
        QColor(0x16, 0x1B, 0x22),   // currentLine
        QColor(0xFF, 0x7B, 0x72),   // keyword    red
        QColor(0x79, 0xC0, 0xFF),   // builtin    blue
        QColor(0x8B, 0x94, 0x9E),   // comment    gray
        QColor(0x79, 0xC0, 0xFF),   // number     blue
        QColor(0xD2, 0xA8, 0xFF),   // funcName   purple
        QColor(0xA5, 0xD6, 0xFF),   // string     light blue
    };

    // ── 方案指针数组: 索引 = ECodeColorScheme ──
    // SCHEME_Auto / SCHEME_Custom 放 vaDark 占位 (resolve 时根据主题替换)
    static const SCodeColors* const s_schemes[SCHEME_Count] = {
        &s_vaDark,       // SCHEME_Auto     (占位, resolve 时替换)
        &s_vaDark,       // SCHEME_VA_Dark
        &s_vaLight,      // SCHEME_VA_Light
        &s_vscodeDark,   // SCHEME_VSCode_Dark
        &s_vscodeLight,  // SCHEME_VSCode_Light
        &s_darcula,      // SCHEME_Darcula
        &s_monokai,      // SCHEME_Monokai
        &s_oneDark,      // SCHEME_OneDark
        &s_dracula,      // SCHEME_Dracula
        &s_nord,         // SCHEME_Nord
        &s_githubDark,   // SCHEME_GitHub_Dark
        &s_vaDark,       // SCHEME_Custom   (占位, resolve 时替换)
    };

    // ── 方案名字符串表 ──
    static const char* const s_schemeNames[SCHEME_Count] = {
        "auto",
        "va_dark",
        "va_light",
        "vscode_dark",
        "vscode_light",
        "darcula",
        "monokai",
        "one_dark",
        "dracula",
        "nord",
        "github_dark",
        "custom",
    };

    // ── 方案中文显示名表 ──
    static const char* const s_schemeLabels[SCHEME_Count] = {
        "跟随主题",
        "Visual Assist Dark",
        "Visual Assist Light",
        "VS Code Dark+",
        "VS Code Light+",
        "PyCharm Darcula",
        "Monokai",
        "One Dark",
        "Dracula",
        "Nord",
        "GitHub Dark",
        "自定义",
    };

    // ══════════════════════════════════════════════════════════════
    //  实现
    // ══════════════════════════════════════════════════════════════

    ECodeColorScheme CCodeColorScheme::fromName(const QString& name)
    {
        for (int i = 0; i < SCHEME_Count; ++i)
            if (name == QLatin1String(s_schemeNames[i]))
                return static_cast<ECodeColorScheme>(i);
        return SCHEME_Auto;
    }

    QString CCodeColorScheme::toName(ECodeColorScheme scheme)
    {
        if (scheme < 0 || scheme >= SCHEME_Count) return s_schemeNames[SCHEME_Auto];
        return QLatin1String(s_schemeNames[scheme]);
    }

    const SCodeColors& CCodeColorScheme::get(ECodeColorScheme scheme)
    {
        if (scheme < 0 || scheme >= SCHEME_Count)
            return *s_schemes[SCHEME_VA_Dark];
        return *s_schemes[scheme];
    }

    const SCodeColors& CCodeColorScheme::resolve(ECodeColorScheme scheme, tkb::EThemeMode mode)
    {
        if (scheme == SCHEME_Auto || scheme == SCHEME_Custom)
            return (mode == tkb::MODE_ThemeDaytime) ? s_vaLight : s_vaDark;
        return get(scheme);
    }

    QStringList CCodeColorScheme::names()
    {
        QStringList list;
        list.reserve(SCHEME_Count);
        for (int i = 0; i < SCHEME_Count; ++i)
            list << QLatin1String(s_schemeNames[i]);
        return list;
    }

    QStringList CCodeColorScheme::labels()
    {
        QStringList list;
        list.reserve(SCHEME_Count);
        for (int i = 0; i < SCHEME_Count; ++i)
            list << QString::fromUtf8(s_schemeLabels[i]);
        return list;
    }

    QStringList CCodeColorScheme::colorItemKeys()
    {
        return {
            QStringLiteral("editorBg"),
            QStringLiteral("editorText"),
            QStringLiteral("selectionBg"),
            QStringLiteral("lineNumberBg"),
            QStringLiteral("lineNumberFg"),
            QStringLiteral("lineNumberCur"),
            QStringLiteral("currentLine"),
            QStringLiteral("keyword"),
            QStringLiteral("builtin"),
            QStringLiteral("comment"),
            QStringLiteral("number"),
            QStringLiteral("funcName"),
            QStringLiteral("string"),
        };
    }

    QStringList CCodeColorScheme::colorItemLabels()
    {
        return {
            QStringLiteral("编辑器背景"),
            QStringLiteral("默认文本"),
            QStringLiteral("选中背景"),
            QStringLiteral("行号区背景"),
            QStringLiteral("行号文字"),
            QStringLiteral("当前行号"),
            QStringLiteral("当前行高亮"),
            QStringLiteral("关键字"),
            QStringLiteral("内置函数"),
            QStringLiteral("注释"),
            QStringLiteral("数字"),
            QStringLiteral("函数名"),
            QStringLiteral("字符串"),
        };
    }

    QStringList CCodeColorScheme::syntaxElementKeys()
    {
        return {
            QStringLiteral("keyword"),
            QStringLiteral("builtin"),
            QStringLiteral("comment"),
            QStringLiteral("number"),
            QStringLiteral("funcName"),
            QStringLiteral("string"),
        };
    }

    QStringList CCodeColorScheme::syntaxElementLabels()
    {
        return {
            QStringLiteral("关键字"),
            QStringLiteral("内置函数"),
            QStringLiteral("注释"),
            QStringLiteral("数字"),
            QStringLiteral("函数名"),
            QStringLiteral("字符串"),
        };
    }
}
