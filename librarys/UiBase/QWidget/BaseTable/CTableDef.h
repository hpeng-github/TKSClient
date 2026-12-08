/****************************************************************************
 *  @brief  ：表格通用属性
 *  @author  hxp
 *  @date   : 2025.07.21
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKB_LIBRARY_BASETABLE_CTABLEDEF_H__
#define __TKB_LIBRARY_BASETABLE_CTABLEDEF_H__

namespace tkb
{
    constexpr r_int32 TABLE_COL_MINIMUM_WIDTH = 30;             // 最小列宽(像素)
    constexpr r_int32 TABLE_COL_MINIMUM_MARGIN = 14;            // 最小列内边距(像素)
    constexpr r_int32 TABLE_COL_RESIZE_THRESHOLD = 5;           // 列宽拖拽感知区域(像素, 距右边缘)

    constexpr r_int32 TABLE_DEFAULT_HEADER_HEIGHT = 32;         // 表头默认高度(像素)
    constexpr r_int32 TABLE_DEFAULT_ROW_HEIGHT = 28;            // 表格默认行高(像素)

    constexpr r_int32 TABLE_NUMBER_COL_ID = -1;                 // 序号列ID
    constexpr r_int32 TABLE_PLACEHOLDER_COL_ID = 999999;        // 占位列ID

    constexpr r_int32 TABLE_WIDGET_ID_SCROLL_H = -1;            // 表格水平滚动条
    constexpr r_int32 TABLE_WIDGET_ID_SCROLL_V = -2;            // 表格垂直滚动条

    // 表格常用功能
    enum ETableFlag : r_uint64
    {
        TF_NONE = 0,
        TF_SHOW_NUMBER = 1 << 0,                    // 显示行号
        TF_SHOW_PLACEHOLDER = 1 << 1,               // 显示占位列
        TF_MULTI_SELECT = 1 << 2,                   // 多选（行）
        TF_TOP_ROW_COMPLETE = 1 << 3,               // 保持顶端行完整显示
        TF_UNDERLINE_WHEN_SELECTED = 1 << 4,        // 选中行画下划线[只适用于单选]
        TF_SHOW_ROW_GRID = 1 << 5,                  // 显示行间网格线
        TF_SHOW_HEADER_SEPARATOR = 1 << 6,          // 显示表头列间分隔线
        TF_COLUMN_RESIZABLE = 1 << 7,               // 允许拖拽表头列边调整列宽
        TF_HEADER_SORTABLE = 1 << 8,                // 允许点击表头列排序

        TF_HPF_DEFAULT = TF_SHOW_NUMBER | TF_TOP_ROW_COMPLETE | TF_SHOW_PLACEHOLDER,
        TF_HPF_COMMON = TF_TOP_ROW_COMPLETE | TF_SHOW_PLACEHOLDER | TF_COLUMN_RESIZABLE | TF_HEADER_SORTABLE,
    };
    TK_DECLARE_FLAGS(ETableFlags, ETableFlag, r_int64)

    static inline bool isNumberColumn(r_int32 nColID) { return TABLE_NUMBER_COL_ID == nColID; }
    static inline bool isPlaceholderColumn(r_int32 nColID) { return TABLE_PLACEHOLDER_COL_ID == nColID; }
}
#endif // __TKB_LIBRARY_BASETABLE_CTABLEDEF_H__