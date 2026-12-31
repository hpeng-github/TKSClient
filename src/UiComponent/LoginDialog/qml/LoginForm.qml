/**
 * LoginForm.qml — 登录界面表单区域
 *
 * 用户名输入 → 密码输入 → 记住密码/自动登录 → 登录按钮 → 状态消息
 * 数据通过 loginModel (CLoginModel) context property 提供。
 */

import QtQuick 2.15
import QtQuick.Layouts 1.15
import QtQuick.Controls.Basic 2.15

Column {
    id: root
    spacing: 0
    width: parent ? parent.width : 360

    // 主题颜色
    readonly property color clrPrimary:    theme.color("CLR_PrimaryNormal")
    readonly property color clrPrimaryHover: theme.color("CLR_PrimaryHover")
    readonly property color clrText:       "#0F172A"
    readonly property color clrLabel:      "#475569"
    readonly property color clrPlaceholder: "#94A3B8"
    readonly property color clrBorder:     "#E2E8F0"
    readonly property color clrBorderHover: "#CBD5E1"
    readonly property color clrInputBg:    "#FFFFFF"
    readonly property color clrBtnText:    theme.color("CLR_TXT_InvertNormal")

    // 用户名标签
    Text {
        text: "用户名"
        color: clrLabel
        font.pixelSize: 13
        renderType: Text.NativeRendering
        width: parent.width
    }
    Item { width: 1; height: 8 }

    // 用户名输入框
    TextField {
        id: userNameInput
        text: loginModel.userName
        placeholderText: "请输入用户名"
        placeholderTextColor: clrPlaceholder
        color: clrText
        font.pixelSize: 13
        renderType: Text.NativeRendering
        maximumLength: 30
        width: parent.width
        height: 40
        background: Rectangle {
            radius: 10
            color: clrInputBg
            border.color: userNameInput.activeFocus ? clrPrimary : (userNameInput.hovered ? clrBorderHover : clrBorder)
            border.width: 1
        }
        onTextChanged: loginModel.userName = text
        leftPadding: 16
        rightPadding: 36
        verticalAlignment: TextInput.AlignVCenter

        // 下拉箭头（保留 ComboBox 视觉提示）
        Image {
            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            source: "qrc:/dialog_login/image/svg/Dialog/tk_img_dialog_arrow_down.svg"
            sourceSize: Qt.size(12, 8)
            width: 12
            height: 8
            fillMode: Image.PreserveAspectFit
            visible: true
        }
    }

    Item { width: 1; height: 20 }

    // 密码标签
    Text {
        text: "密码"
        color: clrLabel
        font.pixelSize: 13
        renderType: Text.NativeRendering
        width: parent.width
    }
    Item { width: 1; height: 8 }

    // 密码输入框
    TextField {
        id: passwordInput
        text: loginModel.password
        placeholderText: "请输入密码"
        placeholderTextColor: clrPlaceholder
        color: clrText
        font.pixelSize: 13
        renderType: Text.NativeRendering
        echoMode: TextInput.Password
        maximumLength: 40
        width: parent.width
        height: 40
        background: Rectangle {
            radius: 10
            color: clrInputBg
            border.color: passwordInput.activeFocus ? clrPrimary : (passwordInput.hovered ? clrBorderHover : clrBorder)
            border.width: 1
        }
        onTextChanged: loginModel.password = text
        leftPadding: 16
        rightPadding: 16
        verticalAlignment: TextInput.AlignVCenter
    }

    Item { width: 1; height: 16 }

    // 记住密码 / 自动登录
    Row {
        width: parent.width
        spacing: 20

        // 记住密码
        Row {
            spacing: 6
            anchors.verticalCenter: parent.verticalCenter

            Rectangle {
                id: chkRememberBox
                width: 16; height: 16
                radius: 3
                anchors.verticalCenter: parent.verticalCenter
                color: loginModel.rememberPwd ? clrPrimary : clrInputBg
                border.color: loginModel.rememberPwd ? clrPrimary : clrBorder
                border.width: 1

                Canvas {
                    anchors.fill: parent
                    visible: loginModel.rememberPwd
                    onPaint: {
                        var ctx = getContext("2d")
                        ctx.reset()
                        ctx.strokeStyle = clrBtnText
                        ctx.lineWidth = 2
                        ctx.lineCap = "round"
                        ctx.lineJoin = "round"
                        ctx.beginPath()
                        ctx.moveTo(3, 8)
                        ctx.lineTo(6.5, 11.5)
                        ctx.lineTo(13, 4.5)
                        ctx.stroke()
                    }
                    Component.onCompleted: requestPaint()
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: loginModel.rememberPwd = !loginModel.rememberPwd
                }
            }

            Text {
                text: "记住密码"
                color: "#334155"
                font.pixelSize: 13
                renderType: Text.NativeRendering
                anchors.verticalCenter: parent.verticalCenter
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: loginModel.rememberPwd = !loginModel.rememberPwd
                }
            }
        }

        Item { width: parent.width - 200; height: 1 }

        // 自动登录
        Row {
            spacing: 6
            anchors.verticalCenter: parent.verticalCenter

            Rectangle {
                id: chkAutoBox
                width: 16; height: 16
                radius: 3
                anchors.verticalCenter: parent.verticalCenter
                color: loginModel.autoLogin ? clrPrimary : clrInputBg
                border.color: loginModel.autoLogin ? clrPrimary : clrBorder
                border.width: 1

                Canvas {
                    anchors.fill: parent
                    visible: loginModel.autoLogin
                    onPaint: {
                        var ctx = getContext("2d")
                        ctx.reset()
                        ctx.strokeStyle = clrBtnText
                        ctx.lineWidth = 2
                        ctx.lineCap = "round"
                        ctx.lineJoin = "round"
                        ctx.beginPath()
                        ctx.moveTo(3, 8)
                        ctx.lineTo(6.5, 11.5)
                        ctx.lineTo(13, 4.5)
                        ctx.stroke()
                    }
                    Component.onCompleted: requestPaint()
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: loginModel.autoLogin = !loginModel.autoLogin
                }
            }

            Text {
                text: "自动登录"
                color: "#334155"
                font.pixelSize: 13
                renderType: Text.NativeRendering
                anchors.verticalCenter: parent.verticalCenter
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: loginModel.autoLogin = !loginModel.autoLogin
                }
            }
        }
    }

    Item { width: 1; height: 24 }

    // 登录按钮
    Button {
        id: btnLogin
        text: loginModel.isLoggingIn ? "登录中..." : "登 录"
        enabled: !loginModel.isLoggingIn
        width: parent.width
        height: 44

        background: Rectangle {
            radius: 10
            color: btnLogin.enabled ? (btnLogin.down ? clrPrimaryHover : (btnLogin.hovered ? clrPrimaryHover : clrPrimary))
                                    : theme.color("CLR_BasicDisable")
        }

        contentItem: Text {
            text: btnLogin.text
            color: clrBtnText
            font.pixelSize: 14
            font.weight: Font.Normal
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }

        onClicked: loginModel.onLoginClicked()
    }

    // 状态消息
    Text {
        text: loginModel.statusMessage
        color: theme.color("CLR_StatusDanger")
        font.pixelSize: 12
        renderType: Text.NativeRendering
        width: parent.width
        height: 20
        visible: loginModel.statusMessage.length > 0
        horizontalAlignment: Text.AlignHCenter
    }
}
