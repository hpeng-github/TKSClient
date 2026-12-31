/**
 * StatusBarView.qml — 状态栏 QML 视图
 *
 * 6 个 Zone（从左到右）:
 *   A: 交易状态    B: 行情状态    C: 消息轮播
 *   D: 指数竖向轮播 (StatusBarIndexZone)  E: 自选股横向滚动 (StatusBarWatchZone)  F: 时钟
 */

import QtQuick 2.15
import QtQuick.Layouts 1.15

Item {
    id: root
    height: 34

    readonly property color clrBg:        theme.color("CLR_StatusBar_Base")
    readonly property color clrText:      theme.color("CLR_TXT_Normal")
    readonly property color clrPrimary:   theme.color("CLR_PrimaryNormal")
    readonly property color clrDanger:    theme.color("CLR_StatusDanger")
    readonly property color clrPriceUp:   theme.color("CLR_Price_Up")
    readonly property color clrPriceDown: theme.color("CLR_Price_Down")
    readonly property color clrVLine:     Qt.rgba(1, 1, 1, 0.27)

    readonly property int iconW:   16
    readonly property int hMargin: 8
    readonly property int zoneGap: 12

    readonly property int zoneTradeW:  iconW + 92
    readonly property int zoneQuoteW:  iconW + 104
    readonly property int zoneMsgW:    555
    readonly property int zoneIndexW:  310
    readonly property int zoneWatchW:  660

    function priceColor(colorName) {
        if (colorName === "CLR_Price_Up")   return clrPriceUp
        if (colorName === "CLR_Price_Down") return clrPriceDown
        return clrText
    }
    function quoteStatusText(state) {
        if (state === 2) return "已连接"
        if (state === 1) return "部分连接"
        return "未连接"
    }
    function quoteStatusColor(state) {
        if (state === 2) return Qt.rgba(0x22/255, 0xC5/255, 0x5E/255, 1)
        if (state === 1) return Qt.rgba(0xF5/255, 0x9E/255, 0x0B/255, 1)
        return Qt.rgba(0x94/255, 0xA3/255, 0xB8/255, 1)
    }

    // ── 背景 ──
    Rectangle { anchors.fill: parent; color: clrBg }
    Rectangle {
        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
        height: 1; color: clrVLine
    }

    // ── 主布局：用 anchors 定位，不用 Row ──
    // 从左到右依次排列，每个 Zone 用 anchors.left 绑定前一个的 right + zoneGap

    // ===== Zone A: 交易状态 =====
    Item {
        id: zoneTrade
        anchors.left: parent.left
        anchors.leftMargin: hMargin
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: zoneTradeW
        clip: true

        Canvas {
            id: icoTrade
            x: 0
            anchors.verticalCenter: parent.verticalCenter
            width: 12; height: 14
            onPaint: {
                var ctx = getContext("2d")
                ctx.reset()
                var cy = height / 2
                ctx.strokeStyle = clrText
                ctx.fillStyle = clrText
                ctx.lineWidth = 1.2
                ctx.lineCap = "round"
                ctx.lineJoin = "round"
                ctx.beginPath()
                ctx.roundedRect(0, cy - 3, 10, 7, 1.5, 1.5)
                ctx.stroke()
                ctx.beginPath()
                ctx.moveTo(3, cy - 3); ctx.lineTo(3, cy - 5)
                ctx.lineTo(7, cy - 5); ctx.lineTo(7, cy - 3)
                ctx.stroke()
            }
            Component.onCompleted: requestPaint()
        }

        Row {
            x: iconW
            anchors.verticalCenter: parent.verticalCenter
            spacing: 6
            Text { text: "交易"; color: clrText; font.pixelSize: 13; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter }
            Rectangle { width: 4; height: 4; radius: 2; color: clrText; anchors.verticalCenter: parent.verticalCenter }
            Text { text: "已连接"; color: clrPrimary; font.pixelSize: 13; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter }
        }

        MouseArea { anchors.fill: parent; onClicked: statusModel.onZoneClicked(0); cursorShape: Qt.PointingHandCursor }
    }

    Rectangle { id: vline1; anchors.left: zoneTrade.right; anchors.leftMargin: zoneGap / 2; anchors.verticalCenter: parent.verticalCenter; width: 1; height: parent.height - 10; color: clrVLine }

    // ===== Zone B: 行情状态 =====
    Item {
        id: zoneQuote
        anchors.left: vline1.right
        anchors.leftMargin: zoneGap / 2
        anchors.top: parent.top; anchors.bottom: parent.bottom
        width: zoneQuoteW
        clip: true

        Canvas {
            id: icoQuote
            x: 0
            anchors.verticalCenter: parent.verticalCenter
            width: 12; height: 14
            onPaint: {
                var ctx = getContext("2d")
                ctx.reset()
                var cy = height / 2
                ctx.fillStyle = clrText
                ctx.beginPath(); ctx.roundedRect(0, cy + 1, 2.5, 4, 0.8, 0.8); ctx.fill()
                ctx.beginPath(); ctx.roundedRect(4, cy - 1, 2.5, 6, 0.8, 0.8); ctx.fill()
                ctx.beginPath(); ctx.roundedRect(8, cy - 3, 2.5, 8, 0.8, 0.8); ctx.fill()
            }
            Component.onCompleted: requestPaint()
        }

        Row {
            x: iconW
            anchors.verticalCenter: parent.verticalCenter
            spacing: 6
            Text { text: "行情"; color: clrText; font.pixelSize: 13; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter }
            Rectangle { width: 4; height: 4; radius: 2; color: clrText; anchors.verticalCenter: parent.verticalCenter }
            Text { text: quoteStatusText(statusModel.quoteConnState); color: quoteStatusColor(statusModel.quoteConnState); font.pixelSize: 13; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter }
        }

        MouseArea { anchors.fill: parent; onClicked: statusModel.onZoneClicked(1); cursorShape: Qt.PointingHandCursor }
    }

    Rectangle { id: vline2; anchors.left: zoneQuote.right; anchors.leftMargin: zoneGap / 2; anchors.verticalCenter: parent.verticalCenter; width: 1; height: parent.height - 10; color: clrVLine }

    // ===== Zone C: 消息轮播 =====
    Item {
        id: zoneMsg
        anchors.left: vline2.right
        anchors.leftMargin: zoneGap / 2
        anchors.top: parent.top; anchors.bottom: parent.bottom
        width: zoneMsgW
        clip: true

        Canvas {
            id: icoMsg
            x: 4
            anchors.verticalCenter: parent.verticalCenter
            width: 12; height: 14
            onPaint: {
                var ctx = getContext("2d")
                ctx.reset()
                var cy = height / 2
                ctx.fillStyle = clrText
                ctx.beginPath()
                ctx.roundedRect(0, cy - 4, 11, 7, 2, 2)
                ctx.fill()
                ctx.beginPath()
                ctx.moveTo(2, cy + 2)
                ctx.lineTo(5, cy + 5)
                ctx.lineTo(5, cy + 2)
                ctx.closePath()
                ctx.fill()
            }
            Component.onCompleted: requestPaint()
        }

        Row {
            x: 4 + iconW
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8
            width: parent.width - 4 - iconW - (statusModel.unreadCount > 0 ? 32 : 8)
            Text { text: statusModel.messageCategory; color: statusModel.messageColor !== "" ? statusModel.messageColor : clrText; font.pixelSize: 13; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter }
            Text { text: statusModel.currentMessage; color: clrText; font.pixelSize: 13; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; elide: Text.ElideRight; width: parent.width - (statusModel.messageCategory ? statusModel.messageCategory.length * 12 + 8 : 0); anchors.verticalCenter: parent.verticalCenter }
        }

        Rectangle {
            visible: statusModel.unreadCount > 0
            anchors.right: parent.right; anchors.rightMargin: 8; anchors.verticalCenter: parent.verticalCenter
            width: { var cnt = statusModel.unreadCount > 99 ? "99+" : String(statusModel.unreadCount); return Math.max(14, cnt.length * 7 + 8) }
            height: 14; radius: 7; color: clrDanger
            Text { anchors.centerIn: parent; text: statusModel.unreadCount > 99 ? "99+" : String(statusModel.unreadCount); color: "#FFFFFF"; font.pixelSize: 11; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering }
        }

        MouseArea { anchors.fill: parent; onClicked: statusModel.onZoneClicked(2); cursorShape: Qt.PointingHandCursor }
    }

    Rectangle { id: vline3; anchors.left: zoneMsg.right; anchors.leftMargin: zoneGap / 2; anchors.verticalCenter: parent.verticalCenter; width: 1; height: parent.height - 10; color: clrVLine }

    // ===== Zone D: 指数竖向轮播 =====
    StatusBarIndexZone {
        id: zIndex
        anchors.left: vline3.right
        anchors.leftMargin: zoneGap / 2
        anchors.top: parent.top; anchors.bottom: parent.bottom
        width: zoneIndexW
        clip: true
    }

    Rectangle { id: vline4; anchors.left: zIndex.right; anchors.leftMargin: zoneGap / 2; anchors.verticalCenter: parent.verticalCenter; width: 1; height: parent.height - 10; color: clrVLine }

    // ===== Zone E: 自选股横向滚动（弹性宽度） =====
    StatusBarWatchZone {
        id: zoneWatch
        anchors.left: vline4.right
        anchors.leftMargin: zoneGap / 2
        anchors.top: parent.top; anchors.bottom: parent.bottom
        anchors.right: clockRow.left
        anchors.rightMargin: zoneGap
        clip: true
    }

    // ===== Zone F: 时钟（固定靠右） =====
    Row {
        id: clockRow
        anchors.right: parent.right
        anchors.rightMargin: hMargin
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        spacing: 4

        Canvas {
            id: icoClock
            anchors.verticalCenter: parent.verticalCenter
            width: 12; height: 14
            onPaint: {
                var ctx = getContext("2d")
                ctx.reset()
                var cy = height / 2
                ctx.strokeStyle = clrText
                ctx.fillStyle = clrText
                ctx.lineWidth = 1.2
                ctx.beginPath()
                ctx.arc(5, cy, 5, 0, 2 * Math.PI)
                ctx.stroke()
                ctx.beginPath()
                ctx.moveTo(5, cy); ctx.lineTo(5, cy - 3)
                ctx.moveTo(5, cy); ctx.lineTo(7, cy + 1)
                ctx.stroke()
            }
            Component.onCompleted: requestPaint()
        }

        Text {
            text: statusModel.clockText
            color: clrText
            font.pixelSize: 13
            font.family: "Microsoft YaHei UI"
            renderType: Text.NativeRendering
            anchors.verticalCenter: parent.verticalCenter
        }
    }
}
