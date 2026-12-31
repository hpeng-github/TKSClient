import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

/// AI 消息气泡 delegate — 用户/助手/建议卡片三种 role
Item {
    id: root

    property int listViewWidth: 400
    property int scrollMarginH: 16

    // 捕获 delegate model 数据到本地属性, 避免内部 Repeater 的 model 遮蔽
    property string msgRole: model ? (model.role || "") : ""
    property string msgText: model ? (model.text || "") : ""
    property bool msgStreaming: model ? (model.streaming === true) : false
    property string msgThinking: model ? (model.thinking || "") : ""
    property bool msgThinkCollapsed: model ? (model.thinkCollapsed === true) : true
    property bool msgIsThinkingOnly: model ? (model.isThinkingOnly === true) : false
    property bool _localThinkCollapsed: false
    property bool msgShowCopy: model ? (model.showCopy === true) : false
    property bool msgShowRetry: model ? (model.showRetry === true) : false
    property bool msgStockSelect: model ? (model.stockSelect === true) : false
    property string msgStockList: model ? (model.stockList || "") : ""
    property string msgCardTitle: model ? (model.cardTitle || "") : ""
    property string msgCardDesc: model ? (model.cardDesc || "") : ""
    property string msgCardActionId: model ? (model.cardActionId || "") : ""
    property string msgCardParam: model ? (model.cardParam || "") : ""
    property int msgIndex: model ? (model.index !== undefined ? model.index : -1) : -1

    // ── 颜色 ──
    readonly property color textNormal:  theme.color("CLR_TXT_Normal")
    readonly property color textMuted:   theme.color("CLR_TXT_DetailsNormal")
    readonly property color textInvert:  theme.color("CLR_TXT_InvertNormal")
    readonly property color userBubbleClr: theme.color("CLR_AI_UserBubble")
    readonly property color assistantBg: theme.color("CLR_BasicBase")
    readonly property color inputBg:     theme.color("CLR_BasicHover")
    readonly property color lineClr:     theme.color("CLR_BasicBorder")
    readonly property color primaryClr:  theme.color("CLR_PrimaryNormal")
    readonly property color dangerClr:   theme.color("CLR_StatusDanger")
    // 代码块配色（浅色主题浅底深字，深色主题深底浅字）
    readonly property color codeBg:      theme.isDark ? "#0F1624" : "#F5F8FA"
    readonly property color codeBorder:  theme.isDark ? lineClr : "#E2E8F0"
    readonly property color codeText:    theme.isDark ? "#C8CDD8" : "#24292E"
    readonly property color codeHeaderBg: theme.isDark ? Qt.rgba(1, 1, 1, 0.05) : Qt.rgba(0, 0, 0, 0.06)

    // ── 尺寸 ──
    readonly property int avatarSize: 28
    readonly property int avatarRadius: 14
    readonly property int bubbleRadius: 10
    readonly property int bubbleMaxWidth: 480          // 用户气泡上限
    readonly property int assistantMaxWidth: 99999     // 未使用, 保留兼容
    readonly property int msgMarginH: 12
    readonly property int msgMarginV: 6

    // ── 字体 ──
    readonly property string fontFamily: "Microsoft YaHei UI"
    readonly property int fsXS: 11
    readonly property int fsSM: 12
    readonly property int fsMD: 13

    width: listViewWidth
    height: {
        if (root.msgRole === "user") return userRow.height + msgMarginV * 2
        if (root.msgRole === "suggestion") return suggRect.height + msgMarginV * 2 + 4
        return assistantRow.height + msgMarginV * 2
    }

    // ── 用户消息气泡（右对齐）──
    Row {
        id: userRow
        visible: root.msgRole === "user"
        anchors.right: parent.right
        anchors.rightMargin: msgMarginH
        anchors.top: parent.top
        anchors.topMargin: msgMarginV
        spacing: 10
        layoutDirection: Qt.RightToLeft

        // 用户头像 "U"
        Column {
            spacing: 0
            // 头像和气泡第一行文字居中对齐（气泡内 topMargin 8 + 文字高度 ~13px/2 ≈ 14）
            topPadding: 0
            Rectangle {
                width: avatarSize; height: avatarSize; radius: avatarRadius
                color: primaryClr
                Text {
                    anchors.centerIn: parent; text: "U"; color: textInvert
                    font.pixelSize: fsXS; font.bold: true; font.family: fontFamily
                    renderType: Text.NativeRendering
                }
            }
        }

        // 内容列
        Column {
            id: userContentCol
            width: Math.min(root.width - avatarSize - 10 - msgMarginH * 2, bubbleMaxWidth)
            spacing: 4

            Rectangle {
                id: userBubble
                width: userContentCol.width
                height: userSegCol.height + 17
                color: userBubbleClr; radius: bubbleRadius

                Column {
                    id: userSegCol
                    anchors.left: parent.left; anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 12
                    anchors.topMargin: 8; anchors.bottomMargin: 9
                    spacing: 10

                    Repeater {
                        model: chatView.markdownSegments(root.msgText)

                        Item {
                            width: userBubble.width - 24
                            height: modelData.type === "code" ? (userCodeSegText.implicitHeight + 20) : Math.max(1, userTextSeg.implicitHeight)

                            TextEdit {
                                id: userTextSeg
                                visible: modelData.type === "text"
                                anchors.fill: parent
                                text: modelData.html || ""
                                color: textNormal
                                font.pixelSize: fsMD; font.family: fontFamily
                                renderType: Text.NativeRendering
                                wrapMode: Text.Wrap; textFormat: Text.RichText
                                readOnly: true
                                selectByMouse: true
                                // 声明 onLinkHovered 才会启用 Qt 的链接 hover 处理, 悬停链接时自动切换手型光标
                                onLinkHovered: function(link) {}
                                onLinkActivated: function(link) { chatView.onLinkActivated(link) }
                            }

                            Rectangle {
                                visible: modelData.type === "code"
                                anchors.fill: parent
                                color: codeBg; radius: 6
                                border.color: codeBorder; border.width: 1

                                TextEdit {
                                    id: userCodeSegText
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    anchors.topMargin: 8; anchors.bottomMargin: 8
                                    text: modelData.html || ""
                                    color: codeText
                                    font.pixelSize: fsMD; font.family: "Consolas"
                                    renderType: Text.NativeRendering
                                    wrapMode: Text.Wrap; textFormat: Text.RichText
                                    readOnly: true
                                    selectByMouse: true
                                }
                            }
                        }
                    }
                }
            }

            // 操作按钮行
            Row {
                visible: root.msgShowCopy === true
                layoutDirection: Qt.RightToLeft
                spacing: 8
                height: root.msgShowCopy === true ? 24 : 0

                Rectangle {
                    width: uCopyRow.implicitWidth + 16; height: 24; radius: 4
                    color: uCopyMa.containsMouse ? inputBg : "transparent"
                    Row {
                        id: uCopyRow; anchors.centerIn: parent; spacing: 4
                        Image {
                            width: 12; height: 12; anchors.verticalCenter: parent.verticalCenter
                            source: chatView.svgColoredUrl("qrc:///ai_widget/image/svg/Common/tk_img_common_copy.svg", (uCopyMa.containsMouse ? primaryClr : textMuted).toString())
                            fillMode: Image.PreserveAspectFit; smooth: true; sourceSize: Qt.size(48, 48)
                        }
                        Text {
                            text: "复制"
                            color: uCopyMa.containsMouse ? primaryClr : textMuted
                            font.pixelSize: fsSM; font.family: fontFamily
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }
                    MouseArea { id: uCopyMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor;
                        onClicked: chatView.copyText(root.msgText) }
                }
            }
        }
    }

    // ── AI 回复气泡（左对齐）──
    Row {
        id: assistantRow
        visible: root.msgRole === "assistant"
        anchors.left: parent.left
        anchors.leftMargin: msgMarginH
        anchors.right: parent.right
        anchors.rightMargin: msgMarginH
        anchors.top: parent.top
        anchors.topMargin: msgMarginV
        spacing: 10

        // AI 头像
        Column {
            spacing: 0; topPadding: 0
            Rectangle {
                width: avatarSize; height: avatarSize; radius: avatarRadius
                color: primaryClr
                Text {
                    anchors.centerIn: parent; text: "AI"; color: textInvert
                    font.pixelSize: fsXS; font.bold: true; font.family: fontFamily
                    renderType: Text.NativeRendering
                }
            }
        }

        // 内容列
        Column {
            id: assistantContentCol
            // AI气泡从左到右, 宽度几乎占满, 但右边缘和用户气泡右边缘对齐
            // 用户气泡右边缘 = root.width - msgMarginH - avatarSize - 10
            // AI内容起点 = msgMarginH + avatarSize + 10
            // AI内容宽度 = 右边缘 - 起点 = root.width - 2*(msgMarginH + avatarSize + 10)
            width: root.width - 2 * (msgMarginH + avatarSize + 10)
            spacing: 4

            // ── 可折叠思考过程（独立框, 对齐 Trae 效果）──
            Rectangle {
                id: thinkBox
                visible: root.msgThinking.length > 0 || (root.msgStreaming && !root.msgThinkCollapsed)
                width: assistantContentCol.width
                height: visible ? (thinkInnerCol.height + 12) : 0
                color: Qt.rgba(0.5, 0.5, 0.5, 0.05)
                radius: 6
                border.color: Qt.rgba(0.5, 0.5, 0.5, 0.15); border.width: 1

                Column {
                    id: thinkInnerCol
                    anchors.left: parent.left; anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 6
                    spacing: 8

                    Row {
                        id: thinkHeaderRow
                        spacing: 4
                        height: 16

                        Image {
                            width: 10; height: 10
                            anchors.verticalCenter: parent.verticalCenter
                            source: root.msgThinkCollapsed
                                ? chatView.svgColoredUrl(":/ai_widget/image/svg/Common/tk_img_common_arrow_right.svg", "#888888")
                                : chatView.svgColoredUrl(":/ai_widget/image/svg/Common/tk_img_common_arrow_down.svg", "#888888")
                            fillMode: Image.PreserveAspectFit
                            smooth: true
                            sourceSize: Qt.size(40, 40)
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: {
                                if (root.msgStreaming && !root.msgThinkCollapsed)
                                    return "思考中" + (chatView.thinkingDots !== undefined ? chatView.thinkingDots : "");
                                if (root.msgThinkCollapsed)
                                    return "已折叠 · 思考过程";
                                return "思考过程";
                            }
                            color: textMuted
                            font.pixelSize: fsSM; font.bold: true; font.family: fontFamily
                            renderType: Text.NativeRendering
                        }
                    }

                    // 思考内容：固定 150px 高度，可滚动
                    Flickable {
                        id: thinkFlickable
                        visible: !root.msgThinkCollapsed && root.msgThinking.length > 0
                        width: thinkBox.width - 12
                        height: 155
                        clip: true
                        contentHeight: thinkContentText.implicitHeight + 4
                        contentWidth: width
                        flickableDirection: Flickable.VerticalFlick
                        boundsBehavior: Flickable.DragOverBounds
                        // 内容不足时不拦截滚轮，让事件冒泡到父 ListView
                        interactive: contentHeight > height

                        // 流式时自动滚到最下方，完成后允许手动滚动
                        onContentHeightChanged: {
                            if (root.msgStreaming && !root.msgThinkCollapsed)
                                contentY = contentHeight > height ? contentHeight - height : 0;
                        }

                        Text {
                            id: thinkContentText
                            width: parent.width
                            text: root.msgThinking
                            color: textMuted
                            font.pixelSize: fsSM; font.family: fontFamily
                            renderType: Text.NativeRendering
                            wrapMode: Text.Wrap
                        }
                    }
                }

                // 点击折叠/展开 — 仅覆盖 header 区域，不遮挡 Flickable 的滚动
                MouseArea {
                    anchors.left: parent.left; anchors.right: parent.right
                    anchors.top: parent.top; height: thinkHeaderRow.height + 4
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        var newCollapsed = !root.msgThinkCollapsed;
                        root.msgThinkCollapsed = newCollapsed;
                        if (model) model.thinkCollapsed = newCollapsed;
                    }
                }
            }

            // ── 回复内容 ──
            // 输出内容为空时不显示气泡
            Item {
                id: assistantBubbleBox
                visible: root.msgText.length > 0
                width: assistantContentCol.width
                height: visible ? (assistantSegCol.height + 17) : 0

                Rectangle {
                    id: bubbleBg
                    anchors.fill: parent
                    color: assistantBg
                    radius: bubbleRadius
                    border.color: lineClr
                    border.width: 1
                    z: 0
                }

                Column {
                    id: assistantSegCol
                    anchors.left: parent.left; anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 12
                    anchors.topMargin: 8; anchors.bottomMargin: 9
                    spacing: 10
                    z: 1

                    Repeater {
                        model: chatView.markdownSegments(root.msgText)

                        Item {
                            width: assistantBubbleBox.width - 24
                            height: modelData.type === "code" ? (codeHeader.height + aCodeSegText.implicitHeight + 16) : Math.max(1, aTextSeg.implicitHeight)

                            TextEdit {
                                id: aTextSeg
                                visible: modelData.type === "text"
                                anchors.fill: parent
                                text: modelData.html || ""
                                color: textNormal
                                font.pixelSize: fsMD; font.family: fontFamily
                                renderType: Text.NativeRendering
                                wrapMode: Text.Wrap; textFormat: Text.RichText
                                readOnly: true
                                selectByMouse: true
                                // 声明 onLinkHovered 才会启用 Qt 的链接 hover 处理, 悬停链接时自动切换手型光标
                                onLinkHovered: function(link) {}
                                onLinkActivated: function(link) { chatView.onLinkActivated(link) }
                            }

                            // 代码块：标题栏 + 内容 + 复制按钮（同 C++ CAiMarkdownWidget）
                            Rectangle {
                                visible: modelData.type === "code"
                                anchors.fill: parent
                                color: codeBg; radius: 6
                                border.color: lineClr; border.width: 1

                                Rectangle {
                                    id: codeHeader
                                    width: parent.width; height: 26
                                    color: codeHeaderBg
                                    radius: 6
                                    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 6; color: codeHeaderBg }
                                    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: lineClr }

                                    Row {
                                        anchors.left: parent.left; anchors.leftMargin: 12
                                        anchors.verticalCenter: parent.verticalCenter
                                        spacing: 6

                                        Text {
                                            text: "</>"
                                            color: textMuted
                                            font.pixelSize: fsXS; font.bold: true; font.family: "Consolas"
                                            renderType: Text.NativeRendering
                                        }
                                        Text {
                                            text: modelData.lang || "code"
                                            color: textMuted
                                            font.pixelSize: fsSM; font.family: "Consolas"
                                            renderType: Text.NativeRendering
                                        }
                                    }

                                    Rectangle {
                                        anchors.right: parent.right; anchors.rightMargin: 8
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: codeCopyTxt.implicitWidth + 16; height: 20; radius: 4
                                        color: codeCopyMa.containsMouse ? inputBg : "transparent"
                                        border.color: codeCopyMa.containsMouse ? lineClr : "transparent"
                                        border.width: 1
                                        Text {
                                            id: codeCopyTxt; anchors.centerIn: parent; text: "复制"
                                            color: codeCopyMa.containsMouse ? primaryClr : textMuted
                                            font.pixelSize: fsSM; font.family: fontFamily
                                            renderType: Text.NativeRendering
                                        }
                                        MouseArea {
                                            id: codeCopyMa; anchors.fill: parent; hoverEnabled: true
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: chatView.copyCode(modelData.html || "")
                                        }
                                    }
                                }

                                TextEdit {
                                    id: aCodeSegText
                                    anchors.left: parent.left; anchors.right: parent.right
                                    anchors.top: codeHeader.bottom
                                    anchors.margins: 10
                                    anchors.topMargin: 8; anchors.bottomMargin: 8
                                    text: modelData.html || ""
                                    color: codeText
                                    font.pixelSize: fsMD; font.family: "Consolas"
                                    renderType: Text.NativeRendering
                                    wrapMode: Text.Wrap; textFormat: Text.RichText
                                    readOnly: true
                                    selectByMouse: true
                                }
                            }
                        }
                    }
                }
            }

            // 选股结果按钮（在操作按钮行之上）
            Rectangle {
                visible: root.msgStockSelect === true
                width: stockTxt.implicitWidth + 8; height: 24; radius: 4
                color: stockMa.containsMouse ? inputBg : "transparent"
                Text {
                    id: stockTxt; anchors.centerIn: parent
                    text: {
                        var n = 0;
                        try { n = JSON.parse(root.msgStockList).length; } catch(e) {}
                        return "📊 查看选股结果（" + n + "只）";
                    }
                    color: "#D4A017"
                    font.pixelSize: fsXS; font.bold: true; font.family: fontFamily
                    renderType: Text.NativeRendering
                }
                MouseArea { id: stockMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor;
                    onClicked: chatView.showStockSelectDialog(root.msgStockList) }
            }

            // 操作按钮行 — 始终保留高度，流式时隐藏按钮但占位
            Row {
                spacing: 8
                height: 24
                opacity: (!root.msgStreaming && (root.msgShowCopy === true || root.msgShowRetry === true)) ? 1 : 0

                Rectangle {
                    visible: root.msgShowCopy === true
                    width: aCopyRow.implicitWidth + 16; height: 24; radius: 4
                    color: aCopyMa.pressed ? primaryClr : (aCopyMa.containsMouse ? inputBg : "transparent")
                    Row {
                        id: aCopyRow; anchors.centerIn: parent; spacing: 4
                        Image {
                            width: 12; height: 12; anchors.verticalCenter: parent.verticalCenter
                            source: chatView.svgColoredUrl("qrc:///ai_widget/image/svg/Common/tk_img_common_copy.svg", (aCopyMa.pressed ? textInvert : (aCopyMa.containsMouse ? primaryClr : textMuted)).toString())
                            fillMode: Image.PreserveAspectFit; smooth: true; sourceSize: Qt.size(48, 48)
                        }
                        Text {
                            text: "复制"
                            color: aCopyMa.pressed ? textInvert : (aCopyMa.containsMouse ? primaryClr : textMuted)
                            font.pixelSize: fsSM; font.family: fontFamily
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }
                    MouseArea { id: aCopyMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor;
                        onClicked: chatView.copyText(root.msgText) }
                }

                Rectangle {
                    visible: root.msgShowRetry === true
                    width: aRetryRow.implicitWidth + 16; height: 24; radius: 4
                    color: aRetryMa.pressed ? primaryClr : (aRetryMa.containsMouse ? inputBg : "transparent")
                    Row {
                        id: aRetryRow; anchors.centerIn: parent; spacing: 4
                        Image {
                            width: 12; height: 12; anchors.verticalCenter: parent.verticalCenter
                            source: chatView.svgColoredUrl("qrc:///ai_widget/image/svg/Common/tk_img_common_refresh.svg", (aRetryMa.pressed ? textInvert : (aRetryMa.containsMouse ? primaryClr : textMuted)).toString())
                            fillMode: Image.PreserveAspectFit; smooth: true; sourceSize: Qt.size(48, 48)
                        }
                        Text {
                            text: "重试"
                            color: aRetryMa.pressed ? textInvert : (aRetryMa.containsMouse ? primaryClr : textMuted)
                            font.pixelSize: fsSM; font.family: fontFamily
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }
                    MouseArea { id: aRetryMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor;
                        onClicked: chatView.retryLastMessage() }
                }
            }
        }
    }

    // ── 建议卡片 ──
    Rectangle {
        id: suggRect
        visible: root.msgRole === "suggestion"
        anchors.left: parent.left
        anchors.leftMargin: msgMarginH + avatarSize + 10
        anchors.right: parent.right
        anchors.rightMargin: msgMarginH + 40
        anchors.top: parent.top
        anchors.topMargin: msgMarginV
        radius: bubbleRadius; color: assistantBg
        border.color: lineClr; border.width: 1
        height: suggCol.height + 17

        MouseArea { anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor;
            onClicked: chatView.onQuickAction(root.msgCardActionId, root.msgCardParam) }

        Column {
            id: suggCol
            anchors.fill: parent; anchors.margins: 12
            anchors.topMargin: 8; anchors.bottomMargin: 9
            spacing: 4

            Text {
                width: parent.width
                text: root.msgCardTitle; color: textNormal
                font.pixelSize: fsMD; font.bold: true; font.family: fontFamily
                wrapMode: Text.Wrap
            }
            Text {
                width: parent.width
                text: root.msgCardDesc; color: textMuted
                font.pixelSize: fsSM; font.family: fontFamily
                wrapMode: Text.Wrap
            }
        }
    }
}
