#include "CAiMarkdownWidget.h"
#include <utils/Func/commonFunc.h>
#include <UiResource/CThemeManager.h>
#include <QtGui/qpainter.h>
#include <QtGui/qfontmetrics.h>
#include <QtGui/qtextlayout.h>
#include <QtGui/qtextoption.h>
#include <QtCore/qregularexpression.h>
#include <QtWidgets/qmenu.h>
#include <QtGui/qguiapplication.h>
#include <QtGui/qclipboard.h>
#include <QtCore/qset.h>
#include <QtGui/qguiapplication.h>
#include <QtGui/qevent.h>
#include <QtGui/qkeysequence.h>
#include <QtCore/qtimer.h>

using tku::safeDeletePtr;

namespace tkb
{
    // ── Markdown 渲染配色常量 ──
    static const QColor CLR_CODE_BG(245, 248, 250);
    static const QColor CLR_LINK("#2563EB");
    static const QColor CLR_SELECTION_HIGHLIGHT(180, 200, 255, 100);

    // ── 布局度量常量 (R3 magic numbers) ──
    static const r_int32 MIN_LAYOUT_WIDTH     = 100;
    static const r_int32 DEFAULT_LAYOUT_WIDTH = 300;
    static const int     HEADING_SIZES[]      = {16, 15, 14, 13, 13, 13};
    static const r_int32 CODE_BLOCK_TOP_PAD   = 24;
    static const r_int32 CODE_BLOCK_BOTTOM_PAD = 14;
    static const r_int32 TABLE_ROW_SPACING    = 8;
    static const r_int32 TABLE_BOTTOM_PAD     = 10;

    static QColor s_clrText;
    static QColor s_clrDetail;
    static QColor s_clrPrimary;
    static QColor s_clrCodeBg;
    static QColor s_clrBorder;
    static QColor s_clrCodeBgDarker;   // 缓存 s_clrCodeBg.darker(105)
    static QColor s_clrCodeBgDarker2;  // 缓存 s_clrCodeBg.darker(110)

    // 缓存常用字体（避免每个 block 反复构造 QFont/QFontMetrics）
    static QFont s_fontBody;       // 13px 正文
    static QFont s_fontCode;       // 13px Consolas 代码
    static QFont s_fontHeader;     // 12px bold 代码块标题
    static QFont s_fontCopy;       // 11px 复制按钮
    static QFontMetrics* s_fmBody = nullptr;
    static QFontMetrics* s_fmCode = nullptr;

    static void ensureFonts(const QFont& baseFont)
    {
        static QString sPrevFamily;
        if (s_fontBody.pixelSize() == 13 && sPrevFamily == baseFont.family())
            return;
        s_fontBody = baseFont;  s_fontBody.setPixelSize(13);
        s_fontCode = baseFont;  s_fontCode.setFamily("Consolas");  s_fontCode.setPixelSize(13);
        s_fontHeader = baseFont; s_fontHeader.setPixelSize(12); s_fontHeader.setBold(true);
        s_fontCopy = baseFont;  s_fontCopy.setPixelSize(11);
        safeDeletePtr(s_fmBody);  s_fmBody = new QFontMetrics(s_fontBody);
        safeDeletePtr(s_fmCode);  s_fmCode = new QFontMetrics(s_fontCode);
        sPrevFamily = baseFont.family();
    }

    // ===== Syntax highlighting (highlight.js-style regex tokenizer) =====

    struct CodeToken { QString text; QColor color; };

    struct LangSyntax {
        QSet<QString> keywords, controls, types, builtins, literals;
        QString commentLine;
        bool hasBlockComment = false, hasPreproc = false, hasDecorator = false;
        bool caseInsensitive = false;
    };

    static const LangSyntax& getLangSyntax(const QString& lang)
    {
        static LangSyntax defPython, defCpp, defJs, defGo, defRust, defSql, defBash, defJson, defDefault;
        static bool bInit = false;
        if (!bInit)
        {
            // ---- Python ----
            defPython.keywords = {"def","class","import","from","as","global","nonlocal",
                "lambda","yield","pass","del","assert","with","async","await"};
            defPython.controls = {"if","elif","else","for","while","return","break",
                "continue","raise","try","except","finally","match","case"};
            defPython.types = {"int","float","str","bool","list","dict","set","tuple",
                "bytes","bytearray","complex","frozenset","object","type"};
            defPython.builtins = {"print","len","range","super","isinstance","issubclass",
                "id","dir","getattr","setattr","hasattr","delattr","callable","repr",
                "format","input","open","iter","next","enumerate","zip","map","filter",
                "sorted","reversed","sum","min","max","abs","round","pow","divmod",
                "all","any","help","vars","globals","locals","property","staticmethod",
                "classmethod"};
            defPython.literals = {"None","True","False","self","cls"};
            defPython.commentLine = "#";
            defPython.hasDecorator = true;

            // ---- C / C++ ----
            defCpp.keywords = {"const","static","auto","struct","class","enum","union",
                "namespace","using","template","typename","public","private","protected",
                "virtual","override","final","inline","extern","typedef","constexpr",
                "mutable","explicit","friend","operator","new","delete","noexcept",
                "sizeof","alignof","alignas","decltype","register","volatile",
                "thread_local","co_await","co_return","co_yield"};
            defCpp.controls = {"if","else","for","while","do","switch","case","default",
                "break","continue","goto","return","throw","try","catch"};
            defCpp.types = {"void","int","float","double","char","bool","short","long",
                "unsigned","signed","size_t","ptrdiff_t","int8_t","int16_t","int32_t",
                "int64_t","uint8_t","uint16_t","uint32_t","uint64_t","std","string",
                "wstring","vector","map","set","unordered_map","unordered_set","list",
                "deque","array","shared_ptr","unique_ptr","weak_ptr","function",
                "optional","variant","tuple","pair","thread","mutex","atomic","FILE",
                "QString","QList","QVector","QMap","QSet","QHash","QObject","QWidget",
                "QPainter","QFont","QColor","QRect","QSize"};
            defCpp.builtins = {"printf","scanf","malloc","free","calloc","realloc",
                "memcpy","memset","strcpy","strlen","strcmp","strcat","fopen","fclose",
                "fread","fwrite","fprintf","fscanf","feof","fgets","fputs","puts",
                "exit","abort","assert","qDebug","qWarning","qCritical","qInfo",
                "qFatal","emit","signals","slots"};
            defCpp.literals = {"true","false","nullptr","NULL","this"};
            defCpp.commentLine = "//";
            defCpp.hasBlockComment = true;
            defCpp.hasPreproc = true;

            // ---- JavaScript / TypeScript ----
            defJs.keywords = {"var","let","const","function","class","extends","super",
                "import","export","from","as","async","await","yield","static","get",
                "set","new","delete","typeof","instanceof","void","in","of"};
            defJs.controls = {"if","else","for","while","do","switch","case","break",
                "continue","default","try","catch","finally","throw","return"};
            defJs.types = {"undefined","symbol","bigint","number","string","boolean",
                "Array","Map","Set","WeakMap","WeakSet","Promise","Date","RegExp",
                "Error","TypeError","RangeError","SyntaxError","Object","Function",
                "Symbol","Reflect","Proxy"};
            defJs.builtins = {"console","Math","JSON","parseInt","parseFloat","isNaN",
                "isFinite","encodeURIComponent","decodeURIComponent","setTimeout",
                "setInterval","clearTimeout","clearInterval","fetch","require",
                "module","exports","process","Buffer","global","window","document"};
            defJs.literals = {"true","false","null","undefined","this","NaN","Infinity"};
            defJs.commentLine = "//";
            defJs.hasBlockComment = true;

            // ---- Go ----
            defGo.keywords = {"func","var","const","type","struct","interface","package",
                "import","map","chan","select","defer","go","range"};
            defGo.controls = {"if","else","for","switch","case","default","break",
                "continue","return","fallthrough"};
            defGo.types = {"int","int8","int16","int32","int64","uint","uint8","uint16",
                "uint32","uint64","float32","float64","complex64","complex128","byte",
                "rune","string","bool","error","uintptr","any","comparable"};
            defGo.builtins = {"make","new","len","cap","append","copy","panic","recover",
                "print","println","close","delete","complex","real","imag","min","max",
                "clear"};
            defGo.literals = {"true","false","nil","iota"};
            defGo.commentLine = "//";
            defGo.hasBlockComment = true;

            // ---- Rust ----
            defRust.keywords = {"fn","let","mut","const","static","struct","enum",
                "trait","impl","pub","use","mod","type","where","async","await",
                "unsafe","extern","crate","super","self","Self","as","in","ref","move",
                "box","dyn"};
            defRust.controls = {"if","else","for","while","loop","match","return",
                "break","continue"};
            defRust.types = {"i8","i16","i32","i64","i128","isize","u8","u16","u32",
                "u64","u128","usize","f32","f64","bool","char","str","String","Vec",
                "HashMap","HashSet","BTreeMap","BTreeSet","Option","Result","Box","Rc",
                "Arc","RefCell","Mutex","RwLock","Cow"};
            defRust.builtins = {"println","print","format","vec","dbg","assert",
                "assert_eq","assert_ne","todo","unimplemented","panic","write",
                "writeln"};
            defRust.literals = {"true","false","None","Some","Ok","Err"};
            defRust.commentLine = "//";
            defRust.hasBlockComment = true;

            // ---- SQL ----
            defSql.keywords = {"select","from","where","insert","into","values",
                "update","set","delete","create","table","drop","alter","index",
                "view","join","inner","outer","left","right","full","cross","on",
                "group","by","order","having","asc","desc","limit","offset","distinct",
                "union","all","as","primary","key","foreign","references","unique",
                "constraint","check","begin","commit","rollback","trigger","procedure",
                "function","returns","language","cascade","temporary","column","add",
                "rename","modify"};
            defSql.controls = {"if","else","case","when","then","end","while","loop","for"};
            defSql.types = {"int","integer","varchar","char","text","float","double",
                "decimal","numeric","boolean","date","time","timestamp","datetime",
                "blob","json","serial","bigint","smallint","real"};
            defSql.builtins = {"count","sum","avg","max","min","now","current_date",
                "current_time","current_timestamp","coalesce","nullif","cast","convert",
                "concat","length","substring","trim","upper","lower","replace","round",
                "abs","extract"};
            defSql.literals = {"null","true","false"};
            defSql.commentLine = "--";
            defSql.hasBlockComment = true;
            defSql.caseInsensitive = true;

            // ---- Bash / Shell ----
            defBash.keywords = {"if","then","else","elif","fi","for","do","done",
                "while","until","case","esac","function","return","break","continue",
                "exit","local","export","source","alias","unalias","in"};
            defBash.controls = {"if","then","else","elif","fi","for","do","done",
                "while","until","case","esac","return","break","continue","exit"};
            defBash.builtins = {"echo","printf","read","cd","pwd","ls","cat","grep",
                "sed","awk","find","mkdir","rmdir","rm","cp","mv","touch","chmod",
                "chown","ps","kill","sleep","wait","jobs","bg","fg","nohup","time",
                "date","whoami","hostname","test","set","unset","shift","eval","exec",
                "trap"};
            defBash.literals = {"true","false"};
            defBash.commentLine = "#";

            // ---- JSON ----
            defJson.literals = {"true","false","null"};
            defJson.commentLine = "";

            // ---- Default (falls back to C/C++) ----
            defDefault = defCpp;
            bInit = true;
        }

        if (lang == "python" || lang == "py") return defPython;
        if (lang == "cpp" || lang == "c++" || lang == "c" || lang == "h" ||
            lang == "hpp" || lang == "cc" || lang == "cxx") return defCpp;
        if (lang == "javascript" || lang == "js" || lang == "jsx" ||
            lang == "typescript" || lang == "ts" || lang == "tsx") return defJs;
        if (lang == "go" || lang == "golang") return defGo;
        if (lang == "rust" || lang == "rs") return defRust;
        if (lang == "sql" || lang == "mysql" || lang == "postgres" ||
            lang == "postgresql") return defSql;
        if (lang == "bash" || lang == "sh" || lang == "shell" || lang == "zsh")
            return defBash;
        if (lang == "json") return defJson;
        return defDefault;
    }

    static QList<CodeToken> tokenizeCodeLine(const QString& line,
        const LangSyntax& syntax, bool& bInBlockComment, const QColor& clrDefault)
    {
        QList<CodeToken> tokens;

        // GitHub Light inspired palette — 高对比度，浅色背景下清晰可读
        static const QColor clrKeyword("#D73A49"), clrControl("#D73A49"),
            clrType("#6F42C1"), clrFunc("#6F42C1"), clrString("#032F62"),
            clrComment("#6A737D"), clrNumber("#005CC5"), clrMacro("#D73A49"),
            clrDecorator("#6F42C1");

        // Regex patterns (compiled once on first call)
        static const QRegularExpression
            reBlockSame("/\\*.*?\\*/"),
            reBlockStart("/\\*.*"),
            reBlockEnd(".*?\\*/"),
            reDString("\"(?:[^\"\\\\]|\\\\.)*\""),
            reSString("'(?:[^'\\\\]|\\\\.)*'"),
            reBacktick("`(?:[^`\\\\]|\\\\.)*`"),
            reHex("0[xX][0-9a-fA-F]+"),
            reBin("0[bB][01]+"),
            reDec("\\d+\\.?\\d*([eE][+-]?\\d+)?[fFuUlL]*"),
            reIdent("[a-zA-Z_]\\w*"),
            rePreproc("#[a-zA-Z_]+");

        int pos = 0;
        int len = line.size();

        // Helper: try to match a regex anchored at current pos
        std::function<QRegularExpressionMatch(const QRegularExpression&)> matchAt = [&](const QRegularExpression& re) -> QRegularExpressionMatch {
            QRegularExpressionMatch m = re.match(line, pos);
            if (m.hasMatch() && m.capturedStart() == pos)
                return m;
            return QRegularExpressionMatch();
        };

        while (pos < len)
        {
            // --- Block comment continuation (multi-line) ---
            if (bInBlockComment)
            {
                QRegularExpressionMatch m = reBlockEnd.match(line, pos);
                if (m.hasMatch() && m.capturedStart() == pos)
                {
                    tokens.append({m.captured(), clrComment});
                    pos = m.capturedEnd();
                    bInBlockComment = false;
                }
                else
                {
                    tokens.append({line.mid(pos), clrComment});
                    pos = len;
                }
                continue;
            }

            // --- Block comment (single-line: /* ... */) ---
            {
                QRegularExpressionMatch m = matchAt(reBlockSame);
                if (m.hasMatch())
                {
                    tokens.append({m.captured(), clrComment});
                    pos = m.capturedEnd();
                    continue;
                }
            }

            // --- Block comment start (multi-line: /* ... to next line) ---
            if (syntax.hasBlockComment)
            {
                QRegularExpressionMatch m = matchAt(reBlockStart);
                if (m.hasMatch())
                {
                    tokens.append({m.captured(), clrComment});
                    pos = m.capturedEnd();
                    bInBlockComment = true;
                    continue;
                }
            }

            // --- Line comment (//, #, --) ---
            if (!syntax.commentLine.isEmpty())
            {
                const QString& cl = syntax.commentLine;
                if (pos + cl.size() <= len && line.mid(pos, cl.size()) == cl)
                {
                    tokens.append({line.mid(pos), clrComment});
                    pos = len;
                    continue;
                }
            }

            // --- Preprocessor directive (C/C++: #include, #define, ...) ---
            if (syntax.hasPreproc && line[pos] == '#')
            {
                QRegularExpressionMatch m = matchAt(rePreproc);
                if (m.hasMatch())
                {
                    tokens.append({m.captured(), clrMacro});
                    pos = m.capturedEnd();
                    // Special: #include <header.h> — color <...> as string
                    int next = pos;
                    while (next < len && line[next].isSpace()) next++;
                    if (next < len && line[next] == '<')
                    {
                        int end = line.indexOf('>', next);
                        if (end > 0)
                        {
                            if (next > pos)
                                tokens.append({line.mid(pos, next - pos), clrDefault});
                            tokens.append({line.mid(next, end - next + 1), clrString});
                            pos = end + 1;
                        }
                    }
                    continue;
                }
                tokens.append({"#", clrMacro});
                pos++;
                continue;
            }

            // --- Decorator (Python: @decorator) ---
            if (syntax.hasDecorator && line[pos] == '@')
            {
                QRegularExpressionMatch m = reIdent.match(line, pos + 1);
                if (m.hasMatch() && m.capturedStart() == pos + 1)
                {
                    tokens.append({"@" + m.captured(), clrDecorator});
                    pos = m.capturedEnd();
                    continue;
                }
                tokens.append({"@", clrDecorator});
                pos++;
                continue;
            }

            // --- Strings ("...", '...', `...`) ---
            if (line[pos] == '"')
            {
                QRegularExpressionMatch m = matchAt(reDString);
                if (m.hasMatch())
                {
                    tokens.append({m.captured(), clrString});
                    pos = m.capturedEnd();
                    continue;
                }
            }
            if (line[pos] == '\'')
            {
                QRegularExpressionMatch m = matchAt(reSString);
                if (m.hasMatch())
                {
                    tokens.append({m.captured(), clrString});
                    pos = m.capturedEnd();
                    continue;
                }
            }
            if (line[pos] == '`')
            {
                QRegularExpressionMatch m = matchAt(reBacktick);
                if (m.hasMatch())
                {
                    tokens.append({m.captured(), clrString});
                    pos = m.capturedEnd();
                    continue;
                }
            }

            // --- Numbers (hex 0x, binary 0b, decimal/float with suffix) ---
            if (line[pos].isDigit())
            {
                QRegularExpressionMatch m = matchAt(reHex);
                if (m.hasMatch()) { tokens.append({m.captured(), clrNumber}); pos = m.capturedEnd(); continue; }
                m = matchAt(reBin);
                if (m.hasMatch()) { tokens.append({m.captured(), clrNumber}); pos = m.capturedEnd(); continue; }
                m = matchAt(reDec);
                if (m.hasMatch()) { tokens.append({m.captured(), clrNumber}); pos = m.capturedEnd(); continue; }
            }

            // --- Identifier / keyword / function ---
            if (line[pos].isLetter() || line[pos] == '_')
            {
                QRegularExpressionMatch m = matchAt(reIdent);
                if (m.hasMatch())
                {
                    QString word = m.captured();
                    int endPos = m.capturedEnd();

                    // Python string prefix (f, r, b, u, fr, rf, br, rb)
                    if (endPos < len && (line[endPos] == '"' || line[endPos] == '\''))
                    {
                        QString lower = word.toLower();
                        if (lower == "f" || lower == "r" || lower == "b" || lower == "u" ||
                            lower == "fr" || lower == "rf" || lower == "br" || lower == "rb")
                        {
                            if (line[endPos] == '"')
                            {
                                QRegularExpressionMatch sm = reDString.match(line, endPos);
                                if (sm.hasMatch() && sm.capturedStart() == endPos)
                                {
                                    tokens.append({word + sm.captured(), clrString});
                                    pos = sm.capturedEnd();
                                    continue;
                                }
                            }
                            else
                            {
                                QRegularExpressionMatch sm = reSString.match(line, endPos);
                                if (sm.hasMatch() && sm.capturedStart() == endPos)
                                {
                                    tokens.append({word + sm.captured(), clrString});
                                    pos = sm.capturedEnd();
                                    continue;
                                }
                            }
                        }
                    }

                    // Function call detection (next non-space char is '(')
                    bool isFunc = false;
                    int next = endPos;
                    while (next < len && line[next].isSpace()) next++;
                    if (next < len && line[next] == '(')
                        isFunc = true;

                    // Classify identifier against language keyword sets
                    QString key = syntax.caseInsensitive ? word.toLower() : word;
                    QColor color = clrDefault;
                    if (syntax.literals.contains(key))
                        color = clrKeyword;
                    else if (syntax.controls.contains(key))
                        color = clrControl;
                    else if (syntax.keywords.contains(key))
                        color = clrKeyword;
                    else if (syntax.types.contains(key))
                        color = clrType;
                    else if (syntax.builtins.contains(key))
                        color = clrType;
                    else if (isFunc)
                        color = clrFunc;

                    tokens.append({word, color});
                    pos = endPos;
                    continue;
                }
            }

            // --- Default: single character ---
            tokens.append({QString(line[pos]), clrDefault});
            pos++;
        }

        return tokens;
    }

    CAiMarkdownWidget::CAiMarkdownWidget(QWidget* pParent)
        : CWidget("ai_markdown", pParent)
        , m_nContentHeight(0)
    {
        setAttribute(Qt::WA_StyledBackground, false);
        s_clrText     = TK_CLR(CLR_TXT_Normal);
        s_clrDetail   = TK_CLR(CLR_TXT_DetailsNormal);
        s_clrPrimary  = TK_CLR(CLR_PrimaryNormal);
        s_clrCodeBg   = CLR_CODE_BG;
        s_clrCodeBgDarker  = s_clrCodeBg.darker(105);
        s_clrCodeBgDarker2 = s_clrCodeBg.darker(110);
        s_clrBorder   = TK_CLR(CLR_BasicBorder);
        ensureFonts(font());
        setMinimumHeight(20);
        setMouseTracking(true);
        setFocusPolicy(Qt::StrongFocus);
        setAttribute(Qt::WA_OpaquePaintEvent, false);  // 透明背景，避免滚动闪烁
    }

    void CAiMarkdownWidget::contextMenuEvent(QContextMenuEvent* e)
    {
        QMenu menu(this);
        QPoint pt = e->pos();

        // 优先检查是否有选中文本 (跨行选择时先提供"复制选中")
        QString qsSel = selectedText();
        if (!qsSel.isEmpty())
        {
            QAction* pCopySel = menu.addAction(QStringLiteral("复制选中"));
            menu.addSeparator();
            QAction* pCopyAll = menu.addAction(QStringLiteral("复制全部"));
            QAction* pRet = menu.exec(e->globalPos());
            if (pRet == pCopySel)
                QGuiApplication::clipboard()->setText(qsSel);
            else if (pRet == pCopyAll)
                QGuiApplication::clipboard()->setText(m_qsText);
            return;
        }

        // 无选中时, 按右键所在 block 提供上下文相关复制
        int nBlk = blockAtY(pt.y());
        if (nBlk >= 0 && nBlk < m_blocks.size())
        {
            const Block& blk = m_blocks[nBlk];
            if (blk.type == Block::CodeBlock)
            {
                QAction* pCopyCode = menu.addAction(QStringLiteral("复制此代码"));
                QAction* pRet = menu.exec(e->globalPos());
                if (pRet == pCopyCode)
                    QGuiApplication::clipboard()->setText(blk.text);
                return;
            }
            if (blk.type == Block::Paragraph || blk.type == Block::ListItem)
            {
                QAction* pCopyPara = menu.addAction(QStringLiteral("复制此段落"));
                QAction* pRet = menu.exec(e->globalPos());
                if (pRet == pCopyPara)
                    QGuiApplication::clipboard()->setText(blk.text);
                return;
            }
        }

        // 无选中且不在特殊 block 上: 复制全部
        QAction* pCopy = menu.addAction(QStringLiteral("复制全部"));
        QAction* pRet = menu.exec(e->globalPos());
        if (pRet == pCopy)
            QGuiApplication::clipboard()->setText(m_qsText);
    }

    void CAiMarkdownWidget::setMarkdown(const QString& qsText, int nForcedWidth)
    {
        m_qsText = qsText;
        m_bHeightLocked = false;
        if (nForcedWidth > 0)
            m_nForcedWidth = nForcedWidth;
        parse();
        // 构造阶段 width()==0，用 forcedWidth 算高度，确保 setFixedHeight 立即生效
        int nW = nForcedWidth > 0 ? nForcedWidth : (width() > 0 ? width() : m_nForcedWidth);
        layoutBlocks(nW);
        updateGeometry();
        update();
    }

    void CAiMarkdownWidget::appendText(const QString& qsChunk)
    {
        m_qsText += qsChunk;
        m_bHeightLocked = false;
        parse();
        layoutBlocks();
        m_bHeightLocked = true;
        updateGeometry();
        update();
    }

    void CAiMarkdownWidget::parse()
    {
        m_blocks.clear();
        QStringList lines = m_qsText.split('\n');
        int i = 0;

        while (i < lines.size())
        {
            const QString& line = lines[i].trimmed();

            // 代码块
            if (line.startsWith("```"))
            {
                Block blk;
                blk.type = Block::CodeBlock;
                blk.lang = line.mid(3).trimmed(); // language hint (not rendered as code)
                blk.text.clear();
                i++;
                while (i < lines.size() && !lines[i].trimmed().startsWith("```"))
                {
                    if (!blk.text.isEmpty())
                        blk.text += '\n';
                    blk.text += lines[i];
                    i++;
                }
                if (i < lines.size()) i++; // skip closing ```
                m_blocks.append(blk);
                continue;
            }

            // 表格（|表头|表头| 格式，第二行是分隔行）
            if (line.contains('|') && i + 1 < lines.size() &&
                lines[i + 1].contains('|') && lines[i + 1].contains('-'))
            {
                Block blk;
                blk.type = Block::Table;
                blk.tableRows.append(line);
                i++;
                // skip separator line
                blk.tableRows.append(lines[i]);
                i++;
                // collect table rows
                while (i < lines.size() && lines[i].contains('|') && !lines[i].trimmed().isEmpty())
                {
                    blk.tableRows.append(lines[i]);
                    i++;
                }
                m_blocks.append(blk);
                continue;
            }

            // 标题
            if (line.startsWith('#'))
            {
                int nLevel = 0;
                while (nLevel < line.size() && line[nLevel] == '#') nLevel++;
                if (nLevel <= 6 && nLevel < line.size() && line[nLevel] == ' ')
                {
                    Block blk;
                    blk.type = Block::Heading;
                    blk.level = nLevel;
                    blk.text = line.mid(nLevel + 1).trimmed();
                    m_blocks.append(blk);
                    i++;
                    continue;
                }
            }

            // 水平线
            if (line == "---" || line == "***" || line == "___")
            {
                Block blk;
                blk.type = Block::HRule;
                m_blocks.append(blk);
                i++;
                continue;
            }

            // 列表项
            if (line.startsWith("- ") || line.startsWith("* ") ||
                (line.size() > 2 && line[0].isDigit() && line[1] == '.'))
            {
                Block blk;
                blk.type = Block::ListItem;
                blk.text = line.mid(line.indexOf(' ') + 1).trimmed();
                m_blocks.append(blk);
                i++;
                continue;
            }

            // 普通段落（合并连续非空行）
            if (!line.isEmpty())
            {
                Block blk;
                blk.type = Block::Paragraph;
                blk.text = line;
                i++;
                while (i < lines.size() && !lines[i].trimmed().isEmpty() &&
                       !lines[i].trimmed().startsWith('#') &&
                       !lines[i].trimmed().startsWith("```") &&
                       !lines[i].trimmed().startsWith("- ") &&
                       !lines[i].trimmed().startsWith("* ") &&
                       !(lines[i].trimmed().size() > 2 && lines[i].trimmed()[0].isDigit() && lines[i].trimmed()[1] == '.') &&
                       !(lines[i].trimmed().contains('|') && i + 1 < lines.size() &&
                         lines[i + 1].contains('|') && lines[i + 1].contains('-')))
                {
                    blk.text += ' ' + lines[i].trimmed();
                    i++;
                }
                m_blocks.append(blk);
                continue;
            }

            i++; // skip empty line
        }
    }

    void CAiMarkdownWidget::layoutBlocks(int nForcedWidth)
    {
        if (m_bInLayout) return;
        if (nForcedWidth > 0)
            m_nForcedWidth = nForcedWidth;
        int nW = (nForcedWidth > 0 ? nForcedWidth : width()) - 16;
        if (nW < MIN_LAYOUT_WIDTH)
        {
            // 宽度无效时，用默认值兜底，确保高度始终被计算
            nW = DEFAULT_LAYOUT_WIDTH;
        }
        m_bInLayout = true;
        ensureFonts(font());

        int nY = 4;

        for (int idx = 0; idx < m_blocks.size(); ++idx)
        {
            Block& blk = m_blocks[idx];
            blk.y = nY;
            int nH = 0;

            switch (blk.type)
            {
            case Block::Heading:
            {
                QFont f = font();
                f.setBold(true);
                f.setPixelSize(HEADING_SIZES[blk.level - 1]);
                QFontMetrics fm(f);
                // drawInline 使用 nW-8 的实际绘制宽度, 布局也用相同宽度避免行数不一致
                QRect rect = fm.boundingRect(0, 0, nW - 8, 0, Qt::TextWordWrap, blk.text);
                // 向上取整避免少算行数; drawInline 每换一行步进 lineSpacing()+4
                int nLS = fm.lineSpacing();
                int nLines = qMax(1, (rect.height() + nLS - 1) / nLS);
                nH = rect.height() + (nLines - 1) * 4 + 20;
                break;
            }
            case Block::CodeBlock:
            {
                QStringList codeLines = blk.text.split('\n');
                nH = CODE_BLOCK_TOP_PAD + codeLines.size() * s_fmCode->lineSpacing() + CODE_BLOCK_BOTTOM_PAD;
                break;
            }
            case Block::Table:
            {
                int nRows = blk.tableRows.size() - 1;
                nH = nRows * (s_fmBody->lineSpacing() + TABLE_ROW_SPACING) + TABLE_BOTTOM_PAD;
                break;
            }
            case Block::Paragraph:
            {
                QRect rect = s_fmBody->boundingRect(0, 0, nW - 26, 0, Qt::TextWordWrap, blk.text);
                // 向上取整避免少算行数; drawInline 每换一行步进 lineSpacing()+4
                int nLS = s_fmBody->lineSpacing();
                int nLines = qMax(1, (rect.height() + nLS - 1) / nLS);
                nH = rect.height() + (nLines - 1) * 4 + 22;
                break;
            }
            case Block::ListItem:
            {
                QRect rect = s_fmBody->boundingRect(0, 0, nW - 20, 0, Qt::TextWordWrap, blk.text);
                // 向上取整避免少算行数; drawInline 每换一行步进 lineSpacing()+4
                int nLS = s_fmBody->lineSpacing();
                int nLines = qMax(1, (rect.height() + nLS - 1) / nLS);
                nH = rect.height() + (nLines - 1) * 4 + 14;
                break;
            }
            case Block::HRule:
                nH = 12;
                break;
            }

            blk.height = nH;
            // 下一段如果是标题，额外加间距（放在块外，不影响背景高度）
            int nExtraSpace = 0;
            if (idx + 1 < m_blocks.size() && m_blocks[idx + 1].type == Block::Heading
                && (blk.type == Block::Paragraph || blk.type == Block::CodeBlock))
                nExtraSpace = 12;
            nY += nH + nExtraSpace;
        }

        m_nContentHeight = nY + 4;
        setFixedHeight(m_nContentHeight);
        m_bHeightLocked = true;
        emit heightChanged(m_nContentHeight);

        m_bInLayout = false;
    }

    void CAiMarkdownWidget::resizeEvent(QResizeEvent* e)
    {
        CWidget::resizeEvent(e);
        // 宽度变化时必须重新计算高度, 即使已锁定
        // 否则布局稳定后宽度变化导致换行数不同, 高度不匹配会裁剪文字
        bool bWidthChanged = (e->oldSize().width() != e->size().width());
        if (!m_bHeightLocked || bWidthChanged)
        {
            if (m_nForcedWidth > 0)
                layoutBlocks(m_nForcedWidth);
            else if (width() > 0)
                layoutBlocks(width());
        }
    }

    QSize CAiMarkdownWidget::sizeHint() const
    {
        // 布局系统通过 sizeHint 决定高度，不重写则返回无效值导致高度异常
        return QSize(-1, m_nContentHeight > 0 ? m_nContentHeight : 20);
    }

    QList<CAiMarkdownWidget::InlineSpan> CAiMarkdownWidget::parseInline(const QString& qsText)
    {
        // 沪深京A股代码正则：6位数字，可选 .SH/.SZ/.BJ 市场后缀
        static const QRegularExpression reStock(
            "\\b(60|68|00|30|83|87|88|43|92)\\d{4}(?:\\.(SH|SZ|BJ|sh|sz|bj))?\\b");

        QList<InlineSpan> spans;
        int i = 0;
        while (i < qsText.size())
        {
            // **bold**
            if (i + 1 < qsText.size() && qsText[i] == '*' && qsText[i+1] == '*')
            {
                int nEnd = qsText.indexOf("**", i + 2);
                if (nEnd > 0)
                {
                    InlineSpan s;
                    s.text = qsText.mid(i + 2, nEnd - i - 2);
                    s.bold = true;
                    spans.append(s);
                    i = nEnd + 2;
                    continue;
                }
            }
            // `code`
            if (qsText[i] == '`')
            {
                int nEnd = qsText.indexOf('`', i + 1);
                if (nEnd > 0)
                {
                    InlineSpan s;
                    s.text = qsText.mid(i + 1, nEnd - i - 1);
                    s.code = true;
                    spans.append(s);
                    i = nEnd + 1;
                    continue;
                }
            }
            // *italic*
            if (qsText[i] == '*')
            {
                int nEnd = qsText.indexOf('*', i + 1);
                if (nEnd > 0)
                {
                    InlineSpan s;
                    s.text = qsText.mid(i + 1, nEnd - i - 1);
                    s.italic = true;
                    spans.append(s);
                    i = nEnd + 1;
                    continue;
                }
            }
            // 普通文本到下一个标记
            int j = i;
            while (j < qsText.size() && qsText[j] != '*' && qsText[j] != '`')
                j++;
            if (j > i)
            {
                QString qsPlain = qsText.mid(i, j - i);
                // 在普通文本中检测股票代码
                QRegularExpressionMatchIterator it = reStock.globalMatch(qsPlain);
                int nLastEnd = 0;
                while (it.hasNext())
                {
                    QRegularExpressionMatch m = it.next();
                    int nMatchStart = m.capturedStart();
                    int nMatchEnd = m.capturedEnd();
                    // 前面的普通文本
                    if (nMatchStart > nLastEnd)
                    {
                        InlineSpan s;
                        s.text = qsPlain.mid(nLastEnd, nMatchStart - nLastEnd);
                        spans.append(s);
                    }
                    // 股票代码 span
                    InlineSpan s;
                    s.text = m.captured();
                    s.stock = true;
                    s.stockCode = m.captured();
                    spans.append(s);
                    nLastEnd = nMatchEnd;
                }
                if (nLastEnd == 0)
                {
                    // 没有股票代码，整段作为普通文本
                    InlineSpan s;
                    s.text = qsPlain;
                    spans.append(s);
                }
                else if (nLastEnd < qsPlain.size())
                {
                    // 尾部的普通文本
                    InlineSpan s;
                    s.text = qsPlain.mid(nLastEnd);
                    spans.append(s);
                }
                i = j;
            }
            else
            {
                InlineSpan s;
                s.text = QString(qsText[i]);
                spans.append(s);
                i++;
            }
        }

        // 第二遍：对 bold/italic 段也检测股票代码（code 段跳过）
        QList<InlineSpan> vFinal;
        for (const InlineSpan& span : spans)
        {
            if (span.code || span.stock)
            {
                vFinal.append(span);
                continue;
            }
            QRegularExpressionMatchIterator it = reStock.globalMatch(span.text);
            int nLastEnd = 0;
            bool bFound = false;
            while (it.hasNext())
            {
                bFound = true;
                QRegularExpressionMatch m = it.next();
                int nMatchStart = m.capturedStart();
                int nMatchEnd = m.capturedEnd();
                if (nMatchStart > nLastEnd)
                {
                    InlineSpan s;
                    s.text = span.text.mid(nLastEnd, nMatchStart - nLastEnd);
                    s.bold = span.bold;
                    s.italic = span.italic;
                    vFinal.append(s);
                }
                InlineSpan s;
                s.text = m.captured();
                s.stockCode = m.captured();
                s.stock = true;
                s.bold = span.bold;
                s.italic = span.italic;
                vFinal.append(s);
                nLastEnd = nMatchEnd;
            }
            if (!bFound)
                vFinal.append(span);
            else if (nLastEnd < span.text.size())
            {
                InlineSpan s;
                s.text = span.text.mid(nLastEnd);
                s.bold = span.bold;
                s.italic = span.italic;
                vFinal.append(s);
            }
        }
        return vFinal;
    }

    int CAiMarkdownWidget::drawInline(QPainter& p, const QString& qsText, int x, int y,
        int nMaxWidth, const QFont& baseFont, const QColor& clrText, const QColor& clrCodeBg,
        QList<StockLinkInfo>* pStockLinks, int nFirstLineIndent,
        int* pEndX, int* pEndY)
    {
        QList<InlineSpan> spans = parseInline(qsText);
        int nCurX = x + nFirstLineIndent;
        QFontMetrics fmBase(baseFont);

        for (const InlineSpan& span : spans)
        {
            QFont f = baseFont;
            if (span.bold) f.setBold(true);
            if (span.italic) f.setItalic(true);
            if (span.code)
            {
                f.setFamily("Consolas");
                QFontMetrics fmCode(f);
                int nW = fmCode.horizontalAdvance(span.text) + 8;
                // Bug fix: wrap to next line if code span overflows
                if (nCurX + nW > x + nMaxWidth && nCurX > x)
                {
                    nCurX = x;
                    y += fmBase.lineSpacing() + 4;
                }
                QRect rectCode(nCurX, y - fmCode.ascent() - 1, nW, fmCode.height() + 2);
                p.fillRect(rectCode, clrCodeBg);
                p.setFont(f);
                p.setPen(clrText);
                p.drawText(nCurX + 4, y, span.text);
                nCurX += nW;
            }
            else if (span.stock)
            {
                QFont f = baseFont;
                if (span.bold) f.setBold(true);
                if (span.italic) f.setItalic(true);
                QFontMetrics fm(f);
                int nTextW = fm.horizontalAdvance(span.text);
                // 不够空间则换行
                if (nCurX + nTextW > x + nMaxWidth && nCurX > x)
                {
                    nCurX = x;
                    y += fmBase.lineSpacing() + 4;
                }
                // 蓝色链接样式
                QColor clrLink = CLR_LINK;
                p.setFont(f);
                p.setPen(clrLink);
                p.drawText(nCurX, y, span.text);
                // 记录可点击区域
                if (pStockLinks)
                {
                    StockLinkInfo info;
                    info.rect = QRect(nCurX, y - fm.ascent(), nTextW, fm.height());
                    info.code = span.stockCode;
                    pStockLinks->append(info);
                }
                nCurX += nTextW;
            }
            else
            {
                p.setFont(f);
                p.setPen(clrText);
                QFontMetrics fm(f);
                QString remaining = span.text;
                while (!remaining.isEmpty() && nCurX < x + nMaxWidth)
                {
                    // 二分查找最大可容纳字符数, 避免逐字符 O(N²) 测量
                    int nAvail = x + nMaxWidth - nCurX;
                    int nLo = 1, nHi = remaining.size(), nFit = 1;
                    while (nLo <= nHi)
                    {
                        int nMid = (nLo + nHi) / 2;
                        if (fm.horizontalAdvance(remaining.left(nMid)) <= nAvail)
                        {
                            nFit = nMid;
                            nLo = nMid + 1;
                        }
                        else
                            nHi = nMid - 1;
                    }
                    p.drawText(nCurX, y, remaining.left(nFit));
                    nCurX += fm.horizontalAdvance(remaining.left(nFit));
                    remaining = remaining.mid(nFit);
                    if (!remaining.isEmpty())
                    {
                        nCurX = x;
                        y += fmBase.lineSpacing() + 4;
                    }
                }
            }
        }
        if (pEndX) *pEndX = nCurX;
        if (pEndY) *pEndY = y;
        return y;
    }

    void CAiMarkdownWidget::paintBlock(QPainter& p, const Block& blk, int idx) const
    {
        int nX = 8;
        int nW = width() - 16;
        if (nW < 100)
            nW = 300;
        p.save();
        p.setRenderHint(QPainter::Antialiasing);

        switch (blk.type)
        {
        case Block::Heading:
        {
            QFont f = font();
            f.setBold(true);
            int nSizes[] = {16, 15, 14, 13, 13, 13};
            f.setPixelSize(nSizes[blk.level - 1]);

            // 绘制选中文本高亮
            if (m_nSelStartBlock >= 0 && m_nSelEndBlock >= 0)
            {
                int nStartBlk = qMin(m_nSelStartBlock, m_nSelEndBlock);
                int nEndBlk = qMax(m_nSelStartBlock, m_nSelEndBlock);
                if (idx >= nStartBlk && idx <= nEndBlk)
                {
                    int nSelStart = (idx == nStartBlk) ?
                        (nStartBlk == m_nSelStartBlock ? m_nSelStartChar : m_nSelEndChar) : 0;
                    int nSelEnd = (idx == nEndBlk) ?
                        (nEndBlk == m_nSelEndBlock ? m_nSelEndChar : m_nSelStartChar) :
                        blk.text.size();
                    if (nSelStart > nSelEnd) qSwap(nSelStart, nSelEnd);
                    if (nSelStart < nSelEnd)
                    {
                        QTextLayout layout(blk.text, f);
                        QTextOption opt;
                        opt.setWrapMode(QTextOption::WordWrap);
                        layout.setTextOption(opt);
                        layout.beginLayout();
                        forever {
                            QTextLine line = layout.createLine();
                            if (!line.isValid()) break;
                            line.setLineWidth(nW - 8);
                        }
                        layout.endLayout();
                        p.setPen(Qt::NoPen);
                        p.setBrush(CLR_SELECTION_HIGHLIGHT);
                        for (int li = 0; li < layout.lineCount(); ++li)
                        {
                            QTextLine line = layout.lineAt(li);
                            int lineStart = line.textStart();
                            int lineLen = line.textLength();
                            if (nSelStart >= lineStart + lineLen || nSelEnd <= lineStart)
                                continue;
                            int s = qMax(nSelStart, lineStart);
                            int e = qMin(nSelEnd, lineStart + lineLen);
                            qreal x1 = line.cursorToX(s);
                            qreal x2 = line.cursorToX(e);
                            qreal ly = blk.y + line.y();
                            p.drawRect(QRectF(nX + 4 + x1, ly, x2 - x1, line.height()));
                        }
                    }
                }
            }

            p.setFont(f);
            p.setPen(s_clrPrimary);
            // 使用 drawInline 渲染以支持股票代码点击检测
            QFontMetrics fmH(f);
            drawInline(p, blk.text, nX + 4, blk.y + fmH.ascent() + 2, nW - 8, f, s_clrPrimary, s_clrCodeBg, &m_stockLinks, 0, &m_nLastTextX, &m_nLastTextY);
            break;
        }
        case Block::CodeBlock:
        {
            int nCodeX = nX + 8;
            int nCodeW = nW - 16;

            QFont f = s_fontCode;
            p.setFont(f);
            QRect rectBg(nCodeX, blk.y, nCodeW, blk.height - 2);
            p.setPen(Qt::NoPen);
            p.setBrush(s_clrCodeBg);
            p.drawRoundedRect(rectBg, 4, 4);

            QRect rectHeader(nCodeX, blk.y, nCodeW, 24);
            p.setPen(Qt::NoPen);
            p.setBrush(s_clrCodeBgDarker);
            p.drawRoundedRect(rectHeader, 4, 4);
            // Cover bottom rounded corners so header blends into code area
            p.drawRect(QRect(nCodeX, blk.y + 12, nCodeW, 12));

            // Header separator line
            p.setPen(QPen(s_clrBorder, 1));
            p.drawLine(nCodeX, blk.y + 24, nCodeX + nCodeW, blk.y + 24);

            // Language label with code icon ( </>
            QFont fHeader = s_fontHeader;
            p.setFont(fHeader);
            p.setPen(s_clrDetail);
            QString qsLang = blk.lang;
            if (qsLang.isEmpty())
                qsLang = QStringLiteral("text");
            else
                qsLang[0] = qsLang[0].toUpper();
            // Draw </> icon before language name
            int nLabelX = nCodeX + 10;
            p.drawText(nLabelX, blk.y + 16, QStringLiteral("</>"));
            nLabelX += QFontMetrics(s_fontHeader).horizontalAdvance(QStringLiteral("</>")) + 6;
            p.setPen(s_clrText);
            p.drawText(nLabelX, blk.y + 16, qsLang);

            // Copy button on the right (icon + text)
            QRect rectCopy(nCodeX + nCodeW - 60, blk.y + 4, 52, 18);
            bool bCopyHovered = false;
            for (const CodeBlockCopyInfo& info : m_codeBlockCopies)
            {
                if (info.code == blk.text) { bCopyHovered = info.hovered; break; }
            }
            if (bCopyHovered)
            {
                p.setPen(Qt::NoPen);
                p.setBrush(s_clrBorder);
                p.drawRoundedRect(rectCopy, 3, 3);
            }
            // Draw copy icon (two small overlapping rects, proportional to 11px text)
            QColor clrIcon = bCopyHovered ? s_clrPrimary : s_clrDetail;
            p.setPen(QPen(clrIcon, 1));
            p.setBrush(Qt::NoBrush);
            int nIx = rectCopy.left() + 2;
            int nIy = rectCopy.top() + 4;
            p.drawRoundedRect(nIx + 3, nIy, 7, 9, 1.5, 1.5);
            p.drawRoundedRect(nIx, nIy + 2, 7, 9, 1.5, 1.5);
            // Draw "复制" text
            QFont fCopy = s_fontCopy;
            p.setFont(fCopy);
            p.setPen(clrIcon);
            p.drawText(rectCopy.adjusted(16, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft, QStringLiteral("复制"));
            m_codeBlockCopies.append({rectCopy, blk.text, bCopyHovered});

            // Code content (below header) — restore code font after header drawing
            const LangSyntax& syntax = getLangSyntax(blk.lang.toLower());
            bool bInBlockComment = false;
            p.setFont(f);
            int nLineY = blk.y + 24 + 6 + s_fmCode->ascent();
            QStringList codeLines = blk.text.split('\n');
            for (const QString& codeLine : codeLines)
            {
                QList<CodeToken> tokens = tokenizeCodeLine(codeLine, syntax, bInBlockComment, s_clrDetail);
                int nTextX = nCodeX + 8;
                for (const CodeToken& tok : tokens)
                {
                    p.setPen(tok.color);
                    p.drawText(nTextX, nLineY, tok.text);
                    nTextX += s_fmCode->horizontalAdvance(tok.text);
                }
                nLineY += s_fmCode->lineSpacing();
            }
            // 记录代码块末尾位置作为光标位置
            if (!codeLines.isEmpty())
            {
                m_nLastTextX = nCodeX + 8 + s_fmCode->horizontalAdvance(codeLines.last());
                m_nLastTextY = nLineY - s_fmCode->lineSpacing();
            }
            break;
        }
        case Block::Paragraph:
        {
            QFont f = s_fontBody;
            QFontMetrics fm(f);
            // 绘制选中文本高亮
            if (m_nSelStartBlock >= 0 && m_nSelEndBlock >= 0)
            {
                int nStartBlk = qMin(m_nSelStartBlock, m_nSelEndBlock);
                int nEndBlk = qMax(m_nSelStartBlock, m_nSelEndBlock);
                if (idx >= nStartBlk && idx <= nEndBlk)
                {
                    int nSelStart = (idx == nStartBlk) ?
                        (nStartBlk == m_nSelStartBlock ? m_nSelStartChar : m_nSelEndChar) : 0;
                    int nSelEnd = (idx == nEndBlk) ?
                        (nEndBlk == m_nSelEndBlock ? m_nSelEndChar : m_nSelStartChar) :
                        blk.text.size();
                    if (nSelStart > nSelEnd) qSwap(nSelStart, nSelEnd);
                    if (nSelStart < nSelEnd)
                    {
                        QTextLayout layout(blk.text, f);
                        QTextOption opt;
                        opt.setWrapMode(QTextOption::WordWrap);
                        layout.setTextOption(opt);
                        layout.beginLayout();
                        forever {
                            QTextLine line = layout.createLine();
                            if (!line.isValid()) break;
                            line.setLineWidth(nW - 26);
                        }
                        layout.endLayout();
                        p.setPen(Qt::NoPen);
                        p.setBrush(CLR_SELECTION_HIGHLIGHT);
                        for (int li = 0; li < layout.lineCount(); ++li)
                        {
                            QTextLine line = layout.lineAt(li);
                            int lineStart = line.textStart();
                            int lineLen = line.textLength();
                            if (nSelStart >= lineStart + lineLen || nSelEnd <= lineStart)
                                continue;
                            int s = qMax(nSelStart, lineStart);
                            int e = qMin(nSelEnd, lineStart + lineLen);
                            qreal x1 = line.cursorToX(s);
                            qreal x2 = line.cursorToX(e);
                            qreal y = blk.y + 4 + line.y();
                            p.drawRect(QRectF(nX + 26 + x1, y, x2 - x1, line.height()));
                        }
                    }
                }
            }
            drawInline(p, blk.text, nX, blk.y + fm.ascent() + 2, nW, f, s_clrText, s_clrCodeBg, &m_stockLinks, 26, &m_nLastTextX, &m_nLastTextY);
            break;
        }
        case Block::ListItem:
        {
            QFont f = s_fontBody;
            QFontMetrics fm(f);
            // 圆点
            p.setBrush(s_clrPrimary);
            p.setPen(Qt::NoPen);
            p.drawEllipse(nX + 4, blk.y + fm.ascent() / 2 + 2, 4, 4);
            drawInline(p, blk.text, nX + 20, blk.y + fm.ascent() + 2, nW - 20, f, s_clrText, s_clrCodeBg, &m_stockLinks, 0, &m_nLastTextX, &m_nLastTextY);
            break;
        }
        case Block::HRule:
        {
            p.setPen(QPen(s_clrBorder, 1));
            p.drawLine(nX, blk.y + 6, nX + nW, blk.y + 6);
            break;
        }
        case Block::Table:
        {
            QFont f = s_fontBody;
            p.setFont(f);
            QFontMetrics fm(f);

            // Parse rows (skip separator at index 1)
            QStringList headerCells;
            QList<QStringList> bodyRows;
            for (int r = 0; r < blk.tableRows.size(); ++r)
            {
                QString row = blk.tableRows[r].trimmed();
                if (row.startsWith('|')) row = row.mid(1);
                if (row.endsWith('|')) row.chop(1);
                QStringList cells = row.split('|');
                if (r == 0) headerCells = cells;
                else if (r > 1) bodyRows.append(cells); // skip separator at r==1
            }

            int nCols = headerCells.size();
            if (nCols == 0) break;

            // Calculate column widths
            QList<int> colWidths;
            colWidths.fill(0, nCols);
            for (int c = 0; c < nCols; ++c)
            {
                colWidths[c] = fm.horizontalAdvance(headerCells[c].trimmed());
                for (const QStringList& row : bodyRows)
                    if (c < row.size())
                        colWidths[c] = qMax(colWidths[c], fm.horizontalAdvance(row[c].trimmed()));
                colWidths[c] += 16; // cell padding
            }
            int totalW = 0;
            for (int w : colWidths) totalW += w;
            if (totalW > nW)
            {
                // Scale down to fit
                double ratio = (double)nW / totalW;
                for (int c = 0; c < nCols; ++c)
                    colWidths[c] = (int)(colWidths[c] * ratio);
                totalW = nW;
            }

            int rowH = fm.lineSpacing() + 8;
            int ty = blk.y;

            // Header background
            p.setPen(Qt::NoPen);
            p.setBrush(s_clrCodeBgDarker2);
            p.drawRoundedRect(nX, ty, totalW, rowH, 4, 4);
            p.drawRect(nX, ty + rowH / 2, totalW, rowH / 2); // square off bottom

            // Header text
            p.setPen(s_clrText);
            int cx = nX;
            for (int c = 0; c < nCols; ++c)
            {
                p.drawText(QRect(cx + 8, ty + 4, colWidths[c] - 16, rowH - 8),
                    Qt::AlignVCenter | Qt::AlignLeft, headerCells[c].trimmed());
                cx += colWidths[c];
            }

            // Separator line
            p.setPen(QPen(s_clrBorder, 1));
            p.drawLine(nX, ty + rowH, nX + totalW, ty + rowH);

            // Body rows
            ty += rowH;
            for (int r = 0; r < bodyRows.size(); ++r)
            {
                // Alternating row background
                if (r % 2 == 1)
                {
                    p.setPen(Qt::NoPen);
                    p.setBrush(s_clrCodeBg);
                    p.drawRect(nX, ty, totalW, rowH);
                }

                p.setPen(s_clrText);
                cx = nX;
                for (int c = 0; c < nCols && c < bodyRows[r].size(); ++c)
                {
                    p.drawText(QRect(cx + 8, ty + 4, colWidths[c] - 16, rowH - 8),
                        Qt::AlignVCenter | Qt::AlignLeft, bodyRows[r][c].trimmed());
                    cx += colWidths[c];
                }

                // Row separator
                p.setPen(QPen(s_clrBorder, 1));
                p.drawLine(nX, ty + rowH, nX + totalW, ty + rowH);

                ty += rowH;
            }

            // Outer border
            p.setPen(QPen(s_clrBorder, 1));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(nX, blk.y, totalW, ty - blk.y, 4, 4);
            break;
        }
        }

        p.restore();
    }

    void CAiMarkdownWidget::paintEvent(QPaintEvent*)
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        m_codeBlockCopies.clear();
        m_stockLinks.clear();

        for (int i = 0; i < m_blocks.size(); ++i)
            paintBlock(p, m_blocks[i], i);

        // Draw streaming cursor (separate from text — no re-parse needed)
        if (m_bShowCursor && !m_blocks.isEmpty())
        {
            const Block& lastBlk = m_blocks.last();
            QFont f = font();
            f.setPixelSize(13);
            p.setFont(f);
            p.setPen(s_clrText);
            // 光标跟在最后一个字后面
            int nCursorX = m_nLastTextX;
            int nCursorY = m_nLastTextY;
            if (nCursorX <= 0 || nCursorY <= 0)
            {
                nCursorX = 8;
                nCursorY = lastBlk.y + lastBlk.height - 4;
            }
            p.drawText(nCursorX, nCursorY, QStringLiteral("▋"));
        }
    }

    void CAiMarkdownWidget::mousePressEvent(QMouseEvent* e)
    {
        if (e->button() != Qt::LeftButton)
            return;
        // 优先检测股票代码链接点击
        for (const StockLinkInfo& info : m_stockLinks)
        {
            if (info.rect.contains(e->pos()))
            {
                emit stockCodeClicked(info.code);
                return;
            }
        }
        for (const CodeBlockCopyInfo& info : m_codeBlockCopies)
        {
            if (info.rect.contains(e->pos()))
            {
                QGuiApplication::clipboard()->setText(info.code);
                update();
                return;
            }
        }
        // 对所有块类型启动文本选择（标题=字符级，代码块/表格=整块）
        int nBlk = blockAtY(e->pos().y());
        if (nBlk >= 0 && nBlk < m_blocks.size())
        {
            m_bSelecting = true;
            m_nSelStartBlock = nBlk;
            m_nSelStartChar = charAtPos(nBlk, e->pos().x(), e->pos().y());
            m_nSelEndBlock = nBlk;
            m_nSelEndChar = m_nSelStartChar;
            update();
        }
        else
        {
            clearSelection();
        }
    }

    void CAiMarkdownWidget::mouseMoveEvent(QMouseEvent* e)
    {
        bool bChanged = false;
        bool bAnyHover = false;
        // 代码块复制按钮 hover
        for (CodeBlockCopyInfo& info : m_codeBlockCopies)
        {
            bool bHover = info.rect.contains(e->pos());
            if (info.hovered != bHover)
            {
                info.hovered = bHover;
                bChanged = true;
            }
            if (bHover) bAnyHover = true;
        }
        // 股票代码链接 hover
        bool bStockHover = false;
        for (StockLinkInfo& info : m_stockLinks)
        {
            bool bHover = info.rect.contains(e->pos());
            info.hovered = bHover;
            if (bHover) bStockHover = true;
        }
        if (m_bSelecting)
        {
            int nBlk = blockAtY(e->pos().y());
            if (nBlk < 0 && !m_blocks.isEmpty())
            {
                // 鼠标在 block 间隙: 找最近的 block (支持跨行选择)
                int nY = e->pos().y();
                if (nY < m_blocks[0].y)
                    nBlk = 0;
                else
                {
                    for (int i = 0; i < m_blocks.size(); ++i)
                    {
                        if (nY < m_blocks[i].y) { nBlk = i - 1; break; }
                    }
                    if (nBlk < 0) nBlk = m_blocks.size() - 1;
                }
            }
            if (nBlk >= 0)
            {
                m_nSelEndBlock = nBlk;
                m_nSelEndChar = charAtPos(nBlk, e->pos().x(), e->pos().y());
                bChanged = true;
            }
            setCursor(Qt::IBeamCursor);
        }
        else
            setCursor((bAnyHover || bStockHover) ? Qt::PointingHandCursor : Qt::IBeamCursor);
        if (bChanged) update();
    }

    void CAiMarkdownWidget::mouseReleaseEvent(QMouseEvent* e)
    {
        if (e->button() == Qt::LeftButton && m_bSelecting)
        {
            m_bSelecting = false;
            update();  // 刷新选择高亮 (含跨行选择)
        }
    }

    void CAiMarkdownWidget::keyPressEvent(QKeyEvent* e)
    {
        if (e->matches(QKeySequence::Copy))
        {
            QString qsSel = selectedText();
            if (!qsSel.isEmpty())
                QGuiApplication::clipboard()->setText(qsSel);
            else
                QGuiApplication::clipboard()->setText(m_qsText);
            return;
        }
        if (e->matches(QKeySequence::SelectAll))
        {
            if (!m_blocks.isEmpty())
            {
                m_nSelStartBlock = 0;
                m_nSelStartChar = 0;
                m_nSelEndBlock = m_blocks.size() - 1;
                m_nSelEndChar = 0;
                update();
            }
            return;
        }
        CWidget::keyPressEvent(e);
    }

    int CAiMarkdownWidget::blockAtY(int y) const
    {
        for (int i = 0; i < m_blocks.size(); ++i)
        {
            if (y >= m_blocks[i].y && y < m_blocks[i].y + m_blocks[i].height)
                return i;
        }
        return -1;
    }

    int CAiMarkdownWidget::charAtPos(int blockIdx, int mx, int my) const
    {
        if (blockIdx < 0 || blockIdx >= m_blocks.size())
            return 0;
        const Block& blk = m_blocks[blockIdx];

        if (blk.type == Block::Paragraph || blk.type == Block::ListItem)
        {
            QFont f = font();
            f.setPixelSize(13);
            QTextLayout layout(blk.text, f);
            QTextOption opt;
            opt.setWrapMode(QTextOption::WordWrap);
            layout.setTextOption(opt);
            int nW = (width() > 0 ? width() : m_nForcedWidth) - 16;
            if (blk.type == Block::ListItem) nW -= 20;
            layout.beginLayout();
            forever {
                QTextLine line = layout.createLine();
                if (!line.isValid()) break;
                line.setLineWidth(nW - 26);
            }
            layout.endLayout();

            int offsetY = blk.y + 4;
            int xOffset = 8 + 26;
            if (blk.type == Block::ListItem) xOffset = 8 + 20;
            for (int i = 0; i < layout.lineCount(); ++i)
            {
                QTextLine line = layout.lineAt(i);
                qreal lineTop = offsetY + line.y();
                qreal lineBottom = lineTop + line.height();
                if (my >= lineTop && my < lineBottom)
                    return line.xToCursor(mx - xOffset);
            }
            if (my >= offsetY + layout.boundingRect().height())
                return blk.text.size();
            return 0;
        }

        if (blk.type == Block::Heading)
        {
            QFont f = font();
            f.setBold(true);
            int nSizes[] = {16, 15, 14, 13, 13, 13};
            f.setPixelSize(blk.level <= 6 ? nSizes[blk.level - 1] : 13);
            QTextLayout layout(blk.text, f);
            QTextOption opt;
            opt.setWrapMode(QTextOption::WordWrap);
            layout.setTextOption(opt);
            int nW = (width() > 0 ? width() : m_nForcedWidth) - 16;
            layout.beginLayout();
            forever {
                QTextLine line = layout.createLine();
                if (!line.isValid()) break;
                line.setLineWidth(nW - 8);
            }
            layout.endLayout();

            int offsetY = blk.y;
            int xOffset = 8 + 4;
            for (int i = 0; i < layout.lineCount(); ++i)
            {
                QTextLine line = layout.lineAt(i);
                qreal lineTop = offsetY + line.y();
                qreal lineBottom = lineTop + line.height();
                if (my >= lineTop && my < lineBottom)
                    return line.xToCursor(mx - xOffset);
            }
            if (my >= offsetY + layout.boundingRect().height())
                return blk.text.size();
            return 0;
        }

        // CodeBlock / Table / HRule: 整块选择
        return (my >= blk.y + blk.height / 2) ? blk.text.size() : 0;
    }

    QString CAiMarkdownWidget::selectedText() const
    {
        if (m_nSelStartBlock < 0 || m_nSelEndBlock < 0)
            return QString();
        int nStartBlk = qMin(m_nSelStartBlock, m_nSelEndBlock);
        int nEndBlk = qMax(m_nSelStartBlock, m_nSelEndBlock);
        QString result;
        for (int i = nStartBlk; i <= nEndBlk && i < m_blocks.size(); ++i)
        {
            if (i < 0) continue;
            const Block& blk = m_blocks[i];
            QString text = blk.text;
            if (i == nStartBlk && i == nEndBlk)
            {
                int s = qMin(m_nSelStartChar, m_nSelEndChar);
                int e = qMax(m_nSelStartChar, m_nSelEndChar);
                if (s == e) return QString();
                text = text.mid(s, e - s);
            }
            else if (i == nStartBlk)
            {
                int s = (nStartBlk == m_nSelStartBlock) ? m_nSelStartChar : m_nSelEndChar;
                text = text.mid(s);
            }
            else if (i == nEndBlk)
            {
                int e = (nEndBlk == m_nSelEndBlock) ? m_nSelEndChar : m_nSelStartChar;
                text = text.left(e);
            }
            result += text;
            if (i < nEndBlk) result += '\n';
        }
        return result;
    }

    void CAiMarkdownWidget::clearSelection()
    {
        m_nSelStartBlock = -1;
        m_nSelEndBlock = -1;
        m_bSelecting = false;
        update();
    }
}
