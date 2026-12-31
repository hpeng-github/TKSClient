/**
 * SettingSpinBox.qml — 设置页数值调节控件
 *
 * 用于 rowType === "spinbox" 的设置行。
 * 数据通过 settingModel context property 提供。
 */

import QtQuick 2.15
import QtQuick.Layouts 1.15
import QtQuick.Controls 2.15

SpinBox {
    id: control

    property var rowData
    property int rowIndex

    readonly property color clrText:   theme.color("CLR_TXT_Normal")
    readonly property color clrCard:   theme.color("CLR_BasicBase")
    readonly property color clrBorder: theme.color("CLR_BasicBorder")

    Layout.alignment: Qt.AlignVCenter
    width: 160
    height: 32
    from: rowData.min
    to: rowData.max
    value: {
        var v = rowData.value
        if (typeof v === "string") return parseInt(v) || 0
        return v || 0
    }
    textFromValue: function(val) { return String(val) + (rowData.suffix ? rowData.suffix : "") }

    onValueModified: {
        settingModel.onRowValueChanged(rowIndex, value)
    }

    contentItem: TextInput {
        text: control.textFromValue(control.value)
        color: control.clrText
        font.pixelSize: 13
        font.family: "Microsoft YaHei UI"
        renderType: Text.NativeRendering
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        readOnly: true
    }

    background: Rectangle {
        implicitWidth: 160
        implicitHeight: 32
        radius: 4
        color: control.clrCard
        border.color: control.clrBorder
        border.width: 1
    }

    up.indicator: Rectangle {
        x: control.mirrored ? 0 : control.width - width
        height: control.height
        width: 28
        color: "transparent"
        border.color: control.clrBorder
        border.width: 1
        radius: 4
        Text {
            text: "+"
            font.pixelSize: 14
            color: control.clrText
            anchors.centerIn: parent
        }
    }

    down.indicator: Rectangle {
        x: control.mirrored ? control.width - width : 0
        height: control.height
        width: 28
        color: "transparent"
        border.color: control.clrBorder
        border.width: 1
        radius: 4
        Text {
            text: "-"
            font.pixelSize: 14
            color: control.clrText
            anchors.centerIn: parent
        }
    }
}
