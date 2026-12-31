import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/// AI 输入区 — 快捷操作按钮 + 文本输入框 + 发送/终止按钮
Item {
    id: root

    property bool isStreaming: false
    property var quickActions: []

    // ── 颜色 ──
    readonly property color bgColor:       theme.color("CLR_WIDGET_Normal")
    readonly property color textNormal:    theme.color("CLR_TXT_Normal")
    readonly property color textMuted:     theme.color("CLR_TXT_DetailsNormal")
    readonly property color textInvert:    theme.color("CLR_TXT_InvertNormal")
    readonly property color assistantBg:   theme.color("CLR_BasicBase")
    readonly property color inputBg:       theme.color("CLR_BasicHover")
    readonly property color searchBg:      theme.color("CLR_Search_Base")
    readonly property color searchBorder:  theme.color("CLR_Search_Border")
    readonly property color lineClr:       theme.color("CLR_BasicBorder")
    readonly property color splitterClr:   theme.color("CLR_LINE_SPILTTER")
    readonly property color primaryClr:    theme.color("CLR_PrimaryNormal")
    readonly property color primaryHover:  theme.color("CLR_PrimaryHover")
    readonly property color primaryPress:  theme.color("CLR_PrimaryPress")
    readonly property color dangerClr:     theme.color("CLR_StatusDanger")

    readonly property string fontFamily: "Microsoft YaHei UI"
    readonly property int fsSM: 12
    readonly property int fsMD: 13
    readonly property int fsLG: 14

    implicitHeight: inputCol.implicitHeight + 18

    Rectangle { anchors.fill: parent; color: bgColor }

    Column {
        id: inputCol
        anchors.left: parent.left; anchors.right: parent.right
        anchors.top: parent.top
        anchors.leftMargin: 12; anchors.rightMargin: 12
        anchors.topMargin: 8
        spacing: 6

        // 快捷操作按钮行
        Flickable {
            width: parent.width
            height: 26
            visible: true
            contentWidth: quickRow.width
            contentHeight: quickRow.height
            clip: true
            flickableDirection: Flickable.HorizontalFlick
            boundsBehavior: Flickable.StopAtBounds

            Row {
                id: quickRow
                spacing: 8

                Repeater {
                    model: quickActions
                    Rectangle {
                        width: qText.implicitWidth + 24; height: 26; radius: 14
                        color: qMa.containsMouse ? inputBg : assistantBg
                        border.color: qMa.containsMouse ? primaryClr : lineClr
                        border.width: 1

                        MouseArea {
                            id: qMa; anchors.fill: parent; hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: chatView.onQuickAction(modelData.id, modelData.label)
                        }

                        Text {
                            id: qText; anchors.centerIn: parent
                            text: modelData.label
                            color: qMa.containsMouse ? textNormal : textMuted
                            font.pixelSize: fsSM; font.family: fontFamily
                            renderType: Text.NativeRendering
                        }
                    }
                }
            }
        }

        // 输入框 + 发送按钮
        Row {
            width: parent.width
            spacing: 8

            Rectangle {
                width: parent.width - (isStreaming ? 100 : 80) - 8
                height: Math.max(80, Math.min(inputEdit.implicitHeight, 150))
                radius: 10
                color: searchBg
                border.color: inputEdit.activeFocus ? primaryClr : lineClr
                border.width: 1

                TextArea {
                    id: inputEdit
                    anchors.fill: parent
                    anchors.margins: 8
                    anchors.leftMargin: 12; anchors.rightMargin: 12
                    placeholderText: "输入消息，Enter 发送，Shift+Enter 换行..."
                    placeholderTextColor: theme.isDark ? "#7C8AA0" : theme.color("CLR_Search_Placeholder")
                    color: textNormal
                    font.pixelSize: fsLG; font.family: fontFamily
                    wrapMode: TextArea.Wrap
                    background: Rectangle { color: "transparent" }
                    renderType: Text.NativeRendering
                    selectByMouse: true
                    // 阻止键盘事件冒泡到主窗口(避免触发全局搜索等快捷键)
                    focus: true
                    activeFocusOnTab: true

                    Keys.onReturnPressed: (event) => {
                        if (event.modifiers === Qt.NoModifier) { doSend(); event.accepted = true; }
                    }
                    // 拦截所有按键, 防止冒泡
                    Keys.onPressed: (event) => {
                        // 放行文本输入/编辑相关按键, 拦截功能键
                        if (event.key === Qt.Key_F1 || event.key === Qt.Key_F2 ||
                            event.key === Qt.Key_F3 || event.key === Qt.Key_F4 ||
                            event.key === Qt.Key_F5 || event.key === Qt.Key_F6 ||
                            event.key === Qt.Key_F7 || event.key === Qt.Key_F8 ||
                            event.key === Qt.Key_F9 || event.key === Qt.Key_F10 ||
                            event.key === Qt.Key_F11 || event.key === Qt.Key_F12)
                            event.accepted = true;
                    }
                    function doSend() {
                        var msg = text.trim();
                        if (msg.length > 0) { chatView.sendMessage(msg); text = ""; }
                    }
                }
            }

            // 发送按钮（同C++: 图标+文字）
            Rectangle {
                width: 80; height: 36; radius: 8
                color: isStreaming ? (sendMa.containsMouse ? dangerClr : "transparent") : (sendMa.containsMouse ? primaryHover : (sendMa.pressed ? primaryPress : primaryClr))
                border.color: dangerClr; border.width: isStreaming ? 1 : 0
                anchors.verticalCenter: parent.verticalCenter

                MouseArea {
                    id: sendMa; anchors.fill: parent; hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (isStreaming) chatView.abortStream();
                        else inputEdit.doSend();
                    }
                }

                Row {
                    anchors.centerIn: parent
                    spacing: 6

                    Image {
                        width: 14; height: 14
                        anchors.verticalCenter: parent.verticalCenter
                        source: chatView.svgColoredUrl(
                            isStreaming
                                ? "qrc:///ai_widget/image/svg/AiWidget/tk_img_ai_abort.svg"
                                : "qrc:///ai_widget/image/svg/AiWidget/tk_img_ai_send.svg",
                            (isStreaming
                                ? (sendMa.containsMouse ? "#FFFFFF" : dangerClr)
                                : textInvert).toString())
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                        sourceSize: Qt.size(14, 14)
                    }

                    Text {
                        text: isStreaming ? "终止" : "发送"
                        color: isStreaming
                            ? (sendMa.containsMouse ? "#FFFFFF" : dangerClr)
                            : textInvert
                        font.pixelSize: fsMD; font.bold: !isStreaming
                        font.family: fontFamily
                        renderType: Text.NativeRendering
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
            }
        }
    }
}
