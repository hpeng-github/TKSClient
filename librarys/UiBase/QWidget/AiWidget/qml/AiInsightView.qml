import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/// AI 洞察面板 — QML 实现
Item {
    id: root

    readonly property color bgColor:      theme.color("CLR_WIDGET_Normal")
    readonly property color baseBg:       theme.color("CLR_BasicBase")
    readonly property color borderClr:    theme.color("CLR_BasicBorder")
    readonly property color splitterClr:  theme.color("CLR_LINE_SPILTTER")
    readonly property color textNormal:   theme.color("CLR_TXT_Normal")
    readonly property color textMuted:    theme.color("CLR_TXT_DetailsNormal")
    readonly property color primaryClr:   theme.color("CLR_PrimaryNormal")
    readonly property string fontFamily:  "Microsoft YaHei UI"

    Rectangle {
        anchors.fill: parent; color: bgColor
        Rectangle { anchors.right: parent.right; anchors.top: parent.top; anchors.bottom: parent.bottom; width: 1; color: splitterClr }
    }

    ColumnLayout {
        anchors.fill: parent; anchors.margins: 12; spacing: 8

        Text {
            text: insightView.title; color: textNormal
            font.pointSize: 11; font.bold: true; font.family: fontFamily; renderType: Text.NativeRendering
            Layout.fillWidth: true; elide: Text.ElideRight
        }

        ScrollView {
            Layout.fillWidth: true; Layout.fillHeight: true

            TextArea {
                id: contentArea
                readOnly: true; text: insightView.content; color: textMuted
                font.pointSize: 10; font.family: fontFamily; renderType: Text.NativeRendering
                wrapMode: TextArea.Wrap; textFormat: TextArea.RichText
                background: Rectangle { color: baseBg; border.color: borderClr; border.width: 1; radius: 8 }
            }
        }
    }
}
