/**
 * HomeMarketOverviewPage.qml — 市场统计页 (Page 0)
 *
 * 包含三个部分: 市场指数、涨跌统计、涨跌幅分布
 * 对齐原 C++ 实现:
 *   CMarketIndexBar: 卡片高度90, 间距8, 圆角8, 数值16pt, 名称9pt
 *   CMarketSegmentTable: 板块为行, 统计为列, 8列, 行高34, 字体11pt, 高度310
 *   CMarketDistTable: 板块为列(卡片), 区间为行(11行), 行高24, 左标签96px, 高度310
 */

import QtQuick 2.15
import QtQuick.Layouts 1.15

Flickable {
    id: root
    Layout.fillWidth: true
    Layout.fillHeight: true
    clip: true
    contentWidth: width
    contentHeight: overviewContent.implicitHeight
    flickableDirection: Flickable.VerticalFlick
    boundsBehavior: Flickable.StopAtBounds

    // ── 主题色 ──
    readonly property color clrBg:        theme.color("CLR_WIDGET_Normal")
    readonly property color clrCard:      theme.color("CLR_BasicBase")
    readonly property color clrCardDeep:  theme.color("CLR_BasicBaseDeep")
    readonly property color clrBorder:    theme.color("CLR_BasicBorder")
    readonly property color clrText:      theme.color("CLR_TXT_Normal")
    readonly property color clrTextDim:   theme.color("CLR_TXT_DetailsNormal")
    readonly property color clrTextHint:  theme.color("CLR_TXT_DisableNormal")
    readonly property color clrUp:        theme.color("CLR_Price_Up_Bright")
    readonly property color clrDown:      theme.color("CLR_Price_Down_Bright")
    readonly property color clrFlat:      theme.color("CLR_Price_Flat_Bright")
    readonly property color clrAccent:    theme.color("CLR_PrimaryNormal")
    readonly property color clrLine:      theme.isDark ? Qt.rgba(1,1,1, 0.06) : Qt.rgba(0,0,0, 0.04)

    // ── 布局常量 ──
    readonly property int hPad: 32
    readonly property int radiusCard: 8
    readonly property int gapCard: 8
    readonly property int gapSection: 16

    // 字体: 直接用 pointSize 对齐原 C++
    readonly property int font16: 16   // pt
    readonly property int font11: 11   // pt
    readonly property int font10: 10   // pt
    readonly property int font9: 9     // pt

    function priceColor(colorName) {
        if (colorName === "CLR_Price_Up")   return clrUp
        if (colorName === "CLR_Price_Down") return clrDown
        return clrFlat
    }

    Column {
        id: overviewContent
        width: parent.width
        spacing: 0

        // ── 市场类型 Tab ──
        Item {
            width: parent.width; height: 36
            Row {
                x: hPad
                spacing: 0
                height: 36

                Repeater {
                    model: [{text:"股票",type:0},{text:"期货",type:1},{text:"期权",type:2}]
                    delegate: Item {
                        width: 56; height: 32
                        property bool active: homeModel.marketType === modelData.type
                        Text {
                            anchors.centerIn: parent
                            text: modelData.text
                            color: parent.active ? "#3B82F6" : "#8B8FA3"
                            font.pointSize: font9
                            font.bold: parent.active
                            font.weight: parent.active ? Font.DemiBold : Font.Normal
                            font.family: "Microsoft YaHei UI"
                            renderType: Text.NativeRendering
                        }
                        Rectangle {
                            anchors.bottom: parent.bottom
                            anchors.left: parent.left; anchors.right: parent.right
                            height: 2; color: "#3B82F6"; visible: parent.active
                        }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: homeModel.onMarketTypeClicked(modelData.type)
                        }
                    }
                }
            }
        }

        Item { width: 1; height: gapSection }

        // ── Section: 市场指数 ──
        Item {
            width: parent.width; height: 22
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 0
                text: "市场指数"
                color: clrText
                font.pointSize: font10
                font.bold: true
                font.family: "Microsoft YaHei UI"
                renderType: Text.NativeRendering
                verticalAlignment: Text.AlignVCenter
            }
        }
        Item { width: 1; height: 6 }

        // ── 指数卡片行 (CMarketIndexBar: h=90, gap=8, radius=8) ──
        Item {
            width: parent.width; height: 90
            Row {
                x: hPad
                spacing: gapCard
                width: parent.width - hPad * 2; height: 90

                Repeater {
                    model: homeModel.overviewCards
                    delegate: Rectangle {
                        width: {
                            var n = homeModel.overviewCards.count
                            if (n === 0) return 0
                            return (parent.width - gapCard*(n-1)) / n
                        }
                        height: 90
                        radius: radiusCard
                        color: clrCard
                        border.width: 1
                        border.color: clrBorder

                        Rectangle {
                            anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom
                            width: 3; color: priceColor(model.colorName); radius: 0
                        }

                        Column {
                            x: 16; y: 14
                            width: parent.width - 32
                            spacing: 4

                            Text {
                                text: model.name
                                color: clrTextDim
                                font.pointSize: font9; font.bold: true
                                font.family: "Microsoft YaHei UI"
                                renderType: Text.NativeRendering
                            }
                            Text {
                                text: model.value
                                color: priceColor(model.colorName)
                                font.pointSize: font16; font.bold: true
                                font.family: "Segoe UI"
                                renderType: Text.NativeRendering
                            }
                            Text {
                                text: model.change + "  " + model.changePct
                                color: priceColor(model.colorName)
                                font.pointSize: font9
                                font.family: "Segoe UI"
                                renderType: Text.NativeRendering
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            hoverEnabled: true
                            onClicked: homeModel.onCardClicked(index)
                        }
                    }
                }
            }
        }

        Item { width: 1; height: gapSection }

        // ── Section: 涨跌统计 ──
        Item {
            width: parent.width; height: 22
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 0
                text: "涨跌统计"
                color: clrText
                font.pointSize: font10; font.bold: true
                font.family: "Microsoft YaHei UI"
                renderType: Text.NativeRendering
                verticalAlignment: Text.AlignVCenter
            }
        }
        Item { width: 1; height: 6 }

        // ── 涨跌统计表 (板块为行, 统计为列) ──
        // 8列: 板块14/上涨12/下跌12/平盘10/涨停10/跌停10/成交额18/成交量14
        Item {
            width: parent.width; height: 310
            Rectangle {
                id: segTable
                x: hPad
                width: parent.width - hPad * 2
                height: 310
                color: "transparent"

            readonly property real availW: width - 32
            readonly property real colW0: availW * 0.14  // 板块
            readonly property real colW1: availW * 0.12  // 上涨
            readonly property real colW2: availW * 0.12  // 下跌
            readonly property real colW3: availW * 0.10  // 平盘
            readonly property real colW4: availW * 0.10  // 涨停
            readonly property real colW5: availW * 0.10  // 跌停
            readonly property real colW6: availW * 0.18  // 成交额
            readonly property real colW7: availW * 0.14  // 成交量
            readonly property int headerH: 34
            readonly property int rowH: 34

            // 表头
            Item {
                x: 16; width: segTable.availW; height: segTable.headerH

                Text { x: 0;                                   y: (segTable.headerH - font11 * 1.33) / 2; width: segTable.colW0; text: "板块";   color: clrTextDim; font.pointSize: font11; font.bold: true; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering }
                Text { x: segTable.colW0;                      y: (segTable.headerH - font11 * 1.33) / 2; width: segTable.colW1; text: "上涨";   color: clrUp;   font.pointSize: font11; font.bold: true; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; horizontalAlignment: Text.AlignHCenter }
                Text { x: segTable.colW0+segTable.colW1;       y: (segTable.headerH - font11 * 1.33) / 2; width: segTable.colW2; text: "下跌";   color: clrDown; font.pointSize: font11; font.bold: true; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; horizontalAlignment: Text.AlignHCenter }
                Text { x: segTable.colW0+segTable.colW1+segTable.colW2;       y: (segTable.headerH - font11 * 1.33) / 2; width: segTable.colW3; text: "平盘"; color: clrTextDim; font.pointSize: font11; font.bold: true; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; horizontalAlignment: Text.AlignHCenter }
                Text { x: segTable.colW0+segTable.colW1+segTable.colW2+segTable.colW3;       y: (segTable.headerH - font11 * 1.33) / 2; width: segTable.colW4; text: "涨停"; color: clrUp; font.pointSize: font11; font.bold: true; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; horizontalAlignment: Text.AlignHCenter }
                Text { x: segTable.colW0+segTable.colW1+segTable.colW2+segTable.colW3+segTable.colW4;       y: (segTable.headerH - font11 * 1.33) / 2; width: segTable.colW5; text: "跌停"; color: clrDown; font.pointSize: font11; font.bold: true; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; horizontalAlignment: Text.AlignHCenter }
                Text { x: segTable.colW0+segTable.colW1+segTable.colW2+segTable.colW3+segTable.colW4+segTable.colW5;       y: (segTable.headerH - font11 * 1.33) / 2; width: segTable.colW6; text: "成交额"; color: clrTextDim; font.pointSize: font11; font.bold: true; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; horizontalAlignment: Text.AlignHCenter }
                Text { x: segTable.colW0+segTable.colW1+segTable.colW2+segTable.colW3+segTable.colW4+segTable.colW5+segTable.colW6; y: (segTable.headerH - font11 * 1.33) / 2; width: segTable.colW7; text: "成交量"; color: clrTextDim; font.pointSize: font11; font.bold: true; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; horizontalAlignment: Text.AlignHCenter }
            }

            // 分隔线
            Rectangle {
                x: 16; width: segTable.availW
                y: segTable.headerH; height: 1
                color: clrLine
            }

            // 数据行
            Column {
                x: 16; y: segTable.headerH
                width: segTable.availW
                spacing: 0

                Repeater {
                    model: homeModel.segmentStats
                    delegate: Item {
                        width: segTable.availW
                        height: segTable.rowH

                        readonly property real cx0: 0
                        readonly property real cx1: segTable.colW0
                        readonly property real cx2: segTable.colW0 + segTable.colW1
                        readonly property real cx3: segTable.colW0 + segTable.colW1 + segTable.colW2
                        readonly property real cx4: segTable.colW0 + segTable.colW1 + segTable.colW2 + segTable.colW3
                        readonly property real cx5: segTable.colW0 + segTable.colW1 + segTable.colW2 + segTable.colW3 + segTable.colW4
                        readonly property real cx6: segTable.colW0 + segTable.colW1 + segTable.colW2 + segTable.colW3 + segTable.colW4 + segTable.colW5
                        readonly property real cx7: segTable.colW0 + segTable.colW1 + segTable.colW2 + segTable.colW3 + segTable.colW4 + segTable.colW5 + segTable.colW6

                        readonly property real cy: (segTable.rowH - font11 * 1.33) / 2

                        readonly property var segColors: ["#4A90D9", "#E74C3C", "#3498DB", "#9B59B6", "#1ABC9C", "#2ECC71", "#E67E22", "#F39C12"]

                        // 板块图标 (彩色圆点, 对齐原 CMarketSegmentTable)
                        Rectangle {
                            x: 0; y: (segTable.rowH - 14) / 2
                            width: 14; height: 14; radius: 7
                            color: parent.segColors[index % 8]
                        }

                        Text { x: 20; y: parent.cy; width: segTable.colW0 - 20; text: model.name;      color: clrText;     font.pointSize: font11; font.family: "Microsoft YaHei UI"; renderType: Text.NativeRendering; elide: Text.ElideRight }
                        Text { x: parent.cx1; y: parent.cy; width: segTable.colW1; text: String(model.up);        color: clrUp;   font.pointSize: font11; font.family: "Segoe UI"; renderType: Text.NativeRendering; horizontalAlignment: Text.AlignHCenter }
                        Text { x: parent.cx2; y: parent.cy; width: segTable.colW2; text: String(model.down);      color: clrDown; font.pointSize: font11; font.family: "Segoe UI"; renderType: Text.NativeRendering; horizontalAlignment: Text.AlignHCenter }
                        Text { x: parent.cx3; y: parent.cy; width: segTable.colW3; text: String(model.flat);      color: clrTextDim; font.pointSize: font11; font.family: "Segoe UI"; renderType: Text.NativeRendering; horizontalAlignment: Text.AlignHCenter }
                        Text { x: parent.cx4; y: parent.cy; width: segTable.colW4; text: String(model.limitUp);   color: clrUp;   font.pointSize: font11; font.family: "Segoe UI"; renderType: Text.NativeRendering; horizontalAlignment: Text.AlignHCenter }
                        Text { x: parent.cx5; y: parent.cy; width: segTable.colW5; text: String(model.limitDown); color: clrDown; font.pointSize: font11; font.family: "Segoe UI"; renderType: Text.NativeRendering; horizontalAlignment: Text.AlignHCenter }
                        Text {
                            x: parent.cx6; y: parent.cy; width: segTable.colW6
                            text: {
                                var a = model.amount
                                if (a > 0) return (a/1e8).toFixed(1) + "亿"
                                return "--"
                            }
                            color: clrText; font.pointSize: font11; font.family: "Segoe UI"
                            renderType: Text.NativeRendering
                            horizontalAlignment: Text.AlignHCenter; elide: Text.ElideRight
                        }
                        Text {
                            x: parent.cx7; y: parent.cy; width: segTable.colW7
                            text: {
                                var v = model.volume
                                if (v > 0) {
                                    if (v >= 1e8) return (v/1e8).toFixed(1) + "亿"
                                    return (v/1e4).toFixed(0) + "万"
                                }
                                return "--"
                            }
                            color: clrText; font.pointSize: font11; font.family: "Segoe UI"
                            renderType: Text.NativeRendering
                            horizontalAlignment: Text.AlignHCenter; elide: Text.ElideRight
                        }

                        Rectangle {
                            anchors.left: parent.left; anchors.right: parent.right
                            anchors.bottom: parent.bottom; height: 1; color: clrLine
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            hoverEnabled: true
                            onClicked: {
                                var nCol = -1
                                var mx = mouse.x
                                var cols = [segTable.colW0, segTable.colW1, segTable.colW2, segTable.colW3, segTable.colW4, segTable.colW5, segTable.colW6, segTable.colW7]
                                var acc = 0
                                for (var i = 0; i < 8; i++) {
                                    if (mx >= acc && mx < acc + cols[i]) { nCol = i; break }
                                    acc += cols[i]
                                }
                                if (nCol >= 1 && nCol <= 5)
                                    homeModel.onSegmentCellClicked(index, nCol)
                            }
                        }
                    }
                }
            }
            }  // close Rectangle segTable
            }  // close Item wrapper for segTable

        Item { width: 1; height: gapSection }

        // ── Section: 涨跌幅分布 ──
        Item {
            width: parent.width; height: 22
            Text {
                x: hPad
                y: 0
                text: "涨跌幅分布"
                color: clrText
                font.pointSize: font10; font.bold: true
                font.family: "Microsoft YaHei UI"
                renderType: Text.NativeRendering
                verticalAlignment: Text.AlignVCenter
            }
        }
        Item { width: 1; height: 6 }

        // ── 涨跌幅分布表 (板块为列/卡片, 区间为行) ──
        // 原 CMarketDistTable:
        //   左标签列 96px, 11行区间标签 (涨停→跌停), 行高24
        //   右侧: N个板块卡片横向排列, 每卡片内11条迷你水平条
        Item {
            width: parent.width; height: 310
            Rectangle {
                id: distTable
                x: hPad
                width: parent.width - hPad * 2
                height: 310
                color: "transparent"

            readonly property int labelW: 96
            readonly property int labelX: 16
            readonly property int titleH: 24
            readonly property int rowH: 24
            readonly property int cardGap: 12
            readonly property int cardPad: 8
            readonly property int minBarW: 6
            readonly property real cardAreaW: width - labelW  // 对齐原 CMarketDistTable: nCardAreaW = nW - nLabelColW
            readonly property int nSegs: homeModel.distStats.count
            readonly property real cardW: nSegs > 1 ? (cardAreaW - cardGap * (nSegs - 1)) / nSegs : cardAreaW

            // 11 档区间标签 (股票: 涨停→跌停, 对齐原 CMarketDistTable s_stockLabelDefs)
            // 有 ~ 的标签: 右对齐 ~ 前部分, 使 ~ 在同一垂直线
            // 无 ~ 的标签 (涨停/跌停/平): 居中
            readonly property var bucketLabels: ["涨停", "9%~涨停", "5~9%", "3~5%", "0~3%", "平", "-3~0", "-5~-3", "-9~-5", "-9%~跌停", "跌停"]

            // ── 左侧区间标签列 ──
            Column {
                id: distLabelCol
                x: distTable.labelX
                y: distTable.titleH
                spacing: 0

                Repeater {
                    model: 11
                    delegate: Item {
                        width: distTable.labelW
                        height: distTable.rowH

                        property string labelText: distTable.bucketLabels[index]
                        property bool hasTilde: labelText.indexOf("~") >= 0
                        property string leftPart: hasTilde ? labelText.split("~")[0] : ""
                        property string rightPart: hasTilde ? labelText.split("~")[1] : labelText

                        // 有~的: 左部分右对齐 + ~ + 右部分左对齐 (使~在同一直线)
                        // 无~的: 居中
                        Text {
                            visible: parent.hasTilde
                            anchors.right: tildeChar.left
                            anchors.rightMargin: 0
                            y: 0; height: parent.height
                            text: parent.leftPart
                            color: {
                                if (index <= 4) return clrUp
                                if (index === 5) return clrTextDim
                                return clrDown
                            }
                            font.pointSize: 10
                            font.bold: true
                            font.family: "Microsoft YaHei UI"
                            renderType: Text.NativeRendering
                            verticalAlignment: Text.AlignVCenter
                            horizontalAlignment: Text.AlignRight
                        }

                        Text {
                            id: tildeChar
                            visible: parent.hasTilde
                            x: parent.width * 0.45
                            y: 0; height: parent.height
                            text: "~"
                            color: {
                                if (index <= 4) return clrUp
                                if (index === 5) return clrTextDim
                                return clrDown
                            }
                            font.pointSize: 10
                            font.bold: true
                            font.family: "Microsoft YaHei UI"
                            renderType: Text.NativeRendering
                            verticalAlignment: Text.AlignVCenter
                        }

                        Text {
                            visible: parent.hasTilde
                            anchors.left: tildeChar.right
                            anchors.leftMargin: 0
                            y: 0; height: parent.height
                            text: parent.rightPart
                            color: {
                                if (index <= 4) return clrUp
                                if (index === 5) return clrTextDim
                                return clrDown
                            }
                            font.pointSize: 10
                            font.bold: true
                            font.family: "Microsoft YaHei UI"
                            renderType: Text.NativeRendering
                            verticalAlignment: Text.AlignVCenter
                        }

                        // 无~的: 居中
                        Text {
                            visible: !parent.hasTilde
                            x: 0; y: 0
                            width: parent.width; height: parent.height
                            text: parent.labelText
                            color: {
                                if (index <= 4) return clrUp
                                if (index === 5) return clrTextDim
                                return clrDown
                            }
                            font.pointSize: 10
                            font.bold: true
                            font.family: "Microsoft YaHei UI"
                            renderType: Text.NativeRendering
                            verticalAlignment: Text.AlignVCenter
                            horizontalAlignment: Text.AlignHCenter
                        }
                    }
                }
            }

            // ── 板块卡片 (横向排列) ──
            Row {
                x: distTable.labelW + distTable.labelX
                y: 0
                width: distTable.cardAreaW
                height: distTable.titleH + distTable.rowH * 11
                spacing: distTable.cardGap

                Repeater {
                    model: homeModel.distStats
                    delegate: Item {
                        width: distTable.cardW
                        height: distTable.titleH + distTable.rowH * 11

                        // 避免内层 Repeater 的 model 属性与外层 role 同名冲突
                        readonly property var distValues: model.dist

                        // 卡片边框
                        Rectangle {
                            anchors.fill: parent
                            radius: radiusCard
                            color: "transparent"
                            border.width: 1
                            border.color: clrBorder
                        }

                        // 板块图标 (隐藏, 标题居中时不显示圆点)

                        // 板块名称 (标题行: 10pt bold, 居中)
                        Text {
                            x: distTable.cardPad
                            y: 0
                            width: parent.width - distTable.cardPad * 2
                            height: distTable.titleH
                            text: model.name
                            color: clrText
                            font.pointSize: 10
                            font.bold: true
                            font.family: "Microsoft YaHei UI"
                            renderType: Text.NativeRendering
                            elide: Text.ElideRight
                            verticalAlignment: Text.AlignVCenter
                            horizontalAlignment: Text.AlignHCenter
                        }

                        // 分隔线
                        Rectangle {
                            x: distTable.cardPad
                            y: distTable.titleH
                            width: parent.width - distTable.cardPad * 2
                            height: 1
                            color: clrLine
                        }

                        // 11 条迷你水平条 (对齐原 CMarketDistTable)
                        // 每卡片独立 min-max 缩放
                        Column {
                            id: distBarCol
                            x: 0
                            y: distTable.titleH
                            width: parent.width
                            spacing: 0

                            // 计算本卡片的 min/max
                            readonly property int cardMax: {
                                var mx = 1
                                var arr = distValues
                                for (var i = 0; i < arr.length; i++) {
                                    if (arr[i] > mx) mx = arr[i]
                                }
                                return mx
                            }
                            readonly property int cardMin: {
                                var mn = 2147483647
                                var arr = distValues
                                for (var i = 0; i < arr.length; i++) {
                                    if (arr[i] > 0 && arr[i] < mn) mn = arr[i]
                                }
                                return mn === 2147483647 ? 0 : mn
                            }
                            readonly property int cardRange: cardMax - cardMin > 0 ? cardMax - cardMin : 1

                            Repeater {
                                model: distValues
                                delegate: Item {
                                    width: distTable.cardW
                                    height: distTable.rowH
                                    property int bucketIdx: index
                                    property int bucketVal: modelData

                                    // bar 区域: 卡片宽度 - padding*2 - 数字区48 - gap6
                                    readonly property real barMaxW: distTable.cardW - distTable.cardPad * 2 - 48 - 6
                                    readonly property real fillW: {
                                        if (bucketVal <= 0) return 0
                                        var ratio = (bucketVal - distBarCol.cardMin) / distBarCol.cardRange
                                        if (ratio < 0) ratio = 0
                                        if (ratio > 1) ratio = 1
                                        return distTable.minBarW + ratio * (barMaxW - distTable.minBarW)
                                    }

                                    // bar 颜色: 纯色, 不随数值变化 (涨停和涨3%同色)
                                    // 对齐原 C++ CMarketDistTable: clrBar = bUp ? clrUp : ...
                                    readonly property color barColor: {
                                        if (bucketIdx <= 4) return clrUp
                                        if (bucketIdx === 5) return clrTextDim
                                        return clrDown
                                    }

                                    // 迷你条 (nBarH = rowH - 8 = 16, nBarY = rowY + 4)
                                    Rectangle {
                                        x: distTable.cardPad
                                        y: 4
                                        width: parent.fillW
                                        height: 16
                                        radius: 3
                                        color: parent.barColor
                                        visible: parent.bucketVal > 0
                                    }

                                    // 数值文本 (48px 宽, 右对齐, 9pt)
                                    Text {
                                        x: distTable.cardPad + parent.barMaxW + 6
                                        y: 0
                                        width: 48
                                        height: parent.height
                                        text: parent.bucketVal > 0 ? String(parent.bucketVal) : ""
                                        color: clrText
                                        font.pointSize: 9
                                        font.family: "Segoe UI"
                                        renderType: Text.NativeRendering
                                        verticalAlignment: Text.AlignVCenter
                                        horizontalAlignment: Text.AlignRight
                                    }
                                }
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            hoverEnabled: true
                            onClicked: {
                                var nBucket = Math.floor((mouse.y - distTable.titleH) / distTable.rowH)
                                if (nBucket >= 0 && nBucket < 11)
                                    homeModel.onDistCellClicked(index, nBucket)
                            }
                        }
                    }
                }
            }
            }  // close Rectangle distTable
            }  // close Item wrapper for distTable

        Item { width: 1; height: 12 }
    }
}
