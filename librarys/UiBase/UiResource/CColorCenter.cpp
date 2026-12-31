#include "CColorCenter.h"
#include "CThemeManager.h"

namespace tkb
{
    /************************************************************************/
    /* class CColorCenterPrivate                                            */
    /************************************************************************/
    class CColorCenterPrivate
    {
    public:
        CColorCenterPrivate(CColorCenter* _this)
            : impl(_this)
            , m_eThemeMode(MODE_ThemeDaytime)
        {

        }

        CColorCenter*                       impl;
        EThemeMode                          m_eThemeMode;
        QMap<EThemeColor, QColor>           m_lightThemeColors;
        QMap<EThemeColor, QColor>           m_darkThemeColors;
        QMap<EThemeColor, EThemeColor>      m_cstColors;
    };


    /************************************************************************/
    /* class CColorCenter                                                   */
    /************************************************************************/
    CColorCenter::CColorCenter()
    {
        impl = boost::make_shared<CColorCenterPrivate>(this);
    }

    CColorCenter::~CColorCenter()
    {
        
    }

    void CColorCenter::initColors()
    {
        // 基础颜色
        impl->m_lightThemeColors[EThemeColor::CLR_basics_Red] = Qt::red;
        impl->m_darkThemeColors[EThemeColor::CLR_basics_Red] = Qt::red;
        impl->m_lightThemeColors[EThemeColor::CLR_basics_Green] = Qt::green;
        impl->m_darkThemeColors[EThemeColor::CLR_basics_Green] = Qt::green;
        impl->m_lightThemeColors[EThemeColor::CLR_basics_Black] = Qt::black;
        impl->m_darkThemeColors[EThemeColor::CLR_basics_Black] = Qt::black;
        impl->m_lightThemeColors[EThemeColor::CLR_basics_White] = Qt::white;
        impl->m_darkThemeColors[EThemeColor::CLR_basics_White] = Qt::white;

        // 文本
        impl->m_lightThemeColors[EThemeColor::CLR_TXT_Normal] = Qt::black;
        impl->m_darkThemeColors[EThemeColor::CLR_TXT_Normal] = Qt::white;
        impl->m_lightThemeColors[EThemeColor::CLR_TXT_InvertNormal] = Qt::white;
        impl->m_darkThemeColors[EThemeColor::CLR_TXT_InvertNormal] = Qt::black;
        impl->m_lightThemeColors[EThemeColor::CLR_TXT_DetailsNormal] = QColor(135, 135, 135);
        impl->m_darkThemeColors[EThemeColor::CLR_TXT_DetailsNormal] = QColor(173, 173, 176);
        impl->m_lightThemeColors[EThemeColor::CLR_TXT_HoverNormal] = QColor(130, 130, 130);
        impl->m_darkThemeColors[EThemeColor::CLR_TXT_HoverNormal] = QColor(125, 125, 125);
        impl->m_lightThemeColors[EThemeColor::CLR_TXT_DisableNormal] = QColor(182, 182, 182);
        impl->m_darkThemeColors[EThemeColor::CLR_TXT_DisableNormal] = QColor(167, 167, 167);
        impl->m_lightThemeColors[EThemeColor::CLR_TXT_PressNormal] = QColor(49, 131, 202);
        impl->m_darkThemeColors[EThemeColor::CLR_TXT_PressNormal] = QColor(187, 187, 191);
        impl->m_lightThemeColors[EThemeColor::CLR_TXT_PressMainMenu] = QColor(150, 0, 0);
        impl->m_darkThemeColors[EThemeColor::CLR_TXT_PressMainMenu] = QColor(105,255,255);
        impl->m_lightThemeColors[EThemeColor::CLR_TXT_QuoteNormal] = QColor(201, 208, 214);
        impl->m_darkThemeColors[EThemeColor::CLR_TXT_QuoteNormal] = QColor(201, 208, 214);
        impl->m_lightThemeColors[EThemeColor::CLR_TXT_QuotePress] = QColor(255, 255, 255);
        impl->m_darkThemeColors[EThemeColor::CLR_TXT_QuotePress] = QColor(255, 255, 255);
        impl->m_lightThemeColors[EThemeColor::CLR_TXT_KLineText] = QColor(64, 64, 64);
        impl->m_darkThemeColors[EThemeColor::CLR_TXT_KLineText] = QColor(64, 64, 64);
        impl->m_lightThemeColors[EThemeColor::CLR_TXT_TimelineScale] = QColor(128, 128, 128);
        impl->m_darkThemeColors[EThemeColor::CLR_TXT_TimelineScale] = QColor(128, 128, 128);

        // 窗口 - PyQt-Fluent-Widgets 风格
        impl->m_lightThemeColors[EThemeColor::CLR_WIDGET_Normal] = QColor(252, 253, 254);
        impl->m_darkThemeColors[EThemeColor::CLR_WIDGET_Normal] = QColor(24, 24, 27);    // PyQt-Fluent 深色背景
        impl->m_lightThemeColors[cstColor(EThemeColor::CLR_WIDGET_Normal)] = Qt::black;
        impl->m_darkThemeColors[cstColor(EThemeColor::CLR_WIDGET_Normal)] = Qt::white;
        impl->m_lightThemeColors[EThemeColor::CLR_WIDGET_MainMenu] = QColor(230, 230, 230);
        impl->m_darkThemeColors[EThemeColor::CLR_WIDGET_MainMenu] = QColor(32, 32, 35);  // PyQt-Fluent 导航背景
        impl->m_lightThemeColors[EThemeColor::CLR_WIDGET_Quote] = QColor(31, 41, 55);
        impl->m_darkThemeColors[EThemeColor::CLR_WIDGET_Quote] = QColor(0x0B, 0x0F, 0x17);    // #0B0F17 参考项目画布背景
        impl->m_lightThemeColors[cstColor(EThemeColor::CLR_WIDGET_Quote)] = QColor(243, 233, 219);
        impl->m_darkThemeColors[cstColor(EThemeColor::CLR_WIDGET_Quote)] = QColor(255, 255, 255);

        // 交替行色（比 CLR_WIDGET_Quote 略浅）
        // 交替行色（比 CLR_WIDGET_Quote 略浅）
        impl->m_lightThemeColors[EThemeColor::CLR_BasicAlternating] = QColor(37, 54, 75);
        impl->m_darkThemeColors[EThemeColor::CLR_BasicAlternating] = QColor(0x13, 0x1B, 0x2B); // #131B2B 参考项目交替行
        impl->m_lightThemeColors[cstColor(EThemeColor::CLR_WIDGET_KLineGraph)] = QColor(18, 22, 36);
        impl->m_darkThemeColors[cstColor(EThemeColor::CLR_WIDGET_KLineGraph)] = QColor(0x0B, 0x0F, 0x17);    // #0B0F17 参考项目画布背景

        // 其他
        impl->m_lightThemeColors[EThemeColor::CLR_LINE_SPILTTER] = QColor(55, 65, 81);   // 行情面板网格线（暗底上的细分隔线）
        impl->m_darkThemeColors[EThemeColor::CLR_LINE_SPILTTER] = QColor(42, 42, 48);
        impl->m_lightThemeColors[EThemeColor::CLR_LINE_StockTableUnder] = QColor(240, 248, 136);
        impl->m_darkThemeColors[EThemeColor::CLR_LINE_StockTableUnder] = QColor(240, 248, 136);
        impl->m_lightThemeColors[EThemeColor::CLR_LINE_Timeline] = QColor(201, 208, 214);
        impl->m_darkThemeColors[EThemeColor::CLR_LINE_Timeline] = QColor(201, 208, 214);
        impl->m_lightThemeColors[EThemeColor::CLR_LINE_KLineRise] = QColor(255, 50, 50);
        impl->m_darkThemeColors[EThemeColor::CLR_LINE_KLineRise] = QColor(255, 50, 50);
        impl->m_lightThemeColors[EThemeColor::CLR_LINE_KLineDrop] = QColor(84, 255, 255);
        impl->m_darkThemeColors[EThemeColor::CLR_LINE_KLineDrop] = QColor(84, 255, 255);

        // 普通窗体
        impl->m_lightThemeColors[EThemeColor::CLR_WindowBase] = QColor(243, 243, 243);
        impl->m_darkThemeColors[EThemeColor::CLR_WindowBase] = QColor(32, 32, 32);
        impl->m_lightThemeColors[EThemeColor::CLR_WindowCentralStackBase] = QColor(255, 255, 255, 120);
        impl->m_darkThemeColors[EThemeColor::CLR_WindowCentralStackBase] = QColor(62, 62, 62, 60);

        // 滚动条
        impl->m_lightThemeColors[EThemeColor::CLR_ScrollBarHandle] = QColor(160, 160, 160);
        impl->m_darkThemeColors[EThemeColor::CLR_ScrollBarHandle] = QColor(159, 159, 159);

        // 选择
        impl->m_lightThemeColors[EThemeColor::CLR_ToggleSwitchNoToggledCenter] = QColor(90, 90, 90);
        impl->m_darkThemeColors[EThemeColor::CLR_ToggleSwitchNoToggledCenter] = QColor(208, 208, 208);

        // 主题颜色 - Element UI 蓝色风格
        impl->m_lightThemeColors[EThemeColor::CLR_PrimaryNormal] = QColor(64, 158, 255);   // #409EFF
        impl->m_darkThemeColors[EThemeColor::CLR_PrimaryNormal] = QColor(64, 158, 255);
        impl->m_lightThemeColors[EThemeColor::CLR_PrimaryHover] = QColor(102, 177, 255);   // #66B1FF
        impl->m_darkThemeColors[EThemeColor::CLR_PrimaryHover] = QColor(102, 177, 255);
        impl->m_lightThemeColors[EThemeColor::CLR_PrimaryPress] = QColor(58, 142, 230);    // #3A8EE6
        impl->m_darkThemeColors[EThemeColor::CLR_PrimaryPress] = QColor(58, 142, 230);

        // 浮动窗体 - Fluent 风格
        impl->m_lightThemeColors[EThemeColor::CLR_PopupBorder] = QColor(214, 214, 214);
        impl->m_darkThemeColors[EThemeColor::CLR_PopupBorder] = QColor(60, 60, 65);
        impl->m_lightThemeColors[EThemeColor::CLR_PopupBorderHover] = QColor(204, 204, 204);
        impl->m_darkThemeColors[EThemeColor::CLR_PopupBorderHover] = QColor(75, 75, 80);
        impl->m_lightThemeColors[EThemeColor::CLR_PopupBase] = QColor(250, 250, 250);
        impl->m_darkThemeColors[EThemeColor::CLR_PopupBase] = QColor(45, 45, 45);
        impl->m_lightThemeColors[EThemeColor::CLR_PopupHover] = QColor(240, 240, 240);
        impl->m_darkThemeColors[EThemeColor::CLR_PopupHover] = QColor(75, 75, 75);

        // Dialog窗体 - Fluent 风格
        impl->m_lightThemeColors[EThemeColor::CLR_DialogBase] = Qt::white;
        impl->m_darkThemeColors[EThemeColor::CLR_DialogBase] = QColor(45, 45, 45);
        impl->m_lightThemeColors[EThemeColor::CLR_DialogLayoutArea] = QColor(243, 243, 243);
        impl->m_darkThemeColors[EThemeColor::CLR_DialogLayoutArea] = QColor(32, 32, 32);

        // 基础颜色 - PyQt-Fluent-Widgets 风格
        impl->m_lightThemeColors[EThemeColor::CLR_BasicBorder] = QColor(229, 229, 229);
        impl->m_darkThemeColors[EThemeColor::CLR_BasicBorder] = QColor(48, 48, 51);
        impl->m_lightThemeColors[EThemeColor::CLR_BasicBorderDeep] = QColor(168, 168, 168);
        impl->m_darkThemeColors[EThemeColor::CLR_BasicBorderDeep] = QColor(64, 64, 69);
        impl->m_lightThemeColors[EThemeColor::CLR_BasicBorderHover] = QColor(218, 218, 218);
        impl->m_darkThemeColors[EThemeColor::CLR_BasicBorderHover] = QColor(64, 64, 69);
        impl->m_lightThemeColors[EThemeColor::CLR_BasicBase] = QColor(253, 253, 253);
        impl->m_darkThemeColors[EThemeColor::CLR_BasicBase] = QColor(32, 32, 35);
        impl->m_lightThemeColors[EThemeColor::CLR_BasicBaseDeep] = QColor(230, 230, 230);
        impl->m_darkThemeColors[EThemeColor::CLR_BasicBaseDeep] = QColor(48, 48, 51);
        impl->m_lightThemeColors[EThemeColor::CLR_BasicBaseDeepAlpha] = QColor(255, 255, 255, 30);
        impl->m_darkThemeColors[EThemeColor::CLR_BasicBaseDeepAlpha] = QColor(255, 255, 255, 25);
        impl->m_lightThemeColors[EThemeColor::CLR_BasicDisable] = QColor(245, 245, 245);
        impl->m_darkThemeColors[EThemeColor::CLR_BasicDisable] = QColor(48, 48, 51);
        impl->m_lightThemeColors[EThemeColor::CLR_BasicHover] = QColor(243, 243, 243);
        impl->m_darkThemeColors[EThemeColor::CLR_BasicHover] = QColor(48, 48, 51);
        impl->m_lightThemeColors[EThemeColor::CLR_BasicPress] = QColor(247, 247, 247);
        impl->m_darkThemeColors[EThemeColor::CLR_BasicPress] = QColor(0, 159, 170);  // PyQt-Fluent 蓝色选中
        impl->m_lightThemeColors[EThemeColor::CLR_BasicBaseLine] = QColor(209, 209, 209);
        impl->m_darkThemeColors[EThemeColor::CLR_BasicBaseLine] = QColor(48, 48, 51);
        impl->m_lightThemeColors[EThemeColor::CLR_BasicHemline] = QColor(134, 134, 134);
        impl->m_darkThemeColors[EThemeColor::CLR_BasicHemline] = QColor(154, 154, 154);
        impl->m_lightThemeColors[EThemeColor::CLR_BasicIndicator] = QColor(117, 124, 135);
        impl->m_darkThemeColors[EThemeColor::CLR_BasicIndicator] = QColor(117, 124, 135);
        impl->m_lightThemeColors[EThemeColor::CLR_BasicChute] = QColor(214, 214, 214);
        impl->m_darkThemeColors[EThemeColor::CLR_BasicChute] = QColor(60, 60, 65);

        impl->m_lightThemeColors[EThemeColor::CLR_BasicSeparator] = QColor(200, 200, 205);
        impl->m_darkThemeColors[EThemeColor::CLR_BasicSeparator] = QColor(0x28, 0x34, 0x48); // #283448 参考项目浅分隔

        // 状态颜色
        impl->m_lightThemeColors[EThemeColor::CLR_StatusDanger] = QColor(232, 17, 35);
        impl->m_darkThemeColors[EThemeColor::CLR_StatusDanger] = QColor(232, 17, 35);

        // 导航栏颜色 — 比内容区明显深一些，确保视觉层次
        impl->m_lightThemeColors[EThemeColor::CLR_Nav_Base] = QColor(228, 231, 236);
        impl->m_darkThemeColors[EThemeColor::CLR_Nav_Base] = QColor(32, 32, 35);
        impl->m_lightThemeColors[EThemeColor::CLR_Nav_Hover] = QColor(221, 225, 230);
        impl->m_darkThemeColors[EThemeColor::CLR_Nav_Hover] = QColor(48, 48, 51);
        impl->m_lightThemeColors[EThemeColor::CLR_Nav_Selected] = QColor(215, 232, 248);
        impl->m_darkThemeColors[EThemeColor::CLR_Nav_Selected] = QColor(0, 159, 170);
        impl->m_lightThemeColors[EThemeColor::CLR_Nav_Border] = QColor(221, 225, 230);
        impl->m_darkThemeColors[EThemeColor::CLR_Nav_Border] = QColor(48, 48, 51);
        impl->m_lightThemeColors[EThemeColor::CLR_Nav_Indicator] = QColor(25, 118, 210);
        impl->m_darkThemeColors[EThemeColor::CLR_Nav_Indicator] = QColor(0, 159, 170);

        // 标题栏颜色 — 全局最深
        impl->m_lightThemeColors[EThemeColor::CLR_TitleBar_Base] = QColor(218, 222, 228);
        impl->m_darkThemeColors[EThemeColor::CLR_TitleBar_Base] = QColor(32, 32, 35);
        impl->m_lightThemeColors[EThemeColor::CLR_TitleBar_Border] = QColor(210, 215, 222);
        impl->m_darkThemeColors[EThemeColor::CLR_TitleBar_Border] = QColor(48, 48, 51);
        impl->m_lightThemeColors[EThemeColor::CLR_TitleBar_Text] = QColor(45, 55, 72);
        impl->m_darkThemeColors[EThemeColor::CLR_TitleBar_Text] = QColor(255, 255, 255);

        // 状态栏颜色 — 与导航栏一致
        impl->m_lightThemeColors[EThemeColor::CLR_StatusBar_Base] = QColor(228, 231, 236);
        impl->m_darkThemeColors[EThemeColor::CLR_StatusBar_Base] = QColor(28, 28, 31);

        // 工具栏颜色（介于导航栏和内容区之间）
        impl->m_lightThemeColors[EThemeColor::CLR_Toolbar_Base] = QColor(243, 245, 248);
        impl->m_darkThemeColors[EThemeColor::CLR_Toolbar_Base] = QColor(37, 37, 40);

        // 搜索框颜色
        impl->m_lightThemeColors[EThemeColor::CLR_Search_Base] = QColor(248, 249, 250);
        impl->m_darkThemeColors[EThemeColor::CLR_Search_Base] = QColor(48, 48, 51);
        impl->m_lightThemeColors[EThemeColor::CLR_Search_Border] = QColor(233, 236, 239);
        impl->m_darkThemeColors[EThemeColor::CLR_Search_Border] = QColor(64, 64, 69);
        impl->m_lightThemeColors[EThemeColor::CLR_Search_Text] = QColor(73, 80, 87);
        impl->m_darkThemeColors[EThemeColor::CLR_Search_Text] = QColor(255, 255, 255);
        impl->m_lightThemeColors[EThemeColor::CLR_Search_Placeholder] = QColor(173, 181, 189);
        impl->m_darkThemeColors[EThemeColor::CLR_Search_Placeholder] = QColor(115, 115, 115);

        // 按钮颜色
        impl->m_lightThemeColors[EThemeColor::CLR_Button_Base] = QColor(255, 255, 255);
        impl->m_darkThemeColors[EThemeColor::CLR_Button_Base] = QColor(32, 32, 35);
        impl->m_lightThemeColors[EThemeColor::CLR_Button_Hover] = QColor(233, 236, 239);
        impl->m_darkThemeColors[EThemeColor::CLR_Button_Hover] = QColor(48, 48, 51);
        impl->m_lightThemeColors[EThemeColor::CLR_Button_Pressed] = QColor(222, 226, 230);
        impl->m_darkThemeColors[EThemeColor::CLR_Button_Pressed] = QColor(64, 64, 69);
        impl->m_lightThemeColors[EThemeColor::CLR_Button_Icon] = QColor(73, 80, 87);
        impl->m_darkThemeColors[EThemeColor::CLR_Button_Icon] = QColor(255, 255, 255);

        // 徽章颜色
        impl->m_lightThemeColors[EThemeColor::CLR_Badge_Base] = QColor(220, 53, 69);
        impl->m_darkThemeColors[EThemeColor::CLR_Badge_Base] = QColor(220, 53, 69);
        impl->m_lightThemeColors[EThemeColor::CLR_Badge_Text] = QColor(255, 255, 255);
        impl->m_darkThemeColors[EThemeColor::CLR_Badge_Text] = QColor(255, 255, 255);

        // 价格涨跌颜色（默认：A股方案 红涨绿跌）
        impl->m_lightThemeColors[EThemeColor::CLR_Price_Up]   = QColor(0xFF, 0x40, 0x40);
        impl->m_darkThemeColors[EThemeColor::CLR_Price_Up]   = QColor(0xFF, 0x00, 0x00);
        impl->m_lightThemeColors[EThemeColor::CLR_Price_Down] = QColor(0x30, 0xD0, 0x60);
        impl->m_darkThemeColors[EThemeColor::CLR_Price_Down] = QColor(0x00, 0xE6, 0x00);
        impl->m_lightThemeColors[EThemeColor::CLR_Price_Flat] = QColor(0xCB, 0xD5, 0xE1);
        impl->m_darkThemeColors[EThemeColor::CLR_Price_Flat] = QColor(0xCB, 0xD5, 0xE1);

        // 亮色涨跌（统计/指数专用）
        impl->m_lightThemeColors[EThemeColor::CLR_Price_Up_Bright]   = QColor(0xCC, 0x00, 0x00);
        impl->m_darkThemeColors[EThemeColor::CLR_Price_Up_Bright]   = QColor(0xFF, 0x00, 0x00);
        impl->m_lightThemeColors[EThemeColor::CLR_Price_Down_Bright] = QColor(0x00, 0x80, 0x00);
        impl->m_darkThemeColors[EThemeColor::CLR_Price_Down_Bright] = QColor(0x00, 0xE6, 0x00);
        impl->m_lightThemeColors[EThemeColor::CLR_Price_Flat_Bright] = QColor(0x78, 0x7B, 0x86);
        impl->m_darkThemeColors[EThemeColor::CLR_Price_Flat_Bright] = QColor(0x78, 0x7B, 0x86);

        // 表格专用颜色 — 浅色主题用标准浅色, 深色主题沿用行情深色风格
        // 行情表格通过 model override 使用 CLR_Quote_* / CLR_WIDGET_Quote
        impl->m_lightThemeColors[EThemeColor::CLR_TABLE_RowBg] = QColor(253, 253, 253);         // #FDFDFD 行背景
        impl->m_darkThemeColors[EThemeColor::CLR_TABLE_RowBg] = QColor(0x0B, 0x0F, 0x17);       // #0B0F17 深色画布底
        impl->m_lightThemeColors[EThemeColor::CLR_TABLE_RowAlt] = QColor(247, 247, 247);        // #F7F7F7 交替行
        impl->m_darkThemeColors[EThemeColor::CLR_TABLE_RowAlt] = QColor(0x13, 0x1B, 0x2B);      // #131B2B 深色交替行
        impl->m_lightThemeColors[EThemeColor::CLR_TABLE_GridLine] = QColor(229, 229, 229);      // #E5E5E5 浅色网格线
        impl->m_darkThemeColors[EThemeColor::CLR_TABLE_GridLine] = QColor(50, 62, 82);          // #323E52 深色网格线
        impl->m_lightThemeColors[EThemeColor::CLR_TABLE_HoverRow] = QColor(237, 242, 250);      // #EDF2FA 浅色hover
        impl->m_darkThemeColors[EThemeColor::CLR_TABLE_HoverRow] = QColor(0x1A, 0x25, 0x36);    // #1A2536 深色hover
        impl->m_lightThemeColors[EThemeColor::CLR_TABLE_HeaderBg] = QColor(238, 238, 238);      // #EEEEEE 浅色表头
        impl->m_darkThemeColors[EThemeColor::CLR_TABLE_HeaderBg] = QColor(15, 23, 42);          // #0F172A 深色表头
        impl->m_lightThemeColors[EThemeColor::CLR_TABLE_HeaderGridLine] = QColor(0x2A, 0x34, 0x47); // #2A3447 深色表头网格线
        impl->m_darkThemeColors[EThemeColor::CLR_TABLE_HeaderGridLine] = QColor(0x32, 0x3E, 0x52);  // #323E52 深色表头网格线
        impl->m_lightThemeColors[EThemeColor::CLR_TABLE_HeaderText] = QColor(0xE8, 0xEA, 0xED);   // #E8EAED 深色表头文字
        impl->m_darkThemeColors[EThemeColor::CLR_TABLE_HeaderText] = QColor(0xE8, 0xEA, 0xED);    // #E8EAED 深色表头文字
        impl->m_lightThemeColors[EThemeColor::CLR_TABLE_SelectedBg] = QColor(210, 225, 245);    // #D2E1F5 浅色选中
        impl->m_darkThemeColors[EThemeColor::CLR_TABLE_SelectedBg] = QColor(30, 58, 95);        // #1E3A5F 深色选中
        impl->m_lightThemeColors[EThemeColor::CLR_TABLE_SelectedBorder] = QColor(59, 130, 246); // #3B82F6 选中边框
        impl->m_darkThemeColors[EThemeColor::CLR_TABLE_SelectedBorder] = QColor(59, 130, 246);
        impl->m_lightThemeColors[EThemeColor::CLR_TABLE_FlashUp] = QColor(239, 68, 68, 80);     // #EF4444 半透明红 涨闪烁
        impl->m_darkThemeColors[EThemeColor::CLR_TABLE_FlashUp] = QColor(239, 68, 68, 80);
        impl->m_lightThemeColors[EThemeColor::CLR_TABLE_FlashDown] = QColor(34, 197, 94, 80);   // #22C55E 半透明绿 跌闪烁
        impl->m_darkThemeColors[EThemeColor::CLR_TABLE_FlashDown] = QColor(34, 197, 94, 80);

        // 行情面板专用配色（参考 KLine 参考项目 — 通达信风格深色主题）
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_Canvas]      = QColor(0x0B, 0x0F, 0x17);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_Canvas]      = QColor(0x0B, 0x0F, 0x17);   // #0B0F17
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_Strip]       = QColor(0x12, 0x18, 0x29);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_Strip]       = QColor(0x12, 0x18, 0x29);   // #121829
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_RowAlt]      = QColor(0x13, 0x1B, 0x2B);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_RowAlt]      = QColor(0x13, 0x1B, 0x2B);   // #131B2B
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_TabActive]   = QColor(0x60, 0xA5, 0xFA);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_TabActive]   = QColor(0x60, 0xA5, 0xFA);   // #60A5FA
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_TabInactive] = QColor(0x9A, 0xA3, 0xB5);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_TabInactive] = QColor(0x9A, 0xA3, 0xB5);   // #9AA3B5
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_SepLight]    = QColor(0x28, 0x34, 0x48);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_SepLight]    = QColor(0x28, 0x34, 0x48);   // #283448
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_Hover]       = QColor(0x1A, 0x25, 0x36);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_Hover]       = QColor(0x1A, 0x25, 0x36);   // #1A2536
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_SelectedRow] = QColor(0x2A, 0x3A, 0x5A);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_SelectedRow] = QColor(0x2A, 0x3A, 0x5A);   // #2A3A5A

        // K线扩展色板 (对标 Python AtKLineTypes.py)
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_Grid]      = QColor(0x1B, 0x23, 0x33);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_Grid]       = QColor(0x1B, 0x23, 0x33);   // #1B2333
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_MenuSep]    = QColor(0x55, 0x55, 0x5C);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_MenuSep]     = QColor(0x55, 0x55, 0x5C);   // #55555C 浅白分隔条
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_Border]    = QColor(0x37, 0x41, 0x51);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_Border]     = QColor(0x37, 0x41, 0x51);   // #374151
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_MA5]       = QColor(0xFA, 0xCC, 0x15);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_MA5]        = QColor(0xFA, 0xCC, 0x15);   // #FACC15
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_MA10]      = QColor(0x3B, 0x82, 0xF6);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_MA10]       = QColor(0x3B, 0x82, 0xF6);   // #3B82F6
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_MA20]      = QColor(0xC0, 0x84, 0xFC);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_MA20]       = QColor(0xC0, 0x84, 0xFC);   // #C084FC
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_MA60]      = QColor(0x06, 0xB6, 0xD4);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_MA60]       = QColor(0x06, 0xB6, 0xD4);   // #06B6D4
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_TsPrice]   = QColor(0xFF, 0xFF, 0xFF);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_TsPrice]    = QColor(0xFF, 0xFF, 0xFF);   // #FFFFFF
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_TsAvg]     = QColor(0xFA, 0xCC, 0x15);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_TsAvg]      = QColor(0xFA, 0xCC, 0x15);   // #FACC15
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_TsPre]     = QColor(0x94, 0xA3, 0xB8);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_TsPre]      = QColor(0x94, 0xA3, 0xB8);   // #94A3B8
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_CrossHair] = QColor(0x64, 0x74, 0x8B);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_CrossHair]  = QColor(0x64, 0x74, 0x8B);   // #64748B
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_InstrName] = QColor(0xFF, 0xD7, 0x00);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_InstrName]  = QColor(0xFF, 0xD7, 0x00);   // #FFD700 亮金色
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_VolBar]    = QColor(0xFF, 0xB3, 0x00);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_VolBar]     = QColor(0xFF, 0xB3, 0x00);   // #FFB300
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_MA]        = QColor(0xFF, 0x6D, 0x00);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_MA]         = QColor(0xFF, 0x6D, 0x00);   // #FF6D00
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_RefLine]   = QColor(0x5A, 0x64, 0x78);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_RefLine]    = QColor(0x5A, 0x64, 0x78);   // #5A6478
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_InfoText]  = QColor(0xC8, 0xCD, 0xD8);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_InfoText]   = QColor(0xC8, 0xCD, 0xD8);   // #C8CDD8
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_KUpLight]  = QColor(0xFF, 0x50, 0x50);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_KUpLight]   = QColor(0xFF, 0x50, 0x50);   // #FF5050
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_KUpDark]   = QColor(0xC8, 0x1E, 0x1E);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_KUpDark]    = QColor(0xC8, 0x1E, 0x1E);   // #C81E1E
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_KDnLight]  = QColor(0x50, 0xE6, 0xA0);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_KDnLight]   = QColor(0x50, 0xE6, 0xA0);   // #50E6A0
        impl->m_lightThemeColors[EThemeColor::CLR_Quote_KDnDark]   = QColor(0x23, 0x96, 0x5F);
        impl->m_darkThemeColors[EThemeColor::CLR_Quote_KDnDark]    = QColor(0x23, 0x96, 0x5F);   // #23965F

        // AI 助手专用配色
        impl->m_lightThemeColors[EThemeColor::CLR_AI_UserBubble]   = QColor(0xed, 0xf3, 0xfe);  // #edf3fe
        impl->m_darkThemeColors[EThemeColor::CLR_AI_UserBubble]    = QColor(43, 49, 56);        // 深色主题用户气泡

        // 对话框专用配色 — 标题栏/底部栏与内容区有明显色差
        impl->m_lightThemeColors[EThemeColor::CLR_Dialog_Bg]        = QColor(0xFF, 0xFF, 0xFF);  // 纯白
        impl->m_darkThemeColors[EThemeColor::CLR_Dialog_Bg]         = QColor(0x12, 0x1A, 0x2A);  // 深蓝灰
        impl->m_lightThemeColors[EThemeColor::CLR_Dialog_TitleBar]  = QColor(0xE8, 0xEC, 0xF1);  // 浅灰蓝 (比内容区深一档)
        impl->m_darkThemeColors[EThemeColor::CLR_Dialog_TitleBar]   = QColor(0x0A, 0x0E, 0x16);  // 更深 (比内容区深一档)
        impl->m_lightThemeColors[EThemeColor::CLR_Dialog_Border]    = QColor(0xD0, 0xD7, 0xDE);  // 边框
        impl->m_darkThemeColors[EThemeColor::CLR_Dialog_Border]     = QColor(0x30, 0x3B, 0x4F);  // 深色边框
        impl->m_lightThemeColors[EThemeColor::CLR_Dialog_TitleText] = QColor(0x1E, 0x29, 0x3B);  // 标题文字
        impl->m_darkThemeColors[EThemeColor::CLR_Dialog_TitleText]  = QColor(0xE2, 0xE8, 0xF0);  // 深色标题文字
        impl->m_lightThemeColors[EThemeColor::CLR_Dialog_Separator] = QColor(0xD0, 0xD7, 0xDE);  // 分隔线
        impl->m_darkThemeColors[EThemeColor::CLR_Dialog_Separator]  = QColor(0x30, 0x3B, 0x4F);  // 深色分隔线
    }

    void CColorCenter::setCurrentTheme(EThemeMode eThemeMode)
    {
        impl->m_eThemeMode = eThemeMode;
    }

    /**
     * 切换涨跌颜色方案
     *   EPriceColorSchemeCN（默认）：A股 红涨绿跌
     *   EPriceColorSchemeUS：美股 绿涨红跌
     */
    void CColorCenter::setPriceColorScheme(r_int32 eScheme)
    {
        using Scheme = tkb::CThemeManager::EPriceColorScheme;

        const QColor cnLightUp   = QColor(0xFF, 0x40, 0x40); // #FF4040
        const QColor cnLightDown = QColor(0x30, 0xD0, 0x60); // #30D060
        const QColor cnDarkUp    = QColor(0xFF, 0x00, 0x00);
        const QColor cnDarkDown  = QColor(0x00, 0xE6, 0x00);

        const QColor usLightUp   = cnLightDown;          // 美股涨 = A股绿
        const QColor usLightDown = cnLightUp;            // 美股跌 = A股红
        const QColor usDarkUp    = cnDarkDown;
        const QColor usDarkDown  = cnDarkUp;

        if (eScheme == Scheme::EPriceColorSchemeCN)
        {
            impl->m_lightThemeColors[CLR_Price_Up]   = cnLightUp;
            impl->m_lightThemeColors[CLR_Price_Down] = cnLightDown;
            impl->m_darkThemeColors[CLR_Price_Up]    = cnDarkUp;
            impl->m_darkThemeColors[CLR_Price_Down]  = cnDarkDown;
        }
        else
        {
            impl->m_lightThemeColors[CLR_Price_Up]   = usLightUp;
            impl->m_lightThemeColors[CLR_Price_Down] = usLightDown;
            impl->m_darkThemeColors[CLR_Price_Up]    = usDarkUp;
            impl->m_darkThemeColors[CLR_Price_Down]  = usDarkDown;
        }
    }

    EThemeColor CColorCenter::cstColor(EThemeColor eColor) const
    {
        return EThemeColor(-eColor);
    }

    const QColor* CColorCenter::getColor(EThemeColor eThemeColor) const
    {
        if (EThemeMode::MODE_ThemeDaytime == impl->m_eThemeMode)
        {
            return &impl->m_lightThemeColors[eThemeColor];
        }
        else
        {
            return &impl->m_darkThemeColors[eThemeColor];
        }
    }

    const QColor& CColorCenter::getColorRef(EThemeColor eThemeColor) const
    {
        static const QColor s_default(Qt::white);
        const QColor* p = getColor(eThemeColor);
        return p ? *p : s_default;
    }

    const QColor* CColorCenter::getCstColor(EThemeColor eThemeColor) const
    {
        return getColor(cstColor(eThemeColor));
    }

    tkb::EThemeColor CColorCenter::getColor2Cst(EThemeColor eThemeColor) const
    {
        return cstColor(eThemeColor);
    }

}