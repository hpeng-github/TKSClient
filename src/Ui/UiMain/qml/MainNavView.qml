import QtQuick
import QtQuick.Controls

/// 主导航栏 — QML 实现（极简透明风格）
/// 通过 theme 上下文属性访问 CThemeManager 颜色
/// 通过 navModel 上下文属性与 C++ 交互（菜单列表 / 激活项 / 徽标）

Item {
    id: root

    // ── 选中项蓝灰色系（与浅灰蓝背景同色系，和谐有层次）──
    readonly property color neonClr:     "#FF6D00"
    readonly property color neonDeep:    "#263238"

    // ── 主题色绑定 ──
    readonly property color bgColor:       theme.color("CLR_Nav_Base")
    readonly property color borderClr:     theme.color("CLR_Nav_Border")
    readonly property color hoverClr:      theme.color("CLR_Nav_Hover")
    readonly property color selectedClr:   theme.color("CLR_Nav_Selected")
    readonly property color indicatorClr:  theme.color("CLR_Nav_Indicator")
    readonly property color textNormal:    theme.color("CLR_TXT_Normal")
    readonly property color textHover:     theme.color("CLR_TXT_HoverNormal")

    // ── 布局常量 ──
    readonly property int navWidthCollapse: 64
    readonly property int navWidthExpand:   220
    readonly property int btnSize:          44
    readonly property int iconSize:         18
    readonly property int spacingSm:        8
    readonly property int spacingXs:        4
    readonly property int indicatorW:       3
    readonly property int indicatorH:       28

    // ── 当前展开状态 ──
    property bool expanded: false
    property int currentWidth: navWidthCollapse

    Behavior on currentWidth {
        NumberAnimation {
            duration: 150
            easing.type: Easing.OutCubic
        }
    }

    function animateWidth(targetWidth) {
        currentWidth = targetWidth;
        expanded = (targetWidth > navWidthCollapse);
    }

    property bool showText: currentWidth > 100

    // ── 背景：纯色透明，无渐变无装饰 ──
    Rectangle {
        id: background
        anchors.fill: parent
        color: bgColor

        Rectangle {
            id: rightBorder
            width: 1
            height: parent.height
            anchors.right: parent.right
            color: borderClr
        }
    }

    // ── 主体布局 ──
    Column {
        id: mainColumn
        anchors.fill: parent
        anchors.topMargin: spacingSm
        anchors.bottomMargin: spacingSm
        anchors.leftMargin: spacingSm
        anchors.rightMargin: spacingSm
        spacing: spacingXs

        Column {
            id: topNav
            width: parent.width
            spacing: spacingXs

            Repeater {
                model: navModel.menus

                delegate: NavButton {
                    width: parent.width
                    height: btnSize
                    menuID: modelData.menuID
                    name: modelData.name
                    iconPath: modelData.iconPath
                    isActive: navModel.activeMenu === modelData.menuID
                    showLabel: root.showText
                    iconSz: iconSize
                    badgeCount: navModel.badgeCount(modelData.menuID)

                    onClicked: {
                        navModel.onNavClicked(modelData.menuID);
                    }
                }
            }
        }

        Item {
            width: parent.width
            height: Math.max(0, mainColumn.height - topNav.height - bottomNav.height - spacingXs * 3)
        }

        Column {
            id: bottomNav
            width: parent.width
            spacing: spacingXs

            Repeater {
                model: navModel.bottomMenus

                delegate: NavButton {
                    width: parent.width
                    height: btnSize
                    menuID: modelData.menuID
                    name: modelData.name
                    iconPath: modelData.iconPath
                    isActive: navModel.activeMenu === modelData.menuID
                    showLabel: root.showText
                    iconSz: iconSize
                    badgeCount: navModel.badgeCount(modelData.menuID)

                    onClicked: {
                        navModel.onNavClicked(modelData.menuID);
                    }
                }
            }
        }
    }

    // ── 选中项左侧细条 ──
    Rectangle {
        id: indicatorBar
        width: indicatorW
        height: indicatorH
        radius: 1.5
        color: root.neonClr
        x: 0
        y: {
            var yPos = findActiveButtonY(navModel.activeMenu);
            return yPos - indicatorH / 2;
        }
        visible: navModel.activeMenu >= 0

        Behavior on y {
            NumberAnimation { duration: 200; easing.type: Easing.OutCubic }
        }
    }

    function findActiveButtonY(menuID) {
        for (var i = 0; i < topNav.children.length; ++i) {
            var child = topNav.children[i];
            if (child && child.menuID === menuID) {
                return child.y + child.height / 2 + topNav.y;
            }
        }
        for (var j = 0; j < bottomNav.children.length; ++j) {
            var btn = bottomNav.children[j];
            if (btn && btn.menuID === menuID) {
                return btn.y + btn.height / 2 + bottomNav.y;
            }
        }
        return 0;
    }

    // ── 导航按钮组件：极简 + 微质感 ──
    // 选中：极淡磨砂背景（强调色低透明渐变）+ 图标高亮 + 左侧细条
    // hover：极淡背景色
    // 未选中：图标略暗
    component NavButton: Item {
        id: navBtn
        property int menuID: -1
        property string name: ""
        property string iconPath: ""
        property bool isActive: false
        property bool showLabel: false
        property int iconSz: 22
        property int badgeCount: 0

        signal clicked()

        // ── 背景层：选中磨砂 / hover 淡色 ──
        Rectangle {
            id: btnBg
            anchors.fill: parent
            radius: 6
            color: "transparent"

            // 选中项：强调色磨砂渐变背景
            Rectangle {
                id: selectedBg
                anchors.fill: parent
                radius: parent.radius
                visible: navBtn.isActive
                gradient: Gradient {
                    GradientStop { position: 0.0; color: Qt.rgba(1.0, 0.43, 0.0, 0.5) }
                    GradientStop { position: 0.5; color: Qt.rgba(1.0, 0.43, 0.0, 0.3) }
                    GradientStop { position: 1.0; color: Qt.rgba(1.0, 0.43, 0.0, 0.1) }
                }

                Behavior on visible { NumberAnimation { duration: 120 } }
            }

            // hover 项：淡背景
            Rectangle {
                id: hoverBg
                anchors.fill: parent
                radius: parent.radius
                visible: !navBtn.isActive && mouseArea.containsMouse
                color: root.hoverClr
                opacity: 0.7

                Behavior on opacity { NumberAnimation { duration: 120 } }
            }
        }

        Row {
            id: btnContent
            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            spacing: 10

            // SVG 图标 — 选中全亮，未选中略暗
            // 图标 — 由 C++ 端 CThemeManager 动态着色渲染
            // 非选中：主题文字色，选中：主题强调色（支持主题切换）
            Image {
                id: icon
                source: navModel.iconUrl(navBtn.menuID, navBtn.isActive)
                width: navBtn.iconSz
                height: navBtn.iconSz
                fillMode: Image.PreserveAspectFit
                anchors.verticalCenter: parent.verticalCenter
                smooth: true
                opacity: navBtn.isActive ? 1.0 : (mouseArea.containsMouse ? 0.85 : 0.6)

                Behavior on opacity { NumberAnimation { duration: 120 } }
                Behavior on source { ColorAnimation { duration: 120 } }
            }

            // 文本标签
            Text {
                id: label
                text: navBtn.name
                color: navBtn.isActive ? root.neonClr : (mouseArea.containsMouse ? root.textHover : root.textNormal)
                font.pixelSize: 13
                font.family: "Microsoft YaHei UI"
                anchors.verticalCenter: parent.verticalCenter
                visible: navBtn.showLabel
                renderType: Text.NativeRendering
            }
        }

        // 徽标计数
        Rectangle {
            id: badge
            width: badgeText.width + 8
            height: 16
            radius: 8
            color: "#FF3B30"
            anchors.right: parent.right
            anchors.rightMargin: 4
            anchors.top: parent.top
            anchors.topMargin: 2
            visible: navBtn.badgeCount > 0

            Text {
                id: badgeText
                text: navBtn.badgeCount > 99 ? "99+" : String(navBtn.badgeCount)
                color: "white"
                font.pixelSize: 10
                font.bold: true
                anchors.centerIn: parent
            }
        }

        MouseArea {
            id: mouseArea
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: {
                navBtn.clicked();
            }
            onPositionChanged: {
                if (!navBtn.showLabel) {
                    var globalPos = navBtn.mapToGlobal(mouseX, mouseY)
                    navModel.showTooltip(navBtn.name, globalPos.x, globalPos.y)
                }
            }
            onExited: {
                navModel.hideTooltip()
            }
        }
    }
}
