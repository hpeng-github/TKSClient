#include "CAiChatView.h"
#include <UiResource/CThemeManager.h>
#include <Qml/BaseQml/CQmlThemeContext.h>
#include <utils/Log/CLogCenter.h>
#include <QtGui/QPixmap>
#include <QtCore/QBuffer>
#include <QtCore/qjsondocument.h>
#include <QtCore/qjsonarray.h>
#include <QtCore/qjsonobject.h>
#include <QtGui/qguiapplication.h>
#include <QtWidgets/QApplication>
#include <QtGui/QMouseEvent>
#include <QtCore/qregularexpression.h>
#include <QtCore/qset.h>
#include <QtCore/QDir>
#include <QtCore/QTimer>
#include <QtCore/QStandardPaths>
#include <QtGui/QDesktopServices>
#include <UiResource/CMd4cHelper.h>
#include "CAiStockSelectDialog.h"
#include <utils/Func/strings.h>

namespace tkb
{
    // ── Markdown → HTML 语法高亮配色（对齐 CAiMarkdownWidget 的 GitHub Light 色板）──
    static const QString CLR_MD_KEYWORD   = QStringLiteral("#D73A49");
    static const QString CLR_MD_TYPE      = QStringLiteral("#6F42C1");
    static const QString CLR_MD_STRING    = QStringLiteral("#032F62");
    static const QString CLR_MD_COMMENT   = QStringLiteral("#6A737D");
    static const QString CLR_MD_NUMBER    = QStringLiteral("#005CC5");
    static const QString CLR_MD_CODE_BG   = QStringLiteral("rgb(245,248,250)");
    static const QString CLR_MD_BORDER    = QStringLiteral("#E2E8F0");

    // ── 深色面板用的语法高亮配色（K 线内嵌 AI 面板）──
    static const QString CLR_MD_DARK_KEYWORD = QStringLiteral("#F97583");
    static const QString CLR_MD_DARK_TYPE    = QStringLiteral("#B392F0");
    static const QString CLR_MD_DARK_STRING  = QStringLiteral("#9ECBFF");
    static const QString CLR_MD_DARK_COMMENT = QStringLiteral("#6A737D");
    static const QString CLR_MD_DARK_NUMBER  = QStringLiteral("#79B8FF");

    // 语法高亮颜色上下文（按面板深/浅色切换）
    struct MdColorSet
    {
        QString keyword, type, str, comment, number;
        static MdColorSet light() { return { CLR_MD_KEYWORD, CLR_MD_TYPE, CLR_MD_STRING, CLR_MD_COMMENT, CLR_MD_NUMBER }; }
        static MdColorSet dark()  { return { CLR_MD_DARK_KEYWORD, CLR_MD_DARK_TYPE, CLR_MD_DARK_STRING, CLR_MD_DARK_COMMENT, CLR_MD_DARK_NUMBER }; }
    };

    // ── 语法高亮语言定义（精简版，对齐 CAiMarkdownWidget::getLangSyntax）──
    struct MdLangSyntax {
        QSet<QString> keywords, controls, types, builtins, literals;
        QString commentLine;
        bool hasBlockComment = false, hasPreproc = false, hasDecorator = false;
        bool caseInsensitive = false;
    };

    static const MdLangSyntax& getMdLangSyntax(const QString& lang)
    {
        static MdLangSyntax defPython, defCpp, defJs, defGo, defRust, defSql, defBash, defJson, defDefault;
        static bool bInit = false;
        if (!bInit)
        {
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

            defJson.literals = {"true","false","null"};
            defJson.commentLine = "";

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

    static QString htmlEscape(const QString& s)
    {
        QString r = s;
        r.replace('&', "&amp;").replace('<', "&lt;").replace('>', "&gt;")
         .replace('"', "&quot;").replace('\'', "&#39;");
        return r;
    }

    static QString tokenizeCodeLineToHtml(const QString& line,
        const MdLangSyntax& syntax, bool& bInBlockComment, const MdColorSet& mc)
    {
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

        QString html;
        int pos = 0, len = line.size();

        // 保留行首缩进：将前导空格转为 &nbsp;（HTML 默认折叠空白）
        while (pos < len && line[pos] == ' ')
        {
            html += "&nbsp;";
            pos++;
        }
        // 制表符也转为 4 个 &nbsp;
        while (pos < len && line[pos] == '\t')
        {
            html += "&nbsp;&nbsp;&nbsp;&nbsp;";
            pos++;
        }

        std::function<QRegularExpressionMatch(const QRegularExpression&)> matchAt = [&](const QRegularExpression& re) -> QRegularExpressionMatch {
            QRegularExpressionMatch m = re.match(line, pos);
            if (m.hasMatch() && m.capturedStart() == pos) return m;
            return QRegularExpressionMatch();
        };

        while (pos < len)
        {
            if (bInBlockComment)
            {
                QRegularExpressionMatch m = reBlockEnd.match(line, pos);
                if (m.hasMatch() && m.capturedStart() == pos)
                {
                    html += "<span style=\"color:" + mc.comment + "\">" +
                        htmlEscape(m.captured()) + "</span>";
                    pos = m.capturedEnd();
                    bInBlockComment = false;
                }
                else
                {
                    html += "<span style=\"color:" + mc.comment + "\">" +
                        htmlEscape(line.mid(pos)) + "</span>";
                    pos = len;
                }
                continue;
            }

            QRegularExpressionMatch m = matchAt(reBlockSame);
            if (m.hasMatch())
            {
                html += "<span style=\"color:" + mc.comment + "\">" +
                    htmlEscape(m.captured()) + "</span>";
                pos = m.capturedEnd();
                continue;
            }

            if (syntax.hasBlockComment)
            {
                m = matchAt(reBlockStart);
                if (m.hasMatch())
                {
                    html += "<span style=\"color:" + mc.comment + "\">" +
                        htmlEscape(m.captured()) + "</span>";
                    pos = m.capturedEnd();
                    bInBlockComment = true;
                    continue;
                }
            }

            if (!syntax.commentLine.isEmpty())
            {
                const QString& cl = syntax.commentLine;
                if (pos + cl.size() <= len && line.mid(pos, cl.size()) == cl)
                {
                    html += "<span style=\"color:" + mc.comment + "\">" +
                        htmlEscape(line.mid(pos)) + "</span>";
                    pos = len;
                    continue;
                }
            }

            if (syntax.hasPreproc && line[pos] == '#')
            {
                m = matchAt(rePreproc);
                if (m.hasMatch())
                {
                    html += "<span style=\"color:" + mc.keyword + "\">" +
                        htmlEscape(m.captured()) + "</span>";
                    pos = m.capturedEnd();
                    int next = pos;
                    while (next < len && line[next].isSpace()) next++;
                    if (next < len && line[next] == '<')
                    {
                        int end = line.indexOf('>', next);
                        if (end > 0)
                        {
                            if (next > pos)
                                html += htmlEscape(line.mid(pos, next - pos));
                            html += "<span style=\"color:" + mc.str + "\">" +
                                htmlEscape(line.mid(next, end - next + 1)) + "</span>";
                            pos = end + 1;
                        }
                    }
                    continue;
                }
                html += "<span style=\"color:" + mc.keyword + "\">#</span>";
                pos++;
                continue;
            }

            if (syntax.hasDecorator && line[pos] == '@')
            {
                QRegularExpressionMatch im = reIdent.match(line, pos + 1);
                if (im.hasMatch() && im.capturedStart() == pos + 1)
                {
                    html += "<span style=\"color:" + mc.type + "\">@" +
                        htmlEscape(im.captured()) + "</span>";
                    pos = im.capturedEnd();
                    continue;
                }
                html += "<span style=\"color:" + mc.type + "\">@</span>";
                pos++;
                continue;
            }

            if (line[pos] == '"')
            {
                m = matchAt(reDString);
                if (m.hasMatch())
                {
                    html += "<span style=\"color:" + mc.str + "\">" +
                        htmlEscape(m.captured()) + "</span>";
                    pos = m.capturedEnd();
                    continue;
                }
            }
            if (line[pos] == '\'')
            {
                m = matchAt(reSString);
                if (m.hasMatch())
                {
                    html += "<span style=\"color:" + mc.str + "\">" +
                        htmlEscape(m.captured()) + "</span>";
                    pos = m.capturedEnd();
                    continue;
                }
            }
            if (line[pos] == '`')
            {
                m = matchAt(reBacktick);
                if (m.hasMatch())
                {
                    html += "<span style=\"color:" + mc.str + "\">" +
                        htmlEscape(m.captured()) + "</span>";
                    pos = m.capturedEnd();
                    continue;
                }
            }

            if (line[pos].isDigit())
            {
                m = matchAt(reHex);
                if (m.hasMatch()) { html += "<span style=\"color:" + mc.number + "\">" + htmlEscape(m.captured()) + "</span>"; pos = m.capturedEnd(); continue; }
                m = matchAt(reBin);
                if (m.hasMatch()) { html += "<span style=\"color:" + mc.number + "\">" + htmlEscape(m.captured()) + "</span>"; pos = m.capturedEnd(); continue; }
                m = matchAt(reDec);
                if (m.hasMatch()) { html += "<span style=\"color:" + mc.number + "\">" + htmlEscape(m.captured()) + "</span>"; pos = m.capturedEnd(); continue; }
            }

            if (line[pos].isLetter() || line[pos] == '_')
            {
                m = matchAt(reIdent);
                if (m.hasMatch())
                {
                    QString word = m.captured();
                    int endPos = m.capturedEnd();

                    // Python string prefix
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
                                    html += "<span style=\"color:" + mc.str + "\">" +
                                        htmlEscape(word + sm.captured()) + "</span>";
                                    pos = sm.capturedEnd();
                                    continue;
                                }
                            }
                            else
                            {
                                QRegularExpressionMatch sm = reSString.match(line, endPos);
                                if (sm.hasMatch() && sm.capturedStart() == endPos)
                                {
                                    html += "<span style=\"color:" + mc.str + "\">" +
                                        htmlEscape(word + sm.captured()) + "</span>";
                                    pos = sm.capturedEnd();
                                    continue;
                                }
                            }
                        }
                    }

                    bool isFunc = false;
                    int next = endPos;
                    while (next < len && line[next].isSpace()) next++;
                    if (next < len && line[next] == '(')
                        isFunc = true;

                    QString key = syntax.caseInsensitive ? word.toLower() : word;
                    QString color;
                    if (syntax.literals.contains(key))         color = mc.keyword;
                    else if (syntax.controls.contains(key))    color = mc.keyword;
                    else if (syntax.keywords.contains(key))    color = mc.keyword;
                    else if (syntax.types.contains(key))       color = mc.type;
                    else if (syntax.builtins.contains(key))    color = mc.type;
                    else if (isFunc)                           color = mc.type;

                    if (!color.isEmpty())
                        html += "<span style=\"color:" + color + "\">" +
                            htmlEscape(word) + "</span>";
                    else
                        html += htmlEscape(word);
                    pos = endPos;
                    continue;
                }
            }

            html += htmlEscape(QString(line[pos]));
            pos++;
        }
        return html;
    }

    // ── 基于 md4c 的 Markdown → HTML 渲染器（QML RichText 兼容）──
    class CAiMarkdownRenderer
    {
    public:
        CAiMarkdownRenderer(bool bDark, bool bSegments)
            : m_bDark(bDark)
            , m_bCollectSegments(bSegments)
        {
            m_mc = m_bDark ? MdColorSet::dark() : MdColorSet::light();
            QColor clrText = m_bDark ? QColor("#D5DCE8") : TK_CLR(CLR_TXT_Normal);
            QColor clrDetail = m_bDark ? QColor("#9AA3B5") : TK_CLR(CLR_TXT_DetailsNormal);
            QColor clrPrimary = m_bDark ? QColor("#60A5FA") : TK_CLR(CLR_PrimaryNormal);
            QColor clrBorder = m_bDark ? QColor("#283448") : TK_CLR(CLR_BasicBorder);
            m_qsText = clrText.name();
            m_qsDetail = clrDetail.name();
            m_qsPrimary = clrPrimary.name();
            m_qsBorder = clrBorder.name();
        }

        QVariantList renderSegments(const QString& qsMarkdown)
        {
            m_vSegments.clear();
            m_qsHtml.clear();
            m_code = CodeState();
            m_vLiStack.clear();
            m_nContainerDepth = 0;
            m_nAnchorDepth = 0;
            parse(qsMarkdown);
            flushTextSegment();
            return m_vSegments;
        }

        QString renderHtml(const QString& qsMarkdown)
        {
            m_qsHtml.clear();
            m_code = CodeState();
            m_vLiStack.clear();
            m_nContainerDepth = 0;
            m_nAnchorDepth = 0;
            parse(qsMarkdown);
            return m_qsHtml;
        }

    private:
        struct CodeState
        {
            bool inCode = false;
            bool topLevel = false;
            QString lang;
            QString buf;
        };

        QString attrToString(const MD_ATTRIBUTE& attr) const
        {
            if (!attr.text || attr.size == 0)
                return QString();
            return QString::fromUtf8(attr.text, int(attr.size));
        }

        // 将普通文本 HTML 转义，并把 A 股代码包装成 stock:// 链接
        QString linkifyStocks(const QString& qsText) const
        {
            static const QRegularExpression reStock(
                "(?<![0-9A-Za-z])((?:60|68|00|30|83|87|88|43|92)\\d{4})(?:\\.(SH|SZ|BJ|sh|sz|bj))?(?![0-9A-Za-z])");

            QString out;
            int nLast = 0;
            QRegularExpressionMatchIterator it = reStock.globalMatch(qsText);
            while (it.hasNext())
            {
                QRegularExpressionMatch m = it.next();
                int nStart = m.capturedStart();
                int nEnd = m.capturedEnd();
                if (nStart > nLast)
                    out += htmlEscape(qsText.mid(nLast, nStart - nLast));
                QString qsCode = m.captured();
                out += QStringLiteral("<a href=\"stock://") + htmlEscape(qsCode) +
                    QStringLiteral("\" style=\"color:") + m_qsPrimary + QStringLiteral(";\">") +
                    htmlEscape(qsCode) + QStringLiteral("</a>");
                nLast = nEnd;
            }
            if (nLast == 0)
                return htmlEscape(qsText);
            if (nLast < qsText.size())
                out += htmlEscape(qsText.mid(nLast));
            return out;
        }

        QString highlightCode(const QString& qsCode, const QString& qsLang) const
        {
            QString code = qsCode;
            if (code.endsWith('\n'))
                code.chop(1);
            if (code.endsWith('\r'))
                code.chop(1);
            const MdLangSyntax& syntax = getMdLangSyntax(qsLang.trimmed().toLower());
            QStringList lines = code.split('\n');
            bool bInBlockComment = false;
            QString html;
            for (int i = 0; i < lines.size(); ++i)
            {
                html += tokenizeCodeLineToHtml(lines[i], syntax, bInBlockComment, m_mc);
                if (i < lines.size() - 1)
                    html += QStringLiteral("<br>");
            }
            return html;
        }

        void flushTextSegment()
        {
            if (m_bCollectSegments && !m_qsHtml.isEmpty())
            {
                QVariantMap seg;
                seg["type"] = QStringLiteral("text");
                seg["html"] = m_qsHtml;
                m_vSegments.append(seg);
                m_qsHtml.clear();
            }
        }

        void parse(const QString& qsMarkdown)
        {
            QByteArray utf8 = qsMarkdown.toUtf8();
            MD_PARSER parser = {};
            parser.abi_version = 0;
            parser.flags = MD_DIALECT_GITHUB | MD_FLAG_NOHTML | MD_FLAG_NOINDENTEDCODEBLOCKS;
            parser.enter_block = &CAiMarkdownRenderer::cbEnterBlock;
            parser.leave_block = &CAiMarkdownRenderer::cbLeaveBlock;
            parser.enter_span = &CAiMarkdownRenderer::cbEnterSpan;
            parser.leave_span = &CAiMarkdownRenderer::cbLeaveSpan;
            parser.text = &CAiMarkdownRenderer::cbText;
            CMd4cHelper::parse(utf8.constData(), (MD_SIZE)utf8.size(), &parser, this);
        }

        static int cbEnterBlock(MD_BLOCKTYPE type, void* detail, void* userdata)
        {
            return static_cast<CAiMarkdownRenderer*>(userdata)->onEnterBlock(type, detail);
        }
        static int cbLeaveBlock(MD_BLOCKTYPE type, void* detail, void* userdata)
        {
            return static_cast<CAiMarkdownRenderer*>(userdata)->onLeaveBlock(type, detail);
        }
        static int cbEnterSpan(MD_SPANTYPE type, void* detail, void* userdata)
        {
            return static_cast<CAiMarkdownRenderer*>(userdata)->onEnterSpan(type, detail);
        }
        static int cbLeaveSpan(MD_SPANTYPE type, void* detail, void* userdata)
        {
            return static_cast<CAiMarkdownRenderer*>(userdata)->onLeaveSpan(type, detail);
        }
        static int cbText(MD_TEXTTYPE type, const MD_CHAR* text, MD_SIZE size, void* userdata)
        {
            QString s = QString::fromUtf8(text, int(size));
            return static_cast<CAiMarkdownRenderer*>(userdata)->onText(type, s);
        }

        int onEnterBlock(MD_BLOCKTYPE type, void* detail)
        {
            switch (type)
            {
            case MD_BLOCK_DOC:
            case MD_BLOCK_HTML:
            case MD_BLOCK_THEAD:
            case MD_BLOCK_TBODY:
                break;
            case MD_BLOCK_QUOTE:
                ++m_nContainerDepth;
                m_qsHtml += QStringLiteral("<blockquote>");
                break;
            case MD_BLOCK_UL:
                ++m_nContainerDepth;
                m_qsHtml += QStringLiteral("<ul>");
                break;
            case MD_BLOCK_OL:
            {
                ++m_nContainerDepth;
                unsigned nStart = detail ? static_cast<MD_BLOCK_OL_DETAIL*>(detail)->start : 1;
                if (nStart > 1)
                    m_qsHtml += QStringLiteral("<ol start=\"%1\">").arg(nStart);
                else
                    m_qsHtml += QStringLiteral("<ol>");
                break;
            }
            case MD_BLOCK_LI:
            {
                m_vLiStack.append(false);
                m_qsHtml += QStringLiteral("<li>");
                const MD_BLOCK_LI_DETAIL* d = static_cast<const MD_BLOCK_LI_DETAIL*>(detail);
                if (d && d->is_task)
                {
                    bool bChecked = (d->task_mark == 'x' || d->task_mark == 'X');
                    m_qsHtml += QStringLiteral("<span style=\"color:") +
                        (bChecked ? m_qsPrimary : m_qsDetail) + QStringLiteral(";\">") +
                        (bChecked ? QStringLiteral("☑") : QStringLiteral("☐")) +
                        QStringLiteral("</span>&nbsp;");
                }
                break;
            }
            case MD_BLOCK_HR:
                m_qsHtml += QStringLiteral("<hr>");
                break;
            case MD_BLOCK_H:
            {
                unsigned nLevel = detail ? static_cast<MD_BLOCK_H_DETAIL*>(detail)->level : 1;
                int nSize = (nLevel <= 2) ? 15 : (nLevel == 3 ? 14 : 13);
                m_qsHtml += QStringLiteral("<p style=\"font-size:%1px;font-weight:bold;color:%2;margin:6px 0 3px 0;\">")
                    .arg(nSize).arg(m_qsText);
                break;
            }
            case MD_BLOCK_CODE:
            {
                const MD_BLOCK_CODE_DETAIL* d = static_cast<const MD_BLOCK_CODE_DETAIL*>(detail);
                m_code.inCode = true;
                m_code.topLevel = (m_bCollectSegments && m_nContainerDepth == 0);
                m_code.lang = d ? attrToString(d->lang).trimmed() : QString();
                m_code.buf.clear();
                if (m_code.topLevel)
                    flushTextSegment();
                break;
            }
            case MD_BLOCK_P:
                if (!m_vLiStack.isEmpty())
                {
                    if (m_vLiStack.last())
                        m_qsHtml += QStringLiteral("<br>");
                    m_vLiStack.last() = true;
                }
                else
                {
                    m_qsHtml += QStringLiteral("<p style=\"margin:4px 0;\">");
                }
                break;
            case MD_BLOCK_TABLE:
                m_qsHtml += QStringLiteral("<table style=\"border-collapse:collapse;width:100%;margin:4px 0;\">");
                break;
            case MD_BLOCK_TR:
                m_qsHtml += QStringLiteral("<tr>");
                break;
            case MD_BLOCK_TH:
            case MD_BLOCK_TD:
            {
                bool bHeader = (type == MD_BLOCK_TH);
                QString qsAlign = QStringLiteral("left");
                if (detail)
                {
                    MD_BLOCK_TD_DETAIL* d = static_cast<MD_BLOCK_TD_DETAIL*>(detail);
                    switch (d->align)
                    {
                    case MD_ALIGN_CENTER: qsAlign = QStringLiteral("center"); break;
                    case MD_ALIGN_RIGHT: qsAlign = QStringLiteral("right"); break;
                    default: break;
                    }
                }
                m_qsHtml += QStringLiteral("<") + (bHeader ? QStringLiteral("th") : QStringLiteral("td")) +
                    QStringLiteral(" style=\"border:1px solid ") + m_qsBorder +
                    QStringLiteral(";padding:4px 8px;text-align:") + qsAlign + QStringLiteral(";");
                if (bHeader)
                    m_qsHtml += QStringLiteral("font-weight:bold;");
                m_qsHtml += QStringLiteral("\">");
                break;
            }
            default:
                break;
            }
            return 0;
        }

        int onLeaveBlock(MD_BLOCKTYPE type, void* detail)
        {
            Q_UNUSED(detail);
            switch (type)
            {
            case MD_BLOCK_QUOTE:
                --m_nContainerDepth;
                m_qsHtml += QStringLiteral("</blockquote>");
                break;
            case MD_BLOCK_UL:
                --m_nContainerDepth;
                m_qsHtml += QStringLiteral("</ul>");
                break;
            case MD_BLOCK_OL:
                --m_nContainerDepth;
                m_qsHtml += QStringLiteral("</ol>");
                break;
            case MD_BLOCK_LI:
                m_qsHtml += QStringLiteral("</li>");
                if (!m_vLiStack.isEmpty())
                    m_vLiStack.pop_back();
                break;
            case MD_BLOCK_H:
                m_qsHtml += QStringLiteral("</p>");
                break;
            case MD_BLOCK_P:
                if (m_vLiStack.isEmpty())
                    m_qsHtml += QStringLiteral("</p>");
                break;
            case MD_BLOCK_CODE:
                finishCodeBlock();
                break;
            case MD_BLOCK_TABLE:
                m_qsHtml += QStringLiteral("</table>");
                break;
            case MD_BLOCK_TR:
                m_qsHtml += QStringLiteral("</tr>");
                break;
            case MD_BLOCK_TH:
                m_qsHtml += QStringLiteral("</th>");
                break;
            case MD_BLOCK_TD:
                m_qsHtml += QStringLiteral("</td>");
                break;
            default:
                break;
            }
            return 0;
        }

        void finishCodeBlock()
        {
            m_code.inCode = false;
            QString codeHtml = highlightCode(m_code.buf, m_code.lang);
            if (m_code.topLevel)
            {
                QVariantMap seg;
                seg["type"] = QStringLiteral("code");
                seg["lang"] = m_code.lang;
                seg["html"] = codeHtml;
                m_vSegments.append(seg);
                m_qsHtml.clear();
            }
            else
            {
                m_qsHtml += QStringLiteral("<pre style=\"font-family:Consolas,monospace;font-size:13px;\">") +
                    codeHtml + QStringLiteral("</pre>");
            }
            m_code.topLevel = false;
            m_code.lang.clear();
            m_code.buf.clear();
        }

        int onEnterSpan(MD_SPANTYPE type, void* detail)
        {
            switch (type)
            {
            case MD_SPAN_EM:
                m_qsHtml += QStringLiteral("<i>");
                break;
            case MD_SPAN_STRONG:
                m_qsHtml += QStringLiteral("<b>");
                break;
            case MD_SPAN_CODE:
                m_qsHtml += QStringLiteral("<code style=\"font-family:Consolas,monospace;font-size:12px;color:") +
                    m_mc.keyword + QStringLiteral(";\">");
                break;
            case MD_SPAN_DEL:
                m_qsHtml += QStringLiteral("<s>");
                break;
            case MD_SPAN_U:
                m_qsHtml += QStringLiteral("<u>");
                break;
            case MD_SPAN_A:
            {
                const MD_SPAN_A_DETAIL* d = static_cast<const MD_SPAN_A_DETAIL*>(detail);
                QString href = d ? attrToString(d->href) : QString();
                m_qsHtml += QStringLiteral("<a href=\"") + htmlEscape(href) +
                    QStringLiteral("\" style=\"color:") + m_qsPrimary + QStringLiteral(";\">");
                ++m_nAnchorDepth;
                break;
            }
            case MD_SPAN_IMG:
                // 聊天文本不加载图片，保留 alt 文本
                ++m_nAnchorDepth;
                break;
            default:
                break;
            }
            return 0;
        }

        int onLeaveSpan(MD_SPANTYPE type, void* detail)
        {
            Q_UNUSED(detail);
            switch (type)
            {
            case MD_SPAN_EM:
                m_qsHtml += QStringLiteral("</i>");
                break;
            case MD_SPAN_STRONG:
                m_qsHtml += QStringLiteral("</b>");
                break;
            case MD_SPAN_CODE:
                m_qsHtml += QStringLiteral("</code>");
                break;
            case MD_SPAN_DEL:
                m_qsHtml += QStringLiteral("</s>");
                break;
            case MD_SPAN_U:
                m_qsHtml += QStringLiteral("</u>");
                break;
            case MD_SPAN_A:
                if (m_nAnchorDepth > 0)
                    --m_nAnchorDepth;
                m_qsHtml += QStringLiteral("</a>");
                break;
            case MD_SPAN_IMG:
                if (m_nAnchorDepth > 0)
                    --m_nAnchorDepth;
                break;
            default:
                break;
            }
            return 0;
        }

        int onText(MD_TEXTTYPE type, const QString& s)
        {
            if (m_code.inCode)
            {
                m_code.buf += s;
                return 0;
            }
            switch (type)
            {
            case MD_TEXT_NULLCHAR:
                m_qsHtml += QChar(QChar::ReplacementCharacter);
                break;
            case MD_TEXT_BR:
                m_qsHtml += QStringLiteral("<br>");
                break;
            case MD_TEXT_SOFTBR:
                m_qsHtml += QStringLiteral(" ");
                break;
            case MD_TEXT_ENTITY:
                m_qsHtml += s;
                break;
            case MD_TEXT_CODE:
            case MD_TEXT_HTML:
                m_qsHtml += htmlEscape(s);
                break;
            case MD_TEXT_NORMAL:
            case MD_TEXT_LATEXMATH:
            default:
                if (m_nAnchorDepth > 0)
                    m_qsHtml += htmlEscape(s);
                else
                    m_qsHtml += linkifyStocks(s);
                break;
            }
            return 0;
        }

        bool m_bDark = false;
        bool m_bCollectSegments = false;
        MdColorSet m_mc;
        QString m_qsText;
        QString m_qsDetail;
        QString m_qsPrimary;
        QString m_qsBorder;
        QString m_qsHtml;
        QVariantList m_vSegments;
        CodeState m_code;
        QVector<bool> m_vLiStack;
        int m_nContainerDepth = 0;
        int m_nAnchorDepth = 0;
    };

    QString CAiChatView::markdownToHtml(const QString& qsMarkdown) const
    {
        if (qsMarkdown.isEmpty())
            return QString();
        CAiMarkdownRenderer renderer(useDarkStyle(), false);
        QString html = renderer.renderHtml(qsMarkdown);
        if (html.isEmpty())
            return QString();
        return QStringLiteral("<div>") + html + QStringLiteral("</div>");
    }

    QVariantList CAiChatView::markdownSegments(const QString& qsMarkdown) const
    {
        QVariantList segments;
        if (qsMarkdown.isEmpty())
            return segments;
        CAiMarkdownRenderer renderer(useDarkStyle(), true);
        return renderer.renderSegments(qsMarkdown);
    }

    void CAiChatView::onLinkActivated(const QString& qsLink)
    {
        if (qsLink.startsWith(QStringLiteral("stock://"), Qt::CaseInsensitive))
        {
            QString qsCode = qsLink.mid(8).trimmed();
            if (qsCode.isEmpty())
                return;
            if (!m_pObserver)
            {
                LOGW("[AI] onLinkActivated: no observer for stock '{}'", qsCode.toStdString());
                return;
            }
            LOGI("[AI] onLinkActivated: stock '{}'", qsCode.toStdString());
            // 延迟到事件循环下一轮再切主面板, 避免在 QQuickTextEdit 鼠标释放事件中途同步隐藏自身导致焦点链访问失效控件而崩溃
            QTimer::singleShot(0, this, [this, qsCode]() {
                if (m_pObserver)
                    m_pObserver->onAiCardAction(AI_CARD_ACTION_VIEW_CHART, qsCode);
            });
            return;
        }
        QUrl url(qsLink);
        if (url.isValid() && (url.scheme() == QStringLiteral("http") || url.scheme() == QStringLiteral("https")))
            QDesktopServices::openUrl(url);
    }

    // 解析选股 JSON (数组或 {"stocks":[...]}) 并弹出选股结果表格
    void CAiChatView::showStockSelectDialog(const QString& qsStocksJson)
    {
        auto inferMarket = [](const QString& qsCode) -> QString {
            if (qsCode.startsWith(QStringLiteral("60")) || qsCode.startsWith(QStringLiteral("68")) ||
                qsCode.startsWith(QStringLiteral("51")) || qsCode.startsWith(QStringLiteral("52")) ||
                qsCode.startsWith(QStringLiteral("58")) || qsCode.startsWith(QStringLiteral("11")) ||
                qsCode.startsWith(QStringLiteral("13")))
                return QStringLiteral("SH");
            if (qsCode.startsWith(QStringLiteral("00")) || qsCode.startsWith(QStringLiteral("30")) ||
                qsCode.startsWith(QStringLiteral("15")) || qsCode.startsWith(QStringLiteral("16")) ||
                qsCode.startsWith(QStringLiteral("12")) || qsCode.startsWith(QStringLiteral("10")))
                return QStringLiteral("SZ");
            if (qsCode.startsWith(QStringLiteral("43")) || qsCode.startsWith(QStringLiteral("83")) ||
                qsCode.startsWith(QStringLiteral("87")) || qsCode.startsWith(QStringLiteral("88")) ||
                qsCode.startsWith(QStringLiteral("92")))
                return QStringLiteral("BJ");
            return QStringLiteral("SH");
        };

        QList<SAiStockItem> vStocks;
        QJsonParseError err;
        QJsonDocument doc = QJsonDocument::fromJson(qsStocksJson.toUtf8(), &err);
        if (err.error == QJsonParseError::NoError)
        {
            QJsonArray arr;
            if (doc.isArray())
                arr = doc.array();
            else if (doc.isObject())
                arr = doc.object().value(QStringLiteral("stocks")).toArray();

            for (const QJsonValue& val : arr)
            {
                QJsonObject obj = val.toObject();
                SAiStockItem item;
                item.m_qsCode = obj.value(QStringLiteral("code")).toString().trimmed();
                item.m_qsName = obj.value(QStringLiteral("name")).toString().trimmed();
                item.m_qsMarket = obj.value(QStringLiteral("market")).toString().trimmed().toUpper();
                if (item.m_qsCode.isEmpty())
                    continue;

                int nDot = item.m_qsCode.indexOf('.');
                if (nDot > 0)
                {
                    if (item.m_qsMarket.isEmpty())
                        item.m_qsMarket = item.m_qsCode.mid(nDot + 1).toUpper();
                    item.m_qsCode = item.m_qsCode.left(nDot);
                }
                // 兼容 SH600008 前缀写法
                if (item.m_qsCode.size() > 6 &&
                    (item.m_qsCode.startsWith("SH", Qt::CaseInsensitive) ||
                     item.m_qsCode.startsWith("SZ", Qt::CaseInsensitive) ||
                     item.m_qsCode.startsWith("BJ", Qt::CaseInsensitive)))
                {
                    if (item.m_qsMarket.isEmpty())
                        item.m_qsMarket = item.m_qsCode.left(2).toUpper();
                    item.m_qsCode = item.m_qsCode.mid(2);
                }
                if (item.m_qsMarket.isEmpty())
                    item.m_qsMarket = inferMarket(item.m_qsCode);
                if (item.m_qsName.isEmpty())
                    item.m_qsName = QStringLiteral("--");

                item.m_uKey = tku::hash(item.m_qsMarket.toStdString() + item.m_qsCode.toStdString());
                vStocks.append(item);
            }
        }
        if (vStocks.isEmpty())
        {
            LOGW("[AI] showStockSelectDialog: no valid stocks, json='{}'",
                 qsStocksJson.left(120).toStdString());
            return;
        }

        CAiStockSelectDialog* pDlg = new CAiStockSelectDialog(this);
        pDlg->setAttribute(Qt::WA_DeleteOnClose);
        pDlg->setStocks(vStocks);
        connect(pDlg, &CAiStockSelectDialog::stockDoubleClicked, this,
                [this, pDlg](const QString& qsCode) {
                    if (m_pObserver)
                        m_pObserver->onAiCardAction(AI_CARD_ACTION_VIEW_CHART, qsCode);
                    pDlg->close();
                });
        pDlg->show();
        pDlg->raise();
        pDlg->activateWindow();
    }

    QString CAiChatView::svgColoredUrl(const QString& qsResourcePath, const QString& qsColorHex) const
    {
        QString path = qsResourcePath;
        path.replace("qrc:///", ":/");

        QFile f(path);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            qWarning("[AI] svgColoredUrl: cannot open '%s'", qPrintable(path));
            return QString();
        }
        QString svg = QString::fromUtf8(f.readAll());
        svg.replace("<svg ", QStringLiteral("<svg fill=\"%1\" ").arg(qsColorHex));

        QString qsDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
        QString hash = QString::number(qHash(path + qsColorHex));
        QString qsPath = qsDir + QStringLiteral("/tk_ai_svg_") + hash + QStringLiteral(".svg");
        QFile out(qsPath);
        if (out.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            out.write(svg.toUtf8());
            out.close();
            return QUrl::fromLocalFile(qsPath).toString();
        }
        return QString();
    }

    // ── Q_PROPERTY getters ──

    static QString svgToDataUrl(const QString& qsSvgPath, EThemeColor eColor)
    {
        // 读 SVG 源文件, 注入主题色, 写到临时文件返回 file:// URL
        // (file:// 走 Qt SVG image provider, 按显示尺寸矢量渲染, 无模糊)
        QFile f(qsSvgPath);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
            return QString();
        QString svg = QString::fromUtf8(f.readAll());
        QColor clr = CThemeManager::instance()->getColorRef(eColor);
        svg.replace("<svg ", QStringLiteral("<svg fill=\"%1\" ").arg(clr.name()));

        // 写到临时目录
        QString qsDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
        QString qsPath = qsDir + QStringLiteral("/tk_ai_assistant.svg");
        QFile out(qsPath);
        if (out.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            out.write(svg.toUtf8());
            out.close();
            return QUrl::fromLocalFile(qsPath).toString();
        }
        return QString();
    }

    CAiChatView::CAiChatView(QWidget* pParent, bool bDarkStyle)
        : CQmlWidget(pParent)
        , m_pObserver(nullptr)
        , m_bDarkStyle(bDarkStyle)
        , m_nCurrentModel(0)
        , m_bAutoMode(true)
        , m_bStreaming(false)
    {
        // 深色面板: 在加载 QML 前强制深色主题，确保首次绑定即取到深色配色
        if (m_bDarkStyle && themeContext())
            themeContext()->setForceDark(true);
        loadQml();
        if (qApp)
            qApp->installEventFilter(this);
    }

    CAiChatView::~CAiChatView()
    {
        if (qApp)
            qApp->removeEventFilter(this);
    }

    // 点击 AI 面板外部（其他 QWidget）时关闭模型选择弹窗
    bool CAiChatView::eventFilter(QObject* pWatched, QEvent* pEvent)
    {
        if (pEvent->type() == QEvent::MouseButtonPress && isVisible())
        {
            QObject* pRoot = rootObject();
            if (pRoot && pRoot->property("modelPopupOpen").toBool())
            {
                QMouseEvent* pMouse = static_cast<QMouseEvent*>(pEvent);
                const QRect rectGlobal(mapToGlobal(QPoint(0, 0)), size());
                if (!rectGlobal.contains(pMouse->globalPosition().toPoint()))
                    QMetaObject::invokeMethod(pRoot, "closeModelPopup", Qt::QueuedConnection);
            }
        }
        return CQmlWidget::eventFilter(pWatched, pEvent);
    }

    QUrl CAiChatView::qmlSource() const
    {
        return QUrl(QStringLiteral("qrc:/ai_chat/qml/AiChatView.qml"));
    }

    void CAiChatView::registerContext(QQmlContext* ctx)
    {
        ctx->setContextProperty(QStringLiteral("chatView"), this);
    }

    void CAiChatView::setObserver(IAiWidgetObserver* pObserver)
    {
        m_pObserver = pObserver;
        refreshWelcomeConfig();
    }

    void CAiChatView::refreshWelcomeConfig()
    {
        if (!m_pObserver)
            return;

        SAiWelcomeConfig cfg = m_pObserver->welcomeConfig();

        // Build welcome cards JSON for QML
        QJsonArray arrCards;
        for (const SAiWelcomeCard& card : cfg.vCards)
        {
            QJsonObject obj;
            obj["actionId"] = card.nActionID;
            obj["badge"]    = card.qsBadge;
            obj["title"]    = card.qsTitle;
            obj["desc"]     = card.qsDesc;
            arrCards.append(obj);
        }

        QJsonDocument doc(arrCards);
        QString qsCardsJson = QString::fromUtf8(doc.toJson(QJsonDocument::Compact));

        if (QObject* pRoot = rootObject())
        {
            QMetaObject::invokeMethod(pRoot, "setWelcomeConfig",
                Qt::DirectConnection,
                Q_ARG(QVariant, QVariant::fromValue(cfg.qsTitle)),
                Q_ARG(QVariant, QVariant::fromValue(cfg.qsSubtitle)),
                Q_ARG(QVariant, QVariant::fromValue(qsCardsJson)));
        }
    }

    void CAiChatView::setWelcomeColumns(int nColumns)
    {
        if (QObject* pRoot = rootObject())
            pRoot->setProperty("cardColumns", nColumns);
    }

    // ── Q_PROPERTY getters ──

    bool CAiChatView::isStreaming() const
    {
        return m_bStreaming;
    }

    bool CAiChatView::darkStyle() const
    {
        return m_bDarkStyle;
    }

    bool CAiChatView::useDarkStyle() const
    {
        return m_bDarkStyle || (themeContext() && themeContext()->isDark());
    }

    bool CAiChatView::autoMode() const
    {
        return m_bAutoMode;
    }

    QString CAiChatView::aiIconUrl() const
    {
        return svgToDataUrl(
            QStringLiteral(":/ai_widget/image/svg/AiWidget/tk_img_ai_assistant.svg"),
            CLR_PrimaryNormal);
    }

    QString CAiChatView::currentModelName() const
    {
        return m_qsCurrentModelName;
    }

    // ── Q_INVOKABLE methods (QML → C++) ──

    void CAiChatView::appendUserAndShowThinking(const QString& qsText)
    {
        m_vMessages.append({AI_ROLE_USER, qsText});
        if (QObject* pRoot = rootObject())
        {
            QMetaObject::invokeMethod(pRoot, "appendUserAndShowThinking",
                Qt::DirectConnection, Q_ARG(QVariant, QVariant::fromValue(qsText)));
        }
    }

    void CAiChatView::sendMessage(const QString& qsText)
    {
        QString qsTrimmed = qsText.trimmed();
        if (qsTrimmed.isEmpty())
            return;

        m_vMessages.append({AI_ROLE_USER, qsTrimmed});

        // 一次 QML 调用完成: 追加用户消息 + 思考指示器, 不会乱序
        if (QObject* pRoot = rootObject())
        {
            bool ok = QMetaObject::invokeMethod(pRoot, "appendUserAndShowThinking",
                Qt::DirectConnection, Q_ARG(QVariant, QVariant::fromValue(qsTrimmed)));
            LOGI("[AI] sendMessage: appendUserAndShowThinking ok={} text='{}'", ok, qsTrimmed.toStdString());
        }

        m_bStreaming = true;
        emit streamingChanged();

        if (m_pObserver)
            m_pObserver->onAiUserMessage(qsTrimmed);
    }

    void CAiChatView::abortStream()
    {
        if (m_pObserver)
            m_pObserver->onAiAbortRequest();
        m_bStreaming = false;
        emit streamingChanged();

        if (QObject* pRoot = rootObject())
            QMetaObject::invokeMethod(pRoot, "finishStream", Qt::DirectConnection);
    }

    void CAiChatView::selectModel(int nModel)
    {
        m_nCurrentModel = nModel;
        m_bAutoMode = (nModel == AI_MODEL_AUTO);
        m_qsCurrentModelName = modelDisplayName(nModel);

        emit autoModeChanged();
        emit currentModelNameChanged();

        if (m_pObserver)
            m_pObserver->onAiModelChanged(nModel);
    }

    void CAiChatView::clearChat()
    {
        clearMessages();
        if (m_pObserver)
            m_pObserver->onAiClearChatRequested();
    }

    void CAiChatView::retryLastMessage()
    {
        // Find last user message
        for (int i = m_vMessages.size() - 1; i >= 0; --i)
        {
            if (m_vMessages[i].role == AI_ROLE_USER)
            {
                QString qsLastUser = m_vMessages[i].text;

                // Record in C++ message history
                m_vMessages.append({AI_ROLE_USER, qsLastUser});

                // 一次 QML 调用完成
                if (QObject* pRoot = rootObject())
                    QMetaObject::invokeMethod(pRoot, "appendUserAndShowThinking",
                        Qt::DirectConnection, Q_ARG(QVariant, QVariant::fromValue(qsLastUser)));

                m_bStreaming = true;
                emit streamingChanged();

                if (m_pObserver)
                    m_pObserver->onAiUserMessage(qsLastUser);
                return;
            }
        }
    }

    void CAiChatView::copyMessage(int nIndex)
    {
        if (nIndex < 0 || nIndex >= m_vMessages.size())
            return;
        QGuiApplication::clipboard()->setText(m_vMessages[nIndex].text);
    }

    void CAiChatView::copyText(const QString& qsText)
    {
        // msgText 是 HTML (markdownSegments 返回), 去标签取纯文本
        QString qsPlain = qsText;
        qsPlain.replace("<br>", "\n");
        qsPlain.remove(QRegularExpression("<[^>]*>"));
        qsPlain.replace("&nbsp;", " ");
        qsPlain.replace("&lt;", "<");
        qsPlain.replace("&gt;", ">");
        qsPlain.replace("&quot;", "\"");
        qsPlain.replace("&#39;", "'");
        qsPlain.replace("&amp;", "&");
        QGuiApplication::clipboard()->setText(qsPlain);
    }

    void CAiChatView::copyCode(const QString& qsCode)
    {
        // qsCode 是 HTML, 去掉 <span> 标签取纯文本
        QString qsPlain = qsCode;
        qsPlain.replace("<br>", "\n");
        qsPlain.remove(QRegularExpression("<[^>]*>"));
        qsPlain.replace("&nbsp;", " ");
        qsPlain.replace("&lt;", "<");
        qsPlain.replace("&gt;", ">");
        qsPlain.replace("&quot;", "\"");
        qsPlain.replace("&#39;", "'");
        qsPlain.replace("&amp;", "&");
        QGuiApplication::clipboard()->setText(qsPlain);
    }

    void CAiChatView::scrollToMessage(int nIndex)
    {
        if (QObject* root = rootObject())
            QMetaObject::invokeMethod(root, "scrollToMessage",
                Qt::DirectConnection, Q_ARG(QVariant, QVariant::fromValue(nIndex)));
    }

    void CAiChatView::onQuickAction(int nActionID, const QString& qsParam)
    {
        // 快捷操作不在此处追加用户消息, 由 CAiPanelManager::onAiQuickAction
        // 用完整 prompt 调 appendUserAndShowThinking
        m_bStreaming = true;
        emit streamingChanged();

        if (m_pObserver)
            m_pObserver->onAiQuickAction(nActionID, qsParam);
    }

    void CAiChatView::onWelcomeCardClicked(int nActionID)
    {
        onQuickAction(nActionID, QString());
    }

    void CAiChatView::closePanel()
    {
        emit closeRequested();
    }

    void CAiChatView::settingsClicked()
    {
        if (m_pObserver)
            m_pObserver->onAiSettingsRequested();
    }

    void CAiChatView::editCustomModel()
    {
        if (m_pObserver)
            m_pObserver->onAiEditCustomModel();
    }

    void CAiChatView::deleteCustomModel()
    {
        if (m_pObserver)
            m_pObserver->onAiCustomModelDeleted();
    }

    // ── Message operations (C++ → QML) ──

    void CAiChatView::appendUserMessage(const QString& qsText)
    {
        m_vMessages.append({AI_ROLE_USER, qsText});

        if (QObject* root = rootObject())
            QMetaObject::invokeMethod(root, "appendUserMessage",
                Qt::DirectConnection, Q_ARG(QVariant, QVariant::fromValue(qsText)));
    }

    void CAiChatView::appendAssistantMessage(const QString& qsText)
    {
        m_vMessages.append({AI_ROLE_ASSISTANT, qsText});

        if (QObject* root = rootObject())
            QMetaObject::invokeMethod(root, "appendAssistantMessage",
                Qt::DirectConnection, Q_ARG(QVariant, QVariant::fromValue(qsText)));
    }

    void CAiChatView::appendAiStreamChunk(const QString& qsChunk)
    {
        if (QObject* root = rootObject())
            QMetaObject::invokeMethod(root, "appendStreamChunk",
                Qt::AutoConnection, Q_ARG(QVariant, QVariant::fromValue(qsChunk)));
    }

    void CAiChatView::finishAiStream()
    {
        if (QObject* pRoot = rootObject())
            QMetaObject::invokeMethod(pRoot, "finishStream", Qt::DirectConnection);

        m_bStreaming = false;
        emit streamingChanged();
    }

    void CAiChatView::appendSuggestionCard(const QString& qsTitle,
                                           const QString& qsDesc,
                                           r_int32 nActionID,
                                           const QString& qsParam)
    {
        if (QObject* root = rootObject())
            QMetaObject::invokeMethod(root, "appendSuggestionCard",
                Qt::DirectConnection,
                Q_ARG(QVariant, QVariant::fromValue(qsTitle)),
                Q_ARG(QVariant, QVariant::fromValue(qsDesc)),
                Q_ARG(QVariant, QVariant::fromValue(nActionID)),
                Q_ARG(QVariant, QVariant::fromValue(qsParam)));
    }

    void CAiChatView::appendStockSelectCard(const QList<SAiStockItem>& vStocks)
    {
        if (vStocks.isEmpty())
            return;

        // Convert SAiStockItem list to JSON for QML
        QJsonArray arrStocks;
        for (const SAiStockItem& stock : vStocks)
        {
            QJsonObject obj;
            obj["code"]   = stock.m_qsCode;
            obj["name"]   = stock.m_qsName;
            obj["market"] = stock.m_qsMarket;
            arrStocks.append(obj);
        }

        QJsonDocument doc(arrStocks);
        QString qsStocksJson = QString::fromUtf8(doc.toJson(QJsonDocument::Compact));

        if (QObject* root = rootObject())
            QMetaObject::invokeMethod(root, "appendStockSelectCard",
                Qt::DirectConnection, Q_ARG(QVariant, QVariant::fromValue(qsStocksJson)));
    }

    void CAiChatView::clearMessages()
    {
        m_vMessages.clear();
        m_bStreaming = false;
        emit streamingChanged();

        if (QObject* root = rootObject())
            QMetaObject::invokeMethod(root, "clearMessages", Qt::DirectConnection);
    }

    // ── Model selection ──

    r_int32 CAiChatView::currentModel() const
    {
        return m_bAutoMode ? AI_MODEL_AUTO : m_nCurrentModel;
    }

    void CAiChatView::setCurrentModel(r_int32 nModel)
    {
        m_nCurrentModel = nModel;
        m_bAutoMode = (nModel == AI_MODEL_AUTO);
        m_qsCurrentModelName = modelDisplayName(nModel);

        if (QObject* root = rootObject())
            QMetaObject::invokeMethod(root, "setCurrentModel",
                Qt::DirectConnection, Q_ARG(QVariant, QVariant::fromValue(nModel)));

        emit autoModeChanged();
        emit currentModelNameChanged();
    }

    void CAiChatView::setCustomModelDisplayName(const QString& qsName)
    {
        m_qsCustomModelName = qsName;
        if (QObject* root = rootObject())
            QMetaObject::invokeMethod(root, "setCustomModelName",
                Qt::DirectConnection, Q_ARG(QVariant, QVariant::fromValue(qsName)));

        if (m_nCurrentModel == AI_MODEL_CUSTOM && !m_bAutoMode)
        {
            m_qsCurrentModelName = qsName;
            emit currentModelNameChanged();
        }
    }

    QString CAiChatView::modelDisplayName(r_int32 nModel) const
    {
        if (nModel == AI_MODEL_CUSTOM && !m_qsCustomModelName.isEmpty())
            return m_qsCustomModelName;
        return aiModelDisplayName(nModel);
    }
}
