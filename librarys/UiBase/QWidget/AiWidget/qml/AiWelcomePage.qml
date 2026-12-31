import QtQuick
import QtQuick.Layouts

/// AI 欢迎页 — 大图标 + 标题 + 副标题 + 功能卡片网格
Item {
    id: root

    property string welcomeTitle: "AI 助手"
    property string welcomeSubtitle: ""
    property var cardsModel: null
    property int scrollMarginH: 16
    property int cardColumns: 3  // 主界面3列，策略面板2列
    readonly property int cardMaxW: 300 * cardColumns + 8 * (cardColumns - 1)

    // ── 颜色 ──
    readonly property color textNormal:  theme.color("CLR_TXT_Normal")
    readonly property color textMuted:   theme.color("CLR_TXT_DetailsNormal")
    readonly property color textInvert:  theme.color("CLR_TXT_InvertNormal")
    readonly property color assistantBg: theme.color("CLR_BasicBase")
    readonly property color inputBg:     theme.color("CLR_BasicHover")
    readonly property color lineClr:     theme.color("CLR_BasicBorder")
    readonly property color primaryClr:  theme.color("CLR_PrimaryNormal")
    readonly property color primaryHover: theme.color("CLR_PrimaryHover")

    readonly property string fontFamily: "Microsoft YaHei UI"
    readonly property int fsSM: 12
    readonly property int fsMD: 13
    readonly property int fsLG: 14
    readonly property int fsXXL: 22

    // 作为 ListView header 时, parent 是 contentItem;
    // 作为独立 Item 时, parent 是父容器
    property int containerWidth: (parent && parent.width > 0) ? parent.width : 400

    width: containerWidth
    height: welcomeCol.implicitHeight + 72

    ColumnLayout {
        id: welcomeCol
        x: Math.max(scrollMarginH, (containerWidth - width) / 2)
        y: 36
        width: Math.min(containerWidth - scrollMarginH * 2, cardMaxW)
        spacing: 14

        // AI 大图标（56x56, 带环边框）
        Rectangle {
            width: 56; height: 56; radius: 28
            color: primaryClr
            border.color: primaryHover; border.width: 2
            Layout.alignment: Qt.AlignHCenter

            Text {
                anchors.centerIn: parent; text: "AI"; color: textInvert
                font.pixelSize: 20; font.bold: true; font.family: fontFamily
                renderType: Text.NativeRendering
            }
        }

        // 标题（22px bold）
        Text {
            text: welcomeTitle; color: textNormal
            font.pixelSize: fsXXL; font.bold: true; font.family: fontFamily
            renderType: Text.NativeRendering
            Layout.alignment: Qt.AlignHCenter
        }

        // 副标题（13px）
        Text {
            width: parent.width
            text: welcomeSubtitle; color: textMuted
            font.pixelSize: fsMD; font.family: fontFamily
            renderType: Text.NativeRendering
            wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter
            Layout.alignment: Qt.AlignHCenter
        }

        Item { Layout.preferredWidth: 1; Layout.preferredHeight: 8 }

        // 功能卡片网格
        GridLayout {
            id: cardGrid
            Layout.fillWidth: true
            Layout.maximumWidth: cardColumns === 2 ? 300 * cardColumns + 8 : -1
            Layout.alignment: cardColumns === 2 ? Qt.AlignHCenter : Qt.AlignLeft
            columns: cardColumns; columnSpacing: 8; rowSpacing: 8

            Repeater {
                model: cardsModel
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 72; radius: 10
                    color: wCardMa.containsMouse ? inputBg : assistantBg
                    border.color: wCardMa.containsMouse ? primaryClr : lineClr
                    border.width: 1

                    MouseArea {
                        id: wCardMa; anchors.fill: parent; hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: chatView.onWelcomeCardClicked(model.actionId)
                    }

                    Row {
                        anchors.fill: parent; anchors.margins: 12; spacing: 10

                        Rectangle {
                            width: 36; height: 36; radius: 18
                            color: primaryClr
                            anchors.verticalCenter: parent.verticalCenter
                            Text {
                                anchors.centerIn: parent
                                text: model.badge || ""
                                color: textInvert
                                font.pixelSize: 16; font.bold: true
                                font.family: fontFamily
                                renderType: Text.NativeRendering
                            }
                        }

                        Column {
                            width: parent.width - 36 - 10
                            spacing: 4
                            anchors.verticalCenter: parent.verticalCenter

                            Text {
                                width: parent.width
                                text: model.title || ""
                                color: primaryClr
                                font.pixelSize: fsLG; font.bold: true
                                font.family: fontFamily
                                renderType: Text.NativeRendering
                                wrapMode: Text.Wrap; maximumLineCount: 2
                                elide: Text.ElideRight
                                horizontalAlignment: Text.AlignLeft
                            }
                            Text {
                                width: parent.width
                                text: model.desc || ""
                                color: textMuted
                                font.pixelSize: fsSM
                                font.family: fontFamily
                                renderType: Text.NativeRendering
                                elide: Text.ElideRight
                            }
                        }
                    }
                }
            }
        }
    }
}
