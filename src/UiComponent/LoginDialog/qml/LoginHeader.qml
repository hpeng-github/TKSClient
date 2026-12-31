/**
 * LoginHeader.qml — 登录界面顶部区域
 *
 * Logo → 欢迎标题 → 副标题(渐变) → 呼吸条
 * 数据通过 loginModel (CLoginModel) context property 提供。
 */

import QtQuick 2.15

Column {
    id: root
    spacing: 0

    // 主题颜色
    readonly property color clrText:       "#0F172A"
    readonly property color clrBtnText:    theme.color("CLR_TXT_InvertNormal")
    readonly property color gradientStart: "#3B82F6"
    readonly property color gradientEnd:   "#8B5CF6"

    // Logo
    Item {
        width: 72; height: 72
        anchors.horizontalCenter: parent.horizontalCenter

        Image {
            anchors.centerIn: parent
            source: "qrc:/global/image/svg/app_logo.svg"
            width: 72; height: 72
            fillMode: Image.PreserveAspectFit
            sourceSize: Qt.size(144, 144)
        }
    }

    Item { width: 1; height: 8 }

    // 欢迎登录标题
    Text {
        text: "欢迎登录"
        color: clrText
        font.pixelSize: 20
        font.weight: Font.Normal
        font.letterSpacing: 4
        renderType: Text.NativeRendering
        anchors.horizontalCenter: parent.horizontalCenter
    }

    Item { width: 1; height: 8 }

    // 副标题：渐变斜体
    Canvas {
        width: 200; height: 22
        anchors.horizontalCenter: parent.horizontalCenter
        onPaint: {
            var ctx = getContext("2d")
            ctx.reset()
            ctx.font = "italic 14px Georgia"
            var text = "TRADE KALEIDOSCOPE"
            var metrics = ctx.measureText(text)
            var x = (width - metrics.width) / 2
            var y = height / 2 + 5

            var grad = ctx.createLinearGradient(x, 0, x + metrics.width, 0)
            grad.addColorStop(0.0, gradientStart)
            grad.addColorStop(1.0, gradientEnd)
            ctx.fillStyle = grad
            ctx.fillText(text, x, y)
        }
    }

    Item { width: 1; height: 14 }

    // 心电图呼吸条（中间基线 + 随机上下波动的折线）
    Canvas {
        width: 220; height: 52
        anchors.horizontalCenter: parent.horizontalCenter

        // 状态：0=静态等待 1=从左到右在原图上画新折线
        property int drawState: 0
        property real drawProgress: 0   // 0~1，绘制到第几个点
        property var oldPts: []         // 旧折线（逐渐被覆盖）
        property var newPts: []         // 新折线（逐步画出）
        property int numPts: 40
        property real phase: 0

        Component.onCompleted: {
            generateLine();
            oldPts = newPts;
            requestPaint();
        }

        function generateLine() {
            var w = width, h = height, midY = h / 2;
            var stepX = w / (numPts - 1);
            var flatEnd = w * 0.18;
            var arr = [];
            for (var i = 0; i < numPts; i++) {
                var x = i * stepX;
                var y = midY;
                if (x >= flatEnd && x <= w - flatEnd) {
                    var s1 = Math.sin(i * 12.9898 + phase * 0.8) * 43758.5453;
                    s1 = s1 - Math.floor(s1);
                    var s2 = Math.sin(i * 78.233 + phase * 0.3) * 43758.5453;
                    s2 = s2 - Math.floor(s2);
                    if (s1 > 0.85)      y = midY - (s1 - 0.85) * 180;
                    else if (s1 < 0.15) y = midY + (0.15 - s1) * 180;
                    else                y = midY + (s2 - 0.5) * 3;
                }
                arr.push({ x: x, y: y });
            }
            newPts = arr;
        }

        // 周期：静态1秒 → 在原图上从左到右画新线0.8秒 → 静态1秒 ...
        Timer {
            id: cycleTimer
            interval: 1000; repeat: false; running: visible
            onTriggered: {
                parent.phase += 1.0;
                parent.generateLine();
                parent.drawState = 1;
                parent.drawProgress = 0;
                drawAnim.start();
            }
        }
        Timer {
            id: drawAnim
            interval: 20; repeat: true
            onTriggered: {
                parent.drawProgress += 20 / 800;
                if (parent.drawProgress >= 1.0) {
                    parent.drawProgress = 1.0;
                    parent.drawState = 0;
                    parent.oldPts = parent.newPts;  // 新线变旧线
                    drawAnim.stop();
                    parent.requestPaint();
                    cycleTimer.restart();
                }
                parent.requestPaint();
            }
        }

        onPaint: {
            var ctx = getContext("2d"); ctx.reset();
            var w = width, h = height;
            var midY = h / 2;
            var total = numPts;

            // ── 中间基线 ──
            var breathAlpha = 0.15 + 0.4 * (0.5 + 0.5 * Math.sin(phase * 0.5));
            var baseGrad = ctx.createLinearGradient(0, midY, w, midY);
            baseGrad.addColorStop(0.0, "rgba(59,130,246,0)");
            baseGrad.addColorStop(0.5, "rgba(59,130,246," + breathAlpha.toFixed(3) + ")");
            baseGrad.addColorStop(1.0, "rgba(139,92,246,0)");
            ctx.strokeStyle = baseGrad;
            ctx.lineWidth = 0.6;
            ctx.beginPath();
            ctx.moveTo(0, midY);
            ctx.lineTo(w, midY);
            ctx.stroke();

            // ── 共用样式 ──
            ctx.imageSmoothingEnabled = false;
            ctx.lineWidth = 1;
            ctx.lineJoin = "miter";
            ctx.lineCap = "square";

            if (drawState === 0) {
                // 静态：完整显示当前折线
                var pts = newPts;
                var lineGrad = ctx.createLinearGradient(0, 0, w, 0);
                lineGrad.addColorStop(0.0, "rgba(59,130,246,0.3)");
                lineGrad.addColorStop(0.5, "rgba(96,165,250,0.9)");
                lineGrad.addColorStop(1.0, "rgba(139,92,246,0.3)");
                ctx.strokeStyle = lineGrad;
                ctx.beginPath();
                for (var i = 0; i < total; i++) {
                    if (i === 0) ctx.moveTo(pts[i].x, pts[i].y);
                    else         ctx.lineTo(pts[i].x, pts[i].y);
                }
                ctx.stroke();
            } else {
                // 绘制中：左侧画新线，右侧保留旧线
                var drawCount = Math.ceil(total * drawProgress);

                // 右段：旧线（渐隐）
                var oldGrad = ctx.createLinearGradient(0, 0, w, 0);
                var fadeStart = drawCount > 0 ? newPts[drawCount - 1].x / w : 0;
                var fade1 = Math.max(0.01, Math.min(0.98, fadeStart - 0.05));
                var fade2 = Math.max(fade1 + 0.01, Math.min(0.99, fadeStart));
                oldGrad.addColorStop(0.0, "rgba(59,130,246,0)");
                oldGrad.addColorStop(fade1, "rgba(59,130,246,0)");
                oldGrad.addColorStop(fade2, "rgba(59,130,246,0.2)");
                oldGrad.addColorStop(1.0, "rgba(139,92,246,0.1)");
                ctx.strokeStyle = oldGrad;
                ctx.beginPath();
                for (var j = drawCount; j < total; j++) {
                    if (j === drawCount) ctx.moveTo(oldPts[j].x, oldPts[j].y);
                    else                 ctx.lineTo(oldPts[j].x, oldPts[j].y);
                }
                if (drawCount < total) ctx.stroke();

                // 左段：新线（高亮）
                var newGrad = ctx.createLinearGradient(0, 0, w, 0);
                newGrad.addColorStop(0.0, "rgba(59,130,246,0.3)");
                newGrad.addColorStop(0.5, "rgba(96,165,250,1.0)");
                newGrad.addColorStop(1.0, "rgba(96,165,250,1.0)");
                ctx.strokeStyle = newGrad;
                ctx.beginPath();
                for (var k = 0; k < drawCount; k++) {
                    if (k === 0) ctx.moveTo(newPts[k].x, newPts[k].y);
                    else         ctx.lineTo(newPts[k].x, newPts[k].y);
                }
                if (drawCount > 0) ctx.stroke();

                // 画笔头部光点（在新旧线交界处）
                if (drawCount > 0 && drawCount < total) {
                    var head = newPts[drawCount - 1];
                    ctx.fillStyle = "rgba(147,197,253,0.9)";
                    ctx.beginPath();
                    ctx.arc(head.x, head.y, 2.5, 0, Math.PI * 2);
                    ctx.fill();
                    ctx.fillStyle = "#FFFFFF";
                    ctx.beginPath();
                    ctx.arc(head.x, head.y, 1, 0, Math.PI * 2);
                    ctx.fill();
                }
            }
        }
    }
}
