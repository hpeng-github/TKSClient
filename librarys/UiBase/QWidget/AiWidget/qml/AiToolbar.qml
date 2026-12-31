import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/// AI 顶部工具栏 — 模型选择 + 设置 + 清空 + 关闭
Item {
    id: root

    // ── 属性（从主文件传入）──
    property string currentModelName: "Auto"

    // ── 颜色 ──
    readonly property color barBg:       theme.color("CLR_Toolbar_Base")
    readonly property color textNormal:  theme.color("CLR_TXT_Normal")
    readonly property color textMuted:   theme.color("CLR_TXT_DetailsNormal")
    readonly property color assistantBg: theme.color("CLR_BasicBase")
    readonly property color inputBg:     theme.color("CLR_BasicHover")
    readonly property color lineClr:     theme.color("CLR_BasicBorder")
    readonly property color splitterClr: theme.color("CLR_LINE_SPILTTER")
    readonly property color primaryClr:  theme.color("CLR_PrimaryNormal")

    readonly property string fontFamily: "Microsoft YaHei UI"
    readonly property int fsSM: 12

    signal settingsClicked()
    signal clearClicked()
    signal closeClicked()
    signal modelBtnClicked()

    Rectangle {
        anchors.fill: parent
        color: "transparent"

        // 底部渐变分割线：中间实色向两侧渐淡，有分隔感但不突兀
        Rectangle {
            anchors.bottom: parent.bottom; width: parent.width; height: 1
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: Qt.rgba(0, 0, 0, 0) }
                GradientStop { position: 0.15; color: lineClr }
                GradientStop { position: 0.85; color: lineClr }
                GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0) }
            }
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 10
            spacing: 4

            Image {
                source: chatView.aiIconUrl
                Layout.preferredHeight: 28
                Layout.preferredWidth: 160
                fillMode: Image.PreserveAspectFit
                smooth: true
                mipmap: true
                Layout.alignment: Qt.AlignVCenter
            }

            Item { Layout.fillWidth: true }

            // 模型选择按钮
            Rectangle {
                Layout.preferredWidth: 210; Layout.preferredHeight: 30; radius: 6
                color: modelBtnMa.containsMouse ? inputBg : assistantBg
                border.color: modelBtnMa.containsMouse ? primaryClr : lineClr
                border.width: 1
                Layout.alignment: Qt.AlignVCenter

                MouseArea {
                    id: modelBtnMa; anchors.fill: parent; hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.modelBtnClicked()
                }

                Row {
                    anchors.fill: parent
                    anchors.leftMargin: 14; anchors.rightMargin: 8
                    spacing: 0

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: root.currentModelName; color: textNormal
                        font.pixelSize: fsSM; font.family: fontFamily
                        renderType: Text.NativeRendering
                        elide: Text.ElideRight
                        width: parent.width - 22
                    }

                    Canvas {
                        width: 8; height: 5
                        anchors.verticalCenter: parent.verticalCenter
                        x: parent.width - 18
                        onPaint: {
                            var ctx = getContext("2d"); ctx.reset();
                            ctx.strokeStyle = textMuted; ctx.lineWidth = 2; ctx.lineCap = "round";
                            ctx.beginPath();
                            ctx.moveTo(0, 0); ctx.lineTo(4, 4); ctx.lineTo(8, 0);
                            ctx.stroke();
                        }
                    }
                }
            }

            // 设置按钮
            Rectangle {
                Layout.preferredWidth: 40; Layout.preferredHeight: 30; radius: 6
                color: settingsMa.containsMouse ? inputBg : "transparent"
                Layout.alignment: Qt.AlignVCenter
                Text {
                    anchors.centerIn: parent; text: "设置"
                    color: settingsMa.containsMouse ? textNormal : textMuted
                    font.pixelSize: fsSM; font.family: fontFamily
                    renderType: Text.NativeRendering
                }
                MouseArea { id: settingsMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor;
                    onClicked: root.settingsClicked() }
            }

            // 清空按钮
            Rectangle {
                Layout.preferredWidth: 40; Layout.preferredHeight: 30; radius: 6
                color: clearMa.containsMouse ? inputBg : "transparent"
                Layout.alignment: Qt.AlignVCenter
                Text {
                    anchors.centerIn: parent; text: "清空"
                    color: clearMa.containsMouse ? textNormal : textMuted
                    font.pixelSize: fsSM; font.family: fontFamily
                    renderType: Text.NativeRendering
                }
                MouseArea { id: clearMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor;
                    onClicked: root.clearClicked() }
            }

            // 关闭按钮
            Rectangle {
                Layout.preferredWidth: 26; Layout.preferredHeight: 26; radius: 6
                color: closeMa.containsMouse ? inputBg : "transparent"
                Layout.alignment: Qt.AlignVCenter
                Text {
                    anchors.centerIn: parent; text: "✕"
                    color: closeMa.containsMouse ? textNormal : textMuted
                    font.pixelSize: fsSM; font.family: fontFamily
                    renderType: Text.NativeRendering
                }
                MouseArea { id: closeMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor;
                    onClicked: root.closeClicked() }
            }
        }
    }
}
