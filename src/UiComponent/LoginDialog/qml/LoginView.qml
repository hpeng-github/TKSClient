/**
 * LoginView.qml — 登录界面右侧表单区
 *
 * 左侧背景图由 CLoginDialog (CCustomDialog) 绘制，
 * 右侧表单由本 QML 渲染：
 *   LoginHeader → LoginForm → 底部链接
 *
 * 数据通过 loginModel (CLoginModel) context property 提供。
 */

import QtQuick 2.15
import QtQuick.Layouts 1.15
import QtQuick.Controls.Basic 2.15

Rectangle {
    id: root
    color: "transparent"

    // 主题颜色
    readonly property color clrLink: "#6B7280"

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 32
        anchors.rightMargin: 32
        anchors.topMargin: 0
        anchors.bottomMargin: 20
        spacing: 0

        // 顶部弹性间距
        Item { Layout.fillHeight: true }

        // 顶部区域：Logo + 标题 + 呼吸条
        LoginHeader {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignHCenter
        }

        Item { Layout.preferredHeight: 36 }

        // 表单区域：用户名 + 密码 + 记住密码/自动登录 + 登录按钮
        LoginForm {
            Layout.fillWidth: true
        }

        // 底部弹性间距
        Item { Layout.fillHeight: true }

        // 底部链接
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: "找回密码"
                color: clrLink
                font.pixelSize: 13
                renderType: Text.NativeRendering
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {} // 占位
                }
            }

            Item { Layout.fillWidth: true }

            Text {
                text: "注册新用户"
                color: clrLink
                font.pixelSize: 13
                renderType: Text.NativeRendering
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {} // 占位
                }
            }
        }
    }
}
