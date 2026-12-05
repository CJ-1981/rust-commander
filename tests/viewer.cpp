#include <QApplication>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPointer>
#include <QSyntaxHighlighter>
#include <QTest>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextLayout>

#include <algorithm>
#include <cmath>

#include "app/Theme.h"
#include "helpers.h"
#include "viewer/Highlighter.h"
#include "viewer/ViewerWindow.h"

namespace {

// A text file in a temp folder, and the dialogs the viewer asks.
struct Fixture {
    QTemporaryDir root;
    QString path;
    QByteArray original;
    ScriptedDialogs dialogs;

    explicit Fixture(const QByteArray &content = "first line\nsecond line\n")
        : path(root.path() + "/notes.txt")
        , original(content)
    {
        writeFile(path, content);
    }

    // The file as it is on disk, byte for byte.
    QByteArray onDisk() const
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }
};

// Applies a color scheme for the scope it lives in; every test that changes
// the theme leaves "default" and System behind, also when a check in the
// middle fails.
struct TempTheme {
    TempTheme(Theme::Mode mode, const QString &scheme) { Theme::apply(mode, scheme); }
    ~TempTheme() { Theme::apply(Theme::Mode::System, QStringLiteral("default")); }
};

// WCAG relative luminance, and the contrast of two colors on its scale.
double luminanceOf(const QColor &color)
{
    const auto channel = [](double c) {
        return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * channel(color.redF()) + 0.7152 * channel(color.greenF())
           + 0.0722 * channel(color.blueF());
}

double contrastOf(const QColor &a, const QColor &b)
{
    return (std::max(luminanceOf(a), luminanceOf(b)) + 0.05)
           / (std::min(luminanceOf(a), luminanceOf(b)) + 0.05);
}

// The nine named schemes, and the mode each is applied with in the tests.
const struct {
    const char *name;
    Theme::Mode mode;
    bool dark;
} kSchemes[] = {
    {"default", Theme::Mode::Light, false},         {"default-dark", Theme::Mode::Dark, true},
    {"solarized-light", Theme::Mode::Light, false}, {"solarized-dark", Theme::Mode::Dark, true},
    {"monokai", Theme::Mode::Dark, true},           {"gruvbox-dark", Theme::Mode::Dark, true},
    {"dracula", Theme::Mode::Dark, true},           {"nord", Theme::Mode::Dark, true},
    {"one-dark", Theme::Mode::Dark, true},
};

// The texts of the colored ranges of one line, with the color of each.
QList<QPair<QString, QColor>> coloredTexts(const QTextDocument *document, int line)
{
    QList<QPair<QString, QColor>> result;
    const QTextBlock block = document->findBlockByNumber(line);
    const QString text = block.text();
    for (const QTextLayout::FormatRange &range : block.layout()->formats()) {
        result.append({text.mid(range.start, range.length), range.format.foreground().color()});
    }
    return result;
}

// The texts painted in exactly `color` on that line.
QStringList rangesOf(const QTextDocument *document, int line, const QColor &color)
{
    QStringList result;
    for (const auto &range : coloredTexts(document, line)) {
        if (range.second == color) {
            result.append(range.first);
        }
    }
    return result;
}

}  // namespace

class TestViewer : public QObject {
    Q_OBJECT

private slots:
    void showsAFileReadOnly();
    void editsAndSaves();
    void tabIndentsAndTheKeysStayInTheText();
    void closingWithChangesAsksFirst();
    void aFileThatIsNotText();

    // ---- added by the reviewer ----
    void reviewSavingAFileInAnotherEncoding();
    void reviewSavingKeepsTheBlankLinesAtTheEnd();

    // ---- Esc ----
    void escapeClosesTheViewer();
    void escapeOnAnEditorWithChangesAsksFirst();

    // ---- SPEC-VIEW-001: syntax highlighting ----
    void lightAndDarkGiveDifferentSyntaxColors();
    void syntaxColorsAreReadableOnEveryScheme();
    void aKeywordInsideAStringStaysAString();
    void anUnknownTypeHasNoColoredRanges();
    void everyKnownTypeResolvesToItsLanguage();
    void aBlockCommentIsColoredAcrossLines();
    void malformedInputIsColoredWithoutHarm();
    void aPythonTripleQuoteStringSpansLines();
    void anHtmlCommentSpansLines();
    void markdownHeadingsCodeAndLinksAreColored();
};

void TestViewer::escapeClosesTheViewer()
{
    Fixture f;
    QPointer<ViewerWindow> viewer = new ViewerWindow(f.path, ViewerWindow::Mode::View, f.dialogs);
    viewer->show();
    QVERIFY(QTest::qWaitForWindowExposed(viewer));
    QTest::keyClick(viewer, Qt::Key_Escape);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(viewer.isNull());
    QCOMPARE(f.dialogs.questions.size(), 0);
}

void TestViewer::escapeOnAnEditorWithChangesAsksFirst()
{
    // Cancel: Esc leaves the window up, exactly as closing with the mouse does.
    Fixture f;
    QPointer<ViewerWindow> viewer = new ViewerWindow(f.path, ViewerWindow::Mode::Edit, f.dialogs);
    viewer->show();
    QVERIFY(QTest::qWaitForWindowExposed(viewer));
    viewer->editor()->appendPlainText(QStringLiteral("kept"));
    f.dialogs.answer = Dialogs::Answer::Cancel;
    QTest::keyClick(viewer, Qt::Key_Escape);
    QVERIFY(!viewer.isNull());
    QVERIFY(viewer->isVisible());
    QCOMPARE(f.dialogs.questions.size(), 1);
}

void TestViewer::showsAFileReadOnly()
{
    Fixture f;
    ViewerWindow viewer(f.path, ViewerWindow::Mode::View, f.dialogs);
    QVERIFY(viewer.isText());
    QCOMPARE(viewer.editor()->toPlainText(), readFile(f.path));
    QVERIFY(viewer.editor()->isReadOnly());
    QVERIFY(!viewer.isModified());
    QVERIFY(viewer.windowTitle().contains(QStringLiteral("notes.txt")));
    QVERIFY(viewer.windowTitle().contains(QStringLiteral("Viewer")));
}

void TestViewer::editsAndSaves()
{
    // Korean, and a line ending that isn't the usual one.
    const QString text = QString::fromUtf8("첫 줄\r\nsecond\r\n");
    Fixture f(text.toUtf8());
    ViewerWindow viewer(f.path, ViewerWindow::Mode::Edit, f.dialogs);
    QVERIFY(!viewer.editor()->isReadOnly());
    // The text shows every line ending the same way.
    QCOMPARE(viewer.editor()->toPlainText(), QString::fromUtf8("첫 줄\nsecond\n"));
    QVERIFY(!viewer.isModified());
    // A newly opened file starts from the top.
    QCOMPARE(viewer.editor()->textCursor().position(), 0);

    // The whole text replaced by two lines.
    viewer.editor()->selectAll();
    viewer.editor()->insertPlainText(QStringLiteral("changed\nagain"));
    QVERIFY(viewer.isModified());
    QVERIFY(viewer.windowTitle().contains(QStringLiteral("*")));
    // Nothing is written until it is saved.
    QCOMPARE(f.onDisk(), f.original);

    QVERIFY(viewer.save());
    // ... with the line endings the file had.
    QCOMPARE(f.onDisk(), QByteArray("changed\r\nagain"));
    QVERIFY(!viewer.isModified());
    QVERIFY(!viewer.windowTitle().contains(QStringLiteral("*")));

    // Another new text, and again with the file's line endings.
    viewer.editor()->selectAll();
    viewer.editor()->insertPlainText(QStringLiteral("a\nb\nc\n"));
    QVERIFY(viewer.isModified());
    QVERIFY(viewer.save());
    QCOMPARE(f.onDisk(), QByteArray("a\r\nb\r\nc\r\n"));
}

void TestViewer::tabIndentsAndTheKeysStayInTheText()
{
    Fixture f;
    ViewerWindow viewer(f.path, ViewerWindow::Mode::Edit, f.dialogs);
    viewer.show();
    QVERIFY(QTest::qWaitForWindowExposed(&viewer));
    viewer.editor()->setFocus();
    viewer.editor()->moveCursor(QTextCursor::End);
    QCOMPARE(QApplication::focusWidget(), viewer.editor());

    QTest::keyClicks(viewer.editor(), "ab");
    QCOMPARE(QApplication::focusWidget(), viewer.editor());
    QTest::keyClick(viewer.editor(), Qt::Key_Tab);
    QTest::keyClicks(viewer.editor(), "c");

    QCOMPARE(viewer.editor()->toPlainText(), QStringLiteral("first line\nsecond line\nab\tc"));
    // After all that typing, the keys are still in the text.
    QCOMPARE(QApplication::focusWidget(), viewer.editor());
}

void TestViewer::closingWithChangesAsksFirst()
{
    // Cancel: the window stays.
    {
        Fixture f;
        QPointer<ViewerWindow> viewer = new ViewerWindow(f.path, ViewerWindow::Mode::Edit, f.dialogs);
        viewer->show();
        QVERIFY(QTest::qWaitForWindowExposed(viewer));
        viewer->editor()->appendPlainText(QStringLiteral("kept"));
        QVERIFY2(viewer->isModified(), "appending a line is a change");
        f.dialogs.answer = Dialogs::Answer::Cancel;
        viewer->close();
        QVERIFY(!viewer.isNull());
        QVERIFY(viewer->isVisible());
        QCOMPARE(readFile(f.path), QStringLiteral("first line\nsecond line\n"));
        QCOMPARE(f.dialogs.questions.size(), 1);
        // Nothing more is asked when there is nothing to save.
        viewer->editor()->document()->setModified(false);
        viewer->close();
        QVERIFY(viewer.isNull() || !viewer->isVisible());
    }

    // Don't save: the changes are dropped.
    {
        Fixture f;
        QPointer<ViewerWindow> viewer = ViewerWindow::open(f.path, ViewerWindow::Mode::Edit, f.dialogs, nullptr);
        viewer->editor()->appendPlainText(QStringLiteral("dropped"));
        QVERIFY(viewer->isModified());
        f.dialogs.answer = Dialogs::Answer::No;
        viewer->close();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(viewer.isNull());
        QCOMPARE(readFile(f.path), QStringLiteral("first line\nsecond line\n"));
    }

    // Save: the changes are in the file.
    {
        Fixture f;
        QPointer<ViewerWindow> viewer = ViewerWindow::open(f.path, ViewerWindow::Mode::Edit, f.dialogs, nullptr);
        viewer->editor()->appendPlainText(QStringLiteral("saved"));
        QVERIFY(viewer->isModified());
        f.dialogs.answer = Dialogs::Answer::Yes;
        viewer->close();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(viewer.isNull());
        // A new paragraph was added after the empty last line of the file.
        QCOMPARE(readFile(f.path), QStringLiteral("first line\nsecond line\n\nsaved"));
    }
}

void TestViewer::aFileThatIsNotText()
{
    Fixture f(QByteArray("text first\x00 then not", 20));
    ViewerWindow viewer(f.path, ViewerWindow::Mode::Edit, f.dialogs);
    QVERIFY(!viewer.isText());
    QVERIFY(viewer.editor()->isReadOnly());  // not even to edit
    QVERIFY(!viewer.isModified());
    // Nothing is saved over it.
    QVERIFY(viewer.save());
    QCOMPARE(f.onDisk(), f.original);

    // What can't be read is said so, and not written over either.
    ViewerWindow missing(f.root.path() + "/no-such-file", ViewerWindow::Mode::View, f.dialogs);
    QVERIFY(!missing.isText());
    QVERIFY(missing.editor()->toPlainText().contains(QStringLiteral("could not be read")));
}

// A text file in a single-byte encoding (Latin-1 here) is edited and saved.
void TestViewer::reviewSavingAFileInAnotherEncoding()
{
    Fixture f(QByteArray("caf\xE9 ol\xE9\n"));
    ViewerWindow viewer(f.path, ViewerWindow::Mode::Edit, f.dialogs);
    qInfo() << "shown:" << viewer.editor()->toPlainText() << "| read-only:" << viewer.editor()->isReadOnly();
    QVERIFY(viewer.isText());
    viewer.editor()->moveCursor(QTextCursor::End);
    viewer.editor()->insertPlainText(QStringLiteral("x"));
    QVERIFY(viewer.save());
    qInfo() << "on disk before:" << f.original.toHex() << "| after:" << f.onDisk().toHex();
    // The letters that were there must still be there.
    QVERIFY(f.onDisk().contains("caf"));
    QVERIFY(!f.onDisk().contains('\xEF'));
}

void TestViewer::reviewSavingKeepsTheBlankLinesAtTheEnd()
{
    Fixture f(QByteArray("a\n\n\n"));
    ViewerWindow viewer(f.path, ViewerWindow::Mode::Edit, f.dialogs);
    qInfo() << "text widget shows" << viewer.editor()->toPlainText().count(QChar('\n'))
            << "newlines for 3 in the file";
    viewer.editor()->moveCursor(QTextCursor::Start);
    viewer.editor()->insertPlainText(QStringLiteral("b"));
    QVERIFY(viewer.save());
    qInfo() << "on disk before:" << f.original.toHex() << "| after:" << f.onDisk().toHex();
    QCOMPARE(f.onDisk(), QByteArray("ba\n\n\n"));
}

// ---- SPEC-VIEW-001: syntax highlighting ----

void TestViewer::lightAndDarkGiveDifferentSyntaxColors()
{
    Theme::SyntaxColors lightColors;
    Theme::SyntaxColors darkColors;
    {
        TempTheme light(Theme::Mode::Light, QStringLiteral("default"));
        lightColors = Theme::syntaxColors();
    }
    {
        TempTheme dark(Theme::Mode::Dark, QStringLiteral("default-dark"));
        darkColors = Theme::syntaxColors();
    }
    // The kinds that must not be confused across the two sets.
    QVERIFY(lightColors.keyword != darkColors.keyword);
    QVERIFY(lightColors.comment != darkColors.comment);
    QVERIFY(lightColors.string != darkColors.string);

    // Every known scheme takes the light or the dark set, by its own darkness.
    for (const auto &scheme : kSchemes) {
        TempTheme guard(scheme.mode, QLatin1String(scheme.name));
        const Theme::SyntaxColors colors = Theme::syntaxColors();
        const Theme::SyntaxColors &expected = scheme.dark ? darkColors : lightColors;
        QCOMPARE(colors.keyword, expected.keyword);
        QCOMPARE(colors.string, expected.string);
        QCOMPARE(colors.comment, expected.comment);
        QCOMPARE(colors.number, expected.number);
        QCOMPARE(colors.preprocessor, expected.preprocessor);
    }
}

void TestViewer::syntaxColorsAreReadableOnEveryScheme()
{
    for (const auto &scheme : kSchemes) {
        TempTheme guard(scheme.mode, QLatin1String(scheme.name));
        const Theme::SyntaxColors colors = Theme::syntaxColors();
        const QColor base = QApplication::palette().base().color();
        // Body text readable, on this scheme's background.
        QVERIFY(contrastOf(colors.keyword, base) >= 4.5);
        QVERIFY(contrastOf(colors.string, base) >= 4.5);
        QVERIFY(contrastOf(colors.comment, base) >= 4.5);
        QVERIFY(contrastOf(colors.number, base) >= 4.5);
        QVERIFY(contrastOf(colors.preprocessor, base) >= 4.5);
        // Five kinds, five colors.
        QVERIFY(colors.keyword != colors.string);
        QVERIFY(colors.string != colors.comment);
        QVERIFY(colors.comment != colors.number);
        QVERIFY(colors.number != colors.preprocessor);
    }
}

void TestViewer::aKeywordInsideAStringStaysAString()
{
    QTextDocument doc;
    doc.setPlainText(QStringLiteral("const char *s = \"if (x) return\";"));
    const Highlighter::Language *cpp = Highlighter::languageFor(QStringLiteral("a.cpp"));
    QVERIFY(cpp != nullptr);
    Highlighter highlighter(*cpp, Theme::syntaxColors(), &doc);
    highlighter.rehighlight();

    const Theme::SyntaxColors colors = Theme::syntaxColors();
    // One string range, and the keywords inside stay inside it.
    const QStringList strings = rangesOf(&doc, 0, colors.string);
    QCOMPARE(strings.size(), 1);
    QVERIFY(strings.first().contains(QStringLiteral("if")));
    QVERIFY(strings.first().contains(QStringLiteral("return")));
    // The words outside the quotes are keywords, in the order they come.
    QCOMPARE(rangesOf(&doc, 0, colors.keyword), QStringList({"const", "char"}));
}

void TestViewer::anUnknownTypeHasNoColoredRanges()
{
    Fixture f("int main() { return 0; } // c\n");
    ViewerWindow viewer(f.path, ViewerWindow::Mode::Edit, f.dialogs);
    QVERIFY(viewer.isText());
    // Not one colored range anywhere: .txt is a type the app doesn't know.
    for (int line = 0; line < viewer.editor()->document()->blockCount(); ++line) {
        QVERIFY2(coloredTexts(viewer.editor()->document(), line).isEmpty(),
                 qPrintable(QStringLiteral("line %1").arg(line)));
    }
    QVERIFY(viewer.editor()->document()->findChildren<QSyntaxHighlighter *>().isEmpty());
    QCOMPARE(viewer.editor()->toPlainText(), readFile(f.path));
    QVERIFY(!viewer.isModified());

    // The resolver agrees: a .txt gets no highlighter.
    QTextDocument doc;
    QVERIFY(Highlighter::forFile(f.path, &doc) == nullptr);
    QVERIFY(doc.findChildren<QSyntaxHighlighter *>().isEmpty());
}

void TestViewer::everyKnownTypeResolvesToItsLanguage()
{
    const struct {
        const char *path;
        const char *language;
    } known[] = {
        {"a.c", "C/C++"},         {"a.cpp", "C/C++"},
        {"a.cc", "C/C++"},        {"a.cxx", "C/C++"},
        {"a.h", "C/C++"},         {"a.hpp", "C/C++"},
        {"a.hh", "C/C++"},        {"CMakeLists.txt", "CMake"},
        {"a.cmake", "CMake"},     {"a.md", "Markdown"},
        {"a.json", "JSON"},       {"a.ini", "INI/TOML"},
        {"a.toml", "INI/TOML"},   {"a.cfg", "INI/TOML"},
        {"a.conf", "INI/TOML"},   {"a.properties", "INI/TOML"},
        {"a.sh", "shell"},        {"a.bash", "shell"},
        {"a.zsh", "shell"},       {"Makefile", "shell"},
        {"MAKEFILE", "shell"},    {"a.py", "Python"},
        {"a.js", "JavaScript/TypeScript"},
        {"a.jsx", "JavaScript/TypeScript"},
        {"a.ts", "JavaScript/TypeScript"},
        {"a.tsx", "JavaScript/TypeScript"},
        {"a.mjs", "JavaScript/TypeScript"},
        {"a.rs", "Rust"},         {"a.html", "HTML"},
        {"a.htm", "HTML"},        {"a.css", "CSS"},
        {"a.xml", "XML"},         {"a.yml", "YAML"},
        {"a.yaml", "YAML"},       {"Dockerfile", "Dockerfile"},
        // Names are matched without regard to case.
        {"MAIN.CPP", "C/C++"},    {"CMAKELISTS.TXT", "CMake"},
    };
    for (const auto &entry : known) {
        const Highlighter::Language *language = Highlighter::languageFor(QLatin1String(entry.path));
        QVERIFY2(language != nullptr, entry.path);
        QCOMPARE(QLatin1String(language->name), QLatin1String(entry.language));
    }

    // And nothing is known about these.
    for (const char *path : {"a.txt", "noext", "CMakeLists.txt.bak", "README"}) {
        QVERIFY2(Highlighter::languageFor(QLatin1String(path)) == nullptr, path);
    }
}

void TestViewer::aBlockCommentIsColoredAcrossLines()
{
    const Theme::SyntaxColors colors = Theme::syntaxColors();

    // A comment over three lines: opened after code, closed before code.
    {
        QTextDocument doc;
        doc.setPlainText(QStringLiteral("int a; /* starts\nstill inside\nends */ int b;"));
        Highlighter highlighter(*Highlighter::languageFor(QStringLiteral("a.cpp")), colors, &doc);
        highlighter.rehighlight();
        // Line 0 is code up to the comment.
        QCOMPARE(rangesOf(&doc, 0, colors.keyword), QStringList({"int"}));
        QCOMPARE(rangesOf(&doc, 0, colors.comment), QStringList({QStringLiteral("/* starts")}));
        // Line 1 is nothing but comment, from column 0 to its end.
        using Colored = QList<QPair<QString, QColor>>;
        QCOMPARE(coloredTexts(&doc, 1),
                 Colored({{QStringLiteral("still inside"), colors.comment}}));
        // On line 2 the comment ends and the code after it colors again.
        QCOMPARE(rangesOf(&doc, 2, colors.comment), QStringList({QStringLiteral("ends */")}));
        QCOMPARE(rangesOf(&doc, 2, colors.keyword), QStringList({"int"}));
    }

    // A change on line 0 recolors the lines after it, and back again.
    {
        QTextDocument doc;
        // The edit-driven rehighlight runs over the document's layout; a plain
        // document makes one only when it is first asked for. A widget's
        // document always has one.
        doc.documentLayout();
        doc.setPlainText(QStringLiteral("int a;\nint b;\n"));
        Highlighter highlighter(*Highlighter::languageFor(QStringLiteral("a.cpp")), colors, &doc);
        highlighter.rehighlight();
        QCOMPARE(rangesOf(&doc, 1, colors.keyword), QStringList({"int"}));

        QTextCursor cursor(&doc);
        cursor.movePosition(QTextCursor::EndOfBlock);
        cursor.insertText(QStringLiteral(" /*"));
        QCoreApplication::processEvents();
        QCOMPARE(coloredTexts(&doc, 1).size(), 1);
        QCOMPARE(coloredTexts(&doc, 1).first().first, QStringLiteral("int b;"));
        QCOMPARE(coloredTexts(&doc, 1).first().second, colors.comment);

        doc.undo();
        QCoreApplication::processEvents();
        QCOMPARE(rangesOf(&doc, 1, colors.keyword), QStringList({"int"}));
        QCOMPARE(coloredTexts(&doc, 1).size(), 1);
    }
}

void TestViewer::malformedInputIsColoredWithoutHarm()
{
    const Theme::SyntaxColors colors = Theme::syntaxColors();
    const Highlighter::Language *cpp = Highlighter::languageFor(QStringLiteral("a.cpp"));
    QVERIFY(cpp != nullptr);

    // A block comment that never closes colors the rest of the document.
    {
        const QString text = QStringLiteral("int a; /* never closes\nint b;\n");
        QTextDocument doc;
        doc.setPlainText(text);
        Highlighter highlighter(*cpp, colors, &doc);
        highlighter.rehighlight();
        QCOMPARE(rangesOf(&doc, 1, colors.comment),
                 QStringList({QStringLiteral("int b;")}));
        // And whatever it colored, the text is the text it was given.
        QCOMPARE(doc.toPlainText(), text);
    }

    // A quote that never closes ends at the end of its line.
    {
        const QString text = QStringLiteral("const char *s = \"unterminated\nint c;\n");
        QTextDocument doc;
        doc.setPlainText(text);
        Highlighter highlighter(*cpp, colors, &doc);
        highlighter.rehighlight();
        QCOMPARE(rangesOf(&doc, 0, colors.string),
                 QStringList({QStringLiteral("\"unterminated")}));
        QCOMPARE(rangesOf(&doc, 1, colors.keyword), QStringList({"int"}));
        QCOMPARE(coloredTexts(&doc, 1).size(), 1);
        QCOMPARE(doc.toPlainText(), text);
    }

    // The empty, the very long, and the every-byte document all come back.
    {
        QTextDocument doc;
        doc.setPlainText(QString());
        Highlighter highlighter(*cpp, colors, &doc);
        highlighter.rehighlight();
        QCOMPARE(doc.toPlainText(), QString());

        QTextDocument longLine;
        longLine.setPlainText(QStringLiteral("x").repeated(100000));
        Highlighter longHighlighter(*cpp, colors, &longLine);
        longHighlighter.rehighlight();
        QCOMPARE(longLine.toPlainText().size(), 100000);

        QByteArray bytes;
        for (int value = 0; value < 256; ++value) {
            bytes.append(char(value));
        }
        QTextDocument everyByte;
        everyByte.setPlainText(QString::fromLatin1(bytes));
        // The document folds \r\n into \n; what must not change is the text
        // the highlighter was given.
        const QString shown = everyByte.toPlainText();
        Highlighter everyByteHighlighter(*cpp, colors, &everyByte);
        everyByteHighlighter.rehighlight();
        QCOMPARE(everyByte.toPlainText(), shown);
    }

    // A shell line that ends in a lone backslash, and one with an odd number
    // of quotes: nothing in shell reaches over the line, so the lines after
    // them are colored by their own text.
    {
        const QString text = QStringLiteral("echo one \\\necho two\necho \"odd\necho three\n");
        QTextDocument doc;
        doc.setPlainText(text);
        Highlighter highlighter(*Highlighter::languageFor(QStringLiteral("a.sh")), colors, &doc);
        highlighter.rehighlight();
        QCOMPARE(rangesOf(&doc, 1, colors.keyword), QStringList({"echo"}));
        QCOMPARE(coloredTexts(&doc, 1).size(), 1);
        // The odd quote colors to the end of its own line, and no further.
        QCOMPARE(rangesOf(&doc, 2, colors.string), QStringList({QStringLiteral("\"odd")}));
        QVERIFY(rangesOf(&doc, 3, colors.string).isEmpty());
        QCOMPARE(rangesOf(&doc, 3, colors.keyword), QStringList({"echo"}));
        QCOMPARE(doc.toPlainText(), text);
    }
}

void TestViewer::aPythonTripleQuoteStringSpansLines()
{
    QTextDocument doc;
    doc.setPlainText(QStringLiteral("s = \"\"\"line one\nline two # x\"\"\" + 1"));
    Highlighter highlighter(*Highlighter::languageFor(QStringLiteral("a.py")),
                            Theme::syntaxColors(), &doc);
    highlighter.rehighlight();
    const Theme::SyntaxColors colors = Theme::syntaxColors();
    // The string runs from the triple quotes over the line end, the # with it.
    QCOMPARE(rangesOf(&doc, 0, colors.string), QStringList({QStringLiteral("\"\"\"line one")}));
    QCOMPARE(rangesOf(&doc, 1, colors.string), QStringList({QStringLiteral("line two # x\"\"\"")}));
    QVERIFY(rangesOf(&doc, 1, colors.comment).isEmpty());
    // After the closing quotes the line is code again.
    QCOMPARE(rangesOf(&doc, 1, colors.number), QStringList({QStringLiteral("1")}));
}

void TestViewer::anHtmlCommentSpansLines()
{
    QTextDocument doc;
    doc.setPlainText(QStringLiteral("<p>a</p> <!-- starts\nends --> <b>x</b>"));
    Highlighter highlighter(*Highlighter::languageFor(QStringLiteral("a.html")),
                            Theme::syntaxColors(), &doc);
    highlighter.rehighlight();
    const Theme::SyntaxColors colors = Theme::syntaxColors();
    QCOMPARE(rangesOf(&doc, 0, colors.comment), QStringList({QStringLiteral("<!-- starts")}));
    QCOMPARE(rangesOf(&doc, 1, colors.comment), QStringList({QStringLiteral("ends -->")}));
    // The tag names are keywords, the text between them is plain.
    QCOMPARE(rangesOf(&doc, 0, colors.keyword), QStringList({"p", "p"}));
    QCOMPARE(rangesOf(&doc, 1, colors.keyword), QStringList({"b", "b"}));
}

void TestViewer::markdownHeadingsCodeAndLinksAreColored()
{
    QTextDocument doc;
    doc.setPlainText(QStringLiteral("# Title\n\nSome *em* and `code` and [link](http://x).\n\n"
                                    "```cpp\nint y;\n```\n"));
    Highlighter highlighter(*Highlighter::languageFor(QStringLiteral("a.md")),
                            Theme::syntaxColors(), &doc);
    highlighter.rehighlight();
    const Theme::SyntaxColors colors = Theme::syntaxColors();
    QCOMPARE(rangesOf(&doc, 0, colors.keyword), QStringList({QStringLiteral("# Title")}));
    // The fenced lines are colored, the code inside the fence is not.
    QCOMPARE(rangesOf(&doc, 4, colors.comment), QStringList({QStringLiteral("```cpp")}));
    QCOMPARE(rangesOf(&doc, 6, colors.comment), QStringList({QStringLiteral("```")}));
    QVERIFY(coloredTexts(&doc, 5).isEmpty());
    // On the text line: the link as a whole, the code span, the markers only.
    QCOMPARE(rangesOf(&doc, 2, colors.string), QStringList({QStringLiteral("[link](http://x)")}));
    QVERIFY(rangesOf(&doc, 2, colors.comment).contains(QStringLiteral("`code`")));
    QCOMPARE(rangesOf(&doc, 2, colors.keyword), QStringList({"*", "*"}));
}

QTEST_MAIN(TestViewer)
#include "viewer.moc"
