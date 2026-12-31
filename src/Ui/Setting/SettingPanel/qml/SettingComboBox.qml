/**
 * SettingComboBox.qml — 设置页下拉选择控件
 *
 * 用于 rowType === "combobox" 的设置行。
 * 数据通过 settingModel context property 提供。
 */

import QtQuick 2.15
import QtQuick.Layouts 1.15
import QtQuick.Controls 2.15

ComboBox {
    id: control

    property var rowData
    property int rowIndex

    readonly property color clrText:    theme.color("CLR_TXT_Normal")
    readonly property color clrCard:    theme.color("CLR_BasicBase")
    readonly property color clrBorder:  theme.color("CLR_BasicBorder")
    readonly property color clrPrimary: theme.color("CLR_PrimaryNormal")

    Layout.alignment: Qt.AlignVCenter
    width: 160
    model: rowData.options
    currentIndex: {
        var v = rowData.value
        // value 可能是 string (选项文本) 或 int (索引)
        if (typeof v === "string") {
            for (var i = 0; i < rowData.options.length; i++) {
                if (rowData.options[i] === v) return i
            }
            return -1
        }
        return v || 0
    }

    onActivated: {
        settingModel.onRowValueChanged(rowIndex, currentIndex)
    }

    // 自定义样式
    delegate: ItemDelegate {
        width: 160
        height: 32
        contentItem: Text {
            text: modelData
            color: control.clrText
            font.pixelSize: 13
            font.family: "Microsoft YaHei UI"
            renderType: Text.NativeRendering
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
            leftPadding: 8
        }
        highlighted: parent.highlightedIndex === index
        background: Rectangle {
            color: highlighted ? Qt.rgba(control.clrPrimary.r, control.clrPrimary.g, control.clrPrimary.b, 0.15) : "transparent"
        }
    }

    contentItem: Text {
        text: parent.displayText
        color: control.clrText
        font.pixelSize: 13
        font.family: "Microsoft YaHei UI"
        renderType: Text.NativeRendering
        verticalAlignment: Text.AlignVCenter
        leftPadding: 8
    }

    background: Rectangle {
        implicitWidth: 160
        implicitHeight: 32
        radius: 4
        color: control.clrCard
        border.color: control.clrBorder
        border.width: 1
    }

    popup: Popup {
        y: parent.height + 2
        width: 160
        implicitHeight: contentList.contentHeight
        padding: 1

        background: Rectangle {
            radius: 4
            color: control.clrCard
            border.color: control.clrBorder
            border.width: 1
        }

        contentItem: ListView {
            id: contentList
            clip: true
            model: control.delegateModel
            currentIndex: control.highlightedIndex
        }
    }
}
