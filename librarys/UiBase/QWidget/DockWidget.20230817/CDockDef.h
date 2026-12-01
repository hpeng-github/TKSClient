#ifndef __LKB_LIBRARY_CUSTOMWIDGET_CDOCKDEF_H__
#define __LKB_LIBRARY_CUSTOMWIDGET_CDOCKDEF_H__

#include <utils/CommonFunc/CFlags.h>

/**************************************************************************************************
|-------------------------------------------------------------------------------------------------
| dockWindow                                                                                     |
| ---------------------------------------------------------------------------------------------- |
| | dockContainer                                                                              | |
| |--------------------------------------------------------------------------------------------| |
| | -------------------------------------------------------------------------------------------| |
| | | dockContainer                     | dockContainer                    | dockContainer                 | |
| | |-------------------------------|                              |                           | |
| | | ------------------------------|                              |                           | | 
| | | | dockTab(title1,title2...)   |                              |                           | | 
| | | |-----------------------------|                              |---------------------------| |
| | | ||---------------------------||------------------------------| dockContainer                 | | 
| | | ||                           || dockContainer                    |                           | | 
| | | ||       dockableWidget      ||                              |                           | | 
| | | ||                           ||                              |                           | | 
| | | ||---------------------------||                              |                           | | 
| | | ------------------------------|                              |                           | | 
| | |-------------------------------|------------------------------|---------------------------| | 
| ---------------------------------------------------------------------------------------------- |
------------------------------------------------------------------------------------------------ |
***************************************************************************************************/

namespace LKB
{
    // 前置声明
    class CDockSplitter;

    // 拖动状态
    enum EDragState
    {
        EDGS_Inactive,             // 不活跃的, 普通状态
        EDGS_Mouse_Pressed,        // 鼠标点击, 但没有发生移动
        EDGS_Mouse_Tab,            // 拖动标签
        EDGS_Widget_Dragging,      // 拖动窗口
    };

    enum CDockBerthMode
    {
        EBerth_Mode_Center,        // 内层小窗
        EBerth_Mode_Border,        // 外层大窗
    };

    enum ERepolishChildOptions
    {
        REPolish_Ignore_Children,
        REPolish_Direct_Children,
        REPolish_Childrenr_Ecursively
    };

    enum EDockAreaState
    {
        EArea_NoDock      = 0x0000000,
        EArea_LeftDock    = 0x0000001,
        EArea_RightDock   = 0x0000002,
        EArea_TopDock     = 0x0000004,
        EArea_BottomDock  = 0x0000008,
        EArea_CenterDock  = 0x0000010,

        EArea_DefaultDock = EArea_NoDock,
        EArea_OuterDock   = EArea_TopDock | EArea_LeftDock | EArea_RightDock | EArea_BottomDock,
        EArea_AllDocks    = EArea_OuterDock | EArea_CenterDock,
    };
    LK_DECLARE_FLAGS(EDockAreaStates, EDockAreaState, r_int32)

    enum EDockFeature
    {
        EFeature_None                        = 0X0000000,
        EFeature_Closable                    = 0X0000001,
        EFeature_Movable                     = 0X0000002,
        EFeature_Floatable                   = 0X0000004,
        EFeature_DeleteonClose               = 0X0000008,
        EFeature_CustomCloseHandling         = 0X0000010,
        EFeature_Focusable                   = 0X0000020,
        EFeature_ForceCloseWithArea          = 0X0000040,
        EFeature_NoTab                       = 0X0000080,
        EFeature_DeleteContentonClose        = 0X0000100,
        EFeature_Default = EFeature_Closable | EFeature_Movable | EFeature_Floatable | EFeature_Focusable,
        EFeature_All = EFeature_Default | EFeature_DeleteContentonClose | EFeature_CustomCloseHandling,
        EFeature_Alwayscloseanddelete = EFeature_ForceCloseWithArea | EFeature_DeleteonClose,
    };
    LK_DECLARE_FLAGS(EDockFeatures, EDockFeature, r_int32)

    enum EDockAttribute
    {
        EAB_ActiveTabHasCloseButton                 = 0x0000001,
        EAB_DockAreaHasCloseButton                  = 0x0000002,
        EAB_DockAreaCloseButtonClosesTab            = 0x0000004,
        EAB_OpaqueSplitterResize                    = 0x0000008,
        EAB_XmlAutoFormattingEnabled                = 0x0000010,
        EAB_XmlCompressionEnabled                   = 0x0000020,
        EAB_TabCloseButtonIsToolButton              = 0x0000040,
        EAB_AllTabsHaveCloseButton                  = 0x0000080,
        EAB_RetainTabSizeWhenCloseButtonHidden      = 0x0000100,
        EAB_OpaqueUndocking                         = 0x0000200,
        EAB_DragPreviewIsDynamic                    = 0x0000400,
        EAB_DragPreviewShowsContentPixmap           = 0x0000800,
        EAB_DragPreviewHasWindowFrame               = 0x0001000,
        EAB_AlwaysShowTabs                          = 0x0002000,
        EAB_DockAreaHasUndockButton                 = 0x0004000,
        EAB_DockAreaHasTabsMenuButton               = 0x0008000,
        EAB_DockAreaHideDisabledButtons             = 0x0010000,
        EAB_DockAreaDynamicTabsMenuButtonVisibility = 0x0020000,
        EAB_FloatingContainerHasWidgetTitle         = 0x0040000,
        EAB_FloatingContainerHasWidgetIcon          = 0x0080000,
        EAB_HideSingleCentralWidgetTitleBar         = 0x0100000,
        EAB_FocusHighlighting                       = 0x0200000,
        EAB_EqualSplitOnInsertion                   = 0x0400000,
        EAB_FloatingContainerForceNativeTitleBar    = 0x0800000,
        EAB_FloatingContainerForceQWidgetTitleBar   = 0x1000000,
        EAB_MiddleMouseButtonClosesTab              = 0x2000000,
        EAB_DefaultDockAreaButtons = EAB_DockAreaHasCloseButton | EAB_DockAreaHasUndockButton | EAB_DockAreaHasTabsMenuButton,
        EAB_DefaultBaseAttribute = EAB_DefaultDockAreaButtons | EAB_ActiveTabHasCloseButton | EAB_XmlCompressionEnabled | EAB_FloatingContainerHasWidgetTitle,
        EAB_DefaultOpaqueAttribute = EAB_DefaultBaseAttribute | EAB_OpaqueSplitterResize | EAB_OpaqueUndocking,
        EAB_DefaultNonOpaqueAttribute = EAB_DefaultBaseAttribute | EAB_DragPreviewShowsContentPixmap,
        EAB_NonOpaqueWithWindowContainer = EAB_DefaultNonOpaqueAttribute | EAB_DragPreviewHasWindowFrame
    };
    LK_DECLARE_FLAGS(EDockAttributes, EDockAttribute, r_int32)

    template <class T>
    T findParent(const QWidget* w)
    {
        QWidget* parentWidget = w->parentWidget();
        while (parentWidget)
        {
            T ParentImpl = dynamic_cast<T>(parentWidget);
            if (ParentImpl)
            {
                return ParentImpl;
            }
            parentWidget = parentWidget->parentWidget();
        }
        return NULL;
    }

    template <class T>
    inline void setFlag(T& Flags, typename T::enum_type flag, bool bOn = true)
    {
        if (bOn)
        {
            Flags |= flag;
        }
        else
        {
            Flags &= ~flag;
        }
    }

    inline QPoint globalPositionOf(QMouseEvent* e)
    {
#if (QT_VERSION >= QT_VERSION_CHECK(6, 0, 0))
        return e->globalPosition().toPoint();
#else
        return e->globalPos();
#endif
    }

    void repolishStyle(QWidget* pWidget, ERepolishChildOptions eOption = REPolish_Ignore_Children);
    void hideEmptyParentSplitters(CDockSplitter* pSplitter);
}
#endif