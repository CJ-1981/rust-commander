#include "Highlighter.h"

#include <QFileInfo>
#include <QTextDocument>

#include <algorithm>

namespace {

using Kind = Highlighter::Kind;
using Rule = Highlighter::Rule;
using Language = Highlighter::Language;

Rule rule(Kind kind, const char *pattern)
{
    return {kind, QRegularExpression(QLatin1String(pattern))};
}

// Any of `list`, but only as a whole word: iffy is not an if.
Rule words(Kind kind, const char *list, bool caseInsensitive = false)
{
    const QString prefix = caseInsensitive ? QStringLiteral("(?i)") : QString();
    return {kind, QRegularExpression(prefix + QStringLiteral("\\b(?:%1)\\b").arg(QLatin1String(list)))};
}

const char kCppKeywords[] =
        "alignas|alignof|auto|bool|break|case|catch|char|char8_t|char16_t|char32_t|class|const"
        "|consteval|constexpr|constinit|const_cast|continue|decltype|default|delete|do|double"
        "|dynamic_cast|else|enum|explicit|export|extern|false|float|for|friend|goto|if|inline|int"
        "|long|mutable|namespace|new|noexcept|nullptr|operator|private|protected|public|register"
        "|reinterpret_cast|return|short|signed|sizeof|static|static_cast|struct|switch|template"
        "|this|thread_local|throw|true|try|typedef|typeid|typename|union|unsigned|using|virtual"
        "|void|volatile|wchar_t|while";

const char kJsKeywords[] =
        "abstract|any|async|await|boolean|break|case|catch|class|const|continue|debugger|declare"
        "|default|delete|do|else|enum|export|extends|false|finally|for|from|function|get|if"
        "|implements|import|in|infer|instanceof|interface|is|keyof|let|namespace|never|new|null"
        "|number|of|private|protected|public|readonly|return|satisfies|set|static|string|super"
        "|switch|symbol|this|throw|true|try|type|typeof|undefined|unknown|var|void|while|yield";

const char kRustKeywords[] =
        "Self|as|async|await|break|const|continue|crate|dyn|else|enum|extern|false|fn|for|if|impl"
        "|in|let|loop|match|mod|move|mut|pub|ref|return|self|static|struct|super|trait|true|type"
        "|unsafe|use|where|while";

const char kPythonKeywords[] =
        "False|None|True|and|as|assert|async|await|break|class|continue|def|del|elif|else|except"
        "|finally|for|from|global|if|import|in|is|lambda|nonlocal|not|or|pass|raise|return|try"
        "|while|with|yield";

const char kShellKeywords[] =
        "alias|break|case|cd|continue|do|done|echo|elif|else|esac|eval|exec|exit|export|fi|for"
        "|function|if|in|local|printf|read|return|select|set|shift|source|test|then|trap|unset"
        "|until|while";

const char kCmakeKeywords[] =
        "block|else|elseif|endblock|endforeach|endfunction|endmacro|foreach|function|if|include"
        "|macro|message|option|project|return|set|unset";

// A quoted string that closes, then one that never does: that one ends at the
// end of its line, so a broken line colors no further than itself.
Rule dqString()
{
    return rule(Kind::String, R"("(?:[^"\\\n]|\\.)*")");
}

Rule sqString()
{
    return rule(Kind::String, R"('(?:[^'\\\n]|\\.)*')");
}

Rule dqUnterminated()
{
    return rule(Kind::String, R"("[^"\n]*$)");
}

Rule sqUnterminated()
{
    return rule(Kind::String, R"('[^'\n]*$)");
}

// @MX:NOTE: [SPEC-VIEW-001] rule-based, not a parser: a language is added by
// adding an entry here, not by adding a class. The rules of an entry are
// applied in their list order: comments, strings, preprocessor, keywords,
// numbers, and the first color at a position wins (see highlightBlock).
const QList<Language> &languages()
{
    static const QList<Language> table = {
        {"C/C++",
         {},
         {"c", "cpp", "cc", "cxx", "h", "hpp", "hh"},
         {"/*", "*/"},
         {
             rule(Kind::Comment, R"(/\*.*?\*/)"),
             rule(Kind::Comment, R"(//[^\n]*)"),
             dqString(),
             sqString(),
             dqUnterminated(),
             sqUnterminated(),
             rule(Kind::Preprocessor, R"(^[ \t]*#[ \t]*\w+)"),
             words(Kind::Keyword, kCppKeywords),
             rule(Kind::Number, R"(\b(?:0[xX][0-9a-fA-F]+|\d+(?:\.\d+)?)\b)"),
         }},
        {"CMake",
         {"CMakeLists.txt"},
         {"cmake"},
         {{}, {}},
         {
             rule(Kind::Comment, R"(#[^\n]*)"),
             rule(Kind::String, R"("[^"\n]*")"),
             rule(Kind::String, R"("[^"\n]*$)"),
             rule(Kind::Preprocessor, R"(\$\{[^}\n]*\})"),
             words(Kind::Keyword, kCmakeKeywords, true),
             rule(Kind::Number, R"(\b\d+(?:\.\d+)?\b)"),
         }},
        {"Markdown",
         {},
         {"md"},
         {{}, {}},
         {
             // The fence lines only: nothing spans them, the code inside
             // stays plain.
             rule(Kind::Comment, R"(^`{3,}[^\n]*)"),
             rule(Kind::Comment, R"(`[^`\n]+`)"),
             rule(Kind::String, R"(\[[^\]\n]*\]\([^)\n]*\))"),
             rule(Kind::Keyword, R"(^#{1,6}[^\n]*)"),
             rule(Kind::Keyword, R"(\*+)"),
         }},
        {"JSON",
         {},
         {"json"},
         {{}, {}},
         {
             rule(Kind::String, R"("(?:[^"\\\n]|\\.)*")"),
             rule(Kind::String, R"("[^"\n]*$)"),
             words(Kind::Keyword, "true|false|null"),
             rule(Kind::Number, R"(-?\b\d+(?:\.\d+)?(?:[eE][+-]?\d+)?)"),
         }},
        {"INI/TOML",
         {},
         {"ini", "toml", "cfg", "conf", "properties"},
         {{}, {}},
         {
             rule(Kind::Comment, R"([;#][^\n]*)"),
             rule(Kind::String, R"("[^"\n]*")"),
             rule(Kind::String, R"('[^'\n]*')"),
             rule(Kind::String, R"("[^"\n]*$)"),
             rule(Kind::String, R"('[^'\n]*$)"),
             rule(Kind::Preprocessor, R"(^[ \t]*\[[^\]\n]*\])"),
             words(Kind::Keyword, "true|false"),
             rule(Kind::Number, R"(\b\d+(?:\.\d+)?\b)"),
         }},
        // @MX:TODO: [SPEC-VIEW-001] targets and prerequisites stay plain here;
        // Makefile gets its own entry when they should be colored too.
        {"shell",
         {"Makefile"},
         {"sh", "bash", "zsh"},
         {{}, {}},
         {
             rule(Kind::Comment, R"(#[^\n]*)"),
             dqString(),
             sqString(),
             dqUnterminated(),
             sqUnterminated(),
             rule(Kind::Preprocessor, R"(\$\{[^}\n]*\}|\$\([^)\n]*\)|\$[\w?@*#-]+)"),
             words(Kind::Keyword, kShellKeywords),
             rule(Kind::Number, R"(\b\d+\b)"),
         }},
        {"Python",
         {},
         {"py"},
         {R"(""")", R"(""")", Kind::String},
         {
             rule(Kind::Comment, R"(#[^\n]*)"),
             dqString(),
             sqString(),
             dqUnterminated(),
             sqUnterminated(),
             rule(Kind::Preprocessor, R"(^[ \t]*@[\w.]+)"),
             words(Kind::Keyword, kPythonKeywords),
             rule(Kind::Number, R"(\b\d+(?:\.\d+)?\b)"),
         }},
        {"JavaScript/TypeScript",
         {},
         {"js", "jsx", "ts", "tsx", "mjs"},
         {"/*", "*/"},
         {
             rule(Kind::Comment, R"(/\*.*?\*/)"),
             rule(Kind::Comment, R"(//[^\n]*)"),
             dqString(),
             sqString(),
             dqUnterminated(),
             sqUnterminated(),
             rule(Kind::String, R"(`[^`\n]*`)"),
             rule(Kind::String, R"(`[^`\n]*$)"),
             rule(Kind::Preprocessor, R"(^[ \t]*#[ \t]*\w+)"),
             words(Kind::Keyword, kJsKeywords),
             rule(Kind::Number, R"(\b(?:0[xX][0-9a-fA-F]+|\d+(?:\.\d+)?)\b)"),
         }},
        {"Rust",
         {},
         {"rs"},
         {"/*", "*/"},
         {
             rule(Kind::Comment, R"(/\*.*?\*/)"),
             rule(Kind::Comment, R"(//[^\n]*)"),
             rule(Kind::String, R"("(?:[^"\\\n]|\\.)*")"),
             rule(Kind::String, R"("(?:[^"\\\n]|\\.)*$)"),
             rule(Kind::String, R"('(?:[^'\\\n]|\\.)')"),
             rule(Kind::Preprocessor, R"(^#!?\[[^\]\n]*\])"),
             words(Kind::Keyword, kRustKeywords),
             rule(Kind::Number, R"(\b(?:0[xX][0-9a-fA-F]+|\d+(?:\.\d+)?)\b)"),
         }},
        {"HTML",
         {},
         {"html", "htm"},
         {"<!--", "-->"},
         {
             rule(Kind::Comment, R"(<!--.*?-->)"),
             rule(Kind::String, R"("[^"\n]*")"),
             rule(Kind::String, R"('[^'\n]*')"),
             rule(Kind::String, R"("[^"\n]*$)"),
             sqUnterminated(),
             rule(Kind::Preprocessor, R"((?i)<!doctype[^>\n]*>)"),
             rule(Kind::Keyword, R"((?<=</)[a-zA-Z][\w-]*|(?<=<)[a-zA-Z][\w-]*)"),
         }},
        {"XML",
         {},
         {"xml"},
         {"<!--", "-->"},
         {
             rule(Kind::Comment, R"(<!--.*?-->)"),
             rule(Kind::String, R"("[^"\n]*")"),
             rule(Kind::String, R"('[^'\n]*')"),
             rule(Kind::String, R"("[^"\n]*$)"),
             sqUnterminated(),
             rule(Kind::Preprocessor, R"(<\?[^>\n]*\?>)"),
             rule(Kind::Preprocessor, R"((?i)<!doctype[^>\n]*>)"),
             rule(Kind::Keyword, R"((?<=</)[a-zA-Z][\w-]*|(?<=<)[a-zA-Z][\w-]*)"),
         }},
        {"CSS",
         {},
         {"css"},
         {"/*", "*/"},
         {
             rule(Kind::Comment, R"(/\*.*?\*/)"),
             rule(Kind::String, R"("[^"\n]*")"),
             rule(Kind::String, R"('[^'\n]*')"),
             rule(Kind::String, R"("[^"\n]*$)"),
             rule(Kind::Preprocessor, R"(@[\w-]+)"),
             rule(Kind::Keyword, R"([-a-z]+(?=[ \t]*:))"),
             rule(Kind::Number, R"(#[0-9a-fA-F]{3,8}\b)"),
             rule(Kind::Number, R"(\b\d+(?:\.\d+)?(?:px|em|rem|vh|vw|ms|deg|fr|s)?\b)"),
         }},
        {"YAML",
         {},
         {"yml", "yaml"},
         {{}, {}},
         {
             rule(Kind::Comment, R"(#[^\n]*)"),
             rule(Kind::String, R"("[^"\n]*")"),
             rule(Kind::String, R"('[^'\n]*')"),
             rule(Kind::String, R"("[^"\n]*$)"),
             rule(Kind::Preprocessor, R"(^[ \t]*[\w.-]+(?=:))"),
             words(Kind::Keyword, "true|false|null|yes|no|on|off"),
             rule(Kind::Number, R"(\b\d+(?:\.\d+)?\b)"),
         }},
        {"Dockerfile",
         {"Dockerfile"},
         {},
         {{}, {}},
         {
             rule(Kind::Comment, R"(#[^\n]*)"),
             rule(Kind::String, R"("[^"\n]*")"),
             rule(Kind::String, R"("[^"\n]*$)"),
             rule(Kind::Preprocessor, R"(\$\{[^}\n]*\})"),
             rule(Kind::Keyword,
                  R"((?i)^[ \t]*(?:FROM|RUN|CMD|LABEL|EXPOSE|ENV|ADD|COPY|ENTRYPOINT|VOLUME|USER)"
                  R"(|WORKDIR|ARG|ONBUILD|STOPSIGNAL|HEALTHCHECK|SHELL|MAINTAINER)\b)"),
             rule(Kind::Number, R"(\b\d+\b)"),
         }},
    };
    return table;
}

}  // namespace

Highlighter::Highlighter(const Language &language, const Theme::SyntaxColors &colors,
                         QTextDocument *document)
    : QSyntaxHighlighter(document)
    , m_language(language)
{
    m_formats[int(Kind::Keyword)].setForeground(colors.keyword);
    m_formats[int(Kind::String)].setForeground(colors.string);
    m_formats[int(Kind::Comment)].setForeground(colors.comment);
    m_formats[int(Kind::Number)].setForeground(colors.number);
    m_formats[int(Kind::Preprocessor)].setForeground(colors.preprocessor);
}

const Highlighter::Language *Highlighter::languageFor(const QString &path)
{
    const QFileInfo file(path);
    const QString fileName = file.fileName();
    for (const Language &language : languages()) {
        for (const QString &name : language.fileNames) {
            if (name.compare(fileName, Qt::CaseInsensitive) == 0) {
                return &language;
            }
        }
    }
    const QString extension = file.suffix();
    if (extension.isEmpty()) {
        return nullptr;
    }
    for (const Language &language : languages()) {
        for (const QString &candidate : language.extensions) {
            if (candidate.compare(extension, Qt::CaseInsensitive) == 0) {
                return &language;
            }
        }
    }
    return nullptr;
}

Highlighter *Highlighter::forFile(const QString &path, QTextDocument *document)
{
    const Language *language = languageFor(path);
    if (!language) {
        return nullptr;
    }
    return new Highlighter(*language, Theme::syntaxColors(), document);
}

// @MX:WARN: [SPEC-VIEW-001] the rule order alone does not make "the first
// color at a position wins": setFormat() overwrites, so a later rule would
// paint over a comment found first. taken[] decides: a match that overlaps a
// taken position is skipped whole, and only an accepted match may setFormat().
void Highlighter::highlightBlock(const QString &text)
{
    QByteArray taken(text.size(), 0);
    colorSpan(text, &taken);
    for (const Rule &rule : m_language.rules) {
        QRegularExpressionMatchIterator matches = rule.pattern.globalMatch(text);
        while (matches.hasNext()) {
            const QRegularExpressionMatch match = matches.next();
            colorRange(match.capturedStart(), match.capturedLength(), rule.kind, &taken);
        }
    }
}

void Highlighter::colorRange(int start, int length, Kind kind, QByteArray *taken)
{
    if (length <= 0) {
        return;
    }
    const auto begin = taken->begin() + start;
    const auto end = begin + length;
    if (std::find(begin, end, char(1)) != end) {
        return;
    }
    std::fill(begin, end, char(1));
    setFormat(start, length, m_formats[int(kind)]);
}

// @MX:WARN: [SPEC-VIEW-001] the block state belongs to the language's own
// construct: 1 is inside it, 0 is not, and a language without one never sets
// a state (-1, "not inside anything"). The construct is colored before the
// rules run, so a comment marker inside it can take nothing over.
void Highlighter::colorSpan(const QString &text, QByteArray *taken)
{
    const Span &span = m_language.span;
    if (span.start.isEmpty()) {
        return;
    }
    int from = 0;
    bool inside = previousBlockState() == 1;
    while (true) {
        if (inside) {
            const int end = text.indexOf(span.end, from);
            if (end < 0) {
                colorRange(from, text.size() - from, span.kind, taken);
                break;
            }
            const int stop = end + span.end.size();
            colorRange(from, stop - from, span.kind, taken);
            from = stop;
            inside = false;
            continue;
        }
        const int start = text.indexOf(span.start, from);
        if (start < 0) {
            break;
        }
        const int end = text.indexOf(span.end, start + span.start.size());
        if (end < 0) {
            colorRange(start, text.size() - start, span.kind, taken);
            inside = true;
            break;
        }
        const int stop = end + span.end.size();
        colorRange(start, stop - start, span.kind, taken);
        from = stop;
    }
    setCurrentBlockState(inside ? 1 : 0);
}
