# SPEC-VIEW-001 — Research

Date: 2026-11-29. All line numbers were read in the working tree while
writing this document.

State of the tree (not clean): HEAD is `ab70298`. On top of it lie the
**uncommitted** changes of `SPEC-CLIP-001` (`git status --porcelain`):
modified `CMakeLists.txt`, `resources/resources.qrc`,
`src/app/MainWindow.{h,cpp}`, `src/panels/{FileModel,FileView,PaneWidget}.{h,cpp}`,
`tests/mainwindow.cpp`, `tests/panewidget.cpp`; untracked
`src/ops/Clipboard.{h,cpp}`, `tests/clipboard.cpp`, two icons and
`.moai/specs/SPEC-CLIP-001/`. This matters in one place: `CMakeLists.txt`
line numbers below are those **with** the clipboard edits, and the run
phase must not disturb them (`plan.md` §E).

## 1. ViewerWindow today

- `src/viewer/ViewerWindow.cpp:62-135` — the constructor. `m_path` is the
  absolute file path (`:64`); `m_mode` is `View` or `Edit` (`:65`).
- `:72` — `m_text = new QPlainTextEdit;`. It has no object name and gets
  the system's fixed-pitch font (`:73`); Tab indents (`:75`).
- `:94-97` — the whole file is read with `file.readAll()`; `m_isText` is
  `opened && !looksBinary(bytes)`. `kSniffBytes = 8192` (`:25`) is only
  how much is looked at to tell text from the rest (`looksBinary`, `:33-36`:
  a zero byte in the first 8 KiB means "not text"). The file itself is
  always read whole.
- `:98-102` — text: `m_text->setPlainText(decode(bytes, &m_encoding))`;
  the line ending is remembered when the bytes hold `\r\n`.
- `:103-118` — not text: a placeholder text and, when the file could be
  read, a button "Open it with its application". Not touched by this SPEC.
- `:119` — `setReadOnly(!m_isText || m_mode == Mode::View)`.
- `:120` — `document()->setModified(false)` right after the text is set.
- `:40-53` — `decode()`: UTF-8 when it decodes cleanly, else Latin-1
  (every byte one character).
- `:137-140` — `isModified()`: the document's flag, and only when the
  text is not read-only.
- `:142-173` — `save()`: `toPlainText()` (`:149`), back to Latin-1 or
  UTF-8 (`:150-161`), line endings restored (`:162-164`), written
  truncated (`:166`). The bytes depend on the text and on `m_encoding` /
  `m_lineEnding` only.
- `:193-200`, `:205-212` — closing asks first; `Esc` closes.
- `src/viewer/ViewerWindow.h:11-59` — the class. `editor()` (`:26`)
  returns the `QPlainTextEdit`; `isText()` (`:28`). Members: `m_text`
  (`:54`), `m_encoding` (`:57`), `m_isText` (`:58`). There is no member
  for anything attached to the document.
- `ViewerWindow.h:15-18` — `Mode::View` is `F3`, `Mode::Edit` is `F4`
  (`README.md:85`, `tests/mainwindow.cpp:638`).

Where the highlighter goes: after `:99` (text set), inside `if (m_isText)`.
The text widget's `document()` is reached with `m_text->document()`.

## 2. Theme

- `src/app/Theme.cpp:15-26` — `struct Colors` (window, base, alternate,
  text, muted, border, accent, hover, pressed, menu). `colorsFor(bool dark)`
  (`:28-57`) gives the default light and dark pair.
- `:184-188` — `struct NamedScheme { const char *name; bool dark; Colors colors; }`;
  `kSchemes[]` (`:192-230`) holds nine: `default` (light, `:193`),
  `default-dark` (`:194`), `solarized-light` (`:195-199`),
  `solarized-dark` (`:200-204`), `monokai` (`:205-209`),
  `gruvbox-dark` (`:210-214`), `dracula` (`:215-219`), `nord`
  (`:220-224`), `one-dark` (`:225-229`).
- `:234-242` — `schemeIsDark()`: the `dark` flag of the named scheme, or
  the fallback (the mode, or the system's scheme).
- `:245-246` — `bool g_dark = false; Colors g_colors = colorsFor(false);`
  both in the file's anonymous namespace: nothing outside `Theme.cpp`
  reads `g_dark` directly. The new accessor has to live in `Theme.cpp`.
- `:293-324` — `apply(mode, scheme)` sets `g_dark` (`:297`), picks the
  colors (`:298-305`), applies the Fusion style, the palette
  (`makePalette`, `:59-85`; `Base` is `c.base` at `:64`) and the style
  sheet. `Icons::reload()` (`:323`) is how the icons follow a theme
  change.
- `:340-351` — `refreshSystem()` re-applies when the system flips between
  light and dark.
- `:353-366` — the accessors `accent()`, `muted()`, `hover()`, in
  `namespace Theme`. `syntaxColors()` goes after `hover()` (`:366`).
- `src/app/Theme.h:38-42` — their declarations: "Colors of the current
  theme, for code that paints by hand." The `SyntaxColors` struct goes
  above, the declaration below `hover()`.
- `Theme.h:3` already includes `<QColor>`.

Finding against the brief: the brief lists the dark schemes as Monokai,
Dracula, Nord, One Dark, Gruvbox and default-dark. `solarized-dark`
(`Theme.cpp:200`) is dark too. The rule "by `g_dark`" takes it in
correctly; the light set goes to `default` and `solarized-light` only.

## 3. Tests

- `tests/viewer.cpp:14-33` — `Fixture`: a `QTemporaryDir`, a file
  `<temp>/notes.txt` with `original` bytes (default `"first line\nsecond
  line\n"`), `ScriptedDialogs dialogs`, and `onDisk()` (`:28-32`) that
  reads the file back byte for byte. The file name is fixed to
  `notes.txt` (`:21`): the new tests write their own files with other
  names under `f.root.path()`, through `writeFile`
  (`tests/helpers.h:22-80`).
- `:37-54` — `TestViewer` with nine slots (`:41-53`).
- `:83-93` `showsAFileReadOnly`, `:95-128` `editsAndSaves` (the pattern
  for an edit and a save, including `\r\n` and Korean), `:200-215`
  `aFileThatIsNotText` (a zero byte inside the file).
- `:246-247` — `QTEST_MAIN(TestViewer)` and `viewer.moc`. The program
  runs on the offscreen platform (`CMakeLists.txt:149`).
- `tests/mainwindow.cpp:216` and `tests/multirename.cpp:201` call
  `Theme::apply(Theme::Mode::Light)`: a test may change the theme inside
  the test process. The new theme tests restore `"default"` and
  `Mode::System` before they return (RAII helper).
- `tests/mainwindow.cpp:140-147` — `viewersFor(path)` finds open viewer
  windows; `:638` `f3AndF4OpenTheViewer` opens one window per mode. It
  is not changed by this SPEC.
- Before this SPEC `test_viewer` declares 9 tests (read from the source,
  not run in the plan phase).

## 4. Build

- `CMakeLists.txt:21-82` — `app_core`, every source listed by hand
  (`src/viewer/ViewerWindow.cpp` / `.h` at `:58-59`). The two new files
  go right before them.
- `:83` — `target_link_libraries(app_core PUBLIC Qt6::Widgets ...)`.
  `QSyntaxHighlighter` is part of Qt GUI, which `Qt6::Widgets`
  interface-links publicly, so nothing is added here and no
  `find_package` changes (`:17`).
- `:143-144` — `APP_TESTS`, 17 names with `clipboard`; `viewer` is in
  it. No new test program.
- `:140` — `CTEST_TEST_TIMEOUT 60`; `:149` offscreen.
- `CMakeLists.txt` is modified in the working tree by `SPEC-CLIP-001`
  (`:50-51` the clipboard sources, `:143-144` the test name). The edit
  for this SPEC is two added lines, nothing moved or re-sorted.

## 5. README

- `README.md:85` — the `F3`/`F4` paragraph, one long bullet: view,
  edit, `Ctrl+S`, closing, `Esc`, Tab, encodings, line endings, a file
  that is not text. The new sentence goes at its end.

## 6. Qt: `QSyntaxHighlighter` (from the Qt documentation, not probed)

Recorded here as the basis of the design. None of it was run in the plan
phase; §9 says what has to be confirmed first in the run phase.

- `QSyntaxHighlighter` is in Qt GUI (module `QtGui`, header
  `<QSyntaxHighlighter>`), reached through `Qt6::Widgets`, which
  interface-links `Qt6::Gui`; headers and symbols arrive transitively,
  so nothing is added to the link line. It
  requires a `QTextDocument`; `QPlainTextEdit::document()` is one, and
  Qt's own syntax highlighter example uses a `QPlainTextEdit`.
- It is attached with `setDocument(QTextDocument *)` or by constructing
  it with the document as parent. A highlighter serves one document at
  a time; a second highlighter on the same document is not supported
  and is not done here (the MX WARN in `plan.md` §K forbids it).
- The subclass reimplements `highlightBlock(const QString &text)`, which
  Qt calls once per text block (per line, for plain text), when the block
  is laid out and when it changes.
- `setFormat(start, count, QTextCharFormat)` (or `QColor`) only adds
  character formats to the block's layout. It never changes the text:
  `toPlainText()`, the modified state (`isModified()`,
  `modificationChanged`), undo history and `save()` are not affected.
- `setCurrentBlockState(int)` and `previousBlockState()` carry a state
  from one block to the next; a block that never set one reads `-1`.
  `rehighlight()` redoes the whole document.
- For a test, the formats of a block can be read after `rehighlight()`
  from `QTextDocument::findBlock(n)->layout()->formats()` — a list of
  `QTextLayout::FormatRange { start, length, format }` with
  `format.foreground().color()`. **This must be confirmed empirically in
  the first milestone** (§9).
- No licence or size issue: it is not a third-party library. The
  alternative `KSyntaxHighlighting` (Framework) was considered and
  declined with the owner: a new dependency for what ordered regular
  expressions do well enough here.

## 7. What follows from the code for the design

- The rules are regular expressions applied in a fixed order. Order alone
  does not make "first wins": a later `setFormat()` over an earlier range
  overwrites it. The highlighter keeps a per-line array of "already
  colored" positions and skips those; `plan.md` §D.
- The text a highlighter sees is the decoded `QString`: a Latin-1 file is
  one character per byte, so positions in the string are not positions in
  the file. That is harmless: formats are never written back.
- A highlighter reads the colors once, when it is made. A window that is
  open while the theme changes keeps its colors (out of scope, `spec.md`
  §G). `Theme::apply` re-creates the palette; it does not touch documents.
- The highlighter's colors must come from `Theme::syntaxColors()` at the
  time the window opens, so the test for "light and dark differ" makes
  two highlighters under two themes.

## 8. Contradictions and differences with the brief

- "Makefile" is listed under the shell entry, so the table has 14 groups
  (15 if Makefile gets its own entry). A Makefile has shell-like
  comments (`#`) and strings, and `$(...)` / `${...}` variables, but no
  shell keywords; targets and prerequisites stay plain. Recorded as the
  accepted, modest result; splitting Makefile into its own entry is left
  to the implementer's judgement and changes no requirement.
- `solarized-dark` (§2): dark by the code, not named in the brief's list.
- `kSniffBytes` (§1): it is not a read limit. The whole file is read
  today (`ViewerWindow.cpp:96`); the figure only bounds the binary check.
  Not a clarification: it is an implementation note for large files
  (`plan.md` §H).

## 9. Confidence and gaps

Confirmed by reading the code: §1-§5 and §7.

Not confirmed (no build, no run, in the plan phase):

- That `layout()->formats()` shows the highlighter's ranges in an
  offscreen `QPlainTextEdit`, and that a document without a highlighter
  shows **no** ranges there (Qt may add layout formats of its own, for
  instance for a block's background). To be probed in M1 before the tests
  are written; if plain text shows foreign ranges, the tests count only
  ranges whose color is one of the five syntax colors.
- Whether `rehighlight()` is synchronous: an explicit call is taken to
  color the whole document in one pass, synchronously; the zero-timer
  pass is the initial highlight after attaching. The tests
  call it and then `QCoreApplication::processEvents()` (or a `QTRY_*`)
  before reading; M0 confirms.
- Whether attaching a highlighter leaves the document unmodified. The
  attach is placed inside the `if (m_isText)` block, after
  `setPlainText` (`ViewerWindow.cpp:99`) and **before**
  `document()->setModified(false)` (`:120`), so the flag is cleared
  after the highlighter exists whatever Qt does; AC-001 asserts
  `!isModified()`.
- What deleting a highlighter leaves in the layout (not needed by this
  SPEC: the highlighter lives as long as the document).
- Cost on large files: whether Qt lays out (and so highlights) only the
  lines it draws, and what a single very long line (minified `.js`, one
  megabyte) costs. AC-014 bounds the first; the second is a hazard
  (`plan.md` §H-3), to be measured in the run phase.
- Whether `QSyntaxHighlighter` is found by `document()->findChildren<QSyntaxHighlighter *>()`
  when made without `Q_OBJECT` in the subclass (it should be, through the
  base class). This check is required: AC-004 counts exactly one for a
  `.cpp`, AC-010 none for a non-text file. M0 confirms it; if it fails,
  the test counts `QObject` children of the document instead.
- The line numbers in `CMakeLists.txt` shift once `SPEC-CLIP-001` is
  committed or edited further; re-read before the edit.
- Line numbers after each milestone.
