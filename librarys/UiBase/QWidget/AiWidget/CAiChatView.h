#ifndef __TKB_UIBASE_AIWIDGET_CAICHATVIEW_H__
#define __TKB_UIBASE_AIWIDGET_CAICHATVIEW_H__

#include <Qml/BaseQml/CQmlWidget.h>
#include "IAiWidgetObserver.h"
#include "AiWidgetDef.h"
#include <QtCore/qjsonvalue.h>

namespace tkb
{
    /// QML 实现的 AI 聊天视图。
    /// 继承 CQmlWidget（View 后缀 = QML 宿主控件）。
    /// 对比 CAiChatWidget（Widget 后缀 = C++ QWidget 实现）。
    class DLL_TRANS_AIWIDGET CAiChatView : public CQmlWidget
    {
        Q_OBJECT

        // ── QML 暴露的属性 ──
        Q_PROPERTY(bool        isStreaming    READ isStreaming    NOTIFY streamingChanged)
        Q_PROPERTY(bool        autoMode       READ autoMode       NOTIFY autoModeChanged)
        Q_PROPERTY(QString     currentModelName READ currentModelName NOTIFY currentModelNameChanged)
        Q_PROPERTY(QString     aiIconUrl      READ aiIconUrl      CONSTANT)
        Q_PROPERTY(bool        darkStyle      READ darkStyle      CONSTANT)

    public:
        CAiChatView(QWidget* pParent = nullptr, bool bDarkStyle = false);
        ~CAiChatView();

        void setObserver(IAiWidgetObserver* pObserver);
        /// 刷新欢迎页配置 (切换合约后调用)
        void refreshWelcomeConfig();
        /// 设置欢迎卡片列数 (窄面板用 2 列)
        void setWelcomeColumns(int nColumns);

        // ── 消息操作 ──
        void appendAssistantMessage(const QString& qsText);
        void appendAiStreamChunk(const QString& qsChunk);
        void finishAiStream();
        void appendSuggestionCard(const QString& qsTitle,
                                  const QString& qsDesc,
                                  r_int32 nActionID,
                                  const QString& qsParam);
        void appendStockSelectCard(const QList<SAiStockItem>& vStocks);
        void clearMessages();

        // ── 模型选择 ──
        r_int32 currentModel() const;
        void setCurrentModel(r_int32 nModel);
        void setCustomModelDisplayName(const QString& qsName);

        // ── Q_PROPERTY getters ──
        bool        isStreaming() const;
        bool        autoMode() const;
        QString     currentModelName() const;
        QString     aiIconUrl() const;
        bool        darkStyle() const;

        // ── Q_INVOKABLE: QML → C++ ──
        Q_INVOKABLE void sendMessage(const QString& qsText);
        Q_INVOKABLE void appendUserMessage(const QString& qsText);
        void appendUserAndShowThinking(const QString& qsText);
        Q_INVOKABLE void abortStream();
        Q_INVOKABLE void selectModel(int nModel);
        Q_INVOKABLE void clearChat();
        Q_INVOKABLE void retryLastMessage();
        Q_INVOKABLE void copyMessage(int nIndex);
        Q_INVOKABLE void copyText(const QString& qsText);
        Q_INVOKABLE void copyCode(const QString& qsCode);
        Q_INVOKABLE void scrollToMessage(int nIndex);
        Q_INVOKABLE void onQuickAction(int nActionID, const QString& qsParam);
        Q_INVOKABLE void onWelcomeCardClicked(int nActionID);
        Q_INVOKABLE void closePanel();
        Q_INVOKABLE void settingsClicked();
        Q_INVOKABLE void editCustomModel();
        Q_INVOKABLE void deleteCustomModel();
        Q_INVOKABLE QString markdownToHtml(const QString& qsMarkdown) const;
        Q_INVOKABLE QVariantList markdownSegments(const QString& qsMarkdown) const;
        Q_INVOKABLE void onLinkActivated(const QString& qsLink);
        Q_INVOKABLE void showStockSelectDialog(const QString& qsStocksJson);
        Q_INVOKABLE QString svgColoredUrl(const QString& qsResourcePath, const QString& qsColorHex) const;

    signals:
        void closeRequested();
        void sendRequested(const QString& qsText);
        void abortRequested();
        void modelChanged(r_int32 nModel);
        void quickActionRequested(r_int32 nActionID, const QString& qsParam);

        void streamingChanged();
        void autoModeChanged();
        void currentModelNameChanged();

    protected:
        QUrl qmlSource() const override;
        void registerContext(QQmlContext* ctx) override;
        bool eventFilter(QObject* pWatched, QEvent* pEvent) override;

    private:
        QString modelDisplayName(r_int32 nModel) const;
        bool useDarkStyle() const;

        IAiWidgetObserver* m_pObserver;
        bool               m_bDarkStyle;
        r_int32            m_nCurrentModel;
        bool               m_bAutoMode;
        bool               m_bStreaming;
        QString            m_qsCustomModelName;
        QString            m_qsCurrentModelName;

        // 消息记录（用于 retry / copy）
        struct AiMsgRecord
        {
            int         role;
            QString     text;
        };
        QList<AiMsgRecord> m_vMessages;
    };
}

#endif // __TKB_UIBASE_AIWIDGET_CAICHATVIEW_H__
