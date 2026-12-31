import QtQuick
import QtQuick.Controls

/// 全局搜索弹窗内容 — QML 实现
/// 通过 theme 上下文属性访问 CThemeManager 颜色
/// 通过 searchModel 上下文属性与 C++ 交互

Item {
    id: root

    // ── 主题色绑定 ──
    readonly property color bgColor: {
        var c = theme.color("CLR_PopupBase");
        // 纯白背景下加一点灰, 和白底内容区分开
        if (c.r > 0.94 && c.g > 0.94 && c.b > 0.94)
            return Qt.rgba(245/255, 246/255, 248/255, 1);
        return c;
    }
    readonly property color searchBg: {
        var c = theme.color("CLR_Search_Base");
        if (c.r > 0.94 && c.g > 0.94 && c.b > 0.94)
            return Qt.rgba(240/255, 241/255, 243/255, 1);
        return c;
    }
    readonly property color searchTextClr: theme.color("CLR_Search_Text")
    readonly property color placeholderClr: theme.color("CLR_Search_Placeholder")
    readonly property color textNormal: theme.color("CLR_TXT_Normal")
    readonly property color hoverClr: theme.color("CLR_TABLE_HoverRow")
    readonly property color borderClr: Qt.rgba(200/255, 200/255, 200/255, 1)

    // ── 语义色 ──
    readonly property color contractClr: Qt.rgba(29/255, 121/255, 232/255, 1)   // 亮蓝
    readonly property color functionClr: Qt.rgba(230/255, 140/255, 0/255, 1)    // 亮金
    readonly property color nameClr: Qt.rgba(230/255, 140/255, 0/255, 1)        // 亮金
    readonly property color codeClr: Qt.rgba(29/255, 121/255, 232/255, 1)       // 亮蓝
    readonly property color marketClr: Qt.rgba(130/255, 130/255, 130/255, 1)    // 中灰

    // ── 选中行高亮 (蓝色半透明) ──
    readonly property color selectedBg: Qt.rgba(29/255, 121/255, 232/255, 40/255)

    // ── 布局常量 ──
    readonly property int rowHeight: 28
    readonly property int searchHeight: 38
    readonly property int typeColW: 44
    readonly property int codeColW: 90
    readonly property int marketColW: 40

    // C++ 调用: 设置搜索文本
    function setSearchText(text) {
        searchInput.text = text;
    }

    // C++ 调用: 聚焦搜索输入框
    function focusSearchInput() {
        searchInput.forceActiveFocus();
        searchInput.cursorPosition = searchInput.text.length;
    }

    // ── 背景 ──
    Rectangle {
        id: background
        anchors.fill: parent
        color: root.bgColor
        border.color: root.borderClr
        border.width: 1
    }

    Column {
        id: mainLayout
        anchors.fill: parent
        spacing: 0

        // ── 搜索输入框 ──
        Rectangle {
            id: searchContainer
            width: parent.width
            height: root.searchHeight
            color: root.searchBg

            Rectangle {
                width: parent.width
                height: 1
                anchors.bottom: parent.bottom
                color: searchInput.activeFocus ? root.codeClr : root.borderClr
            }

            TextField {
                id: searchInput
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                placeholderText: qsTr("代码 / 名称 / 拼音 / 功能")
                placeholderTextColor: root.placeholderClr
                color: root.searchTextClr
                font.pixelSize: 15
                font.family: "Microsoft YaHei UI"
                renderType: Text.NativeRendering
                background: Item {}
                verticalAlignment: TextInput.AlignVCenter

                onTextChanged: {
                    searchModel.performSearch(text);
                }

                Keys.onUpPressed: function(event) {
                    var idx = searchModel.selectedRow;
                    if (idx > 0) {
                        searchModel.selectRow(idx - 1);
                    }
                    event.accepted = true;
                }
                Keys.onDownPressed: function(event) {
                    var idx = searchModel.selectedRow;
                    searchModel.selectRow(idx + 1);
                    event.accepted = true;
                }
                Keys.onReturnPressed: function(event) {
                    searchModel.activateRow(searchModel.selectedRow);
                    event.accepted = true;
                }
                Keys.onEnterPressed: function(event) {
                    searchModel.activateRow(searchModel.selectedRow);
                    event.accepted = true;
                }
                Keys.onEscapePressed: function(event) {
                    searchModel.closed();
                    event.accepted = true;
                }
            }
        }

        // ── 结果列表 ──
        ListView {
            id: resultView
            width: parent.width
            height: parent.height - searchContainer.height
            clip: true
            model: searchModel.results
            currentIndex: searchModel.selectedRow

            Connections {
                target: searchModel
                function onSelectedRowChanged() {
                    resultView.currentIndex = searchModel.selectedRow;
                    if (resultView.currentIndex >= 0)
                        resultView.positionViewAtIndex(resultView.currentIndex, ListView.Contain);
                }
            }

            delegate: Item {
                width: resultView.width
                height: modelData.type === "separator" ? 8 : root.rowHeight

                // 分隔线: 仅渲染留白
                Rectangle {
                    anchors.fill: parent
                    color: "transparent"
                    visible: modelData.type === "separator"
                }

                // 正常结果行
                Rectangle {
                    anchors.fill: parent
                    visible: modelData.type !== "separator"
                    color: {
                        if (index === searchModel.selectedRow)
                            return root.selectedBg;
                        if (mouseArea.containsMouse)
                            return root.hoverClr;
                        return "transparent";
                    }

                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: 4
                        anchors.rightMargin: 4
                        spacing: 0

                        // 类型标签列
                        Text {
                            width: root.typeColW
                            height: parent.height
                            text: modelData.type
                            color: modelData.type === "合约" ? root.contractClr : root.functionClr
                            font.pixelSize: 13
                            font.family: "Microsoft YaHei UI"
                            renderType: Text.NativeRendering
                            verticalAlignment: Text.AlignVCenter
                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight
                        }

                        // 名称列 (stretch)
                        Text {
                            width: parent.width - root.typeColW - root.codeColW - root.marketColW
                            height: parent.height
                            text: modelData.name
                            color: root.nameClr
                            font.pixelSize: 14
                            font.family: "Microsoft YaHei UI"
                            renderType: Text.NativeRendering
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                        }

                        // 代码列
                        Text {
                            width: root.codeColW
                            height: parent.height
                            text: modelData.code
                            color: root.codeClr
                            font.pixelSize: 14
                            font.family: "Microsoft YaHei UI"
                            renderType: Text.NativeRendering
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                        }

                        // 市场列
                        Text {
                            width: root.marketColW
                            height: parent.height
                            text: modelData.market
                            color: root.marketClr
                            font.pixelSize: 13
                            font.family: "Microsoft YaHei UI"
                            renderType: Text.NativeRendering
                            verticalAlignment: Text.AlignVCenter
                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight
                        }
                    }
                }

                MouseArea {
                    id: mouseArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: modelData.type === "separator" ? Qt.ArrowCursor : Qt.PointingHandCursor
                    onClicked: {
                        if (modelData.type !== "separator") {
                            searchModel.selectRow(index);
                        }
                    }
                    onDoubleClicked: {
                        if (modelData.type !== "separator") {
                            searchModel.activateRow(index);
                        }
                    }
                }
            }
        }
    }
}
