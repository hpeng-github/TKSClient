#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CDOCKDEF_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CDOCKDEF_H__

#include <utils/Func/CFlags.h>
#include <QtWidgets/qstyle.h>
#include <QtGui/qpixmap.h>
#include <QtWidgets/qabstractbutton.h>
#include <QtWidgets/qwidget.h>
#include <QtWidgets/qsplitter.h>

/**************************************************************************************************
|-------------------------------------------------------------------------------------------------
| dockWindow                                                                                     |
| ---------------------------------------------------------------------------------------------- |
| | dockPanel                                                                                  | |
| |--------------------------------------------------------------------------------------------| |
| | -------------------------------------------------------------------------------------------| |
| | | dockPanel                     | dockPanel                    | dockPanel                 | |
| | |-------------------------------|                              |                           | |
| | | ------------------------------|                              |                           | | 
| | | | dockTab(title1,title2...)   |                              |                           | | 
| | | |-----------------------------|                              |---------------------------| |
| | | ||---------------------------||------------------------------| dockPanel                 | | 
| | | ||                           || dockPanel                    |                           | | 
| | | ||       dockableWidget      ||                              |                           | | 
| | | ||                           ||                              |                           | | 
| | | ||---------------------------||                              |                           | | 
| | | ------------------------------|                              |                           | | 
| | |-------------------------------|------------------------------|---------------------------| | 
 ----------------------------------------------------------------------------------------------  |
------------------------------------------------------------------------------------------------ |
***************************************************************************************************/

namespace tkb
{
    static const bool RestoreTesting = true;
    static const bool Restore = false;
    static const char* const ClosedProperty = "close";
    static const char* const DirtyProperty = "dirty";
    extern const r_int32 FloatingWidgetDragStartEvent;
    extern const r_int32 DockedWidgetDragStartEvent;

#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
    xcb_atom_t xcb_get_atom(const char* name);
    void xcb_add_prop(bool state, WId window, const char* type, const char* prop);
    void xcb_update_prop(bool set, WId window, const char* type, const char* prop, const char* prop2 = nullptr);
    bool xcb_dump_props(WId window, const char* type);
    QString windowManager();
#endif

    class CDockInsertParam : public QPair<Qt::Orientation, bool>
    {
    public:
        using QPair<Qt::Orientation, bool>::QPair;
        Qt::Orientation orientation() const { return this->first; }
        bool append() const { return this->second; }
        r_int32 insertOffset() const { return append() ? 1 : 0; }
    };

#ifdef TK_DEBUG_PRINT
#define TK_PRINT(s) qDebug() << s
#else
#define TK_PRINT(s)
#endif

    // 前置声明
    class CDockSplitter;

    // 拖动状态
    enum EDragState
    {
        Drag_Inactive,             // 不活跃的, 普通状态
        Drag_MousePressed,        // 鼠标点击, 但没有发生移动
        Drag_MouseTab,            // 拖动标签
        Drag_WidgetDragging,      // 拖动窗口
    };

    enum EDockBerthMode
    {
        Berth_Center,        // 内层小窗
        Berth_Border,        // 外层大窗
    };

    enum ERepolishChildOptions
    {
        Repolish_Ignore,
        Repolish_Direct,
        Repolish_Recursive
    };

    enum ESideBarLocation
    {
        SB_Top,
        SB_Left,
        SB_Right,
        SB_Bottom,
        SB_None
    };

    enum EBitwiseOperator
    {
        OP_And,
        OP_Or
    };

    enum ETitleBarButtonID
    {
        Btn_TabsMenu,
        Btn_Undock,
        Btn_Close,
        Btn_AutoHide
    };

    enum ETabIndex
    {
        Tab_DefaultInsert = -1,
        Tab_Invalid = -2
    };

    enum ETitleBarIcon
    {
        Icon_Close,
        Icon_AutoHide,
        Icon_ContainerMenu,
        Icon_ContainerUndock,
        Icon_AreaClose,
        Icon_Count,               // range delimiter
    };

    enum EDockAreaState
    {
        Area_NoDock         = 0x0000000,
        Area_Left           = 0x0000001,
        Area_Right          = 0x0000002,
        Area_Top            = 0x0000004,
        Area_Bottom         = 0x0000008,
        Area_Center         = 0x0000010,
        Area_LeftAuto       = 0x0000020,
        Area_RightAuto      = 0x0000040,
        Area_TopAuto        = 0x0000080,
        Area_BottomAuto     = 0x0000100,

        Area_Default        = Area_NoDock,
        Area_Outer          = Area_Top | Area_Left | Area_Right | Area_Bottom,
        Area_AutoHide       = Area_LeftAuto | Area_RightAuto | Area_TopAuto | Area_BottomAuto,
        Area_All            = Area_Outer | Area_Center,
    };
    TK_DECLARE_FLAGS(EDockAreaStates, EDockAreaState, r_int32)

    enum EDockFeature
    {
        Feat_None                = 0X0000000,
        Feat_Closable            = 0X0000001,
        Feat_Movable             = 0X0000002,
        Feat_Floatable           = 0X0000004,
        Feat_DeleteOnClose       = 0X0000008,
        Feat_CustomClose         = 0X0000010,
        Feat_Focusable           = 0X0000020,
        Feat_ForceCloseArea      = 0X0000040,
        Feat_NoTab               = 0X0000080,
        Feat_DeleteContent       = 0X0000100,
        Feat_Pinnable            = 0X0000200,
        Feat_Default             = Feat_Closable | Feat_Movable | Feat_Floatable | Feat_Focusable,
        Feat_All                 = Feat_Default | Feat_DeleteContent | Feat_CustomClose,
        Feat_AlwaysCloseDelete   = Feat_ForceCloseArea | Feat_DeleteOnClose,
    };
    TK_DECLARE_FLAGS(EDockFeatures, EDockFeature, r_int32);

    enum EDockAttribute
    {
        Attr_ActiveTabClose      = 0x0000001,
        Attr_AreaCloseBtn        = 0x0000002,
        Attr_AreaCloseClosesTab  = 0x0000004,
        Attr_OpaqueSplitter      = 0x0000008,
        Attr_XmlAutoFormat       = 0x0000010,
        Attr_XmlCompress         = 0x0000020,
        Attr_TabCloseIsTool      = 0x0000040,
        Attr_AllTabsClose        = 0x0000080,
        Attr_KeepTabSizeNoClose  = 0x0000100,
        Attr_OpaqueUndock        = 0x0000200,
        Attr_DynamicDragPreview  = 0x0000400,
        Attr_DragPreviewContent  = 0x0000800,
        Attr_DragPreviewFrame    = 0x0001000,
        Attr_AlwaysTabs          = 0x0002000,
        Attr_AreaUndockBtn       = 0x0004000,
        Attr_AreaTabsMenuBtn     = 0x0008000,
        Attr_AreaHideDisabledBtns = 0x0010000,
        Attr_AreaDynamicTabsMenu = 0x0020000,
        Attr_FloatTitle          = 0x0040000,
        Attr_FloatIcon           = 0x0080000,
        Attr_HideCentralTitle    = 0x0100000,
        Attr_FocusHighlight      = 0x0200000,
        Attr_EqualSplit          = 0x0400000,
        Attr_FloatNativeTitle    = 0x0800000,
        Attr_FloatQWidgetTitle   = 0x1000000,
        Attr_MidClickCloseTab    = 0x2000000,
        Attr_DefaultAreaBtns     = Attr_AreaCloseBtn | Attr_AreaUndockBtn | Attr_AreaTabsMenuBtn,
        Attr_DefaultBase         = Attr_DefaultAreaBtns | Attr_ActiveTabClose | Attr_XmlCompress | Attr_FloatTitle,
        Attr_DefaultOpaque       = Attr_DefaultBase | Attr_OpaqueSplitter | Attr_OpaqueUndock,
        Attr_DefaultNonOpaque    = Attr_DefaultBase | Attr_DragPreviewContent,
        Attr_NonOpaqueFrame      = Attr_DefaultNonOpaque | Attr_DragPreviewFrame
    };
    TK_DECLARE_FLAGS(EDockAttributes, EDockAttribute, r_int32);

    enum EDockAutoHideFlag
    {
        AutoHide_Enabled         = 0x01,
        AutoHide_AreaHasBtn      = 0x02,
        AutoHide_BtnTogglesArea  = 0x04,
        AutoHide_BtnCheckable    = 0x08,
        AutoHide_IconOnly        = 0x10,
        AutoHide_MouseOver       = 0x20,
        AutoHide_CloseCollapses  = 0x40,
        AutoHide_Default         = AutoHide_Enabled | AutoHide_AreaHasBtn | AutoHide_CloseCollapses
    };
    TK_DECLARE_FLAGS(EDockAutoHideFlags, EDockAutoHideFlag, r_int32);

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
        return nullptr;
    }

    template <class T>
    void setFlag(T& flags, typename T::enum_type flag, bool bOn = true)
    {
//#if QT_VERSION >= 0x050700
//        flags.setFlag(flag, bOn);
//#else
        if (bOn)
        {
            flags |= flag;
        }
        else
        {
            flags &= ~flag;
        }
//#endif
    }

    template <class QObjectPtr>
    void setToolTip(QObjectPtr obj, const QString& tip)
    {
#ifndef QT_NO_TOOLTIP
        obj->setToolTip(tip);
#else
        Q_UNUSED(obj);
        Q_UNUSED(tip);
#endif
    }

    inline QPoint globalPositionOf(QMouseEvent* e)
    {
#if (QT_VERSION >= QT_VERSION_CHECK(6, 0, 0))
        return e->globalPosition().toPoint();
#else
        return e->globalPos();
#endif
    }

    bool isSideBarArea(EDockAreaState area);
    bool isHorizontalSideBarLocation(ESideBarLocation location);

    QRect globalGeometry(QWidget* pWidget);
    QPixmap createTransparentPixmap(const QPixmap& source, qreal opacity);
    ESideBarLocation toSideBarLocation(EDockAreaState eArea);
    CDockInsertParam dockAreaInsertParameters(EDockAreaState area);

    void setButtonIcon(QAbstractButton* button, QStyle::StandardPixmap standarPixmap, ETitleBarIcon eCustomIconID);
    void repolishStyle(QWidget* pWidget, ERepolishChildOptions eOption = Repolish_Ignore);
    void hideEmptyParentSplitters(CDockSplitter* pSplitter);
    void replaceSplitterWidget(QSplitter* pSplitter, QWidget* pFrom, QWidget* pTo);
}
#endif