import QtQuick

/// 主窗口标题栏 — QML 渲染
/// 左侧：[菜单切换] [图标] [应用名]
/// 右侧：[最小化] [最大化] [关闭]
/// 所有图标均由 Canvas 直接绘制，不依赖 C++ SVG 着色

Item {
    id: root

    readonly property color bgColor:      theme.color("CLR_TitleBar_Base")
    readonly property color borderColor:  theme.color("CLR_TitleBar_Border")
    readonly property color titleTextClr: theme.color("CLR_TitleBar_Text")
    readonly property color iconClr:      theme.color("CLR_TXT_Normal")
    readonly property color iconHoverClr: theme.color("CLR_TXT_DetailsNormal")

    // 主题强调色
    readonly property color accentClr:    theme.color("CLR_TXT_DetailsNormal")
    readonly property color titleInk:     "#0D2A4A"     // 深海军蓝 — 万花筒，最高对比
    readonly property color subtitleClr:  "#1A3D7A"     // 深蓝 — 智能交易系统

    // ── 背景 ──
    Rectangle {
        anchors.fill: parent
        color: root.bgColor
    }

    // ── 底部分割线 ──
    Rectangle {
        width: parent.width
        height: 1
        anchors.bottom: parent.bottom
        color: root.borderColor
        opacity: 0.6
    }

    // ── 菜单切换按钮 ──
    Item {
        id: menuBtn
        width: 36
        height: 36
        x: 8
        anchors.verticalCenter: parent.verticalCenter

        Rectangle {
            anchors.fill: parent
            radius: 6
            color: menuMA.containsMouse ? Qt.rgba(0.5, 0.5, 0.5, 0.3) : "transparent"
        }

        // 三横线菜单图标
        Canvas {
            anchors.centerIn: parent
            width: 18; height: 18
            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                const c = menuMA.containsMouse ? root.iconHoverClr : root.iconClr
                ctx.strokeStyle = c
                ctx.lineWidth = 1.8
                ctx.lineCap = "round"
                for (let i = 0; i < 3; i++) {
                    const y = 4 + i * 5
                    ctx.beginPath()
                    ctx.moveTo(2, y)
                    ctx.lineTo(16, y)
                    ctx.stroke()
                }
            }
            Component.onCompleted: requestPaint()
        }

        MouseArea {
            id: menuMA
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onEntered: parent.children[1].requestPaint()
            onExited: parent.children[1].requestPaint()
            onClicked: titleModel.onButtonClicked(0)
        }
    }

    // ── 标题区 — 手写体统一风格 + 深墨蓝色系 ──
    Row {
        spacing: 10
        anchors.left: menuBtn.right
        anchors.leftMargin: 12
        anchors.verticalCenter: parent.verticalCenter

        // 主标题 — 万花筒（深墨蓝，手写体）
        Text {
            text: "萬花筒"
            color: root.titleInk
            font.pixelSize: 20
            font.family: artFontName || "Microsoft YaHei UI"
            font.weight: Font.DemiBold
            renderType: Text.NativeRendering
            anchors.verticalCenter: parent.verticalCenter
        }

        // 竖分隔线
        Rectangle {
            width: 1
            height: 20
            color: root.titleInk
            opacity: 0.25
            anchors.verticalCenter: parent.verticalCenter
        }

        // 副标题 — 智能交易系统（明蓝，同手写体保持统一）
        Text {
            text: "智能交易系統"
            color: root.subtitleClr
            font.pixelSize: 15
            font.family: artFontName || "Microsoft YaHei UI"
            font.weight: Font.Normal
            renderType: Text.NativeRendering
            anchors.verticalCenter: parent.verticalCenter
        }
    }

    // ── 最小化按钮 ──
    Item {
        id: minBtn
        width: 46
        height: 32
        anchors.right: maxBtn.left
        anchors.top: parent.top

        Rectangle {
            anchors.fill: parent
            color: minMA.containsMouse ? Qt.rgba(0.5, 0.5, 0.5, 0.15) : "transparent"
        }

        Canvas {
            anchors.centerIn: parent
            width: 16; height: 16
            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                ctx.strokeStyle = minMA.containsMouse ? root.iconHoverClr : root.iconClr
                ctx.lineWidth = 1.6
                ctx.lineCap = "round"
                ctx.beginPath()
                ctx.moveTo(2, 8)
                ctx.lineTo(14, 8)
                ctx.stroke()
            }
            Component.onCompleted: requestPaint()
        }

        MouseArea {
            id: minMA
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onEntered: parent.children[1].requestPaint()
            onExited: parent.children[1].requestPaint()
            onClicked: titleModel.onButtonClicked(1)
        }
    }

    // ── 最大化按钮 ──
    Item {
        id: maxBtn
        width: 46
        height: 32
        anchors.right: closeBtn.left
        anchors.top: parent.top

        Rectangle {
            anchors.fill: parent
            color: maxMA.containsMouse ? Qt.rgba(0.5, 0.5, 0.5, 0.15) : "transparent"
        }

        Canvas {
            anchors.centerIn: parent
            width: 16; height: 16
            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                ctx.strokeStyle = maxMA.containsMouse ? root.iconHoverClr : root.iconClr
                ctx.lineWidth = 1.6
                ctx.lineJoin = "round"
                ctx.strokeRect(3, 3, 10, 10)
            }
            Component.onCompleted: requestPaint()
        }

        MouseArea {
            id: maxMA
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onEntered: parent.children[1].requestPaint()
            onExited: parent.children[1].requestPaint()
            onClicked: titleModel.onButtonClicked(2)
        }
    }

    // ── 关闭按钮 ──
    Item {
        id: closeBtn
        width: 46
        height: 32
        anchors.right: parent.right
        anchors.top: parent.top

        Rectangle {
            anchors.fill: parent
            color: closeMA.containsMouse ? "#E04040" : "transparent"
        }

        Canvas {
            anchors.centerIn: parent
            width: 16; height: 16
            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                ctx.strokeStyle = closeMA.containsMouse ? "#FFFFFF" : root.iconClr
                ctx.lineWidth = 1.6
                ctx.lineCap = "round"
                ctx.beginPath()
                ctx.moveTo(3, 3)
                ctx.lineTo(13, 13)
                ctx.moveTo(13, 3)
                ctx.lineTo(3, 13)
                ctx.stroke()
            }
            Component.onCompleted: requestPaint()
        }

        MouseArea {
            id: closeMA
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onEntered: parent.children[1].requestPaint()
            onExited: parent.children[1].requestPaint()
            onClicked: titleModel.onButtonClicked(3)
        }
    }
}
