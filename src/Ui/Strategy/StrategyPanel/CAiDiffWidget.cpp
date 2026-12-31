#include "CAiDiffWidget.h"
#include "CCodeColorUtils.h"
#include <UiResource/CThemeManager.h>
#include <UiResource/CThemeDef.h>
#include <UiResource/CCodeColorScheme.h>
#include <Env/CUserSettings.h>
#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseDialog/CMessageBox.h>

using namespace tkb;

namespace tkc
{
    // ── Diff 视图配色常量（深色/浅色双主题） ──
    static const QColor CLR_DIFF_ADDED_BG_DARK(34, 61, 34);
    static const QColor CLR_DIFF_ADDED_BG_LIGHT(223, 240, 216);
    static const QColor CLR_DIFF_REMOVED_BG_DARK(61, 34, 34);
    static const QColor CLR_DIFF_REMOVED_BG_LIGHT(244, 218, 215);
    static const QColor CLR_DIFF_ADDED_TEXT_DARK(150, 220, 150);
    static const QColor CLR_DIFF_ADDED_TEXT_LIGHT(40, 100, 40);
    static const QColor CLR_DIFF_REMOVED_TEXT_DARK(220, 150, 150);
    static const QColor CLR_DIFF_REMOVED_TEXT_LIGHT(140, 40, 40);
    static const QColor CLR_DIFF_ADDED_HL_DARK(52, 94, 52);
    static const QColor CLR_DIFF_ADDED_HL_LIGHT(196, 224, 196);
    static const QColor CLR_DIFF_REMOVED_HL_DARK(94, 52, 52);
    static const QColor CLR_DIFF_REMOVED_HL_LIGHT(224, 196, 196);
    static const QColor CLR_DIFF_LINENUM_DARK(0x85, 0x85, 0x85);
    static const QColor CLR_DIFF_LINENUM_LIGHT(0x90, 0x90, 0x90);

    // 计算两字符串的行内差异区间 (公共前缀/后缀法)
    // 返回 s1 中需要高亮的 [start, start+length) 区间
    struct InlineDiffRange { r_int32 nStart; r_int32 nLength; };
    static InlineDiffRange computeInlineDiff(const QString& s1, const QString& s2)
    {
        InlineDiffRange r = {0, 0};
        r_int32 nMinLen = qMin(s1.length(), s2.length());
        // 公共前缀
        r_int32 nPrefix = 0;
        while (nPrefix < nMinLen && s1[nPrefix] == s2[nPrefix])
            ++nPrefix;
        if (nPrefix >= s1.length())
            return r;  // s1 是 s2 的前缀或相等
        // 公共后缀
        r_int32 nS1End = s1.length() - 1;
        r_int32 nS2End = s2.length() - 1;
        while (nS1End >= nPrefix && nS2End >= nPrefix && s1[nS1End] == s2[nS2End])
        {
            --nS1End;
            --nS2End;
        }
        r.nStart = nPrefix;
        r.nLength = nS1End - nPrefix + 1;
        if (r.nLength < 0) r.nLength = 0;
        return r;
    }

    // Python 词法分析正则 — 按优先级匹配: 注释 > 字符串 > 数字 > 关键字 > 内置 > 标识符 > 空白 > 其他
    static const QRegularExpression s_tokenRe(
        QStringLiteral(
        "(#[^\\n]*)"                                       // 1: comment
        "|(\"[^\"\\n]*\")"                                 // 2: double-quoted string
        "|('[^'\\n]*')"                                    // 3: single-quoted string
        "|(\\b\\d+\\.?\\d*\\b)"                            // 4: number
        "|(\\b(?:def|class|import|from|return|if|elif|else|for|while|"
        "try|except|finally|with|as|pass|break|continue|lambda|yield|global|"
        "nonlocal|async|await|in|not|and|or|is|del|raise|assert)\\b)" // 5: keyword
        "|(\\b(?:print|len|range|int|float|str|list|dict|set|tuple|"
        "bool|None|True|False|type|isinstance|enumerate|zip|map|filter|sorted|"
        "open|abs|round|min|max|sum|format|tks)\\b)"       // 6: builtin/tks
        "|([a-zA-Z_]\\w*)"                                 // 7: identifier
        "|(\\s+)"                                          // 8: whitespace
        "|(.)"                                             // 9: other
        ));

    // 分析 hunk 变更内容, 生成简短描述
    static QString generateHunkSummary(const QVector<SDiffLine>& vLines)
    {
        r_int32 nAdded = 0, nRemoved = 0;
        bool bAddDef = false, bAddImport = false, bAddClass = false;
        bool bRmDef = false, bRmImport = false;
        bool bHasReturn = false, bHasIf = false, bHasFor = false, bHasAssign = false;

        for (const SDiffLine& line : vLines)
        {
            const QString& t = line.qsText;
            if (line.eType == SDiffLine::Added)
            {
                ++nAdded;
                if (t.contains("def "))    bAddDef = true;
                if (t.contains("import ")) bAddImport = true;
                if (t.contains("class "))  bAddClass = true;
                if (t.contains("return ")) bHasReturn = true;
                if (t.contains("if ") || t.contains("elif ")) bHasIf = true;
                if (t.contains("for ") || t.contains("while ")) bHasFor = true;
                if (t.contains('=') && !t.contains("==") && !t.contains("<=") && !t.contains(">=")) bHasAssign = true;
            }
            else if (line.eType == SDiffLine::Removed)
            {
                ++nRemoved;
                if (t.contains("def "))    bRmDef = true;
                if (t.contains("import ")) bRmImport = true;
            }
        }

        if (bAddDef && bRmDef)   return QStringLiteral("修改函数定义");
        if (bAddDef && !bRmDef)  return QStringLiteral("新增函数");
        if (bRmDef && !bAddDef)  return QStringLiteral("删除函数");
        if (bAddClass)           return QStringLiteral("新增类定义");
        if (bAddImport && bRmImport) return QStringLiteral("修改导入");
        if (bAddImport && !bRmImport) return QStringLiteral("新增导入");
        if (bRmImport && !bAddImport) return QStringLiteral("删除导入");
        if (bHasReturn)          return QStringLiteral("修改返回逻辑");
        if (bHasIf)              return QStringLiteral("调整条件判断");
        if (bHasFor)             return QStringLiteral("修改循环逻辑");
        if (bHasAssign)          return QStringLiteral("修改变量赋值");
        if (nAdded > 0 && nRemoved == 0) return QStringLiteral("新增代码");
        if (nRemoved > 0 && nAdded == 0) return QStringLiteral("删除代码");
        return QStringLiteral("修改代码逻辑");
    }

    // ══════════════════════════════════════════════════════════════
    //  CAiDiffLinesWidget
    // ══════════════════════════════════════════════════════════════

    CAiDiffLinesWidget::CAiDiffLinesWidget(const QVector<SDiffLine>& vLines, QWidget* parent)
        : CWidget(QString(), parent), m_vLines(vLines)
    {
        m_font.setFamilies({ "Consolas", "Microsoft YaHei", "Courier New" });
        m_font.setPointSize(10);
        m_font.setStyleHint(QFont::Monospace);
        m_font.setFixedPitch(true);

        refreshColors();

        QFontMetrics fm(m_font);
        m_nLineHeight = fm.height() + 4;

        r_int32 nMaxLineNum = 1;
        for (const SDiffLine& line : m_vLines)
        {
            if (line.nOldLine >= 0) nMaxLineNum = qMax(nMaxLineNum, line.nOldLine + 1);
            if (line.nNewLine >= 0) nMaxLineNum = qMax(nMaxLineNum, line.nNewLine + 1);
        }
        r_int32 nDigits = 1;
        while (nMaxLineNum >= 10) { nMaxLineNum /= 10; ++nDigits; }
        m_nLineNumWidth = 8 + fm.horizontalAdvance(QLatin1Char('9')) * nDigits + 8;

        r_int32 nHeight = m_vLines.size() * m_nLineHeight;
        setMinimumHeight(nHeight);
        setFixedHeight(nHeight);
    }

    QSize CAiDiffLinesWidget::sizeHint() const
    {
        return QSize(400, m_vLines.size() * m_nLineHeight);
    }

    QColor CAiDiffLinesWidget::colorForAdded() const
    {
        bool bDark = (TK_THEME() == MODE_ThemeNighttime);
        return bDark ? CLR_DIFF_ADDED_BG_DARK : CLR_DIFF_ADDED_BG_LIGHT;
    }

    QColor CAiDiffLinesWidget::colorForRemoved() const
    {
        bool bDark = (TK_THEME() == MODE_ThemeNighttime);
        return bDark ? CLR_DIFF_REMOVED_BG_DARK : CLR_DIFF_REMOVED_BG_LIGHT;
    }

    QColor CAiDiffLinesWidget::colorForAddedText() const
    {
        bool bDark = (TK_THEME() == MODE_ThemeNighttime);
        return bDark ? CLR_DIFF_ADDED_TEXT_DARK : CLR_DIFF_ADDED_TEXT_LIGHT;
    }

    QColor CAiDiffLinesWidget::colorForRemovedText() const
    {
        bool bDark = (TK_THEME() == MODE_ThemeNighttime);
        return bDark ? CLR_DIFF_REMOVED_TEXT_DARK : CLR_DIFF_REMOVED_TEXT_LIGHT;
    }

    QColor CAiDiffLinesWidget::colorForAddedHighlight() const
    {
        bool bDark = (TK_THEME() == MODE_ThemeNighttime);
        return bDark ? CLR_DIFF_ADDED_HL_DARK : CLR_DIFF_ADDED_HL_LIGHT;
    }

    QColor CAiDiffLinesWidget::colorForRemovedHighlight() const
    {
        bool bDark = (TK_THEME() == MODE_ThemeNighttime);
        return bDark ? CLR_DIFF_REMOVED_HL_DARK : CLR_DIFF_REMOVED_HL_LIGHT;
    }

    QColor CAiDiffLinesWidget::colorForContext() const
    {
        return TK_CLR(CLR_WIDGET_Normal);
    }

    QColor CAiDiffLinesWidget::colorForLineNum() const
    {
        bool bDark = (TK_THEME() == MODE_ThemeNighttime);
        return bDark ? CLR_DIFF_LINENUM_DARK : CLR_DIFF_LINENUM_LIGHT;
    }

    void CAiDiffLinesWidget::refreshColors()
    {
        QString qsScheme = tksc::CUserSettings::instance()->getString(
            "strategy/editor", "colorScheme", QStringLiteral("auto"));
        SCodeColors colors = resolveColorsWithOverrides(qsScheme, TK_THEME());
        m_clrKeyword = colors.keyword;
        m_clrBuiltin = colors.builtin;
        m_clrComment = colors.comment;
        m_clrNumber  = colors.number;
        m_clrString  = colors.string;
        m_clrFuncName= colors.funcName;
    }

    void CAiDiffLinesWidget::drawSyntaxText(QPainter& p, const QString& text,
                                            r_int32 x, r_int32 y, r_int32 nHeight,
                                            const QColor& defaultColor)
    {
        QFontMetrics fm = p.fontMetrics();
        r_int32 nTextYOffset = (nHeight - fm.height()) / 2;
        r_int32 nCurX = x;

        // 检测 def 后的函数名高亮
        bool bPrevWasDef = false;

        QRegularExpressionMatchIterator it = s_tokenRe.globalMatch(text);
        while (it.hasNext())
        {
            QRegularExpressionMatch m = it.next();
            QString token = m.captured();
            r_int32 nGroup = m.lastCapturedIndex();

            QColor color = defaultColor;
            switch (nGroup)
            {
            case 1:  color = m_clrComment; break;            // comment
            case 2:  color = m_clrString; break;             // double-quoted string
            case 3:  color = m_clrString; break;             // single-quoted string
            case 4:  color = m_clrNumber; break;             // number
            case 5:  color = m_clrKeyword; break;            // keyword
            case 6:  color = m_clrBuiltin; break;            // builtin
            case 7:  // identifier
                if (bPrevWasDef)
                    color = m_clrFuncName;
                else
                    color = defaultColor;
                break;
            default: color = defaultColor; break;            // whitespace, other
            }

            bPrevWasDef = (nGroup == 5 && token == "def");

            r_int32 nWidth = fm.horizontalAdvance(token);
            p.setPen(color);
            p.drawText(QRect(nCurX, y + nTextYOffset, nWidth, fm.height()),
                       Qt::AlignLeft | Qt::AlignVCenter, token);
            nCurX += nWidth;
        }
    }

    void CAiDiffLinesWidget::paintEvent(QPaintEvent* e)
    {
        Q_UNUSED(e);
        QPainter p(this);
        p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
        p.setFont(m_font);

        QRect r = rect();
        r_int32 nLineNumAreaWidth = m_nLineNumWidth;
        r_int32 nIndicatorWidth = 20;
        r_int32 nTextX = nLineNumAreaWidth + nIndicatorWidth;

        // 背景
        p.fillRect(r, colorForContext());

        QColor clrAdded = colorForAdded();
        QColor clrRemoved = colorForRemoved();
        QColor clrAddedText = colorForAddedText();
        QColor clrRemovedText = colorForRemovedText();
        QColor clrAddedHl = colorForAddedHighlight();
        QColor clrRemovedHl = colorForRemovedHighlight();
        QColor clrLineNum = colorForLineNum();
        QColor clrNormalText = TK_CLR(CLR_TXT_Normal);

        QFontMetrics fm(m_font);
        r_int32 nTextYOffset = (m_nLineHeight - fm.height()) / 2;
        r_int32 nTextStartX = nTextX + 4;  // 文本绘制起始 x

        for (r_int32 i = 0; i < m_vLines.size(); ++i)
        {
            const SDiffLine& line = m_vLines[i];
            r_int32 nY = i * m_nLineHeight;
            QRect lineRect(0, nY, r.width(), m_nLineHeight);

            // 行背景
            if (line.eType == SDiffLine::Added)
                p.fillRect(lineRect, clrAdded);
            else if (line.eType == SDiffLine::Removed)
                p.fillRect(lineRect, clrRemoved);

            // 行号区背景
            QRect numRect(0, nY, nLineNumAreaWidth, m_nLineHeight);
            p.fillRect(numRect, TK_CLR(CLR_TitleBar_Base));

            // 行号文字
            QString qsLineNum;
            if (line.eType == SDiffLine::Added)
                qsLineNum = QString::number(line.nNewLine + 1);
            else if (line.eType == SDiffLine::Removed)
                qsLineNum = QString::number(line.nOldLine + 1);
            else
                qsLineNum = QString::number(line.nNewLine + 1);

            p.setPen(clrLineNum);
            p.drawText(numRect.adjusted(0, nTextYOffset, -4, 0),
                       Qt::AlignRight | Qt::AlignVCenter, qsLineNum);

            // +/- 指示符
            if (line.eType == SDiffLine::Added)
            {
                p.setPen(clrAddedText);
                p.drawText(QRect(nLineNumAreaWidth, nY, nIndicatorWidth, m_nLineHeight)
                           .adjusted(0, nTextYOffset, 0, 0), Qt::AlignCenter, "+");
            }
            else if (line.eType == SDiffLine::Removed)
            {
                p.setPen(clrRemovedText);
                p.drawText(QRect(nLineNumAreaWidth, nY, nIndicatorWidth, m_nLineHeight)
                           .adjusted(0, nTextYOffset, 0, 0), Qt::AlignCenter, "-");
            }

            // 代码文本 (tab 替换为 4 空格)
            QString qsText = line.qsText;
            qsText.replace('\t', "    ");

            // 行内差异高亮 — 对比相邻的 Removed/Added 行
            if (line.eType == SDiffLine::Removed && i + 1 < m_vLines.size() &&
                m_vLines[i + 1].eType == SDiffLine::Added)
            {
                QString qsNext = m_vLines[i + 1].qsText;
                qsNext.replace('\t', "    ");
                InlineDiffRange dr = computeInlineDiff(qsText, qsNext);
                if (dr.nLength > 0)
                {
                    r_int32 nHlX = nTextStartX + fm.horizontalAdvance(qsText.left(dr.nStart));
                    r_int32 nHlW = fm.horizontalAdvance(qsText.mid(dr.nStart, dr.nLength));
                    p.fillRect(QRect(nHlX, nY, nHlW, m_nLineHeight), clrRemovedHl);
                }
            }
            else if (line.eType == SDiffLine::Added && i > 0 &&
                     m_vLines[i - 1].eType == SDiffLine::Removed)
            {
                QString qsPrev = m_vLines[i - 1].qsText;
                qsPrev.replace('\t', "    ");
                InlineDiffRange dr = computeInlineDiff(qsText, qsPrev);
                if (dr.nLength > 0)
                {
                    r_int32 nHlX = nTextStartX + fm.horizontalAdvance(qsText.left(dr.nStart));
                    r_int32 nHlW = fm.horizontalAdvance(qsText.mid(dr.nStart, dr.nLength));
                    p.fillRect(QRect(nHlX, nY, nHlW, m_nLineHeight), clrAddedHl);
                }
            }

            // 绘制文本 (Python 语法高亮)
            QColor textColor = (line.eType == SDiffLine::Added) ? clrAddedText :
                               (line.eType == SDiffLine::Removed) ? clrRemovedText :
                               clrNormalText;
            drawSyntaxText(p, qsText, nTextStartX, nY, m_nLineHeight, textColor);
        }
    }

    // ══════════════════════════════════════════════════════════════
    //  CAiDiffHunkWidget
    // ══════════════════════════════════════════════════════════════

    CAiDiffHunkWidget::CAiDiffHunkWidget(r_int32 nIndex, const QVector<SDiffLine>& vLines, QWidget* parent)
        : CWidget(QString(), parent), m_nIndex(nIndex), m_nAdded(0), m_nRemoved(0)
          , m_pHeader(nullptr)
    {
        // 统计增删行数
        for (const SDiffLine& line : vLines)
        {
            if (line.eType == SDiffLine::Added) ++m_nAdded;
            else if (line.eType == SDiffLine::Removed) ++m_nRemoved;
        }

        QVBoxLayout* pLayout = new QVBoxLayout(this);
        pLayout->setSpacing(0);
        pLayout->setContentsMargins(1, 1, 1, 1);

        // 头部
        m_pHeader = new tkb::CFrame(this);
        m_pHeader->setFixedHeight(32);
        m_pHeader->setAutoFillBackground(true);
        QHBoxLayout* pHeaderLayout = new QHBoxLayout(m_pHeader);
        pHeaderLayout->setContentsMargins(10, 0, 8, 0);
        pHeaderLayout->setSpacing(6);

        QString qsSummary = generateHunkSummary(vLines);
        QString qsStats = QStringLiteral("变更块 %1 · %2  (+%3 / -%4)")
            .arg(nIndex + 1).arg(qsSummary).arg(m_nAdded).arg(m_nRemoved);
        m_pLabel = new tkb::CLabel(qsStats, m_pHeader);
        pHeaderLayout->addWidget(m_pLabel);
        pHeaderLayout->addStretch();

        m_pBtnAccept = new tkb::CPushButton(0, m_pHeader);
        m_pBtnAccept->setText(QStringLiteral("接受"));
        m_pBtnAccept->setCursor(Qt::PointingHandCursor);
        m_pBtnAccept->setFixedHeight(24);
        pHeaderLayout->addWidget(m_pBtnAccept);

        m_pBtnReject = new tkb::CPushButton(0, m_pHeader);
        m_pBtnReject->setText(QStringLiteral("拒绝"));
        m_pBtnReject->setCursor(Qt::PointingHandCursor);
        m_pBtnReject->setFixedHeight(24);
        pHeaderLayout->addWidget(m_pBtnReject);

        pLayout->addWidget(m_pHeader);

        // 代码行区
        m_pLinesWidget = new CAiDiffLinesWidget(vLines, this);
        pLayout->addWidget(m_pLinesWidget);

        connect(m_pBtnAccept, &tkb::CPushButton::clicked, this, [this]() {
            emit acceptRequested(m_nIndex);
        });
        connect(m_pBtnReject, &tkb::CPushButton::clicked, this, [this]() {
            emit rejectRequested(m_nIndex);
        });
    }

    void CAiDiffHunkWidget::setAccepted(bool bAccepted)
    {
        if (bAccepted)
        {
            m_pBtnAccept->setText(QStringLiteral("已接受 ✓"));
            m_pBtnReject->setText(QStringLiteral("拒绝"));
            QPalette pal = m_pLabel->palette();
            pal.setColor(QPalette::WindowText, TK_CLR(CLR_basics_Green));
            m_pLabel->setPalette(pal);
        }
        else
        {
            m_pBtnAccept->setText(QStringLiteral("接受"));
            QPalette pal = m_pLabel->palette();
            pal.setColor(QPalette::WindowText, TK_CLR(CLR_TXT_Normal));
            m_pLabel->setPalette(pal);
        }
    }

    void CAiDiffHunkWidget::setRejected(bool bRejected)
    {
        if (bRejected)
        {
            m_pBtnReject->setText(QStringLiteral("已拒绝 ✗"));
            m_pBtnAccept->setText(QStringLiteral("接受"));
            QPalette pal = m_pLabel->palette();
            pal.setColor(QPalette::WindowText, TK_CLR(CLR_StatusDanger));
            m_pLabel->setPalette(pal);
        }
        else
        {
            m_pBtnReject->setText(QStringLiteral("拒绝"));
            QPalette pal = m_pLabel->palette();
            pal.setColor(QPalette::WindowText, TK_CLR(CLR_TXT_Normal));
            m_pLabel->setPalette(pal);
        }
    }

    void CAiDiffHunkWidget::paintEvent(QPaintEvent*)
    {
        QPainter p(this);
        // 背景
        p.fillRect(rect(), TK_CLR(CLR_WIDGET_Normal));
        // 边框
        p.setPen(QPen(TK_CLR(CLR_BasicBorder), 1));
        p.drawRect(rect().adjusted(0, 0, -1, -1));
        // 头部分隔线
        if (m_pHeader)
        {
            r_int32 nY = m_pHeader->geometry().bottom();
            p.setPen(QPen(TK_CLR(CLR_BasicBorder), 1));
            p.drawLine(1, nY, width() - 2, nY);
        }
    }

    void CAiDiffHunkWidget::refreshColors()
    {
        // 头部背景
        if (m_pHeader)
        {
            QPalette pal = m_pHeader->palette();
            pal.setColor(QPalette::Window, TK_CLR(CLR_TitleBar_Base));
            m_pHeader->setPalette(pal);
        }
        // 标签文字
        QFont f = m_pLabel->font();
        f.setBold(true);
        f.setPixelSize(12);
        m_pLabel->setFont(f);
        QPalette lpal = m_pLabel->palette();
        lpal.setColor(QPalette::WindowText, TK_CLR(CLR_TXT_Normal));
        m_pLabel->setPalette(lpal);
        // 按钮文字
        for (tkb::CPushButton* btn : {m_pBtnAccept, m_pBtnReject})
        {
            QPalette bpal = btn->palette();
            bpal.setColor(QPalette::ButtonText, TK_CLR(CLR_TXT_Normal));
            btn->setPalette(bpal);
        }
        // 行绘制区
        if (m_pLinesWidget)
        {
            m_pLinesWidget->refreshColors();
            m_pLinesWidget->update();
        }
        update();
    }

    // ══════════════════════════════════════════════════════════════
    //  CAiDiffWidget
    // ══════════════════════════════════════════════════════════════

    CAiDiffWidget::CAiDiffWidget(QWidget* parent)
        : CWidget("ai_diff_view", parent)
        , m_pToolbar(nullptr)
        , m_pTitleLabel(nullptr)
        , m_pStatusLabel(nullptr)
        , m_pBtnAcceptAll(nullptr)
        , m_pBtnRejectAll(nullptr)
        , m_pBtnDone(nullptr)
        , m_pBtnCancel(nullptr)
        , m_pScrollArea(nullptr)
        , m_pScrollContent(nullptr)
        , m_pHunksLayout(nullptr)
    {
        QVBoxLayout* pMainLayout = new QVBoxLayout(this);
        pMainLayout->setSpacing(0);
        pMainLayout->setContentsMargins(0, 0, 0, 0);

        // 工具栏 — 与策略编辑器工具栏风格一致
        m_pToolbar = new tkb::CWidget(QString(), this);
        m_pToolbar->setFixedHeight(40);
        m_pToolbar->setObjectName("diff_toolbar");
        QHBoxLayout* pToolbarLayout = new QHBoxLayout(m_pToolbar);
        pToolbarLayout->setSpacing(4);
        pToolbarLayout->setContentsMargins(10, 4, 10, 4);

        m_pTitleLabel = new tkb::CLabel(QStringLiteral("AI 代码变更"), m_pToolbar);
        m_pTitleLabel->setObjectName("diff_title");
        pToolbarLayout->addWidget(m_pTitleLabel);
        pToolbarLayout->addSpacing(12);

        m_pStatusLabel = new tkb::CLabel(QString(), m_pToolbar);
        m_pStatusLabel->setObjectName("diff_status");
        pToolbarLayout->addWidget(m_pStatusLabel);
        pToolbarLayout->addStretch();

        m_pBtnAcceptAll = new tkb::CPushButton(0, m_pToolbar);
        m_pBtnAcceptAll->setText(QStringLiteral("全部接受"));
        m_pBtnRejectAll = new tkb::CPushButton(0, m_pToolbar);
        m_pBtnRejectAll->setText(QStringLiteral("全部拒绝"));
        m_pBtnDone = new tkb::CPushButton(0, m_pToolbar);
        m_pBtnDone->setText(QStringLiteral("完成"));
        m_pBtnCancel = new tkb::CPushButton(0, m_pToolbar);
        m_pBtnCancel->setText(QStringLiteral("取消"));

        for (tkb::CPushButton* btn : {m_pBtnAcceptAll, m_pBtnRejectAll, m_pBtnDone, m_pBtnCancel})
        {
            btn->setObjectName("diff_btn");
            btn->setCursor(Qt::PointingHandCursor);
            btn->setFixedHeight(30);
        }

        pToolbarLayout->addWidget(m_pBtnAcceptAll);
        pToolbarLayout->addWidget(m_pBtnRejectAll);
        pToolbarLayout->addSpacing(8);
        pToolbarLayout->addWidget(m_pBtnDone);
        pToolbarLayout->addWidget(m_pBtnCancel);

        pMainLayout->addWidget(m_pToolbar);

        // 滚动区域
        m_pScrollArea = new tkb::CScrollArea(this);
        m_pScrollArea->setWidgetResizable(true);
        m_pScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_pScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_pScrollArea->setFrameShape(QFrame::NoFrame);

        m_pScrollContent = new tkb::CWidget();
        m_pHunksLayout = new QVBoxLayout(m_pScrollContent);
        m_pHunksLayout->setSpacing(8);
        m_pHunksLayout->setContentsMargins(8, 8, 8, 8);
        m_pHunksLayout->addStretch();

        m_pScrollArea->setWidget(m_pScrollContent);
        pMainLayout->addWidget(m_pScrollArea, 1);

        // 信号连接
        connect(m_pBtnAcceptAll, &tkb::CPushButton::clicked, this, &CAiDiffWidget::onAcceptAll);
        connect(m_pBtnRejectAll, &tkb::CPushButton::clicked, this, &CAiDiffWidget::onRejectAll);
        connect(m_pBtnDone, &tkb::CPushButton::clicked, this, &CAiDiffWidget::onDone);
        connect(m_pBtnCancel, &tkb::CPushButton::clicked, this, &CAiDiffWidget::onCancel);

        // 键盘快捷键
        QShortcut* scDone = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Return), this);
        connect(scDone, &QShortcut::activated, this, &CAiDiffWidget::onDone);
        QShortcut* scCancel = new QShortcut(QKeySequence(Qt::Key_Escape), this);
        connect(scCancel, &QShortcut::activated, this, &CAiDiffWidget::onCancel);
        QShortcut* scAcceptAll = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_A), this);
        connect(scAcceptAll, &QShortcut::activated, this, &CAiDiffWidget::onAcceptAll);
        QShortcut* scRejectAll = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_R), this);
        connect(scRejectAll, &QShortcut::activated, this, &CAiDiffWidget::onRejectAll);

        // 延迟到事件循环后应用主题, 避免在构造期间调用 update() 导致崩溃
        QMetaObject::invokeMethod(this, [this]() { applyTheme(); }, Qt::QueuedConnection);
    }

    CAiDiffWidget::~CAiDiffWidget()
    {
    }

    void CAiDiffWidget::setDiff(const QString& qsOldCode, const QString& qsNewCode,
                              const QString& qsTitle)
    {
        m_qsTitle = qsTitle;
        m_diff.compute(qsOldCode, qsNewCode);

        // 标题显示文件名 + 变更数量
        r_int32 nChanges = m_diff.hunks().size();
        QString qsBase = qsTitle.isEmpty() ? QStringLiteral("AI 代码变更") : qsTitle;
        if (nChanges > 0)
            m_pTitleLabel->setText(QStringLiteral("%1 · %2处修改").arg(qsBase).arg(nChanges));
        else
            m_pTitleLabel->setText(qsBase);

        rebuildHunks();
    }

    void CAiDiffWidget::rebuildHunks()
    {
        // 清除旧内容
        QLayoutItem* pItem;
        while ((pItem = m_pHunksLayout->takeAt(0)) != nullptr)
        {
            if (pItem->widget())
                delete pItem->widget();
            delete pItem;
        }
        m_vHunkWidgets.clear();

        if (!m_diff.hasChanges())
        {
            tkb::CLabel* pNoChanges = new tkb::CLabel(QStringLiteral("没有发现代码变更"), m_pScrollContent);
            pNoChanges->setAlignment(Qt::AlignCenter);
            pNoChanges->setAutoFillBackground(true);
            {
                QFont f = pNoChanges->font();
                f.setPixelSize(14);
                pNoChanges->setFont(f);
                QPalette pal = pNoChanges->palette();
                pal.setColor(QPalette::WindowText, TK_CLR(CLR_TXT_DisableNormal));
                pNoChanges->setPalette(pal);
            }
            pNoChanges->setContentsMargins(40, 40, 40, 40);
            m_pHunksLayout->insertWidget(0, pNoChanges);
        }
        else
        {
            // 连续代码视图 — 所有 diff 行在一个 widget 中展示 (类似代码编辑器)
            const QVector<SDiffLine>& allLines = m_diff.lines();
            CAiDiffLinesWidget* pCodeView = new CAiDiffLinesWidget(allLines, m_pScrollContent);
            m_pHunksLayout->addWidget(pCodeView);
        }

        m_pHunksLayout->addStretch();
        applyTheme();
        updateStatus();
    }

    void CAiDiffWidget::onAcceptAll()
    {
        m_diff.acceptAll();
        for (r_int32 i = 0; i < m_vHunkWidgets.size(); ++i)
        {
            m_vHunkWidgets[i]->setAccepted(true);
            m_vHunkWidgets[i]->setRejected(false);
        }
        updateStatus();
    }

    void CAiDiffWidget::onRejectAll()
    {
        m_diff.rejectAll();
        for (r_int32 i = 0; i < m_vHunkWidgets.size(); ++i)
        {
            m_vHunkWidgets[i]->setAccepted(false);
            m_vHunkWidgets[i]->setRejected(true);
        }
        updateStatus();
    }

    void CAiDiffWidget::onDone()
    {
        // 未决定的 hunk 被视为"拒绝" (保留旧代码), 提醒用户
        if (!m_diff.allDecided())
        {
            auto ret = tkb::CMessageBox::question(this, QStringLiteral("未完成的审批"),
                QStringLiteral("存在未审批的代码变更, 这些变更将被忽略。\n\n是否继续完成?"),
                tkb::CMessageBox::Yes | tkb::CMessageBox::No, tkb::CMessageBox::No);
            if (ret != tkb::CMessageBox::Yes)
                return;
        }
        emit accepted(m_diff.mergedCode());
    }

    void CAiDiffWidget::onCancel()
    {
        emit rejected();
    }

    void CAiDiffWidget::onHunkAccept(r_int32 nIndex)
    {
        m_diff.acceptHunk(nIndex);
        if (nIndex >= 0 && nIndex < m_vHunkWidgets.size())
        {
            m_vHunkWidgets[nIndex]->setAccepted(true);
            m_vHunkWidgets[nIndex]->setRejected(false);
        }
        updateStatus();
    }

    void CAiDiffWidget::onHunkReject(r_int32 nIndex)
    {
        m_diff.rejectHunk(nIndex);
        if (nIndex >= 0 && nIndex < m_vHunkWidgets.size())
        {
            m_vHunkWidgets[nIndex]->setAccepted(false);
            m_vHunkWidgets[nIndex]->setRejected(true);
        }
        updateStatus();
    }

    void CAiDiffWidget::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {
        applyTheme();
    }

    void CAiDiffWidget::applyTheme()
    {
        setBackgroundColor(CLR_WIDGET_Normal);

        // 工具栏 — 与策略编辑器工具栏完全一致的风格
        m_pToolbar->setStyleSheet(
            QString(
                "QWidget#diff_toolbar { background: %1; border-bottom: 1px solid %2; }"
                "QPushButton#diff_btn { color: %3; border: none; padding: 6px 10px;"
                "  border-radius: 4px; font-size: 12px; }"
                "QPushButton#diff_btn:hover { background: %4; }"
                "QPushButton#diff_btn:pressed { background: %5; }"
                "QPushButton#diff_btn:disabled { color: %6; }")
            .arg(TK_CLR(CLR_Toolbar_Base).name(),
                 TK_CLR(CLR_BasicBorder).name(),
                 TK_CLR(CLR_TXT_Normal).name(),
                 TK_CLR(CLR_Button_Hover).name(),
                 TK_CLR(CLR_Button_Pressed).name(),
                 TK_CLR(CLR_TXT_DisableNormal).name()));

        // 标题 — QPalette 替代 styleSheet
        {
            QFont f = m_pTitleLabel->font();
            f.setBold(true);
            f.setPixelSize(12);
            m_pTitleLabel->setFont(f);
            QPalette pal = m_pTitleLabel->palette();
            pal.setColor(QPalette::WindowText, TK_CLR(CLR_TXT_Normal));
            m_pTitleLabel->setPalette(pal);
        }

        // 状态标签 — QPalette
        {
            QFont f = m_pStatusLabel->font();
            f.setPixelSize(11);
            m_pStatusLabel->setFont(f);
            QPalette pal = m_pStatusLabel->palette();
            pal.setColor(QPalette::WindowText, TK_CLR(CLR_TXT_DetailsNormal));
            m_pStatusLabel->setPalette(pal);
        }

        // 滚动区域与滚动条
        m_pScrollArea->setStyleSheet(QString(
            "QScrollArea { background: %1; border: none; }"
            "QScrollBar:vertical { background: %2; width: 8px; border: none; }"
            "QScrollBar::handle:vertical { background: %3; border-radius: 4px; min-height: 30px; }"
            "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
            "QScrollBar:horizontal { background: %2; height: 8px; border: none; }"
            "QScrollBar::handle:horizontal { background: %3; border-radius: 4px; min-width: 30px; }"
            "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }")
            .arg(TK_CLR(CLR_WIDGET_Normal).name(),
                 TK_CLR(CLR_TitleBar_Base).name(),
                 TK_CLR(CLR_ScrollBarHandle).name()));

        m_pScrollContent->setAutoFillBackground(true);
        {
            QPalette pal = m_pScrollContent->palette();
            pal.setColor(QPalette::Window, TK_CLR(CLR_WIDGET_Normal));
            m_pScrollContent->setPalette(pal);
        }

        // hunk 控件 — 不使用 styleSheet, 用 QPalette + paintEvent
        // 避免 QStyleSheetStyle::renderRule 递归计算 minimumSizeHint 时 OOM
        QList<CAiDiffLinesWidget*> linesWidgets = findChildren<CAiDiffLinesWidget*>();
        for (CAiDiffLinesWidget* pLines : linesWidgets)
        {
            pLines->refreshColors();
            pLines->update();
        }

        updateStatus();
    }

    void CAiDiffWidget::updateStatus()
    {
        if (!m_pStatusLabel)
            return;

        r_int32 nTotal = m_diff.hunks().size();
        r_int32 nPending = m_diff.pendingCount();
        r_int32 nDecided = nTotal - nPending;

        if (nTotal == 0)
        {
            m_pStatusLabel->setText(QString());
        }
        else if (nPending == 0)
        {
            m_pStatusLabel->setText(
                QStringLiteral("全部 %1 个变更已决定").arg(nTotal));
        }
        else
        {
            m_pStatusLabel->setText(
                QStringLiteral("已决定 %1 / %2").arg(nDecided).arg(nTotal));
        }
    }
}
