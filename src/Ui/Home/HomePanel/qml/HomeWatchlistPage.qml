/**
 * HomeWatchlistPage.qml — 自选股页 (Page 1)
 */

import QtQuick 2.15
import QtQuick.Layouts 1.15

Flickable {
    id: root
    Layout.fillWidth: true
    Layout.fillHeight: true
    clip: true
    contentWidth: width
    contentHeight: watchColumn.implicitHeight
    flickableDirection: Flickable.VerticalFlick
    boundsBehavior: Flickable.StopAtBounds

    // ── 主题色 ──
    readonly property color clrCard:      theme.color("CLR_BasicBase")
    readonly property color clrCardDeep:  theme.color("CLR_BasicBaseDeep")
    readonly property color clrText:      theme.color("CLR_TXT_Normal")
    readonly property color clrTextDim:   theme.color("CLR_TXT_DetailsNormal")
    readonly property color clrTextHint:  theme.color("CLR_TXT_DisableNormal")
    readonly property color clrUp:        theme.color("CLR_Price_Up_Bright")
    readonly property color clrDown:      theme.color("CLR_Price_Down_Bright")
    readonly property color clrFlat:      theme.color("CLR_Price_Flat_Bright")

    // ── 布局常量 ──
    readonly property int hPad: 32
    readonly property int radiusRow: 6

    // 字体
    readonly property int font9: 9     // pt
    readonly property int font11: 11   // pt

    function priceColor(colorName) {
        if (colorName === "CLR_Price_Up")   return clrUp
        if (colorName === "CLR_Price_Down") return clrDown
        return clrFlat
    }

    ColumnLayout {
        id: watchColumn
        width: parent.width
        spacing: 4

        // 表头
        Rectangle {
            Layout.leftMargin: hPad; Layout.rightMargin: hPad
            Layout.fillWidth: true; Layout.preferredHeight: 36
            radius: radiusRow; color: clrCardDeep

            Row {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                Text { width: parent.width*0.18; text: "代码";   color: clrTextDim; font.pointSize: font9; font.bold: true; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter }
                Text { width: parent.width*0.22; text: "名称";   color: clrTextDim; font.pointSize: font9; font.bold: true; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter }
                Text { width: parent.width*0.18; text: "现价";   color: clrTextDim; font.pointSize: font9; font.bold: true; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter; horizontalAlignment: Text.AlignHCenter }
                Text { width: parent.width*0.20; text: "涨跌幅"; color: clrTextDim; font.pointSize: font9; font.bold: true; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter; horizontalAlignment: Text.AlignHCenter }
                Text { width: parent.width*0.22; text: "成交量"; color: clrTextDim; font.pointSize: font9; font.bold: true; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter; horizontalAlignment: Text.AlignRight }
            }
        }

        Repeater {
            model: homeModel.watchlist
            delegate: Rectangle {
                Layout.leftMargin: hPad; Layout.rightMargin: hPad
                Layout.fillWidth: true; Layout.preferredHeight: 40
                radius: radiusRow; color: clrCard

                Row {
                    anchors.fill: parent
                    anchors.leftMargin: 12; anchors.rightMargin: 12

                    Text { width: parent.width*0.18; text: model.code;      color: clrText; font.pointSize: font9; font.family: "Segoe UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter }
                    Text { width: parent.width*0.22; text: model.name;      color: clrText; font.pointSize: font9; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter; elide: Text.ElideRight }
                    Text { width: parent.width*0.18; text: model.price;     color: priceColor(model.colorName); font.pointSize: font9; font.family: "Segoe UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter; horizontalAlignment: Text.AlignHCenter }
                    Text { width: parent.width*0.20; text: model.changePct; color: priceColor(model.colorName); font.pointSize: font9; font.family: "Segoe UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter; horizontalAlignment: Text.AlignHCenter }
                    Text { width: parent.width*0.22; text: model.volume;    color: clrTextDim; font.pointSize: font9; font.family: "Segoe UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter; horizontalAlignment: Text.AlignRight }
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    hoverEnabled: true
                    onClicked: homeModel.onWatchlistItemClicked(index)
                }
            }
        }

        Text {
            Layout.leftMargin: hPad
            Layout.topMargin: 40
            visible: homeModel.watchlist.count === 0
            text: "暂无自选股"
            color: clrTextHint
            font.pointSize: font11; font.family: "Microsoft YaHei UI"
            renderType: Text.NativeRendering
        }

        Item { Layout.fillWidth: true; Layout.preferredHeight: 12 }
    }
}
