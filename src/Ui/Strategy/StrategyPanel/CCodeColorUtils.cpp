#include "CCodeColorUtils.h"
#include <Env/CUserSettings.h>
#include <functional>

namespace tkc
{
    SCodeColors resolveColorsWithOverrides(const QString& name, tkb::EThemeMode mode)
    {
        SCodeColors colors = CCodeColorScheme::resolve(
            CCodeColorScheme::fromName(name), mode);

        tksc::CUserSettings* us = tksc::CUserSettings::instance();
        const QString sec = "strategy/editor";

        std::function<QColor(const QString&)> readColor = [&us, &sec](const QString& key) -> QColor {
            QString hex = us->getString(sec, key);
            if (hex.isEmpty()) return QColor();
            QColor c(hex);
            return c.isValid() ? c : QColor();
        };

        // 前景色覆盖
        std::function<void(QColor&, const QString&)> applyFg = [&readColor](QColor& target, const QString& key) {
            QColor c = readColor(QString("color/%1").arg(key));
            if (c.isValid()) target = c;
        };

        // 背景色覆盖 (空串 = 透明, 有值 = 覆盖)
        std::function<void(QColor&, const QString&)> applyBg = [&readColor](QColor& target, const QString& key) {
            QColor c = readColor(QString("bgColor/%1").arg(key));
            target = c; // isValid = 有色, invalid = 透明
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

        // 语法元素背景色覆盖
        applyBg(colors.keywordBg,  "keyword");
        applyBg(colors.builtinBg,  "builtin");
        applyBg(colors.commentBg,  "comment");
        applyBg(colors.numberBg,   "number");
        applyBg(colors.funcNameBg, "funcName");
        applyBg(colors.stringBg,   "string");

        // 字体族/字号覆盖
        QString fam = us->getString(sec, "fontFamily");
        if (!fam.isEmpty()) colors.fontFamily = fam;

        r_int32 sz = us->getInt(sec, "fontSize", 0);
        if (sz > 0) colors.fontSize = sz;

        // 字体样式覆盖 (style/keyword/bold = "1"/"0", 空串 = 未设置→保持方案默认)
        std::function<void(SElementFontStyle&, const QString&)> applyStyle = [&us, &sec](SElementFontStyle& style, const QString& elem) {
            QString b = us->getString(sec, QString("style/%1/bold").arg(elem));
            if (!b.isEmpty())      style.bold      = (b == "1");
            QString i = us->getString(sec, QString("style/%1/italic").arg(elem));
            if (!i.isEmpty())      style.italic    = (i == "1");
            QString u = us->getString(sec, QString("style/%1/underline").arg(elem));
            if (!u.isEmpty())      style.underline = (u == "1");
        };

        applyStyle(colors.keywordFont,  "keyword");
        applyStyle(colors.builtinFont,  "builtin");
        applyStyle(colors.commentFont,  "comment");
        applyStyle(colors.numberFont,   "number");
        applyStyle(colors.funcNameFont, "funcName");
        applyStyle(colors.stringFont,   "string");

        return colors;
    }
}
