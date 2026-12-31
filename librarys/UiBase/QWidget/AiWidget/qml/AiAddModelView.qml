import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/// 添加自定义模型对话框 — QML 实现
Item {
    id: root

    readonly property color widgetBg:     theme.color("CLR_WIDGET_Normal")
    readonly property color baseBg:       theme.color("CLR_BasicBase")
    readonly property color borderClr:    theme.color("CLR_BasicBorder")
    readonly property color textNormal:   theme.color("CLR_TXT_Normal")
    readonly property color textMuted:    theme.color("CLR_TXT_DetailsNormal")
    readonly property color primaryClr:   theme.color("CLR_PrimaryNormal")
    readonly property color primaryHover: theme.color("CLR_PrimaryHover")
    readonly property color hoverBg:      theme.color("CLR_BasicHover")
    readonly property string fontFamily:  "Microsoft YaHei UI"

    Rectangle { anchors.fill: parent; color: widgetBg }

    ColumnLayout {
        anchors.fill: parent; anchors.margins: 24; spacing: 14

        Text {
            text: addModelView.editMode ? "编辑自定义模型" : "添加自定义模型"
            color: textNormal; font.pointSize: 12; font.bold: true
            font.family: fontFamily; renderType: Text.NativeRendering
            Layout.bottomMargin: 4
        }

        // API 格式
        RowLayout {
            Layout.fillWidth: true; spacing: 8
            Text { text: "API 格式："; color: textNormal; font.pointSize: 10
                font.family: fontFamily; renderType: Text.NativeRendering
                Layout.preferredWidth: 80; horizontalAlignment: Text.AlignRight }
            ComboBox {
                id: formatCombo; Layout.fillWidth: true
                model: ["OpenAI 兼容", "Anthropic Claude", "Ollama (本地)"]
                currentIndex: addModelView.apiFormat
                onCurrentIndexChanged: { if (currentIndex >= 0) addModelView.apiFormat = currentIndex; }
                Connections { target: addModelView; function onApiFormatChanged() {
                    if (formatCombo.currentIndex !== addModelView.apiFormat) formatCombo.currentIndex = addModelView.apiFormat; } }
            }
        }

        // 显示名称
        RowLayout {
            Layout.fillWidth: true; spacing: 8
            Text { text: "显示名称："; color: textNormal; font.pointSize: 10
                font.family: fontFamily; renderType: Text.NativeRendering
                Layout.preferredWidth: 80; horizontalAlignment: Text.AlignRight }
            TextField {
                id: displayNameEdit; Layout.fillWidth: true
                text: addModelView.displayName; placeholderText: "如：我的 GPT-4o"
                color: textNormal; font.pointSize: 10; font.family: fontFamily
                background: Rectangle { color: baseBg; border.color: displayNameEdit.activeFocus ? primaryClr : borderClr; border.width: 1; radius: 4 }
                onTextChanged: addModelView.displayName = text
                Connections { target: addModelView; function onDisplayNameChanged() {
                    if (displayNameEdit.text !== addModelView.displayName) displayNameEdit.text = addModelView.displayName; } }
            }
        }

        // API 地址
        RowLayout {
            Layout.fillWidth: true; spacing: 8
            Text { text: "API 地址："; color: textNormal; font.pointSize: 10
                font.family: fontFamily; renderType: Text.NativeRendering
                Layout.preferredWidth: 80; horizontalAlignment: Text.AlignRight }
            TextField {
                id: endpointEdit; Layout.fillWidth: true
                text: addModelView.endpoint; placeholderText: "https://api.openai.com/v1/chat/completions"
                color: textNormal; font.pointSize: 10; font.family: fontFamily
                background: Rectangle { color: baseBg; border.color: endpointEdit.activeFocus ? primaryClr : borderClr; border.width: 1; radius: 4 }
                onTextChanged: addModelView.endpoint = text
                Connections { target: addModelView; function onEndpointChanged() {
                    if (endpointEdit.text !== addModelView.endpoint) endpointEdit.text = addModelView.endpoint; } }
            }
        }

        // 模型名称
        RowLayout {
            Layout.fillWidth: true; spacing: 8
            Text { text: "模型名称："; color: textNormal; font.pointSize: 10
                font.family: fontFamily; renderType: Text.NativeRendering
                Layout.preferredWidth: 80; horizontalAlignment: Text.AlignRight }
            TextField {
                id: modelNameEdit; Layout.fillWidth: true
                text: addModelView.modelName; placeholderText: "gpt-4o"
                color: textNormal; font.pointSize: 10; font.family: fontFamily
                background: Rectangle { color: baseBg; border.color: modelNameEdit.activeFocus ? primaryClr : borderClr; border.width: 1; radius: 4 }
                onTextChanged: addModelView.modelName = text
                Connections { target: addModelView; function onModelNameChanged() {
                    if (modelNameEdit.text !== addModelView.modelName) modelNameEdit.text = addModelView.modelName; } }
            }
        }

        // API Key
        RowLayout {
            Layout.fillWidth: true; spacing: 8
            Text { text: "API Key："; color: textNormal; font.pointSize: 10
                font.family: fontFamily; renderType: Text.NativeRendering
                Layout.preferredWidth: 80; horizontalAlignment: Text.AlignRight }
            TextField {
                id: apiKeyEdit; Layout.fillWidth: true
                text: addModelView.apiKey; placeholderText: "sk-..."
                color: textNormal; font.pointSize: 10; font.family: fontFamily; echoMode: TextField.Password
                background: Rectangle { color: baseBg; border.color: apiKeyEdit.activeFocus ? primaryClr : borderClr; border.width: 1; radius: 4 }
                onTextChanged: addModelView.apiKey = text
                Connections { target: addModelView; function onApiKeyChanged() {
                    if (apiKeyEdit.text !== addModelView.apiKey) apiKeyEdit.text = addModelView.apiKey; } }
            }
        }

        RowLayout {
            Layout.fillWidth: true; Layout.topMargin: 8; spacing: 12
            Item { Layout.fillWidth: true }

            Rectangle {
                Layout.preferredWidth: 80; Layout.preferredHeight: 32; radius: 4
                color: cancelArea.containsMouse ? hoverBg : baseBg; border.color: borderClr; border.width: 1
                MouseArea { id: cancelArea; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor;
                    onClicked: addModelView.onRejected() }
                Text { anchors.centerIn: parent; text: "取消"; color: textNormal;
                    font.pointSize: 10; font.family: fontFamily; renderType: Text.NativeRendering }
            }

            Rectangle {
                Layout.preferredWidth: 80; Layout.preferredHeight: 32; radius: 4
                color: okArea.containsMouse ? primaryHover : primaryClr
                MouseArea { id: okArea; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor;
                    onClicked: addModelView.onAccepted() }
                Text { anchors.centerIn: parent; text: "确定"; color: "#FFFFFF";
                    font.pointSize: 10; font.bold: true; font.family: fontFamily; renderType: Text.NativeRendering }
            }
        }
    }
}
