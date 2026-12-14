#include <QApplication>
#include <QElapsedTimer>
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
#include "viewer/NumberedTextEdit.h"
#include "viewer/ViewerWindow.h"

#include <QFileSystemWatcher>
#include <QImage>
#include <QLineEdit>
#include <QToolButton>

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
    return ((std::max)(luminanceOf(a), luminanceOf(b)) + 0.05)
           / ((std::min)(luminanceOf(a), luminanceOf(b)) + 0.05);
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
    void keywordsAndCommentsAreColoredInCppInViewAndEdit();
    void aLargeFileOpensAndIsColoredInTime();
    void aHighlightedFileSavesTheSameBytes();
    void aFileThatIsNotTextGetsNoHighlighter();

    // ---- SPEC-EDIT-001: line numbers, find/replace, reload ----
    void lineNumbersShowInViewAndEdit();
    void theCursorLinesNumberIsBrighter();
    void aFileThatIsNotTextShowsNoNumbersAndNoBar();
    void findOpensAndEscapeGivesTheKeyboardBack();
    void typingHighlightsEveryMatchAndClearingClearsThem();
    void nextAndPreviousMoveAndWrap();
    void caseAndWholeWordsChoicesNarrowTheMatches();
    void replaceKeepsTheEncodingAndTheEndings();
    void aFileChangedOutsideReloadsAndKeepsThePlace();
    void aChangeOutsideAsksWhenThereAreUnsavedChanges();
    void theWindowsOwnSaveAsksNothing();
    void theViewerProtectionsHold();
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

    // A window on a known type, on the other hand, has exactly one.
    const QString codePath = f.root.path() + QStringLiteral("/code.cpp");
    writeFile(codePath, "int main() { return 0; } // c\n");
    ViewerWindow code(codePath, ViewerWindow::Mode::Edit, f.dialogs);
    QTRY_VERIFY(!coloredTexts(code.editor()->document(), 0).isEmpty());
    QCOMPARE(code.editor()->document()->findChildren<QSyntaxHighlighter *>().size(), 1);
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

void TestViewer::keywordsAndCommentsAreColoredInCppInViewAndEdit()
{
    const Theme::SyntaxColors colors = Theme::syntaxColors();
    Fixture f;
    const QString path = f.root.path() + QStringLiteral("/code.cpp");
    writeFile(path, "int main() {\n    // say it\n    return 0;\n}\n");

    // The viewer (F3).
    {
        ViewerWindow viewer(path, ViewerWindow::Mode::View, f.dialogs);
        QVERIFY(viewer.isText());
        QVERIFY(viewer.editor()->isReadOnly());
        // The coloring arrives with the first pass over the document.
        QTRY_VERIFY(!coloredTexts(viewer.editor()->document(), 0).isEmpty());
        // Line 0: the keyword, and nothing over main or the parentheses.
        QCOMPARE(rangesOf(viewer.editor()->document(), 0, colors.keyword),
                 QStringList({"int"}));
        QCOMPARE(coloredTexts(viewer.editor()->document(), 0).size(), 1);
        // Line 1 is one comment range.
        QCOMPARE(rangesOf(viewer.editor()->document(), 1, colors.comment),
                 QStringList({QStringLiteral("// say it")}));
        // Line 2: return and the 0 after it.
        QCOMPARE(rangesOf(viewer.editor()->document(), 2, colors.keyword),
                 QStringList({"return"}));
        QCOMPARE(rangesOf(viewer.editor()->document(), 2, colors.number),
                 QStringList({"0"}));
        QVERIFY(!viewer.isModified());
    }

    // The editor (F4), in a fresh window.
    {
        ViewerWindow editor(path, ViewerWindow::Mode::Edit, f.dialogs);
        QVERIFY(editor.isText());
        QVERIFY(!editor.editor()->isReadOnly());
        QTRY_VERIFY(!coloredTexts(editor.editor()->document(), 0).isEmpty());
        QCOMPARE(rangesOf(editor.editor()->document(), 0, colors.keyword),
                 QStringList({"int"}));
        QCOMPARE(rangesOf(editor.editor()->document(), 1, colors.comment),
                 QStringList({QStringLiteral("// say it")}));
        QCOMPARE(rangesOf(editor.editor()->document(), 2, colors.keyword),
                 QStringList({"return"}));
        QVERIFY(!editor.isModified());
    }
}

void TestViewer::aLargeFileOpensAndIsColoredInTime()
{
    // 10,000 lines of the same shape.
    QString text;
    text.reserve(10000 * 32);
    for (int line = 0; line < 10000; ++line) {
        text += QStringLiteral("int i%1 = %1; // line %1\n").arg(line);
    }
    Fixture f;
    const QString path = f.root.path() + QStringLiteral("/big.cpp");
    writeFile(path, text.toUtf8());

    QElapsedTimer timer;
    timer.start();
    ViewerWindow viewer(path, ViewerWindow::Mode::View, f.dialogs);
    QVERIFY(viewer.isText());

    // The 5 s is a liveness bound: Qt colors the whole document in one pass.
    QTRY_VERIFY_WITH_TIMEOUT(!coloredTexts(viewer.editor()->document(), 0).isEmpty(), 5000);
    qInfo() << "big.cpp open and line 0 colored in" << timer.elapsed() << "ms";

    const Theme::SyntaxColors colors = Theme::syntaxColors();
    QCOMPARE(rangesOf(viewer.editor()->document(), 0, colors.keyword),
             QStringList({"int"}));
    QVERIFY(!rangesOf(viewer.editor()->document(), 0, colors.comment).isEmpty());
    QCOMPARE(rangesOf(viewer.editor()->document(), 9999, colors.keyword),
             QStringList({"int"}));
    QVERIFY(!rangesOf(viewer.editor()->document(), 9999, colors.comment).isEmpty());
}

void TestViewer::aHighlightedFileSavesTheSameBytes()
{
    const QByteArray content = "int a;\nint b;\n";
    Fixture f;
    const QString cppPath = f.root.path() + QStringLiteral("/code.cpp");
    const QString txtPath = f.root.path() + QStringLiteral("/code.txt");
    writeFile(cppPath, content);
    writeFile(txtPath, content);

    // The same edit on both, at the same cursor position.
    {
        ViewerWindow viewer(cppPath, ViewerWindow::Mode::Edit, f.dialogs);
        QTRY_VERIFY(!coloredTexts(viewer.editor()->document(), 0).isEmpty());
        QTextCursor cursor(viewer.editor()->document());
        cursor.setPosition(5);
        viewer.editor()->setTextCursor(cursor);
        viewer.editor()->insertPlainText(QStringLiteral("x"));
        QVERIFY(viewer.save());
        QFile saved(cppPath);
        QVERIFY(saved.open(QIODevice::ReadOnly));
        QCOMPARE(saved.readAll(), QByteArray("int ax;\nint b;\n"));
    }
    {
        ViewerWindow viewer(txtPath, ViewerWindow::Mode::Edit, f.dialogs);
        QVERIFY(coloredTexts(viewer.editor()->document(), 0).isEmpty());
        QTextCursor cursor(viewer.editor()->document());
        cursor.setPosition(5);
        viewer.editor()->setTextCursor(cursor);
        viewer.editor()->insertPlainText(QStringLiteral("x"));
        QVERIFY(viewer.save());
        QFile saved(txtPath);
        QVERIFY(saved.open(QIODevice::ReadOnly));
        QCOMPARE(saved.readAll(), QByteArray("int ax;\nint b;\n"));
    }

    // A Latin-1 file with \r\n: the letters survive, the endings too.
    {
        const QByteArray latin = "caf\xE9\r\nx\r\n";
        const QString latinCpp = f.root.path() + QStringLiteral("/latin.cpp");
        const QString latinTxt = f.root.path() + QStringLiteral("/latin.txt");
        writeFile(latinCpp, latin);
        writeFile(latinTxt, latin);
        ViewerWindow viewer(latinCpp, ViewerWindow::Mode::Edit, f.dialogs);
        ViewerWindow plain(latinTxt, ViewerWindow::Mode::Edit, f.dialogs);
        viewer.editor()->moveCursor(QTextCursor::End);
        viewer.editor()->insertPlainText(QStringLiteral("x"));
        plain.editor()->moveCursor(QTextCursor::End);
        plain.editor()->insertPlainText(QStringLiteral("x"));
        QVERIFY(viewer.save());
        QVERIFY(plain.save());

        QFile one(latinCpp);
        QVERIFY(one.open(QIODevice::ReadOnly));
        const QByteArray savedCpp = one.readAll();
        QFile two(latinTxt);
        QVERIFY(two.open(QIODevice::ReadOnly));
        const QByteArray savedTxt = two.readAll();
        QCOMPARE(savedCpp, savedTxt);
        QCOMPARE(savedCpp, QByteArray("caf\xE9\r\nx\r\nx"));
        QVERIFY(savedCpp.contains('\xE9'));
        QVERIFY(!savedCpp.contains('\xEF'));
    }
}

void TestViewer::aFileThatIsNotTextGetsNoHighlighter()
{
    // A known type by name, but not text: it keeps the placeholder and is
    // left alone.
    Fixture f;
    const QString path = f.root.path() + QStringLiteral("/photo.cpp");
    const QByteArray bytes("text first\x00 then not", 20);
    writeFile(path, bytes);

    ViewerWindow viewer(path, ViewerWindow::Mode::View, f.dialogs);
    QVERIFY(!viewer.isText());
    QVERIFY(viewer.editor()->document()->findChildren<QSyntaxHighlighter *>().isEmpty());
    QVERIFY(viewer.editor()->toPlainText().contains(QStringLiteral("Not a text file")));
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), bytes);
}

namespace {

void rewrite(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    QCOMPARE(file.write(bytes), bytes.size());
    file.close();
}

}  // namespace

void TestViewer::lineNumbersShowInViewAndEdit()
{
    Fixture f;
    const QString path10 = f.root.path() + QStringLiteral("/small.cpp");
    QByteArray smallBytes;
    for (int i = 1; i <= 10; ++i) {
        smallBytes += QByteArray("int line") + QByteArray::number(i) + " = 0;\n";
    }
    writeFile(path10, smallBytes);

    const QString path1000 = f.root.path() + QStringLiteral("/large.cpp");
    QByteArray largeBytes;
    for (int i = 1; i <= 1000; ++i) {
        largeBytes += QByteArray("int line") + QByteArray::number(i) + " = 0;\n";
    }
    writeFile(path1000, largeBytes);

    for (ViewerWindow::Mode mode : {ViewerWindow::Mode::View, ViewerWindow::Mode::Edit}) {
        ViewerWindow w10(path10, mode, f.dialogs);
        w10.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w10));
        auto *ed10 = static_cast<NumberedTextEdit *>(w10.editor());
        QVERIFY(ed10->lineNumberAreaWidth() > 0);
        auto *area = ed10->findChild<QWidget *>(QStringLiteral("lineNumberArea"));
        QVERIFY(area != nullptr);
        QVERIFY(area->isVisible());
        QVERIFY(!w10.isModified());
        QCOMPARE(ed10->toPlainText(), QString::fromUtf8(smallBytes));

        const QImage img = area->grab().toImage();
        QVERIFY(!img.isNull());
        const QRgb firstPixel = img.pixel(0, 0);
        bool hasDifferentPixel = false;
        for (int y = 0; y < img.height() && !hasDifferentPixel; ++y) {
            for (int x = 0; x < img.width(); ++x) {
                if (img.pixel(x, y) != firstPixel) {
                    hasDifferentPixel = true;
                    break;
                }
            }
        }
        QVERIFY(hasDifferentPixel);

        ViewerWindow w1000(path1000, mode, f.dialogs);
        w1000.show();
        auto *ed1000 = static_cast<NumberedTextEdit *>(w1000.editor());
        QVERIFY(ed1000->lineNumberAreaWidth() > ed10->lineNumberAreaWidth());
    }
}

void TestViewer::theCursorLinesNumberIsBrighter()
{
    Fixture f;
    const QString path = f.root.path() + QStringLiteral("/lines.cpp");
    writeFile(path, "line0\nline1\nline2\nline3\n");

    ViewerWindow w(path, ViewerWindow::Mode::Edit, f.dialogs);
    auto *ed = static_cast<NumberedTextEdit *>(w.editor());

    QCOMPARE(ed->numberColorForLine(0), Theme::accent());
    QCOMPARE(ed->numberColorForLine(1), Theme::muted());
    QCOMPARE(ed->numberColorForLine(2), Theme::muted());

    QTextCursor c = ed->textCursor();
    c.movePosition(QTextCursor::Down);
    c.movePosition(QTextCursor::Down);
    ed->setTextCursor(c);

    QCOMPARE(ed->numberColorForLine(0), Theme::muted());
    QCOMPARE(ed->numberColorForLine(2), Theme::accent());

    {
        TempTheme light(Theme::Mode::Light, QStringLiteral("default"));
        QCOMPARE(ed->numberColorForLine(2), Theme::accent());
        QCOMPARE(ed->numberColorForLine(0), Theme::muted());
    }
    {
        TempTheme dark(Theme::Mode::Dark, QStringLiteral("default-dark"));
        QCOMPARE(ed->numberColorForLine(2), Theme::accent());
        QCOMPARE(ed->numberColorForLine(0), Theme::muted());
    }
}

void TestViewer::aFileThatIsNotTextShowsNoNumbersAndNoBar()
{
    Fixture f;
    const QString path = f.root.path() + QStringLiteral("/photo.cpp");
    const QByteArray bytes("text first\x00 then not", 20);
    writeFile(path, bytes);

    ViewerWindow w(path, ViewerWindow::Mode::Edit, f.dialogs);
    w.show();
    QVERIFY(!w.isText());
    QVERIFY(w.editor()->toPlainText().contains(QStringLiteral("Not a text file")));
    auto *ed = static_cast<NumberedTextEdit *>(w.editor());
    QCOMPARE(ed->lineNumberAreaWidth(), 0);
    auto *area = ed->findChild<QWidget *>(QStringLiteral("lineNumberArea"));
    QVERIFY(!area || !area->isVisible());
    QVERIFY(w.findChildren<QFileSystemWatcher *>().isEmpty());

    QTest::keyClick(&w, Qt::Key_F, Qt::ControlModifier);
    auto *bar = w.findChild<QWidget *>(QStringLiteral("findBar"));
    QVERIFY(!bar || !bar->isVisible());
}

void TestViewer::findOpensAndEscapeGivesTheKeyboardBack()
{
    Fixture f;
    const QString path = f.root.path() + QStringLiteral("/code.txt");
    writeFile(path, "hello world\nsecond line\n");

    {
        ViewerWindow viewer(path, ViewerWindow::Mode::View, f.dialogs);
        viewer.show();
        QVERIFY(QTest::qWaitForWindowExposed(&viewer));
        QTest::keyClick(viewer.editor(), Qt::Key_F, Qt::ControlModifier);
        auto *bar = viewer.findChild<QWidget *>(QStringLiteral("findBar"));
        auto *field = viewer.findChild<QLineEdit *>(QStringLiteral("findField"));
        QVERIFY(bar && bar->isVisible());
        QVERIFY(field && field->hasFocus());

        QTest::keyClicks(field, QStringLiteral("hello"));
        QCOMPARE(field->text(), QStringLiteral("hello"));

        QTest::keyClick(field, Qt::Key_Escape);
        QVERIFY(!bar->isVisible());
        QVERIFY(viewer.editor()->hasFocus());
        QVERIFY(f.dialogs.questions.isEmpty());
    }

    {
        ViewerWindow editor(path, ViewerWindow::Mode::Edit, f.dialogs);
        editor.show();
        QVERIFY(QTest::qWaitForWindowExposed(&editor));
        QTest::keyClick(editor.editor(), Qt::Key_F, Qt::ControlModifier);
        auto *bar = editor.findChild<QWidget *>(QStringLiteral("findBar"));
        auto *field = editor.findChild<QLineEdit *>(QStringLiteral("findField"));
        QVERIFY(bar && bar->isVisible());
        QVERIFY(field && field->hasFocus());

        QTest::keyClick(field, Qt::Key_Escape);
        QVERIFY(!bar->isVisible());
        QVERIFY(editor.editor()->hasFocus());

        editor.editor()->insertPlainText(QStringLiteral("x"));
        QVERIFY(editor.isModified());
        f.dialogs.answer = Dialogs::Answer::Cancel;
        QTest::keyClick(editor.editor(), Qt::Key_Escape);
        QCOMPARE(f.dialogs.questions.size(), 1);
    }
}

void TestViewer::typingHighlightsEveryMatchAndClearingClearsThem()
{
    Fixture f;
    const QString path = f.root.path() + QStringLiteral("/matches.txt");
    writeFile(path, "needle NEEDLE needles a.c abc\n");

    ViewerWindow w(path, ViewerWindow::Mode::View, f.dialogs);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QTest::keyClick(w.editor(), Qt::Key_F, Qt::ControlModifier);
    auto *field = w.findChild<QLineEdit *>(QStringLiteral("findField"));
    QVERIFY(field != nullptr);

    field->setText(QStringLiteral("needle"));
    QCOMPARE(w.editor()->extraSelections().size(), 3);

    field->setText(QStringLiteral("NEEDLE"));
    QCOMPARE(w.editor()->extraSelections().size(), 3);

    field->setText(QStringLiteral("a.c"));
    const auto dotMatches = w.editor()->extraSelections();
    QCOMPARE(dotMatches.size(), 1);
    QCOMPARE(dotMatches.first().cursor.selectedText(), QStringLiteral("a.c"));

    field->clear();
    QCOMPARE(w.editor()->extraSelections().size(), 0);
    const int posBefore = w.editor()->textCursor().position();
    QTest::keyClick(field, Qt::Key_Return);
    QCOMPARE(w.editor()->textCursor().position(), posBefore);

    field->setText(QStringLiteral("zzzz"));
    QCOMPARE(w.editor()->extraSelections().size(), 0);
    QTest::keyClick(field, Qt::Key_Return);
    QCOMPARE(w.editor()->textCursor().position(), posBefore);

    QVERIFY(!w.isModified());
    QCOMPARE(w.editor()->toPlainText(), QStringLiteral("needle NEEDLE needles a.c abc\n"));

    const QString emptyPath = f.root.path() + QStringLiteral("/empty.txt");
    writeFile(emptyPath, "");
    ViewerWindow emptyWin(emptyPath, ViewerWindow::Mode::View, f.dialogs);
    emptyWin.show();
    QTest::keyClick(emptyWin.editor(), Qt::Key_F, Qt::ControlModifier);
    auto *emptyField = emptyWin.findChild<QLineEdit *>(QStringLiteral("findField"));
    emptyField->setText(QStringLiteral("a"));
    QCOMPARE(emptyWin.editor()->extraSelections().size(), 0);
    QTest::keyClick(emptyField, Qt::Key_Return);
    QCOMPARE(emptyWin.editor()->textCursor().position(), 0);
}

void TestViewer::nextAndPreviousMoveAndWrap()
{
    Fixture f;
    const QString path = f.root.path() + QStringLiteral("/wrap.txt");
    writeFile(path, "go one go two go three\n");

    ViewerWindow w(path, ViewerWindow::Mode::View, f.dialogs);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QTest::keyClick(w.editor(), Qt::Key_F, Qt::ControlModifier);
    auto *field = w.findChild<QLineEdit *>(QStringLiteral("findField"));
    field->setText(QStringLiteral("go"));

    QTest::keyClick(field, Qt::Key_Return);
    QCOMPARE(w.editor()->textCursor().selectionStart(), 0);
    QTest::keyClick(field, Qt::Key_Return);
    QCOMPARE(w.editor()->textCursor().selectionStart(), 7);
    QTest::keyClick(field, Qt::Key_Return);
    QCOMPARE(w.editor()->textCursor().selectionStart(), 14);
    QTest::keyClick(field, Qt::Key_Return);
    QCOMPARE(w.editor()->textCursor().selectionStart(), 0);

    const auto sels = w.editor()->extraSelections();
    QCOMPARE(sels.size(), 3);
    QCOMPARE(sels[0].format.background().color(), Theme::accent());
    QCOMPARE(sels[1].format.background().color(), Theme::hover());
    QCOMPARE(sels[2].format.background().color(), Theme::hover());

    QTest::keyClick(field, Qt::Key_Return, Qt::ShiftModifier);
    QCOMPARE(w.editor()->textCursor().selectionStart(), 14);
    QTest::keyClick(field, Qt::Key_Return, Qt::ShiftModifier);
    QCOMPARE(w.editor()->textCursor().selectionStart(), 7);
}

void TestViewer::caseAndWholeWordsChoicesNarrowTheMatches()
{
    Fixture f;
    const QString path = f.root.path() + QStringLiteral("/choices.txt");
    writeFile(path, "Word word wordy\n");

    ViewerWindow w(path, ViewerWindow::Mode::View, f.dialogs);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QTest::keyClick(w.editor(), Qt::Key_F, Qt::ControlModifier);
    auto *field = w.findChild<QLineEdit *>(QStringLiteral("findField"));
    auto *caseBtn = w.findChild<QToolButton *>(QStringLiteral("findCase"));
    auto *wordsBtn = w.findChild<QToolButton *>(QStringLiteral("findWords"));
    QVERIFY(field && caseBtn && wordsBtn);

    field->setText(QStringLiteral("word"));
    QCOMPARE(w.editor()->extraSelections().size(), 3);

    caseBtn->setChecked(true);
    QCOMPARE(w.editor()->extraSelections().size(), 2);

    wordsBtn->setChecked(true);
    QCOMPARE(w.editor()->extraSelections().size(), 1);
    QCOMPARE(w.editor()->extraSelections().first().cursor.selectionStart(), 5);

    caseBtn->setChecked(false);
    QCOMPARE(w.editor()->extraSelections().size(), 2);

    wordsBtn->setChecked(false);
    QCOMPARE(w.editor()->extraSelections().size(), 3);

    caseBtn->setChecked(true);
    field->setText(QStringLiteral("wor"));
    QCOMPARE(w.editor()->extraSelections().size(), 2);
}

void TestViewer::replaceKeepsTheEncodingAndTheEndings()
{
    Fixture f;
    const QString path = f.root.path() + QStringLiteral("/code.txt");
    writeFile(path, "a go\r\nb go\r\nc\r\n");

    ViewerWindow w(path, ViewerWindow::Mode::Edit, f.dialogs);
    w.show();
    QTest::keyClick(w.editor(), Qt::Key_F, Qt::ControlModifier);
    auto *field = w.findChild<QLineEdit *>(QStringLiteral("findField"));
    auto *replaceField = w.findChild<QLineEdit *>(QStringLiteral("findReplace"));
    auto *replaceBtn = w.findChild<QToolButton *>(QStringLiteral("findReplaceOne"));
    auto *replaceAllBtn = w.findChild<QToolButton *>(QStringLiteral("findReplaceAll"));
    QVERIFY(field && replaceField && replaceBtn && replaceAllBtn);

    field->setText(QStringLiteral("go"));
    replaceField->setText(QStringLiteral("went"));
    replaceBtn->click();
    QCOMPARE(w.editor()->toPlainText(), QStringLiteral("a went\nb go\nc\n"));
    QVERIFY(w.isModified());

    field->setText(QStringLiteral("went"));
    replaceField->setText(QStringLiteral("go"));
    replaceBtn->click();
    QCOMPARE(w.editor()->toPlainText(), QStringLiteral("a go\nb go\nc\n"));

    field->setText(QStringLiteral("go"));
    replaceField->setText(QStringLiteral("gogo"));
    replaceAllBtn->click();
    QCOMPARE(w.editor()->toPlainText(), QStringLiteral("a gogo\nb gogo\nc\n"));

    w.editor()->undo();
    QCOMPARE(w.editor()->toPlainText(), QStringLiteral("a go\nb go\nc\n"));

    replaceField->setText(QStringLiteral("went"));
    replaceAllBtn->click();
    QVERIFY(w.save());
    QFile savedFile(path);
    QVERIFY(savedFile.open(QIODevice::ReadOnly));
    QCOMPARE(savedFile.readAll(), QByteArray("a went\r\nb went\r\nc\r\n"));

    const QString latinPath = f.root.path() + QStringLiteral("/latin.txt");
    writeFile(latinPath, "caf\xE9\r\ngo\r\ngo");
    ViewerWindow latinWin(latinPath, ViewerWindow::Mode::Edit, f.dialogs);
    latinWin.show();
    QTest::keyClick(latinWin.editor(), Qt::Key_F, Qt::ControlModifier);
    latinWin.findChild<QLineEdit *>(QStringLiteral("findField"))->setText(QStringLiteral("go"));
    latinWin.findChild<QLineEdit *>(QStringLiteral("findReplace"))->setText(QStringLiteral("x"));
    latinWin.findChild<QToolButton *>(QStringLiteral("findReplaceAll"))->click();
    QVERIFY(latinWin.save());
    QFile latinSaved(latinPath);
    QVERIFY(latinSaved.open(QIODevice::ReadOnly));
    const QByteArray latinBytes = latinSaved.readAll();
    QCOMPARE(latinBytes, QByteArray("caf\xE9\r\nx\r\nx"));
    QVERIFY(latinBytes.contains('\xE9'));
    QVERIFY(!latinBytes.contains('\xEF'));

    ViewerWindow viewer(path, ViewerWindow::Mode::View, f.dialogs);
    viewer.show();
    QTest::keyClick(viewer.editor(), Qt::Key_F, Qt::ControlModifier);
    QVERIFY(!viewer.findChild<QLineEdit *>(QStringLiteral("findReplace")));
    QVERIFY(!viewer.findChild<QToolButton *>(QStringLiteral("findReplaceOne")));
    QVERIFY(!viewer.findChild<QToolButton *>(QStringLiteral("findReplaceAll")));
}

void TestViewer::aFileChangedOutsideReloadsAndKeepsThePlace()
{
    Fixture f;
    const QString path = f.root.path() + QStringLiteral("/reload.txt");
    writeFile(path, "line0\nline1\nline2\n");

    ViewerWindow editor(path, ViewerWindow::Mode::Edit, f.dialogs);
    ViewerWindow viewer(path, ViewerWindow::Mode::View, f.dialogs);

    QTextCursor c = editor.editor()->textCursor();
    c.movePosition(QTextCursor::Down);
    editor.editor()->setTextCursor(c);
    QCOMPARE(editor.editor()->textCursor().blockNumber(), 1);

    rewrite(path, "new0\nnew1\nnew2\nnew3\nnew4\n");
    QTRY_VERIFY_WITH_TIMEOUT(editor.editor()->toPlainText().startsWith(QStringLiteral("new0")), 3000);
    QTRY_VERIFY_WITH_TIMEOUT(viewer.editor()->toPlainText().startsWith(QStringLiteral("new0")), 3000);
    QVERIFY(f.dialogs.questions.isEmpty());
    QVERIFY(!editor.isModified());
    QCOMPARE(editor.editor()->textCursor().blockNumber(), 1);

    c = editor.editor()->textCursor();
    c.movePosition(QTextCursor::Down);
    editor.editor()->setTextCursor(c);
    QCOMPARE(editor.editor()->textCursor().blockNumber(), 2);

    rewrite(path, "onlyone");
    QTRY_COMPARE_WITH_TIMEOUT(editor.editor()->toPlainText(), QStringLiteral("onlyone"), 3000);
    QCOMPARE(editor.editor()->textCursor().blockNumber(), 0);
}

void TestViewer::aChangeOutsideAsksWhenThereAreUnsavedChanges()
{
    Fixture f;
    const QString path = f.root.path() + QStringLiteral("/ask.txt");
    writeFile(path, "initial\n");

    ViewerWindow w(path, ViewerWindow::Mode::Edit, f.dialogs);
    w.editor()->insertPlainText(QStringLiteral("edited "));
    QVERIFY(w.isModified());

    f.dialogs.answer = Dialogs::Answer::No;
    rewrite(path, "outside1\n");
    QTRY_COMPARE_WITH_TIMEOUT(f.dialogs.questions.size(), 1, 3000);
    QVERIFY(w.isModified());
    QVERIFY(w.editor()->toPlainText().startsWith(QStringLiteral("edited ")));

    f.dialogs.answer = Dialogs::Answer::Cancel;
    rewrite(path, "outside2\n");
    QTRY_COMPARE_WITH_TIMEOUT(f.dialogs.questions.size(), 2, 3000);
    QVERIFY(w.isModified());
    QVERIFY(w.editor()->toPlainText().startsWith(QStringLiteral("edited ")));

    f.dialogs.answer = Dialogs::Answer::Yes;
    rewrite(path, "outside3\n");
    rewrite(path, "outside4\n");
    QTRY_COMPARE_WITH_TIMEOUT(f.dialogs.questions.size(), 3, 3000);
    QCOMPARE(w.editor()->toPlainText(), QStringLiteral("outside4\n"));
    QVERIFY(!w.isModified());
}

void TestViewer::theWindowsOwnSaveAsksNothing()
{
    Fixture f;
    const QString lfPath = f.root.path() + QStringLiteral("/lf.txt");
    const QString crlfPath = f.root.path() + QStringLiteral("/crlf.txt");
    const QString latinPath = f.root.path() + QStringLiteral("/latin.txt");
    writeFile(lfPath, "one\n");
    writeFile(crlfPath, "two\r\n");
    writeFile(latinPath, "caf\xE9\r\n");

    ViewerWindow wLf(lfPath, ViewerWindow::Mode::Edit, f.dialogs);
    ViewerWindow wCrlf(crlfPath, ViewerWindow::Mode::Edit, f.dialogs);
    ViewerWindow wLatin(latinPath, ViewerWindow::Mode::Edit, f.dialogs);

    wLf.editor()->insertPlainText(QStringLiteral("a "));
    wCrlf.editor()->insertPlainText(QStringLiteral("b "));
    wLatin.editor()->insertPlainText(QStringLiteral("c "));

    QVERIFY(wLf.save());
    QVERIFY(wCrlf.save());
    QVERIFY(wLatin.save());

    QTest::qWait(300);
    QVERIFY(f.dialogs.questions.isEmpty());
    QVERIFY(!wLf.isModified());
    QVERIFY(!wCrlf.isModified());
    QVERIFY(!wLatin.isModified());

    QFile crlfFile(crlfPath);
    QVERIFY(crlfFile.open(QIODevice::ReadOnly));
    QCOMPARE(crlfFile.readAll(), QByteArray("b two\r\n"));

    QFile latinFile(latinPath);
    QVERIFY(latinFile.open(QIODevice::ReadOnly));
    const QByteArray latinBytes = latinFile.readAll();
    QCOMPARE(latinBytes, QByteArray("c caf\xE9\r\n"));
    QVERIFY(latinBytes.contains('\xE9'));
    QVERIFY(!latinBytes.contains('\xEF'));

    rewrite(lfPath, "a one\n");
    QTest::qWait(300);
    QVERIFY(f.dialogs.questions.isEmpty());

    wLf.editor()->undo();
    QCOMPARE(wLf.editor()->toPlainText(), QStringLiteral("one\n"));
}

void TestViewer::theViewerProtectionsHold()
{
    Fixture f;
    const QString path = f.root.path() + QStringLiteral("/code.cpp");
    writeFile(path, "int a;\nint b;\n");

    ViewerWindow w(path, ViewerWindow::Mode::Edit, f.dialogs);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QCOMPARE(w.editor()->toPlainText(), QStringLiteral("int a;\nint b;\n"));
    QVERIFY(!w.isModified());

    QTest::keyClick(w.editor(), Qt::Key_F, Qt::ControlModifier);
    w.findChild<QLineEdit *>(QStringLiteral("findField"))->setText(QStringLiteral("int"));
    QCOMPARE(w.editor()->extraSelections().size(), 2);

    QTextCursor c = w.editor()->textCursor();
    c.setPosition(5);
    c.insertText(QStringLiteral("x"));
    QVERIFY(w.save());

    QFile saved(path);
    QVERIFY(saved.open(QIODevice::ReadOnly));
    QCOMPARE(saved.readAll(), QByteArray("int ax;\nint b;\n"));

    rewrite(path, "return 42;\n");
    QTRY_COMPARE_WITH_TIMEOUT(w.editor()->toPlainText(), QStringLiteral("return 42;\n"), 3000);
    QCOMPARE(w.editor()->extraSelections().size(), 0);
    QVERIFY(!w.editor()->document()->findBlockByNumber(0).layout()->formats().isEmpty());
}

QTEST_MAIN(TestViewer)
#include "viewer.moc"
