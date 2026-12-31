#ifndef __TKC_UI_STRATEGY_CAIDIFFWIDGET_H__
#define __TKC_UI_STRATEGY_CAIDIFFWIDGET_H__

#include "CAiCodeDiff.h"
#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/BaseWidget/CFrame.h>
#include <QWidget/BaseWidget/CScrollArea.h>

class QVBoxLayout;

namespace tkc
{
    // 差异行绘制控件 — 用 QPainter 绘制单 hunk 内的 diff 行
    class CAiDiffLinesWidget : public tkb::CWidget
    {
    public:
        CAiDiffLinesWidget(const QVector<SDiffLine>& vLines, QWidget* parent = nullptr);
        QSize sizeHint() const override;
        void refreshColors();

    protected:
        void paintEvent(QPaintEvent* e) override;

    private:
        QVector<SDiffLine> m_vLines;
        QFont              m_font;
        r_int32           m_nLineHeight;
        r_int32           m_nLineNumWidth;

        // 语法高亮颜色 (从 SCodeColors 提取)
        QColor m_clrKeyword;
        QColor m_clrBuiltin;
        QColor m_clrComment;
        QColor m_clrNumber;
        QColor m_clrString;
        QColor m_clrFuncName;

        void drawSyntaxText(QPainter& p, const QString& text,
                            r_int32 x, r_int32 y, r_int32 nHeight, const QColor& defaultColor);

        QColor colorForAdded() const;
        QColor colorForRemoved() const;
        QColor colorForAddedText() const;
        QColor colorForRemovedText() const;
        QColor colorForAddedHighlight() const;
        QColor colorForRemovedHighlight() const;
        QColor colorForContext() const;
        QColor colorForLineNum() const;
    };

    // 差异块控件 — 包含头部 (标题 + 接受/拒绝按钮) 和代码区
    class CAiDiffHunkWidget : public tkb::CWidget
    {
        Q_OBJECT
    public:
        CAiDiffHunkWidget(r_int32 nIndex, const QVector<SDiffLine>& vLines, QWidget* parent = nullptr);

        void setAccepted(bool bAccepted);
        void setRejected(bool bRejected);
        void refreshColors();

    signals:
        void acceptRequested(r_int32 nIndex);
        void rejectRequested(r_int32 nIndex);

    private:
        r_int32          m_nIndex;
        r_int32          m_nAdded;
        r_int32          m_nRemoved;
        tkb::CLabel*          m_pLabel;
        tkb::CPushButton*     m_pBtnAccept;
        tkb::CPushButton*     m_pBtnReject;
        tkb::CFrame*          m_pHeader;
        CAiDiffLinesWidget* m_pLinesWidget;

    protected:
        void paintEvent(QPaintEvent* e) override;
    };

    // 差异对比主视图 — 工具栏 + 滚动区域 + 多个 hunk 卡片
    class CAiDiffWidget : public tkb::CWidget
    {
        Q_OBJECT

    public:
        CAiDiffWidget(QWidget* parent = nullptr);
        ~CAiDiffWidget();

        // 设置差异内容 (自动计算 diff)
        void setDiff(const QString& qsOldCode, const QString& qsNewCode,
                     const QString& qsTitle = QString());

    signals:
        // 用户点击"完成"时发出, 携带合并后的代码
        void accepted(const QString& qsMergedCode);
        // 用户点击"取消"时发出
        void rejected();

    private slots:
        void onAcceptAll();
        void onRejectAll();
        void onDone();
        void onCancel();
        void onHunkAccept(r_int32 nIndex);
        void onHunkReject(r_int32 nIndex);

    protected:
        void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd) override;

    private:
        void rebuildHunks();
        void applyTheme();
        void updateStatus();

        tkb::CWidget*      m_pToolbar;
        tkb::CLabel*           m_pTitleLabel;
        tkb::CLabel*           m_pStatusLabel;
        tkb::CPushButton*      m_pBtnAcceptAll;
        tkb::CPushButton*      m_pBtnRejectAll;
        tkb::CPushButton*      m_pBtnDone;
        tkb::CPushButton*      m_pBtnCancel;
        tkb::CScrollArea*      m_pScrollArea;
        tkb::CWidget*      m_pScrollContent;
        QVBoxLayout*      m_pHunksLayout;

        CAiCodeDiff       m_diff;
        QString           m_qsTitle;
        QVector<CAiDiffHunkWidget*> m_vHunkWidgets;
    };
}

#endif // __TKC_UI_STRATEGY_CAIDIFFWIDGET_H__
