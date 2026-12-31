#include "CQmlThemeContext.h"
#include <UiResource/CThemeManager.h>
#include <UiResource/CThemeDef.h>

namespace tkb
{
    CQmlThemeContext::CQmlThemeContext(QObject* parent)
        : QObject(parent)
        , m_bDark(false)
        , m_bForceDark(false)
        , m_nFontPx(14)
    {
        refresh();
    }

    CQmlThemeContext::~CQmlThemeContext()
    {
    }

    bool CQmlThemeContext::isDark() const
    {
        return m_bDark;
    }

    int CQmlThemeContext::fontPx() const
    {
        return m_nFontPx;
    }

    QStringList CQmlThemeContext::colorNames() const
    {
        return m_colorCache.keys();
    }

    QString CQmlThemeContext::color(const QString& name) const
    {
        auto it = m_colorCache.constFind(name);
        if (it != m_colorCache.constEnd())
            return it.value().name(QColor::HexArgb);
        return QStringLiteral("#00000000");
    }

    QFont CQmlThemeContext::font(const QString& name) const
    {
        // name → EThemeFont 枚举映射
        static const QHash<QString, EThemeFont> s_fontMap = {
            { QStringLiteral("FNT_Normal"),         FNT_Normal },
        };
        auto it = s_fontMap.constFind(name);
        if (it != s_fontMap.constEnd())
            return TK_FNT(it.value());
        return QFont();
    }

    void CQmlThemeContext::setForceDark(bool bForceDark)
    {
        if (m_bForceDark == bForceDark)
            return;
        m_bForceDark = bForceDark;
        refresh();
    }

    bool CQmlThemeContext::forceDark() const
    {
        return m_bForceDark;
    }

    void CQmlThemeContext::refresh()
    {
        m_bDark = m_bForceDark || (TK_THEME() == MODE_ThemeNighttime);
        const QFont& f = TK_FNT(FNT_Normal);
        m_nFontPx = f.pixelSize() > 0 ? f.pixelSize() : 14;
        buildColorCache();
        emit themeChanged();
    }

    void CQmlThemeContext::buildColorCache()
    {
        m_colorCache.clear();

        // QML 端使用的名称 → EThemeColor 枚举映射
        // 名称与 CThemeDef.h 中的枚举值保持一致
        static const struct { const char* name; EThemeColor clr; } s_map[] = {
            { "CLR_WIDGET_Normal",    CLR_WIDGET_Normal },
            { "CLR_WIDGET_MainMenu",  CLR_WIDGET_MainMenu },
            { "CLR_WIDGET_Quote",     CLR_WIDGET_Quote },
            { "CLR_WIDGET_KLineGraph",CLR_WIDGET_KLineGraph },
            { "CLR_TXT_Normal",       CLR_TXT_Normal },
            { "CLR_TXT_HoverNormal",  CLR_TXT_HoverNormal },
            { "CLR_TXT_DisableNormal",CLR_TXT_DisableNormal },
            { "CLR_TXT_InvertNormal", CLR_TXT_InvertNormal },
            { "CLR_BasicBase",        CLR_BasicBase },
            { "CLR_BasicBaseDeep",    CLR_BasicBaseDeep },
            { "CLR_BasicHover",       CLR_BasicHover },
            { "CLR_BasicPress",       CLR_BasicPress },
            { "CLR_BasicDisable",     CLR_BasicDisable },
            { "CLR_BasicBorder",      CLR_BasicBorder },
            { "CLR_Nav_Base",         CLR_Nav_Base },
            { "CLR_Nav_Hover",        CLR_Nav_Hover },
            { "CLR_Nav_Selected",     CLR_Nav_Selected },
            { "CLR_Nav_Border",       CLR_Nav_Border },
            { "CLR_Nav_Indicator",    CLR_Nav_Indicator },
            { "CLR_TitleBar_Base",    CLR_TitleBar_Base },
            { "CLR_TitleBar_Border",  CLR_TitleBar_Border },
            { "CLR_TitleBar_Text",    CLR_TitleBar_Text },
            { "CLR_StatusBar_Base",   CLR_StatusBar_Base },
            { "CLR_Toolbar_Base",     CLR_Toolbar_Base },
            { "CLR_Button_Base",      CLR_Button_Base },
            { "CLR_Button_Hover",     CLR_Button_Hover },
            { "CLR_Button_Pressed",   CLR_Button_Pressed },
            { "CLR_PrimaryNormal",    CLR_PrimaryNormal },
            { "CLR_PrimaryHover",     CLR_PrimaryHover },
            { "CLR_PrimaryPress",     CLR_PrimaryPress },
            { "CLR_StatusDanger",     CLR_StatusDanger },
            { "CLR_Price_Up",         CLR_Price_Up },
            { "CLR_Price_Down",       CLR_Price_Down },
            { "CLR_Price_Flat",       CLR_Price_Flat },
            { "CLR_Price_Up_Bright",  CLR_Price_Up_Bright },
            { "CLR_Price_Down_Bright",CLR_Price_Down_Bright },
            { "CLR_Price_Flat_Bright",CLR_Price_Flat_Bright },
            { "CLR_TXT_DetailsNormal",CLR_TXT_DetailsNormal },
            { "CLR_TABLE_RowBg",      CLR_TABLE_RowBg },
            { "CLR_TABLE_GridLine",   CLR_TABLE_GridLine },
            { "CLR_TABLE_HeaderBg",   CLR_TABLE_HeaderBg },
            { "CLR_AI_UserBubble",    CLR_AI_UserBubble },
            { "CLR_PopupBase",        CLR_PopupBase },
            { "CLR_Search_Base",      CLR_Search_Base },
            { "CLR_Search_Border",    CLR_Search_Border },
            { "CLR_Search_Text",      CLR_Search_Text },
            { "CLR_Search_Placeholder", CLR_Search_Placeholder },
            { "CLR_LINE_SPILTTER",    CLR_LINE_SPILTTER },
            { "CLR_ScrollBarHandle",  CLR_ScrollBarHandle },
            // 对话框专用配色
            { "CLR_Dialog_Bg",        CLR_Dialog_Bg },
            { "CLR_Dialog_TitleBar",  CLR_Dialog_TitleBar },
            { "CLR_Dialog_Border",    CLR_Dialog_Border },
            { "CLR_Dialog_TitleText", CLR_Dialog_TitleText },
            { "CLR_Dialog_Separator", CLR_Dialog_Separator },
        };

        for (const auto& entry : s_map)
        {
            const QColor* pClr = TK_COLOR(entry.clr);
            if (pClr)
                m_colorCache[QString::fromLatin1(entry.name)] = *pClr;
        }

        // 强制深色模式：采用 K 线行情区同款深色配色，保证与左侧 K 线界面风格统一
        if (m_bForceDark)
        {
            static const struct { const char* name; unsigned int hex; } s_darkQuote[] = {
                { "CLR_WIDGET_Normal",     0x0B0F17 },
                { "CLR_WIDGET_MainMenu",   0x121829 },
                { "CLR_WIDGET_Quote",      0x0B0F17 },
                { "CLR_WIDGET_KLineGraph", 0x0B0F17 },
                { "CLR_Toolbar_Base",      0x121829 },
                { "CLR_BasicBase",         0x131B2B },
                { "CLR_BasicBaseDeep",     0x16213A },
                { "CLR_BasicHover",        0x1A2536 },
                { "CLR_BasicPress",        0x223149 },
                { "CLR_BasicBorder",       0x283448 },
                { "CLR_LINE_SPILTTER",     0x283448 },
                { "CLR_TXT_Normal",        0xC8CDD8 },
                { "CLR_TXT_HoverNormal",   0xCBD5E1 },
                { "CLR_TXT_DisableNormal", 0x5B6577 },
                { "CLR_TXT_InvertNormal",  0xFFFFFF },
                { "CLR_TXT_DetailsNormal", 0x9AA3B5 },
                { "CLR_PrimaryNormal",     0x60A5FA },
                { "CLR_PrimaryHover",      0x7DB8FC },
                { "CLR_PrimaryPress",      0x3B82F6 },
                { "CLR_StatusDanger",      0xF87171 },
                { "CLR_AI_UserBubble",     0x1E3A5F },
                { "CLR_Search_Base",       0x0F1624 },
                { "CLR_Search_Border",     0x283448 },
                { "CLR_Search_Text",       0xC8CDD8 },
                { "CLR_Search_Placeholder",0x64748B },
                { "CLR_ScrollBarHandle",   0x374151 },
            };
            for (const auto& entry : s_darkQuote)
                m_colorCache[QString::fromLatin1(entry.name)] = QColor::fromRgb(entry.hex);
        }
    }
}
