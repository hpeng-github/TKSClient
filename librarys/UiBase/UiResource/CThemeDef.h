/**
 *  @brief  主题相关定义（颜色/字体/度量/图片枚举）
 *  @author hxp
 *  @date   2025.01.17
 *  @notices：
 *     - 1.0 none
 *     - 2026-11-11 加 Q_NAMESPACE + Q_ENUM_NS，支持 QSS 里 {{CLR_xxx}} Token 自动解析
 */

#ifndef __TKB_LIBRARYS_UIRESOURCE_CTHEMEDEF_H__
#define __TKB_LIBRARYS_UIRESOURCE_CTHEMEDEF_H__

#include <QObject>

namespace tkb
{
    Q_NAMESPACE         // ← 让 Qt 为 namespace 生成元对象
    Q_CLASSINFO("Namespace", "tkb")

    const r_int32 s_nKindCount = 10000;

    enum EThemeMode
    {
        MODE_ThemeDaytime = 0,
        MODE_ThemeNighttime,
    };
    Q_ENUM_NS(EThemeMode)

    enum EThemeColor
    {
        CLR_NONE = -1,

        // 基础颜色
        CLR_basics_Red,
        CLR_basics_Green,
        CLR_basics_Black,
        CLR_basics_White,

        // 文本
        CLR_TXT_Normal,
        CLR_TXT_InvertNormal,
        CLR_TXT_HoverNormal,
        CLR_TXT_PressNormal,
        CLR_TXT_PressMainMenu,
        CLR_TXT_DisableNormal,
        CLR_TXT_DetailsNormal,
        CLR_TXT_QuoteNormal,
        CLR_TXT_QuotePress,
        CLR_TXT_KLineText,
        CLR_TXT_TimelineScale,

        // 窗口
        CLR_WIDGET_Normal,
        CLR_WIDGET_MainMenu,
        CLR_WIDGET_Quote,
        CLR_WIDGET_KLineGraph,

        // 其他
        CLR_LINE_SPILTTER,
        CLR_LINE_StockTableUnder,
        CLR_LINE_Timeline,
        CLR_LINE_KLineRise,
        CLR_LINE_KLineDrop,

        CLR_ScrollBarHandle,
        CLR_ToggleSwitchNoToggledCenter,
        CLR_WindowBase,
        CLR_WindowCentralStackBase,
        CLR_PrimaryNormal,
        CLR_PrimaryHover,
        CLR_PrimaryPress,
        CLR_PopupBorder,
        CLR_PopupBorderHover,
        CLR_PopupBase,
        CLR_PopupHover,
        CLR_DialogBase,
        CLR_DialogLayoutArea,
        CLR_BasicBorder,
        CLR_BasicBorderDeep,
        CLR_BasicBorderHover,
        CLR_BasicBase,
        CLR_BasicBaseDeep,
        CLR_BasicDisable,
        CLR_BasicHover,
        CLR_BasicPress,
        CLR_BasicSelectedHover,
        CLR_BasicBaseLine,
        CLR_BasicHemline,
        CLR_BasicIndicator,
        CLR_BasicChute,
        CLR_BasicSeparator,
        CLR_BasicAlternating,
        CLR_BasicBaseAlpha,
        CLR_BasicBaseDeepAlpha,
        CLR_BasicHoverAlpha,
        CLR_BasicPressAlpha,
        CLR_BasicSelectedAlpha,
        CLR_BasicSelectedHoverAlpha,
        CLR_StatusDanger,

        // 导航栏颜色
        CLR_Nav_Base,
        CLR_Nav_Hover,
        CLR_Nav_Selected,
        CLR_Nav_Border,
        CLR_Nav_Indicator,

        // 标题栏颜色
        CLR_TitleBar_Base,
        CLR_TitleBar_Border,
        CLR_TitleBar_Text,

        // 状态栏颜色
        CLR_StatusBar_Base,

        // 工具栏颜色（策略面板等子面板的工具栏背景）
        CLR_Toolbar_Base,

        // 搜索框颜色
        CLR_Search_Base,
        CLR_Search_Border,
        CLR_Search_Text,
        CLR_Search_Placeholder,

        // 按钮颜色
        CLR_Button_Base,
        CLR_Button_Hover,
        CLR_Button_Pressed,
        CLR_Button_Icon,

        // 徽章颜色
        CLR_Badge_Base,
        CLR_Badge_Text,

        // ========== 表格专用颜色 ==========
        CLR_TABLE_RowBg,            // 表格行背景（偶数行/画布底色）
        CLR_TABLE_RowAlt,           // 表格交替行背景（奇数行）
        CLR_TABLE_GridLine,          // 表格网格线（行间分隔线）
        CLR_TABLE_HoverRow,          // 表格 hover 行背景
        CLR_TABLE_HeaderBg,          // 表头背景
        CLR_TABLE_HeaderGridLine,    // 表头网格线（适配深色表头）
        CLR_TABLE_HeaderText,        // 表头文字（适配深色表头）
        CLR_TABLE_SelectedBg,        // 选中行背景
        CLR_TABLE_SelectedBorder,    // 选中行边框
        CLR_TABLE_FlashUp,           // 最新价上涨闪烁背景（半透明红）
        CLR_TABLE_FlashDown,         // 最新价下跌闪烁背景（半透明绿）

        // ========== 新增：价格涨跌颜色（按方案切换） ==========
        CLR_Price_Up,           // 涨（A股红/美股绿）
        CLR_Price_Down,         // 跌
        CLR_Price_Flat,         // 平
        CLR_Price_Up_Bright,    // 亮红（统计/指数专用）
        CLR_Price_Down_Bright,  // 亮绿
        CLR_Price_Flat_Bright,  // 亮灰

        // ========== 行情面板专用配色（参考 KLine 参考项目） ==========
        CLR_Quote_Canvas,        // 画布背景 #0B0F17
        CLR_Quote_Strip,         // 条带/标题栏背景 #121829
        CLR_Quote_RowAlt,        // 交替行 #131B2B
        CLR_Quote_TabActive,     // 选中tab文字 #60A5FA
        CLR_Quote_TabInactive,   // 未选中tab文字 #9AA3B5
        CLR_Quote_SepLight,      // 浅分隔线 #283448
        CLR_Quote_Hover,         // hover行背景 #1A2536
        CLR_Quote_SelectedRow,   // 选中行背景 #2A3A5A
        CLR_Quote_Grid,          // K线网格 #1B2333
        CLR_Quote_MenuSep,       // 菜单分隔条 #55555C
        CLR_Quote_Border,        // 分隔线 #374151
        CLR_Quote_MA5,           // MA5 黄 #FACC15
        CLR_Quote_MA10,          // MA10 蓝 #3B82F6
        CLR_Quote_MA20,          // MA20 紫 #C084FC
        CLR_Quote_MA60,          // MA60 青 #06B6D4
        CLR_Quote_TsPrice,       // 分时价格线 #F59E0B
        CLR_Quote_TsAvg,         // 分时均价线 #FACC15
        CLR_Quote_TsPre,         // 分时昨收线 #94A3B8
        CLR_Quote_CrossHair,     // 十字光标 #64748B
        CLR_Quote_InstrName,     // 合约名称 #FFD700 亮金色
        CLR_Quote_VolBar,        // 量柱 #FFB300
        CLR_Quote_MA,            // 均线(统一) #FF6D00
        CLR_Quote_RefLine,       // 基准参考线 #7A8499
        CLR_Quote_InfoText,      // 十字线详情文字 #C8CDD8
        CLR_Quote_KUpLight,      // 阳线渐变亮色 #FF5050
        CLR_Quote_KUpDark,       // 阳线渐变深色 #C81E1E
        CLR_Quote_KDnLight,      // 阴线渐变亮色 #50E6A0
        CLR_Quote_KDnDark,       // 阴线渐变深色 #23965F

        // ========== AI 助手专用配色 ==========
        CLR_AI_UserBubble,       // 用户消息气泡背景 #edf3fe

        // ========== 对话框专用配色 ==========
        CLR_Dialog_Bg,           // 对话框背景
        CLR_Dialog_TitleBar,     // 标题栏/底部栏背景
        CLR_Dialog_Border,       // 对话框边框
        CLR_Dialog_TitleText,    // 标题栏文字
        CLR_Dialog_Separator,    // 区域分隔线
    };
    Q_ENUM_NS(EThemeColor)

    enum EThemeFont
    {
        FNT_Normal,
        FNT_MainMenu,

        // quoter
        FNT_QuoteTableHeader,
        FNT_QuoteTableContent,
        FNT_KLineAxis,
        FNT_KLineInfo,          // K线详情盒
        FNT_QuoteBasic,         // 盘口名称/代码
        FNT_QuotePrice,         // 盘口价格（大号粗体）
        FNT_QuoteTier,          // 五档买卖盘

        // 状态栏
        FNT_StatusBar,          // 状态栏标签/名称/时钟 10pt
        FNT_StatusBarValue,     // 状态栏数值/价格/计数 Segoe UI 11pt
    };
    Q_ENUM_NS(EThemeFont)

    enum EThemeImage
    {
        IMG_None = 0,
        IMG_KindSystem = 1,

        /************************************************************************/
        /* 系统按钮                                                              */
        /************************************************************************/
        IMG_SystemBegin = s_nKindCount * IMG_KindSystem,
        IMG_SystemThemeChange,          // 主题切换
        IMG_SystemMinimize,             // 最小化
        IMG_SystemRestore,              // 还原
        IMG_SystemMaximize,             // 最大化
        IMG_SystemClose,                // 关闭

        IMG_SystemMainMenuBegin = IMG_SystemBegin + 100,
        IMG_SystemMainMenuQuote,        // 主菜单 - 行情
        IMG_SystemMainMenuTrade,        // 主菜单 - 交易
        IMG_SystemMainMenuHome,         // 主菜单 - 我的
        IMG_SystemMainMenuStrategy,     // 主菜单 - 策略
        IMG_SystemMainMenuTools,        // 主菜单 - 工具
        IMG_SystemMainMenuSetting,      // 主菜单 - 设置

        IMG_QuoteBegin = IMG_SystemBegin + 200,
        IMG_QuotePackUp,                // 行情 - 收起
        IMG_QuoteUnfold,                // 行情 - 展开

    };
    Q_ENUM_NS(EThemeImage)

    enum EThemeMetrics
    {
        MTR_TABLE_SCROLL_BAR_WIDTH,     // 表格滚动条默认宽度
    };
    Q_ENUM_NS(EThemeMetrics)
}
#endif
