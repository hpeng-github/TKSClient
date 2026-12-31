/**
 * StatusBarWatchZone.qml — 状态栏 Zone E: 自选股横向滚动
 */

import QtQuick 2.15

Item {
    id: root

    readonly property color clrText:      theme.color("CLR_TXT_Normal")
    readonly property color clrPriceUp:   theme.color("CLR_Price_Up")
    readonly property color clrPriceDown: theme.color("CLR_Price_Down")

    function priceColor(colorName) {
        if (colorName === "CLR_Price_Up")   return clrPriceUp
        if (colorName === "CLR_Price_Down") return clrPriceDown
        return clrText
    }

    property var items: statusModel.watchlist || []
    property var watchNames:      statusModel.watchNames      || []
    property var watchPrices:     statusModel.watchPrices     || []
    property var watchChanges:    statusModel.watchChanges    || []
    property var watchChangePcts: statusModel.watchChangePcts || []
    property var watchColors:     statusModel.watchColors     || []

    readonly property int itemGap: 28
    readonly property int textGap: 12
    readonly property real scrollSpeed: 35   // px/s
    readonly property int itemCount: items.length

    // 数值列固定宽度：用 TextMetrics 同步量取模板宽度（Segoe UI 数字等宽），
    // 行情跳动只改文本不改布局，避免 Row 重排 / 滚动动画反复重启
    readonly property real priceColW:  Math.ceil(priceMetrics.advanceWidth)
    readonly property real changeColW: Math.ceil(changeMetrics.advanceWidth)
    readonly property real pctColW:    Math.ceil(pctMetrics.advanceWidth)

    TextMetrics { id: priceMetrics;  font.pixelSize: 15; font.family: "Segoe UI"; text: "00000.00" }
    TextMetrics { id: changeMetrics; font.pixelSize: 15; font.family: "Segoe UI"; text: "+0000.00" }
    TextMetrics { id: pctMetrics;    font.pixelSize: 15; font.family: "Segoe UI"; text: "+000.00%" }

    // 两份内容排在同一条 Row 中，一份内容的循环周期 = 第二份首条的起始 x
    // = 一份内容宽 + 条目间距；单轮位移取 unitW 即首尾无缝
    readonly property real unitW: itemCount > 0 && track.width > 0
                                  ? (track.width + itemGap) / 2 : 0

    clip: true

    Component {
        id: watchItemComp
        Row {
            property int itemIndex: index % root.itemCount
            height: parent.height
            spacing: root.textGap
            anchors.verticalCenter: parent.verticalCenter

            Text {
                text: root.watchNames[parent.itemIndex] || ""
                color: root.clrText
                font.pixelSize: 13; font.family: "Microsoft YaHei UI"
                renderType: Text.NativeRendering
                anchors.verticalCenter: parent.verticalCenter
            }
            Text {
                text: root.watchPrices[parent.itemIndex] || ""
                color: root.priceColor(root.watchColors[parent.itemIndex] || "")
                font.pixelSize: 15; font.family: "Segoe UI"
                renderType: Text.NativeRendering
                width: root.priceColW
                anchors.verticalCenter: parent.verticalCenter
            }
            Text {
                text: root.watchChanges[parent.itemIndex] || ""
                color: root.priceColor(root.watchColors[parent.itemIndex] || "")
                font.pixelSize: 15; font.family: "Segoe UI"
                renderType: Text.NativeRendering
                width: root.changeColW
                anchors.verticalCenter: parent.verticalCenter
            }
            Text {
                text: root.watchChangePcts[parent.itemIndex] || ""
                color: root.priceColor(root.watchColors[parent.itemIndex] || "")
                font.pixelSize: 15; font.family: "Segoe UI"
                renderType: Text.NativeRendering
                width: root.pctColW
                anchors.verticalCenter: parent.verticalCenter
            }
        }
    }

    Item {
        id: mover
        height: parent.height
        anchors.verticalCenter: parent.verticalCenter

        // 注: QQuickWidget 在 GUI 线程渲染, Animator(XAnimator) 无法绕开主线程阻塞,
        // 所以保持 NumberAnimation, 由源头(首页隐藏页不再刷新)保证主线程不卡顿
        NumberAnimation on x {
            id: scrollAnim
            from: 0; to: 0
            duration: 1000; loops: Animation.Infinite
            running: false
        }

        Row {
            id: track
            height: parent.height
            spacing: root.itemGap
            anchors.verticalCenter: parent.verticalCenter

            Repeater {
                model: root.itemCount > 0 ? root.itemCount * 2 : 0
                delegate: watchItemComp
            }
        }
    }

    onUnitWChanged: updateAnim()
    onWidthChanged: updateAnim()

    function updateAnim() {
        if (itemCount === 0 || unitW <= 0 || unitW <= width) {
            scrollAnim.stop()
            return
        }
        // 目标位移未变时不打断当前滚动
        if (scrollAnim.running && Math.abs(scrollAnim.to + unitW) < 0.5)
            return
        scrollAnim.stop()
        scrollAnim.from = 0
        scrollAnim.to = -unitW
        scrollAnim.duration = unitW / scrollSpeed * 1000
        scrollAnim.running = true
    }

    MouseArea { anchors.fill: parent; onClicked: statusModel.onZoneClicked(4); cursorShape: Qt.PointingHandCursor }
}
