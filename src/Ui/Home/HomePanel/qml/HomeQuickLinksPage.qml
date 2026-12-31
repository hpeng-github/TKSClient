/**
 * HomeQuickLinksPage.qml — 快捷入口页 (Page 3)
 */

import QtQuick 2.15
import QtQuick.Layouts 1.15

Flickable {
    id: root
    Layout.fillWidth: true
    Layout.fillHeight: true
    clip: true
    contentWidth: width
    contentHeight: quickColumn.implicitHeight
    flickableDirection: Flickable.VerticalFlick
    boundsBehavior: Flickable.StopAtBounds

    // ── 主题色 ──
    readonly property color clrCard:      theme.color("CLR_BasicBase")
    readonly property color clrCardDeep:  theme.color("CLR_BasicBaseDeep")
    readonly property color clrText:      theme.color("CLR_TXT_Normal")
    readonly property color clrTextDim:   theme.color("CLR_TXT_DetailsNormal")
    readonly property color clrAccent:    theme.color("CLR_PrimaryNormal")

    // ── 布局常量 ──
    readonly property int hPad: 32
    readonly property int radiusRow: 6

    // 字体
    readonly property int font9: 9     // pt

    ColumnLayout {
        id: quickColumn
        width: parent.width
        spacing: 4

        Rectangle {
            Layout.leftMargin: hPad; Layout.rightMargin: hPad
            Layout.fillWidth: true; Layout.preferredHeight: 36
            radius: radiusRow; color: clrCardDeep

            Row {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                Text { width: parent.width*0.25; text: "名称";   color: clrTextDim; font.pointSize: font9; font.bold: true; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter }
                Text { width: parent.width*0.55; text: "说明";   color: clrTextDim; font.pointSize: font9; font.bold: true; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter }
                Text { width: parent.width*0.20; text: "快捷键"; color: clrTextDim; font.pointSize: font9; font.bold: true; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter; horizontalAlignment: Text.AlignRight }
            }
        }

        Repeater {
            model: homeModel.quickActions
            delegate: Rectangle {
                Layout.leftMargin: hPad; Layout.rightMargin: hPad
                Layout.fillWidth: true; Layout.preferredHeight: 40
                radius: radiusRow; color: clrCard

                Row {
                    anchors.fill: parent
                    anchors.leftMargin: 12; anchors.rightMargin: 12

                    Text { width: parent.width*0.25; text: modelData.name;     color: clrText;   font.pointSize: font9; font.bold: true; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter }
                    Text { width: parent.width*0.55; text: modelData.desc;     color: clrTextDim; font.pointSize: font9; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter; elide: Text.ElideRight }
                    Text { width: parent.width*0.20; text: modelData.shortcut; color: clrAccent;  font.pointSize: font9; font.family: "Segoe UI"; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter; horizontalAlignment: Text.AlignRight }
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    hoverEnabled: true
                    onClicked: homeModel.onActionClicked(index)
                }
            }
        }

        Item { Layout.fillWidth: true; Layout.preferredHeight: 12 }
    }
}
