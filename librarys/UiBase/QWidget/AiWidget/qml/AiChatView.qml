import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

/// AI 聊天视图 — 主容器
/// 子组件：AiToolbar / AiWelcomePage / AiMessageDelegate / AiInputArea / AiModelPopup
Item {
    id: root

    // ── 状态 ──
    property int  streamingIndex: -1
    property bool isStreaming: false
    property bool showWelcome: true
    property bool showThinking: false
    property string currentModelName: "Auto"
    property int  currentModelId: 0
    property bool autoMode: true
    property string customModelName: ""
    property string thinkingDots: ""
    readonly property bool modelPopupOpen: modelPopup.visible
    property string welcomeTitle: "AI 助手"
    property string welcomeSubtitle: "我可以帮你分析行情、诊断持仓、生成策略、筛选标的..."
    property int cardColumns: 3  // 主界面3列，策略面板2列

    // ── 尺寸 ──
    readonly property int avatarSize: 28
    readonly property int msgMarginH: 10
    readonly property int msgMarginV: 6
    readonly property int msgSpacing: 12
    readonly property int scrollMarginH: 12
    readonly property int scrollMarginTop: 16
    readonly property int scrollMarginBottom: 50

    // ── 颜色（供子组件间接引用）──
    readonly property color bgColor:      theme.color("CLR_WIDGET_Normal")
    readonly property color chatBg:      theme.isDark ? Qt.rgba(0,0,0,0.12) : Qt.rgba(0,0,0,0.02)
    readonly property color primaryClr:   theme.color("CLR_PrimaryNormal")
    readonly property color primaryHover: theme.color("CLR_PrimaryHover")
    readonly property color lineClr:      theme.color("CLR_BasicBorder")
    readonly property color splitterClr:  theme.color("CLR_LINE_SPILTTER")
    readonly property color assistantBg:  theme.color("CLR_BasicBase")
    readonly property color scrollHandle: theme.color("CLR_ScrollBarHandle")
    readonly property color textInvert:   theme.color("CLR_TXT_InvertNormal")
    readonly property color textMuted:    theme.color("CLR_TXT_DetailsNormal")

    readonly property string fontFamily: "Microsoft YaHei UI"
    readonly property int fsXS: 11
    readonly property int fsSM: 12

    // 快捷操作列表
    readonly property var quickActions: [
        {"id": 1, "label": "行情分析"},
        {"id": 2, "label": "持仓诊断"},
        {"id": 3, "label": "策略生成"},
        {"id": 4, "label": "风险预警"},
        {"id": 5, "label": "回测总结"},
        {"id": 6, "label": "指标解读"},
        {"id": 7, "label": "智能选股"},
        {"id": 8, "label": "板块轮动"},
        {"id": 9, "label": "资金流向"},
        {"id": 10, "label": "基本面"}
    ]

    ListModel { id: messageModel }
    ListModel { id: navDotsModel }
    ListModel { id: welcomeCardsModel }

    Timer {
        id: thinkingTimer
        interval: 400
        repeat: true
        onTriggered: thinkingDots = ".".repeat((thinkingDots.length + 1) % 4)
    }

    // ════════════════════════════════════════
    // C++ 可调用函数
    // ════════════════════════════════════════

    function appendUserMessage(text) {
        var t = text.toString ? text.toString() : String(text);
        showWelcome = false;
        messageModel.append({ "role": "user", "text": t, "streaming": false,
            "showCopy": true, "showRetry": false, "stockSelect": false, "stockList": "" });
        updateNavDots();
        scrollToBottom();
    }

    // C++ 通过 QMetaObject::invokeMethod 查找快捷操作标签
    function getQuickActionLabel(actionId) {
        var id = parseInt(actionId);
        for (var i = 0; i < quickActions.length; i++) {
            if (quickActions[i].id === id)
                return quickActions[i].label;
        }
        return "";
    }

    // C++ 调用: appendUserMessage + showThinkingIndicator 合并执行, 确保顺序正确
    function appendUserAndShowThinking(text) {
        var t = text.toString ? text.toString() : String(text);
        showWelcome = false;
        pendingChunk = ""; pendingThinking = ""; inThinking = false;
        inStockSelect = false; stockSelectBuffer = ""; tagCarry = "";
        messageModel.append({ "role": "user", "text": t, "streaming": false,
            "showCopy": true, "showRetry": false, "stockSelect": false, "stockList": "" });
        updateNavDots();
        showThinking = true; thinkingDots = ""; thinkingTimer.start();
        messageModel.append({ "role": "assistant", "text": "", "streaming": true,
            "showCopy": false, "showRetry": false, "stockSelect": false, "stockList": "",
            "thinking": "", "thinkCollapsed": false, "isThinkingOnly": true });
        streamingIndex = messageModel.count - 1;
        scrollToBottom();
    }

    function appendAssistantMessage(text) {
        var t = text.toString ? text.toString() : String(text);
        showWelcome = false;
        showThinking = false;
        thinkingTimer.stop();
        messageModel.append({ "role": "assistant", "text": t, "streaming": false,
            "showCopy": true, "showRetry": true, "stockSelect": false, "stockList": "" });
        scrollToBottom();
    }

    // 流式节流 Timer — 100ms 内只更新一次 UI, 避免每个 token 都全文刷新
    property string pendingChunk: ""
    property string pendingThinking: ""    // imd 标签内的思考内容缓冲
    property bool inThinking: false         // 是否正在 imd 标签内
    property bool inStockSelect: false      // 是否在 [STOCK_SELECT] 标记内
    property string stockSelectBuffer: ""   // [STOCK_SELECT] 内容缓冲
    property string tagCarry: ""            // 跨 chunk 被拆分的标记前缀缓冲
    Timer {
        id: streamFlushTimer
        interval: 16
        repeat: false
        onTriggered: {
            if (streamingIndex < 0) return;
            var item = messageModel.get(streamingIndex);
            if (pendingThinking.length > 0) {
                messageModel.setProperty(streamingIndex, "thinking", (item.thinking || "") + pendingThinking);
                pendingThinking = "";
            }
            if (pendingChunk.length > 0) {
                messageModel.setProperty(streamingIndex, "text", item.text + pendingChunk);
                pendingChunk = "";
                // 有实际回复内容了, 关闭思考指示器
                if (showThinking) {
                    showThinking = false;
                    thinkingTimer.stop();
                }
            }
            scrollToBottom();
        }
    }

    function appendStreamChunk(chunk) {
        var text = chunk.toString ? chunk.toString() : String(chunk);
        if (streamingIndex < 0) {
            showWelcome = false;
            // 没有临时思考消息, 创建新的流式消息
            messageModel.append({ "role": "assistant", "text": "", "streaming": true,
                "showCopy": false, "showRetry": false, "stockSelect": false, "stockList": "",
                "thinking": "", "thinkCollapsed": false, "isThinkingOnly": false });
            streamingIndex = messageModel.count - 1;
            isStreaming = true;
            pendingChunk = ""; pendingThinking = ""; inThinking = false;
            inStockSelect = false; stockSelectBuffer = ""; tagCarry = "";
        } else {
            // 已有临时思考消息, 转为正式流式消息
            var item = messageModel.get(streamingIndex);
            if (item && item.isThinkingOnly) {
                messageModel.setProperty(streamingIndex, "isThinkingOnly", false);
                isStreaming = true;
                pendingChunk = ""; pendingThinking = ""; inThinking = false;
                inStockSelect = false; stockSelectBuffer = ""; tagCarry = "";
            }
        }
        // 拼接上一块残留的标记前缀，避免 [STOCK_SELECT] 等标记被 chunk 边界拆断导致原文泄漏
        text = tagCarry + text;
        tagCarry = "";
        if (text.length > 0) {
            var carryMarkers = inThinking ? ["</think>"]
                : (inStockSelect ? ["[/STOCK_SELECT]"] : ["<think>", "[STOCK_SELECT]"]);
            for (var ci = 0; ci < carryMarkers.length && tagCarry.length === 0; ci++) {
                var mk = carryMarkers[ci];
                var maxLen = Math.min(mk.length - 1, text.length);
                for (var sl = maxLen; sl > 0; sl--) {
                    if (text.substring(text.length - sl) === mk.substring(0, sl)) {
                        tagCarry = text.substring(text.length - sl);
                        text = text.substring(0, text.length - sl);
                        break;
                    }
                }
            }
        }
        if (text.length === 0) return;
        // 关闭顶层思考指示器（思考内容由 delegate 内部的思考框显示）
        if (showThinking) {
            showThinking = false;
            thinkingTimer.stop();
        }

        // 解析 <think> 标签: <think> 进入思考模式, </think> 退出
        var remaining = text;
        while (remaining.length > 0) {
            if (inThinking) {
                var endIdx = remaining.indexOf("</think>");
                if (endIdx >= 0) {
                    pendingThinking += remaining.substring(0, endIdx);
                    remaining = remaining.substring(endIdx + 8);  // skip "</think>"
                    inThinking = false;
                    // 遇到 </imd> 自动收起思考区(同C++ CAiStreamLabel)
                    if (streamingIndex >= 0) {
                        streamFlushTimer.stop();
                        if (pendingThinking.length > 0) {
                            var ti = messageModel.get(streamingIndex);
                            messageModel.setProperty(streamingIndex, "thinking", (ti.thinking || "") + pendingThinking);
                            pendingThinking = "";
                        }
                        messageModel.setProperty(streamingIndex, "thinkCollapsed", true);
                        if (pendingChunk.length > 0) {
                            var it = messageModel.get(streamingIndex);
                            messageModel.setProperty(streamingIndex, "text", it.text + pendingChunk);
                            pendingChunk = "";
                        }
                        scrollToBottom();
                    }
                    // 跳过  后的换行
                    if (remaining.startsWith("\n"))
                        remaining = remaining.substring(1);
                } else {
                    pendingThinking += remaining;
                    remaining = "";
                }
            } else {
                var startIdx = remaining.indexOf("<think>");
                if (startIdx >= 0) {
                    if (startIdx > 0) pendingChunk += remaining.substring(0, startIdx);
                    remaining = remaining.substring(startIdx + 7);  // skip "<think>"
                    inThinking = true;
                    // 遇到 <imd> 展开思考区(同C++ CAiStreamLabel)
                    if (streamingIndex >= 0) {
                        streamFlushTimer.stop();
                        if (pendingChunk.length > 0) {
                            var it = messageModel.get(streamingIndex);
                            messageModel.setProperty(streamingIndex, "text", it.text + pendingChunk);
                            pendingChunk = "";
                        }
                        messageModel.setProperty(streamingIndex, "thinkCollapsed", false);
                        scrollToBottom();
                    }
                    // 跳过  后的换行
                    if (remaining.startsWith("\n"))
                        remaining = remaining.substring(1);
                } else {
                    // 过滤 [STOCK_SELECT]...[/STOCK_SELECT] 标记, 不在聊天中显示选股 JSON 原文
                    if (inStockSelect) {
                        var endSIdx = remaining.indexOf("[/STOCK_SELECT]");
                        if (endSIdx >= 0) {
                            stockSelectBuffer += remaining.substring(0, endSIdx);
                            remaining = remaining.substring(endSIdx + 15);
                            inStockSelect = false;
                            // 解析选股结果 (生成 markdown 表格 + 按钮数据)
                            applyStockSelectJson(stockSelectBuffer);
                            stockSelectBuffer = "";
                            if (remaining.startsWith("\n")) remaining = remaining.substring(1);
                        } else {
                            stockSelectBuffer += remaining;
                            remaining = "";
                        }
                    } else {
                        var startSIdx = remaining.indexOf("[STOCK_SELECT]");
                        if (startSIdx >= 0) {
                            if (startSIdx > 0) pendingChunk += remaining.substring(0, startSIdx);
                            remaining = remaining.substring(startSIdx + 14);
                            inStockSelect = true;
                            stockSelectBuffer = "";
                            if (remaining.startsWith("\n")) remaining = remaining.substring(1);
                        } else {
                            pendingChunk += remaining;
                            remaining = "";
                        }
                    }
                }
            }
        }

        // 同一 chunk 内刚进入选股/思考状态、末尾闭合标记被 chunk 截断时，移到 tagCarry 等下一块拼接
        if (inStockSelect && stockSelectBuffer.length > 0) {
            var closeMark = "[/STOCK_SELECT]";
            var maxK = Math.min(closeMark.length - 1, stockSelectBuffer.length);
            for (var k = maxK; k > 0; k--) {
                if (stockSelectBuffer.substring(stockSelectBuffer.length - k) === closeMark.substring(0, k)) {
                    tagCarry = stockSelectBuffer.substring(stockSelectBuffer.length - k);
                    stockSelectBuffer = stockSelectBuffer.substring(0, stockSelectBuffer.length - k);
                    break;
                }
            }
        } else if (inThinking && pendingThinking.length > 0) {
            var thinkEnd = "</think>";
            var maxK2 = Math.min(thinkEnd.length - 1, pendingThinking.length);
            for (var k2 = maxK2; k2 > 0; k2--) {
                if (pendingThinking.substring(pendingThinking.length - k2) === thinkEnd.substring(0, k2)) {
                    tagCarry = pendingThinking.substring(pendingThinking.length - k2);
                    pendingThinking = pendingThinking.substring(0, pendingThinking.length - k2);
                    break;
                }
            }
        }

        if (!streamFlushTimer.running) {
            streamFlushTimer.start();
        }
    }

    function finishStream() {
        // 先 flush 残留的 pending chunk
        streamFlushTimer.stop();
        if (tagCarry.length > 0) {
            // 仅当残留内容不是被截断的标记时才作为正文/缓冲处理
            var dropCarry = false;
            if (inThinking) dropCarry = ("</think>".indexOf(tagCarry) === 0);
            else if (inStockSelect) dropCarry = ("[/STOCK_SELECT]".indexOf(tagCarry) === 0);
            else dropCarry = ("[STOCK_SELECT]".indexOf(tagCarry) === 0 || "<think>".indexOf(tagCarry) === 0);
            if (!dropCarry) {
                if (inThinking) pendingThinking += tagCarry;
                else if (inStockSelect) stockSelectBuffer += tagCarry;
                else pendingChunk += tagCarry;
            }
            tagCarry = "";
        }
        if (streamingIndex >= 0) {
            // 流被截断未收到闭合标记时，尝试按已缓冲内容解析选股
            if (inStockSelect && stockSelectBuffer.length > 0)
                applyStockSelectJson(stockSelectBuffer);
            if (pendingChunk.length > 0) {
                var item = messageModel.get(streamingIndex);
                messageModel.setProperty(streamingIndex, "text", item.text + pendingChunk);
                pendingChunk = "";
            }
            if (pendingThinking.length > 0) {
                var item2 = messageModel.get(streamingIndex);
                messageModel.setProperty(streamingIndex, "thinking", (item2.thinking || "") + pendingThinking);
                pendingThinking = "";
            }
            // 不自动收起思考区 — 避免 delegate 高度变化导致滚动位置错误
            messageModel.setProperty(streamingIndex, "streaming", false);
            messageModel.setProperty(streamingIndex, "showCopy", true);
            messageModel.setProperty(streamingIndex, "showRetry", true);
            inThinking = false;
            inStockSelect = false;
            stockSelectBuffer = "";
            tagCarry = "";
            streamingIndex = -1;
        } else {
            inThinking = false;
            inStockSelect = false;
            stockSelectBuffer = "";
            tagCarry = "";
        }
        showThinking = false;
        thinkingTimer.stop();
        isStreaming = false;
        // 富文本排版高度可能延后一帧更新，滚动后再延迟补一次确保贴底
        scrollToBottom();
        finalScrollTimer.restart();
    }

    function clearChat() {
        if (isStreaming) {
            chatView.abortStream();
        }
        clearMessages();
    }

    function clearMessages() {
        messageModel.clear();
        navDotsModel.clear();
        streamingIndex = -1;
        isStreaming = false;
        showWelcome = true;
        showThinking = false;
        thinkingTimer.stop();
        streamFlushTimer.stop();
        finalScrollTimer.stop();
        pendingChunk = ""; pendingThinking = ""; inThinking = false;
        inStockSelect = false; stockSelectBuffer = ""; tagCarry = "";
    }

    function setCurrentModel(modelId) {
        currentModelId = modelId;
        if (modelId === 0) {
            autoMode = true;
            currentModelName = "Auto";
        } else {
            autoMode = false;
            currentModelName = modelDisplayName(modelId);
        }
    }

    function setCustomModelName(name) {
        var n = name.toString ? name.toString() : String(name);
        customModelName = n;
        if (currentModelId === 11 && !autoMode) currentModelName = n;
    }

    // 关闭模型选择弹窗（供 QML 外部点击与本控件外部点击统一调用）
    function closeModelPopup() {
        if (modelPopup.visible)
            modelPopup.close();
    }

    function setStreaming(streaming) { isStreaming = streaming; }
    function showThinkingIndicator() {
        showThinking = true; thinkingDots = ""; thinkingTimer.start();
        // 在消息列表最后加一条临时思考消息（同C++ insertWidget 效果）
        // 无论 streamingIndex 状态，都新建一条，确保排在用户消息之后
        messageModel.append({ "role": "assistant", "text": "", "streaming": true,
            "showCopy": false, "showRetry": false, "stockSelect": false, "stockList": "",
            "thinking": "", "thinkCollapsed": false, "isThinkingOnly": true });
        streamingIndex = messageModel.count - 1;
        scrollToBottom();
    }
    function hideThinkingIndicator() {
        showThinking = false; thinkingTimer.stop();
        // 移除临时思考消息
        if (streamingIndex >= 0) {
            var item = messageModel.get(streamingIndex);
            if (item && item.isThinkingOnly) {
                messageModel.remove(streamingIndex);
                streamingIndex = -1;
            }
        }
    }

    function setWelcomeConfig(title, subtitle, cardsJson) {
        welcomeTitle = title ? title.toString() : "";
        welcomeSubtitle = subtitle ? subtitle.toString() : "";
        var json = cardsJson ? cardsJson.toString() : "";
        welcomeCardsModel.clear();
        if (json.length > 0) {
            try {
                var arr = JSON.parse(json);
                for (var i = 0; i < arr.length; i++) welcomeCardsModel.append(arr[i]);
            } catch(e) {}
        }
    }

    function showWelcomePage() { showWelcome = true; }
    function hideWelcomePage() { showWelcome = false; }

    function appendSuggestionCard(title, desc, actionId, param) {
        var t = title ? title.toString() : "";
        var d = desc ? desc.toString() : "";
        var p = param ? param.toString() : "";
        showWelcome = false;
        messageModel.append({ "role": "suggestion", "text": "", "streaming": false,
            "showCopy": false, "showRetry": false, "stockSelect": false, "stockList": "",
            "cardTitle": t, "cardDesc": d, "cardActionId": actionId, "cardParam": p });
        scrollToBottom();
    }

    function inferStockMarket(code) {
        var s = String(code || "").trim();
        var dot = s.lastIndexOf(".");
        if (dot > 0)
            return s.substring(dot + 1).toUpperCase();
        var pure = s.replace(/^(SH|SZ|BJ)/i, "").replace(/\D/g, "");
        if (pure.length === 6) {
            var p = pure.substring(0, 2);
            if (p === "60" || p === "68" || p === "51" || p === "52" || p === "58" || p === "11" || p === "13")
                return "SH";
            if (p === "00" || p === "30" || p === "15" || p === "16" || p === "12" || p === "10")
                return "SZ";
            if (p === "43" || p === "83" || p === "87" || p === "88" || p === "92")
                return "BJ";
        }
        return "SH";
    }

    function normalizeStockCode(code) {
        var s = String(code || "").trim();
        if (s.length === 0) return "";
        if (s.indexOf(".") < 0) {
            var pure = s.replace(/^(SH|SZ|BJ)/i, "");
            return pure + "." + inferStockMarket(s);
        }
        return s.toUpperCase();
    }

    // 选股结果生成 GFM 表格 (代码会被 C++ md4c 渲染为可点击链接)
    function buildStockTableMarkdown(stocks) {
        if (!stocks || stocks.length === 0) return "";
        var md = "\n\n| 序号 | 代码 | 名称 |\n| --- | --- | --- |\n";
        for (var i = 0; i < stocks.length; i++) {
            var st = stocks[i] || {};
            var code = normalizeStockCode(st.code || "");
            var name = st.name ? String(st.name) : "-";
            md += "| " + (i + 1) + " | " + code + " | " + name + " |\n";
        }
        return md;
    }

    function findLastAssistantIndex() {
        for (var i = messageModel.count - 1; i >= 0; i--) {
            if (messageModel.get(i).role === "assistant")
                return i;
        }
        return -1;
    }

    function applyStockSelectJson(jsonText) {
        try {
            var obj = JSON.parse(jsonText);
            var stocks = null;
            if (obj && obj.stocks && obj.stocks.length > 0)
                stocks = obj.stocks;
            else if (Object.prototype.toString.call(obj) === "[object Array]" && obj.length > 0)
                stocks = obj;
            if (!stocks)
                return false;
            var idx = streamingIndex >= 0 ? streamingIndex : findLastAssistantIndex();
            if (idx < 0)
                return false;
            streamFlushTimer.stop();
            var item = messageModel.get(idx);
            var already = (item.stockSelect === true);
            var curText = item.text || "";
            if (idx === streamingIndex && pendingChunk.length > 0) {
                curText += pendingChunk;
                pendingChunk = "";
            }
            if (idx === streamingIndex && pendingThinking.length > 0) {
                messageModel.setProperty(idx, "thinking", (item.thinking || "") + pendingThinking);
                pendingThinking = "";
            }
            messageModel.setProperty(idx, "stockSelect", true);
            messageModel.setProperty(idx, "stockList", JSON.stringify(stocks));
            if (!already) {
                var md = buildStockTableMarkdown(stocks);
                if (md.length > 0)
                    messageModel.setProperty(idx, "text", curText + md);
            }
            return true;
        } catch(e) {
            return false;
        }
    }

    function appendStockSelectCard(stocksJson) {
        var json = stocksJson ? stocksJson.toString() : "";
        if (json.length === 0) return;
        var idx = streamingIndex >= 0 ? streamingIndex : findLastAssistantIndex();
        if (idx >= 0) {
            var item = messageModel.get(idx);
            var already = (item.stockSelect === true);
            messageModel.setProperty(idx, "stockSelect", true);
            messageModel.setProperty(idx, "stockList", json);
            if (!already) {
                try {
                    var stocks = JSON.parse(json);
                    var md = buildStockTableMarkdown(stocks);
                    if (md.length > 0)
                        messageModel.setProperty(idx, "text", (item.text || "") + md);
                } catch(e) {}
            }
        }
        scrollToBottom();
    }

    function modelDisplayName(id) {
        var names = { 0: "自动选择", 1: "GPT-4o", 2: "GPT-4o mini", 3: "Claude 3.5 Sonnet",
            4: "Claude 3 Haiku", 5: "DeepSeek Chat", 6: "DeepSeek R1", 7: "Qwen Max",
            8: "Qwen Plus", 9: "硅基流动 Qwen2.5-7B", 10: "硅基流动 GLM-4-9B",
            11: customModelName.length > 0 ? customModelName : "自定义模型" };
        return names[id] || "Auto";
    }

    function updateNavDots() {
        navDotsModel.clear();
        for (var i = 0; i < messageModel.count; i++)
            if (messageModel.get(i).role === "user") navDotsModel.append({"index": i});
    }

    function scrollToMessage(index) {
        if (index >= 0 && index < messageModel.count)
            listView.positionViewAtIndex(index, ListView.Center);
    }

    function scrollToBottom() {
        listView.autoFollow = true;
        Qt.callLater(function() {
            if (listView.autoFollow)
                listView.positionViewAtEnd();
        });
    }

    // 流式结束/富文本高度稳定后补一次滚动
    Timer {
        id: finalScrollTimer
        interval: 60
        repeat: false
        onTriggered: {
            if (listView.autoFollow)
                listView.positionViewAtEnd();
        }
    }

    // ════════════════════════════════════════
    // 背景
    // ════════════════════════════════════════
    Rectangle { anchors.fill: parent; color: bgColor }

    // ════════════════════════════════════════
    // 主布局：工具栏 + 聊天区 + 输入区
    // ════════════════════════════════════════
    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ── 顶部工具栏 ──
        AiToolbar {
            Layout.fillWidth: true
            Layout.preferredHeight: 44
            currentModelName: root.currentModelName
            onSettingsClicked: chatView.settingsClicked()
            onClearClicked: chatView.clearChat()
            onCloseClicked: chatView.closePanel()
            onModelBtnClicked: {
                if (modelPopup.visible)
                    modelPopup.close()
                else
                    modelPopup.open()
            }
        }

        // ── 聊天区：导航点 + 消息列表 ──
        // 消息列表
        ListView {
            id: listView
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: 0
                Layout.rightMargin: 0
                clip: true
                model: messageModel
                spacing: msgSpacing
                boundsBehavior: Flickable.DragOverBounds

                // 聊天区背景（透明，无边框无背景色）
                Rectangle {
                    z: -1
                    anchors.fill: parent
                    color: "transparent"
                    border.width: 0
                }

                ScrollBar.vertical: ScrollBar {
                    policy: ScrollBar.AlwaysOff
                    contentItem: Rectangle {
                        implicitWidth: 0
                        color: "transparent"
                    }
                }

                leftMargin: 0
                rightMargin: 0
                topMargin: scrollMarginTop
                bottomMargin: scrollMarginBottom

                // 内容高度/视口尺寸变化时跟随底部（表格/富文本排版高度异步更新、窗口最大化/还原也能滚到底）
                property bool autoFollow: true
                function followBottom() {
                    if (!autoFollow) return;
                    Qt.callLater(function() { if (autoFollow) listView.positionViewAtEnd(); });
                }
                onContentHeightChanged: followBottom()
                onCountChanged: followBottom()
                onHeightChanged: followBottom()
                onWidthChanged: followBottom()
                onMovementEnded: {
                    autoFollow = atYEnd;
                }

                // 欢迎页
                header: showWelcome ? welcomeComp : null
                Component {
                    id: welcomeComp
                    AiWelcomePage {
                        welcomeTitle: root.welcomeTitle
                        welcomeSubtitle: root.welcomeSubtitle
                        cardsModel: welcomeCardsModel
                        scrollMarginH: root.scrollMarginH
                        cardColumns: root.cardColumns
                    }
                }

                // 消息 delegate
                delegate: AiMessageDelegate {
                    listViewWidth: listView.width
                    scrollMarginH: root.scrollMarginH
                }
            }

        // ── 输入区 ──
        AiInputArea {
            id: inputArea
            Layout.fillWidth: true
            Layout.preferredHeight: inputArea.implicitHeight
            isStreaming: root.isStreaming
            quickActions: root.quickActions
        }
    }

    // 模型弹窗显示时，点击弹窗外部任意位置关闭弹窗（Popup 位于窗口 Overlay 层，不受此 MouseArea 遮挡）
    MouseArea {
        anchors.fill: parent
        visible: modelPopup.visible
        enabled: modelPopup.visible
        z: 100
        onPressed: function(mouse) {
            closeModelPopup()
            mouse.accepted = true
        }
    }

    // ── 模型选择弹出框 ──
    AiModelPopup {
        id: modelPopup
        autoMode: root.autoMode
        currentModelId: root.currentModelId
        currentModelName: root.currentModelName
        customModelName: root.customModelName
        x: root.width - 360; y: 44
        width: 360
        height: Math.min(modelPopup.popupContentHeight, root.height - 60)
        onSelectModel: function(modelId) {
            root.currentModelId = modelId;
            root.autoMode = (modelId === 0);
            root.currentModelName = root.modelDisplayName(modelId);
            chatView.selectModel(modelId);
        }
        onEditCustomModel: chatView.editCustomModel()
        onDeleteCustomModel: chatView.deleteCustomModel()
    }
}
