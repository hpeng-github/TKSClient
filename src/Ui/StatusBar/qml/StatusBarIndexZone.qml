/**
 * StatusBarIndexZone.qml — 状态栏 Zone D: 指数竖向轮播
 *
 * 每 5 秒切换一条指数，带竖向滑动动画。
 * 用 NumberAnimation + onRunningChanged 替代 SequentialAnimation，
 * 避免场景图同步阻塞自选股滚动动画。
 */

import QtQuick 2.15

Item {
    id: root

    // 主题颜色
    readonly property color clrText:      theme.color("CLR_TXT_Normal")
    readonly property color clrPriceUp:   theme.color("CLR_Price_Up")
    readonly property color clrPriceDown: theme.color("CLR_Price_Down")
    readonly property int iconW: 16

    function priceColor(colorName) {
        if (colorName === "CLR_Price_Up")   return clrPriceUp
        if (colorName === "CLR_Price_Down") return clrPriceDown
        return clrText
    }

    // ── 指数轮播状态 ──
    property int  curIndex: 0
    property real indexOffset: 0

    Timer {
        interval: 5000; repeat: true
        running: statusModel.indices.length > 1
        onTriggered: slideAnim.start()
    }

    NumberAnimation {
        id: slideAnim
        target: root
        property: "indexOffset"
        from: 0.0; to: 1.0
        duration: 400
        easing.type: Easing.OutCubic
        onRunningChanged: {
            if (!running) {
                if (statusModel.indices.length > 0)
                    root.curIndex = (root.curIndex + 1) % statusModel.indices.length
                root.indexOffset = 0.0
            }
        }
    }

    Canvas {
        id: icoIndex
        x: 4
        anchors.verticalCenter: parent.verticalCenter
        width: 12; height: 14
        onPaint: {
            var ctx = getContext("2d")
            ctx.reset()
            var cy = height / 2
            ctx.strokeStyle = clrText
            ctx.fillStyle = clrText
            ctx.lineWidth = 1.4
            ctx.lineCap = "round"
            ctx.lineJoin = "round"
            ctx.beginPath()
            ctx.moveTo(0, cy + 4)
            ctx.lineTo(4, cy)
            ctx.lineTo(8, cy + 2)
            ctx.lineTo(11, cy - 4)
            ctx.stroke()
            ctx.beginPath()
            ctx.arc(11, cy - 4, 1.5, 0, 2 * Math.PI)
            ctx.fill()
        }
        Component.onCompleted: requestPaint()
    }

    Item {
        x: 4 + iconW
        width: parent.width - 4 - iconW
        height: parent.height
        clip: true

        Repeater {
            model: statusModel.indices.length > 0 ? 2 : 0
            Item {
                property int itemIndex: {
                    if (statusModel.indices.length === 0) return 0
                    return index === 0 ? root.curIndex : (root.curIndex + 1) % statusModel.indices.length
                }
                property var indexData: statusModel.indices.length > itemIndex ? statusModel.indices[itemIndex] : null
                y: index === 0 ? -root.indexOffset * parent.height : (1 - root.indexOffset) * parent.height
                width: parent.width; height: parent.height

                Row {
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 12
                    Text { text: indexData ? indexData.name : ""; color: clrText; font.pixelSize: 13; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter }
                    Text { text: indexData ? indexData.value : ""; color: indexData ? priceColor(indexData.colorName) : clrText; font.pixelSize: 15; font.family: "Segoe UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter }
                    Text { text: indexData ? indexData.change : ""; color: indexData ? priceColor(indexData.colorName) : clrText; font.pixelSize: 15; font.family: "Segoe UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter }
                    Text { text: indexData ? indexData.changePct : ""; color: indexData ? priceColor(indexData.colorName) : clrText; font.pixelSize: 15; font.family: "Segoe UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter }
                }
            }
        }
    }

    MouseArea { anchors.fill: parent; onClicked: statusModel.onZoneClicked(3); cursorShape: Qt.PointingHandCursor }
}
