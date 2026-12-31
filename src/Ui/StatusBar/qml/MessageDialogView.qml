/**
 * MessageDialogView.qml — 消息中心对话框 QML 内容
 *
 * 由 CMessageDialogView 加载，dialogModel 提供：
 *   - notifications: QVariantList (filtered, newest first)
 *   - currentFilter: int (-1=all, 0=init, 1=quote, 2=trade, 3=system)
 *   - setFilter(int), copyAll(), clearAll(), copyItem(int)
 *   - closeRequested() signal
 */

import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Item {
    id: root

    readonly property color clrBg:        theme.color("CLR_Dialog_Bg")
    readonly property color clrText:      theme.color("CLR_Dialog_TitleText")
    readonly property color clrTextMuted: theme.isDark ? "#64748B" : "#64748B"
    readonly property color clrPrimary:   theme.color("CLR_PrimaryNormal")
    readonly property color clrDanger:    theme.color("CLR_StatusDanger")
    readonly property color clrBorder:    theme.color("CLR_Dialog_Border")
    readonly property color clrHover:     theme.isDark ? "#1E2838" : "#F1F5F9"
    readonly property color clrCardBg:    theme.isDark ? "#161E2E" : "#FFFFFF"
    readonly property color clrTitleBar:  theme.color("CLR_Dialog_TitleBar")

    // 分类颜色（固定，不随主题切换）
    function categoryColor(cat) {
        switch (cat) {
        case 0:  return "#336699"
        case 1:  return "#8068A0"
        case 2:  return "#2D8C5F"
        case 3:  return "#64748B"
        default: return "#64748B"
        }
    }
    function severityColor(sev) {
        if (sev === 2) return clrDanger
        if (sev === 1) return clrPrimary
        return theme.isDark ? "#475569" : "#94A3B8"
    }

    // 关闭图标: 从 common/tk_img_common_close.svg 取 path, 注入指定颜色生成 data URL
    // (Qt6 移除了 QtGraphicalEffects, 无法用 ColorOverlay 着色, 改用 inline SVG 注色)
    function closeIconSrc(colorHex) {
        var path = "M556.8 512L832 236.8c12.8-12.8 12.8-32 0-44.8-12.8-12.8-32-12.8-44.8 0L512 467.2l-275.2-277.333333c-12.8-12.8-32-12.8-44.8 0-12.8 12.8-12.8 32 0 44.8l275.2 277.333333-277.333333 275.2c-12.8 12.8-12.8 32 0 44.8 6.4 6.4 14.933333 8.533333 23.466666 8.533333s17.066667-2.133333 23.466667-8.533333L512 556.8 787.2 832c6.4 6.4 14.933333 8.533333 23.466667 8.533333s17.066667-2.133333 23.466666-8.533333c12.8-12.8 12.8-32 0-44.8L556.8 512z"
        var c = colorHex.toString().replace("#", "%23")
        return "data:image/svg+xml;utf8,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 1024 1024'><path fill='" + c + "' d='" + path + "'/></svg>"
    }

    property var filterTabs: [
        { id: -1, label: "全部" },
        { id:  0, label: "初始化" },
        { id:  1, label: "行情" },
        { id:  2, label: "交易" },
        { id:  3, label: "系统" }
    ]

    // 背景 + 边框
    Rectangle {
        anchors.fill: parent
        color: clrBg
    }

    // ── 顶部标题栏 ──
    Rectangle {
        id: titleBar
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 56
        color: clrTitleBar

        // 底部分隔线
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            color: clrBorder
        }

        Text {
            text: "消息中心"
            color: clrText
            font.pixelSize: 20
            font.bold: true
            font.family: "Microsoft YaHei UI"
            renderType: Text.NativeRendering
            anchors.left: parent.left
            anchors.leftMargin: 24
            anchors.verticalCenter: parent.verticalCenter
        }

        Text {
            text: dialogModel.notifications ? (dialogModel.notifications.length + " 条") : ""
            color: clrTextMuted
            font.pixelSize: 13
            font.family: "Microsoft YaHei UI"
            renderType: Text.NativeRendering
            anchors.left: parent.left
            anchors.leftMargin: 130
            anchors.verticalCenter: parent.verticalCenter
            visible: dialogModel.notifications && dialogModel.notifications.length > 0
        }

        // 关闭按钮 — SVG 图标 (从 common/tk_img_common_close.svg 取 path, 注入主题色)
        Item {
            id: btnClose
            anchors.right: parent.right
            anchors.rightMargin: 14
            anchors.verticalCenter: parent.verticalCenter
            width: 36; height: 36

            Rectangle {
                anchors.fill: parent
                radius: 6
                color: closeMa.containsMouse ? clrHover : "transparent"
            }

            Image {
                anchors.centerIn: parent
                width: 16; height: 16
                fillMode: Image.PreserveAspectFit
                smooth: true
                sourceSize: Qt.size(48, 48)
                source: closeMa.containsMouse
                    ? closeIconSrc(clrDanger)
                    : closeIconSrc(clrText)
            }

            MouseArea {
                id: closeMa
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: dialogModel.closeRequested()
            }
        }
    }

    // ── 过滤标签栏 ──
    Row {
        id: filterBar
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: titleBar.bottom
        anchors.leftMargin: 24
        anchors.rightMargin: 24
        height: 44
        spacing: 4

        Repeater {
            model: filterTabs
            Rectangle {
                width: 76; height: filterBar.height
                radius: 6
                color: active ? (theme.isDark ? "#2D3548" : "#E8F0FE") : "transparent"
                property int tabId: modelData.id
                property bool active: dialogModel.currentFilter === tabId

                Text {
                    text: modelData.label
                    color: active ? clrPrimary : clrTextMuted
                    font.pixelSize: 14
                    font.bold: active
                    font.family: "Microsoft YaHei UI"
                    renderType: Text.NativeRendering
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.verticalCenter: parent.verticalCenter
                }
                // 激活指示条
                Rectangle {
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 4
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 24; height: 3; radius: 1.5
                    color: active ? clrPrimary : "transparent"
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: dialogModel.setFilter(tabId)
                }
            }
        }
    }

    // ── 消息列表 ──
    Rectangle {
        id: listContainer
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: filterBar.bottom
        anchors.bottom: bottomBar.top
        anchors.leftMargin: 24
        anchors.rightMargin: 24
        anchors.topMargin: 8
        anchors.bottomMargin: 12
        color: clrCardBg
        radius: 8

        ListView {
            id: msgList
            anchors.fill: parent
            anchors.margins: 2
            clip: true
            model: dialogModel.notifications
            spacing: 0

            delegate: Item {
                width: msgList.width
                height: 42

                Rectangle {
                    anchors.fill: parent
                    color: rowMa.containsMouse ? clrHover : "transparent"
                }

                Row {
                    anchors.fill: parent
                    anchors.leftMargin: 16
                    anchors.rightMargin: 16
                    spacing: 12

                    // 严重度圆点
                    Rectangle {
                        width: 10; height: 10; radius: 5
                        color: severityColor(modelData.severity)
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    // 时间 — 固定宽度右对齐, 各行时间对齐
                    Text {
                        width: 64
                        text: modelData.time
                        color: clrTextMuted
                        font.pixelSize: 13
                        font.family: "Segoe UI"
                        renderType: Text.NativeRendering
                        horizontalAlignment: Text.AlignRight
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    // 分类标签 — 固定宽度居中
                    Rectangle {
                        width: 56; height: 22; radius: 4
                        color: categoryColor(modelData.category)
                        anchors.verticalCenter: parent.verticalCenter
                        Text {
                            id: catText
                            anchors.centerIn: parent
                            text: modelData.categoryText
                            color: "#FFFFFF"
                            font.pixelSize: 12
                            font.bold: true
                            font.family: "Microsoft YaHei UI"
                            renderType: Text.NativeRendering
                        }
                    }

                    // 消息文本 — 填充剩余空间, 左对齐
                    Text {
                        text: modelData.text
                        color: clrText
                        font.pixelSize: 14
                        font.family: "Microsoft YaHei UI"
                        renderType: Text.NativeRendering
                        elide: Text.ElideRight
                        anchors.verticalCenter: parent.verticalCenter
                        Layout.fillWidth: true

                        ToolTip.text: modelData.fullTime
                        ToolTip.visible: rowMa.containsMouse
                        ToolTip.delay: 500
                    }
                }

                // 底部分隔线
                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    height: 1
                    color: clrBorder
                    opacity: 0.4
                }

                MouseArea {
                    id: rowMa
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    onClicked: {
                        if (mouse.button === Qt.RightButton)
                            dialogModel.copyItem(index)
                    }
                }
            }

            // 空状态
            Column {
                anchors.centerIn: parent
                spacing: 8
                visible: msgList.count === 0
                Text {
                    text: "暂无消息"
                    color: clrTextMuted
                    font.pixelSize: 16
                    font.family: "Microsoft YaHei UI"
                    renderType: Text.NativeRendering
                    anchors.horizontalCenter: parent.horizontalCenter
                }
            }
        }
    }

    // ── 底部操作栏 ──
    Rectangle {
        id: bottomBar
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 52
        color: clrTitleBar

        // 顶部分隔线
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: 1
            color: clrBorder
        }

        // 复制全部
        Rectangle {
            id: btnCopyAll
            anchors.left: parent.left
            anchors.leftMargin: 24
            anchors.verticalCenter: parent.verticalCenter
            width: 92; height: 36; radius: 8
            color: copyAllMa.containsMouse ? clrHover : "transparent"
            border.color: clrBorder; border.width: 1
            Text {
                anchors.centerIn: parent
                text: "复制全部"
                color: clrText
                font.pixelSize: 14
                font.family: "Microsoft YaHei UI"
                renderType: Text.NativeRendering
            }
            MouseArea {
                id: copyAllMa
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: dialogModel.copyAll()
            }
        }

        // 清空
        Rectangle {
            id: btnClear
            anchors.left: btnCopyAll.right
            anchors.leftMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            width: 72; height: 36; radius: 8
            color: clearMa.containsMouse ? clrHover : "transparent"
            border.color: clrBorder; border.width: 1
            Text {
                anchors.centerIn: parent
                text: "清空"
                color: clrText
                font.pixelSize: 14
                font.family: "Microsoft YaHei UI"
                renderType: Text.NativeRendering
            }
            MouseArea {
                id: clearMa
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: dialogModel.clearAll()
            }
        }

        // 关闭（主按钮，靠右）
        Rectangle {
            anchors.right: parent.right
            anchors.rightMargin: 24
            anchors.verticalCenter: parent.verticalCenter
            width: 92; height: 36; radius: 8
            color: closeBtnMa.containsMouse ? Qt.lighter(clrPrimary, 1.15) : clrPrimary
            Text {
                anchors.centerIn: parent
                text: "关闭"
                color: "#FFFFFF"
                font.pixelSize: 14
                font.bold: true
                font.family: "Microsoft YaHei UI"
                renderType: Text.NativeRendering
            }
            MouseArea {
                id: closeBtnMa
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: dialogModel.closeRequested()
            }
        }
    }
}
