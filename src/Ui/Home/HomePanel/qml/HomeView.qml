/**
 * HomeView.qml — 首页 QML 视图 (主容器)
 *
 * 严格对齐原 C++ 实现:
 *   CHomePageBase: 边距 32/24/32/24, 标题 16pt bold
 *
 * 页面内容拆分为独立组件:
 *   Page 0: HomeMarketOverviewPage.qml — 市场统计
 *   Page 1: HomeWatchlistPage.qml      — 自选股
 *   Page 2: HomeNewsPage.qml           — 资讯
 *   Page 3: HomeQuickLinksPage.qml     — 快捷入口
 */

import QtQuick 2.15
import QtQuick.Layouts 1.15

Item {
    id: root

    // ── 主题色 ──
    readonly property color clrBg:        theme.color("CLR_WIDGET_Normal")

    // ── 布局常量 ──
    readonly property int hPad: 32
    readonly property int vPad: 24

    // 字体
    readonly property int font16: 16   // pt

    // ── 背景 ──
    Rectangle { anchors.fill: parent; color: clrBg }

    // ── 页面标题 ──
    readonly property var pageTitles: ["市场统计", "自选股", "资讯", "快捷入口"]

    Text {
        id: pageTitle
        text: pageTitles[homeModel.currentPage] || ""
        color: theme.color("CLR_TXT_Normal")
        font.pointSize: font16
        font.bold: true
        font.family: "Microsoft YaHei UI"
        renderType: Text.NativeRendering
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: vPad
    }

    // ── 页面内容区 ──
    StackLayout {
        id: pageStack
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: pageTitle.bottom
        anchors.topMargin: 20
        anchors.bottom: parent.bottom
        currentIndex: homeModel.currentPage

        // ================================================================
        // Page 0: 市场统计 (概览)
        // ================================================================
        HomeMarketOverviewPage {}

        // ================================================================
        // Page 1: 自选股
        // ================================================================
        HomeWatchlistPage {}

        // ================================================================
        // Page 2: 资讯
        // ================================================================
        HomeNewsPage {}

        // ================================================================
        // Page 3: 快捷入口
        // ================================================================
        HomeQuickLinksPage {}
    }
}
