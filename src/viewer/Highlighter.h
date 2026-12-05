#pragma once

#include <QList>
#include <QRegularExpression>
#include <QSyntaxHighlighter>
#include <QStringList>

#include "app/Theme.h"

class QTextDocument;

// Colors the lines of a document for the file types the app knows: ordered
// regular expressions per language, comments and strings before the rest, and
// the first color at a position wins. Rule-based, not a parser: the picture is
// a good one, not a perfect one.
class Highlighter : public QSyntaxHighlighter {
public:
    // Five kinds, the same five in every language.
    enum class Kind { Keyword, String, Comment, Number, Preprocessor };

    // One regular expression, and the color its match gets.
    struct Rule {
        Kind kind;
        QRegularExpression pattern;
    };

    // What of a language reaches across lines: a C block comment, a Python
    // triple-quoted string, an HTML comment. An empty start: nothing spans.
    struct Span {
        QString start;
        QString end;
        Kind kind = Kind::Comment;
    };

    // A language of the table: the file names that mean it outright
    // (CMakeLists.txt, Makefile, Dockerfile), its extensions without the dot,
    // its spanning construct, and its rules in the order they are applied.
    struct Language {
        const char *name;
        QStringList fileNames;
        QStringList extensions;
        Span span;
        QList<Rule> rules;
    };

    // The language of a path: its file name first, then its extension, both
    // without regard to case. Null for a type the app doesn't know.
    static const Language *languageFor(const QString &path);

    // A highlighter for `path` on `document`, in the colors of the theme in
    // use; null for an unknown type. The document owns the highlighter.
    static Highlighter *forFile(const QString &path, QTextDocument *document);

    Highlighter(const Language &language, const Theme::SyntaxColors &colors, QTextDocument *document);

protected:
    void highlightBlock(const QString &text) override;

private:
    // Marks [start, start + length) taken and colors it; a range that overlaps
    // a taken position is skipped whole.
    void colorRange(int start, int length, Kind kind, QByteArray *taken);
    // The spanning construct, from the block state of the line before.
    void colorSpan(const QString &text, QByteArray *taken);

    Language m_language;
    QTextCharFormat m_formats[5];  // by Kind
};
