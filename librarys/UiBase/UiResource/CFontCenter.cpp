#include "CFontCenter.h"

namespace tkb
{
    /************************************************************************/
    /* class CFontCenterPrivate                                             */
    /************************************************************************/
    class CFontCenterPrivate
    {
    public:
        CFontCenterPrivate(CFontCenter* _this)
            : impl(_this)
            , m_eThemeMode(MODE_ThemeDaytime)
        {

        }

        CFontCenter*                        impl;
        EThemeMode                          m_eThemeMode;
        QMap<EThemeFont, QFont>             m_fonts;
    };


    /************************************************************************/
    /* class CFontCenter                                                    */
    /************************************************************************/
    CFontCenter::CFontCenter()
    {
        impl = boost::make_shared<CFontCenterPrivate>(this);
    }

    CFontCenter::~CFontCenter()
    {

    }

    void CFontCenter::initFonts()
    {
        // 通用：Microsoft YaHei UI（汉字优先）+ Consolas（英文/数字回退）
        QFont uiFont("Microsoft YaHei UI");
        uiFont.setStyleHint(QFont::SansSerif);
        uiFont.setFamilies({ "Microsoft YaHei UI", "Consolas" });
        uiFont.setPixelSize(14);

        impl->m_fonts[EThemeFont::FNT_Normal] = uiFont;

        QFont menuFont = uiFont;
        menuFont.setPointSize(12);
        impl->m_fonts[EThemeFont::FNT_MainMenu] = menuFont;

        // 行情表格内容: 14px (介于 10pt~11pt 之间)
        QFont tableFont = uiFont;
        tableFont.setPixelSize(14);
        impl->m_fonts[EThemeFont::FNT_QuoteTableHeader] = tableFont;
        impl->m_fonts[EThemeFont::FNT_QuoteTableContent] = tableFont;

        // 坐标轴：Consolas 为主（纯数字）
        QFont axisFont("Consolas");
        axisFont.setFamilies({ "Consolas", "Microsoft YaHei UI" });
        axisFont.setPointSize(9);
        impl->m_fonts[EThemeFont::FNT_KLineAxis] = axisFont;

        // K线详情盒：9pt
        QFont infoFont = uiFont;
        infoFont.setPointSize(9);
        impl->m_fonts[EThemeFont::FNT_KLineInfo] = infoFont;

        // 盘口名称/代码：12pt（需加粗，用 Microsoft YaHei 有原生 Bold）
        QFont basicFont("Microsoft YaHei");
        basicFont.setFamilies({ "Microsoft YaHei", "Consolas" });
        basicFont.setPointSize(12);
        impl->m_fonts[EThemeFont::FNT_QuoteBasic] = basicFont;

        // 盘口价格：16pt Bold
        QFont priceFont("Microsoft YaHei");
        priceFont.setFamilies({ "Microsoft YaHei", "Consolas" });
        priceFont.setPointSize(16);
        priceFont.setBold(true);
        impl->m_fonts[EThemeFont::FNT_QuotePrice] = priceFont;

        // 五档买卖盘：9pt
        QFont tierFont = uiFont;
        tierFont.setPixelSize(14);
        impl->m_fonts[EThemeFont::FNT_QuoteTier] = tierFont;

        // 状态栏标签/名称/时钟: 10pt 普通字体
        QFont sbFont = uiFont;
        sbFont.setPointSize(10);
        impl->m_fonts[EThemeFont::FNT_StatusBar] = sbFont;

        // 状态栏数值/价格/计数: Segoe UI 11pt (与标签同族, 清爽统一)
        QFont sbValFont("Segoe UI");
        sbValFont.setPointSize(11);
        sbValFont.setBold(false);
        impl->m_fonts[EThemeFont::FNT_StatusBarValue] = sbValFont;
    }

    void CFontCenter::setCurrentTheme(EThemeMode eThemMode)
    {
        impl->m_eThemeMode = eThemMode;
    }

    const QFont* CFontCenter::getFont(EThemeFont eThemeFont) const
    {
        return &impl->m_fonts[eThemeFont];
    }

    const QFont& CFontCenter::getFontRef(EThemeFont eThemeFont) const
    {
        return impl->m_fonts[eThemeFont];
    }
}