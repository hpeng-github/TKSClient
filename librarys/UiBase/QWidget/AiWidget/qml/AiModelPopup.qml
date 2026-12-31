import QtQuick
import QtQuick.Controls

/// AI 模型选择弹出菜单 — Auto 开关 + 内置模型 + 自定义模型
Popup {
    id: root

    property bool autoMode: true
    property int currentModelId: 0
    property string currentModelName: "Auto"
    property string customModelName: ""

    // ── 颜色 ──
    readonly property color popupBg:     theme.color("CLR_BasicBase")
    readonly property color popupBorder:  theme.color("CLR_BasicBorder")
    readonly property color textNormal:  theme.color("CLR_TXT_Normal")
    readonly property color textMuted:   theme.color("CLR_TXT_DetailsNormal")
    readonly property color textDisable:  theme.color("CLR_TXT_DisableNormal")
    readonly property color textInvert:  theme.color("CLR_TXT_InvertNormal")
    readonly property color inputBg:     theme.color("CLR_BasicHover")
    readonly property color inputBgDeep:  theme.color("CLR_BasicBaseDeep")
    readonly property color splitterClr:  theme.color("CLR_LINE_SPILTTER")
    readonly property color primaryClr:  theme.color("CLR_PrimaryNormal")
    readonly property color dangerClr:   theme.color("CLR_StatusDanger")

    readonly property string fontFamily: "Microsoft YaHei UI"
    readonly property int fsXS: 11
    readonly property int fsSM: 12
    readonly property int fsLG: 14

    signal selectModel(int modelId)
    signal editCustomModel()
    signal deleteCustomModel()

    modal: false
    closePolicy: Popup.CloseOnEscape
    background: Rectangle {
        color: popupBg; border.color: popupBorder; border.width: 1; radius: 12
        // 拦截弹窗空白区域点击，避免穿透到下方遮罩导致弹窗被误关闭
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onPressed: mouse.accepted = true }
    }
    padding: 0

    onClosed: visible = false

    // 内容高度（供外部设置 Popup.height 时引用）
    property int popupContentHeight: modelPopupCol.implicitHeight + 12

    function modelDisplayName(id) {
        var names = { 0: "自动选择", 1: "GPT-4o", 2: "GPT-4o mini", 3: "Claude 3.5 Sonnet",
            4: "Claude 3 Haiku", 5: "DeepSeek Chat", 6: "DeepSeek R1", 7: "Qwen Max",
            8: "Qwen Plus", 9: "硅基流动 Qwen2.5-7B", 10: "硅基流动 GLM-4-9B",
            11: customModelName.length > 0 ? customModelName : "自定义模型" };
        return names[id] || "Auto";
    }

    Column {
        id: modelPopupCol
        anchors.fill: parent
        anchors.margins: 6
        spacing: 2

        // Auto 行
        Item {
            width: parent.width; height: 44
            Rectangle { anchors.fill: parent; color: autoRowMa.containsMouse ? inputBg : "transparent"; radius: 4 }

            Row {
                anchors.fill: parent; anchors.leftMargin: 14; anchors.rightMargin: 14; spacing: 8

                Column {
                    width: parent.width - 46
                    anchors.verticalCenter: parent.verticalCenter
                    Text { text: "Auto"; color: textNormal; font.pixelSize: fsLG; font.bold: true; font.family: fontFamily; renderType: Text.NativeRendering }
                    Text { text: "自动选择最佳可用模型"; color: textMuted; font.pixelSize: fsXS; font.family: fontFamily; renderType: Text.NativeRendering }
                }
            }

            // 开关（iOS toggle, 38x20）
            Rectangle {
                anchors.right: parent.right; anchors.rightMargin: 14
                anchors.verticalCenter: parent.verticalCenter
                width: 38; height: 20; radius: 10
                color: autoMode ? primaryClr : inputBgDeep
                Rectangle {
                    x: autoMode ? 38 - 16 - 2 : 2; y: 2; width: 16; height: 16; radius: 8; color: textInvert
                    Behavior on x { NumberAnimation { duration: 150 } }
                }
                MouseArea { id: autoRowMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor;
                    onClicked: {
                        autoMode = !autoMode;
                        if (autoMode) { currentModelId = 0; currentModelName = "Auto"; root.selectModel(0); root.close(); }
                        else { currentModelName = modelDisplayName(currentModelId); root.selectModel(currentModelId); }
                    }
                }
            }
        }

        // 分割线
        Rectangle { width: parent.width - 20; height: 1; color: splitterClr; anchors.horizontalCenter: parent.horizontalCenter }

        // 分组标题：内置模型
        Item {
            width: parent.width; height: 24
            Row {
                anchors.fill: parent; anchors.leftMargin: 14; anchors.rightMargin: 10; spacing: 6
                Text { text: "内置模型"; color: textDisable; font.pixelSize: fsXS; font.bold: true; font.family: fontFamily; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter }
                Rectangle { height: 1; width: parent.width - 80; color: splitterClr; anchors.verticalCenter: parent.verticalCenter }
            }
        }

        // 内置模型列表
        Repeater {
            model: [
                {"id": 1, "name": "GPT-4o"}, {"id": 2, "name": "GPT-4o mini"},
                {"id": 3, "name": "Claude 3.5 Sonnet"}, {"id": 4, "name": "Claude 3 Haiku"},
                {"id": 5, "name": "DeepSeek Chat"}, {"id": 6, "name": "DeepSeek R1"},
                {"id": 7, "name": "Qwen Max"}, {"id": 8, "name": "Qwen Plus"},
                {"id": 9, "name": "硅基流动 Qwen2.5-7B"}, {"id": 10, "name": "硅基流动 GLM-4-9B"}
            ]
            Item {
                width: modelPopupCol.width; height: 30
                property bool isActive: !autoMode && currentModelId === modelData.id
                property bool isHovered: mRowMa.containsMouse && !autoMode

                Rectangle { anchors.fill: parent; color: parent.isHovered ? inputBg : "transparent"; radius: 4 }

                Row {
                    anchors.fill: parent; anchors.leftMargin: 14; spacing: 8
                    Rectangle {
                        width: 10; height: 10; radius: 5; anchors.verticalCenter: parent.verticalCenter
                        color: "#4CAF50"; visible: parent.parent.isActive
                    }
                    Text {
                        text: modelData.name; color: autoMode ? textDisable : textNormal
                        font.pixelSize: fsSM; font.family: fontFamily
                        renderType: Text.NativeRendering
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }

                MouseArea {
                    id: mRowMa; anchors.fill: parent; hoverEnabled: true
                    cursorShape: autoMode ? Qt.ArrowCursor : Qt.PointingHandCursor
                    onClicked: {
                        if (autoMode) return;
                        currentModelId = modelData.id; currentModelName = modelData.name;
                        autoMode = false; root.selectModel(modelData.id); root.close();
                    }
                }
            }
        }

        // 分割线
        Rectangle { width: parent.width - 20; height: 1; color: splitterClr; anchors.horizontalCenter: parent.horizontalCenter }

        // 自定义模型行
        Item {
            width: modelPopupCol.width; height: customModelName.length > 0 ? 30 : 0
            visible: customModelName.length > 0
            property bool isActive: !autoMode && currentModelId === 11
            property bool isHovered: cRowMa.containsMouse && !autoMode

            Rectangle { anchors.fill: parent; color: parent.isHovered ? inputBg : "transparent"; radius: 4 }

            Row {
                anchors.fill: parent; anchors.leftMargin: 14; spacing: 8
                Rectangle {
                    width: 10; height: 10; radius: 5; anchors.verticalCenter: parent.verticalCenter
                    color: "#4CAF50"; visible: parent.parent.isActive
                }
                Text {
                    text: customModelName.length > 0 ? customModelName : "自定义模型"
                    color: autoMode ? textDisable : textNormal
                    font.pixelSize: fsSM; font.family: fontFamily
                    renderType: Text.NativeRendering
                    anchors.verticalCenter: parent.verticalCenter
                }
                Item { width: 4; height: 1 }
                Text { text: "✎"; color: editMa.containsMouse ? primaryClr : textDisable;
                    font.pixelSize: fsSM; font.family: fontFamily; renderType: Text.NativeRendering
                    anchors.verticalCenter: parent.verticalCenter
                    MouseArea { id: editMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor;
                        onClicked: { root.editCustomModel(); root.close(); } } }
                Text { text: "✕"; color: delMa.containsMouse ? dangerClr : textDisable;
                    font.pixelSize: fsSM; font.family: fontFamily; renderType: Text.NativeRendering
                    anchors.verticalCenter: parent.verticalCenter
                    MouseArea { id: delMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor;
                        onClicked: { root.deleteCustomModel(); root.close(); } } }
            }

            MouseArea {
                id: cRowMa; anchors.fill: parent; hoverEnabled: true
                cursorShape: autoMode ? Qt.ArrowCursor : Qt.PointingHandCursor
                onClicked: {
                    if (autoMode) return;
                    currentModelId = 11; currentModelName = customModelName;
                    autoMode = false; root.selectModel(11); root.close();
                }
            }
        }

        // 分割线
        Rectangle { width: parent.width - 20; height: 1; color: splitterClr; anchors.horizontalCenter: parent.horizontalCenter }

        // 添加模型
        Item {
            width: modelPopupCol.width; height: 32
            Rectangle { anchors.fill: parent; color: addMa.containsMouse ? inputBg : "transparent"; radius: 4 }
            Row {
                anchors.fill: parent; anchors.leftMargin: 14; spacing: 8
                Text { text: "+"; color: primaryClr; font.pixelSize: fsSM; font.bold: true; font.family: fontFamily; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter }
                Text { text: "添加模型"; color: textMuted; font.pixelSize: fsSM; font.family: fontFamily; renderType: Text.NativeRendering; anchors.verticalCenter: parent.verticalCenter }
            }
            MouseArea { id: addMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor;
                onClicked: { chatView.settingsClicked(); root.close(); } }
        }
    }
}
