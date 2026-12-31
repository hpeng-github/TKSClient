/**
 * SettingView.qml — 设置页面 QML 视图
 *
 * 根据 settingModel.rows 渲染不同类型的设置行：
 *   checkbox / combobox / spinbox / label / card
 *
 * 卡片样式：CLR_BasicBase 背景, 6px 圆角, 44px 高度, 16px 水平内边距
 * 标题：16pt 粗体
 * 标签：10pt
 */

import QtQuick 2.15
import QtQuick.Layouts 1.15
import QtQuick.Controls 2.15

ScrollView {
    id: root
    anchors.fill: parent
    clip: true

    readonly property color clrBg:      theme.color("CLR_WIDGET_Normal")
    readonly property color clrCard:    theme.color("CLR_BasicBase")
    readonly property color clrText:    theme.color("CLR_TXT_Normal")
    readonly property color clrBorder:  theme.color("CLR_BasicBorder")
    readonly property color clrPrimary: theme.color("CLR_PrimaryNormal")

    contentWidth: availableWidth

    Column {
        id: content
        width: root.availableWidth
        spacing: 6

        // ── 顶部内边距 ──
        Item { width: 1; height: 24 }

        // ── 页面标题 ──
        Text {
            text: settingModel.pageTitle
            color: clrText
            font.pixelSize: 22
            font.bold: true
            font.family: "Microsoft YaHei UI"
            renderType: Text.NativeRendering
            leftPadding: 32
            bottomPadding: 20
        }

        // ── 行列表 ──
        Repeater {
            model: settingModel.rows

            // 卡片容器
            Rectangle {
                width: content.width - 64
                height: rowType === "card" ? cardCol.height + 40 : 44
                anchors.horizontalCenter: parent.horizontalCenter
                radius: rowType === "card" ? 8 : 6
                color: clrCard

                // 捕获 modelData 和 index 到本地属性，防止内部 Repeater/ComboBox delegate 遮蔽
                property var rowData: modelData
                property string rowType: modelData.type
                property int rowIndex: index

                // ── card 类型：关于页信息卡片 ──
                Column {
                    id: cardCol
                    visible: rowType === "card"
                    anchors.centerIn: parent
                    spacing: 8

                    Text {
                        text: rowData.label
                        color: clrText
                        font.pixelSize: 24
                        font.bold: true
                        font.family: "Microsoft YaHei UI"
                        renderType: Text.NativeRendering
                        anchors.horizontalCenter: parent.horizontalCenter
                    }
                    Text {
                        text: rowData.value
                        color: clrText
                        font.pixelSize: 14
                        font.family: "Microsoft YaHei UI"
                        renderType: Text.NativeRendering
                        anchors.horizontalCenter: parent.horizontalCenter
                    }
                    Text {
                        text: "量化交易终端 · 深度行情 · 策略回测"
                        color: clrText
                        font.pixelSize: 12
                        font.family: "Microsoft YaHei UI"
                        renderType: Text.NativeRendering
                        anchors.horizontalCenter: parent.horizontalCenter
                        opacity: 0.7
                    }
                }

                // ── 通用行：label + 控件 ──
                RowLayout {
                    visible: rowType !== "card"
                    anchors.fill: parent
                    anchors.leftMargin: 16
                    anchors.rightMargin: 16
                    spacing: 12

                    // 标签
                    Text {
                        text: rowData.label
                        color: clrText
                        font.pixelSize: 14
                        font.family: "Microsoft YaHei UI"
                        renderType: Text.NativeRendering
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                    }

                    // ── checkbox 类型 ──
                    Switch {
                        visible: rowType === "checkbox"
                        Layout.alignment: Qt.AlignVCenter
                        checked: rowData.value

                        onToggled: {
                            settingModel.onRowValueChanged(rowIndex, checked)
                        }

                        // 自定义样式
                        indicator: Rectangle {
                            implicitWidth: 40
                            implicitHeight: 22
                            x: 0
                            y: parent.height / 2 - height / 2
                            radius: 11
                            color: parent.checked ? root.clrPrimary : "#555555"
                            border.color: root.clrBorder
                            border.width: 1

                            Rectangle {
                                x: parent.parent.checked ? parent.width - width - 3 : 3
                                y: parent.height / 2 - height / 2
                                width: 16
                                height: 16
                                radius: 8
                                color: "#FFFFFF"
                                Behavior on x { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }
                            }
                        }
                    }

                    // ── combobox 类型 ──
                    SettingComboBox {
                        visible: rowType === "combobox"
                        rowData: parent.parent.rowData
                        rowIndex: parent.parent.rowIndex
                    }

                    // ── spinbox 类型 ──
                    SettingSpinBox {
                        visible: rowType === "spinbox"
                        rowData: parent.parent.rowData
                        rowIndex: parent.parent.rowIndex
                    }

                    // ── label 类型 ──
                    Text {
                        visible: rowType === "label"
                        text: rowData.value
                        color: root.clrText
                        font.pixelSize: 14
                        font.family: "Microsoft YaHei UI"
                        renderType: Text.NativeRendering
                        Layout.alignment: Qt.AlignVCenter
                        opacity: 0.8
                    }
                }
            }
        }

        // ── 底部留白 ──
        Item { width: 1; height: 24 }
    }
}
