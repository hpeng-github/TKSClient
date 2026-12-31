/**
  *  自定义消息
  *
 **/

#ifndef __TKB_LIBRARYS_UIEVENT_CEVENDEF_H__
#define __TKB_LIBRARYS_UIEVENT_CEVENDEF_H__

namespace tkb
{
    // 通用事件ID
    enum EEventDef
    {
        /************************************************************************/
        /* 基类预留事件                                                          */
        /************************************************************************/
        EVT_BASE_WIDGET_ACTIVE = 0,                   // 窗口激活
        EVT_NAVIGATION_BTN_CLICKED,                   // 主菜单点击

        /************************************************************************/
        /* 按钮相关                                                              */
        /************************************************************************/
        EVT_PUSH_BUTTON = 10000,                      // 按钮
        EVT_PUSH_BUTTON_CLICKED,                      // 按钮-点击

        // CLabel
        EVT_LABEL = 11000,                            // qt标签类
        EVT_LABEL_ELIDED_CHANGED,                     // 省略状态变化
        EVT_LABEL_CLICKED,                            // 单击
        EVT_LABEL_DOUBLE_CLICKED,                     // 双击

        /************************************************************************/
        /* 鼠标相关                                                              */
        /************************************************************************/
        EVT_MOUSE_TRANSPORT = 20000,                  // 鼠标事件
        EVT_MOUSE_TRANSPORT_MOVE,                     // 鼠标移动

        EVT_SCROLLBAR = 20100,                        // 滚动条
        EVT_SCROLLBAR_PRESSED,                        // 鼠标左键按下
        EVT_SCROLLBAR_RELEASED,                       // 鼠标左键抬起
        EVT_SCROLLBAR_VALUE_CHANGED,                  // 位置发生变化
        EVT_SCROLLBAR_USER_DRAGING,                   // 拖拽
        EVT_SCROLLBAR_SET_VALUE,                      // 设置滚动条的值

        /************************************************************************/
        /* dock相关                                                             */
        /************************************************************************/
        EVT_DOCK_TAB = 30000,                         // tab
        EVT_DOCK_TAB_MOVE,                            // 移动dockTab
        EVT_DOCK_TAB_CLICKED,                         // 激活dockTab

        /************************************************************************/
        /* table相关                                                            */
        /************************************************************************/
        EVT_TABLE = 40000,                            // table
        EVT_TABLE_COLUMN_ORDER_CHANGE,                // 表格列顺序改变
        EVT_TABLE_ROW_DOUBLE_CLICKED,                 // 双击行
        EVT_TABLE_COLUMN_RESIZE,                      // 列宽拖拽改变 (uIntParam=列ID, nSenderID=新宽度)
        EVT_TABLE_SORT_REQUEST,                       // 请求排序 (uIntParam=列ID)

        /************************************************************************/
        /* LineEdit                                                              */
        /************************************************************************/
        EVT_LINEEDIT = 50000,                          // 行编辑框
        EVT_LINEEDIT_TEXT_CHANGED,                     // 文本变化 (qsParam=新文本)

        /************************************************************************/
        /* 其他                                                                 */
        /************************************************************************/
        EVT_OTHER = 90000,                             // 其他 
        EVT_QUOTE_SNAPSHOT_TRUN_DETAIL,                // 合约表格 明细查看
        EVT_QUOTE_FAVORITE_TOGGLE,                     // 加入/移除自选 (uIntParam=uKey, checked=加入)
        EVT_STATUSBAR_INDEX_CLICK,                     // 状态栏指数区点击
        EVT_STATUSBAR_WATCHLIST_CLICK,                 // 状态栏自选区点击
        EVT_QUOTE_KLINE_AI_TOGGLE,                     // K线顶栏 AI 助手按钮点击 (切换详情页 AI 面板)
    };

    // 通用控件ID
    enum EWidgetID 
    {
        // CWindow
        ID_BTN_WINDOW_MINIMIZE = -1,                   // 窗口-最小化
        ID_BTN_WINDOW_MAXIMIZE = -2,                   // 窗口-最大化
        ID_BTN_WINDOW_CLOSE = -3,                      // 窗口-关闭
        ID_BTN_WINDOW_THEME_CHANGE_BW = -4,            // 窗口-主题切换 日间模式和夜间模式
    };
}
#endif