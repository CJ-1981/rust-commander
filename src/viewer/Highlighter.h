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

    // A language of the table: the file names that mean it outright
    // (CMakeLists.txt, Makefile, Dockerfile), its extensions without the dot,
    // and its rules in the order they are applied.
    struct Language {
        const char *name;
        QStringList fileNames;
        QStringList extensions;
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
    Language m_language;
    QTextCharFormat m_formats[5];  // by Kind
};
