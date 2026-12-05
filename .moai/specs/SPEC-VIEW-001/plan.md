# SPEC-VIEW-001 — Implementation Plan

Tier M. Route A (main-direct, late-branch: no branch at plan time).
Development mode: `tdd` (`quality.yaml` `constitution.development_mode`),
applied as RED -> GREEN -> REFACTOR, requirement by requirement. Line
numbers are those of the working tree on 2026-11-29 (HEAD `ab70298`, with
the uncommitted changes of `SPEC-CLIP-001` on top; `research.md` header).

## §A Context

See `spec.md` §A-§B and `research.md`. The feature is one new class
(`Highlighter`), a five-color struct and one accessor in `Theme`, one
call in the `ViewerWindow` constructor, two lines in `CMakeLists.txt`,
one sentence in the README, and tests in the existing `test_viewer`.
Nothing in `save()`, `decode()`, the read path or the non-text branch
changes.

## §B Decision 1 (most likely to change): the shape of `Highlighter`

```cpp
class Highlighter : public QSyntaxHighlighter {
public:
    enum class Kind { Keyword, String, Comment, Number, Preprocessor };
    static Highlighter *forFile(const QString &path, QTextDocument *document);
    static const Language *languageFor(const QString &path);   // nullptr: unknown
    Highlighter(const Language &language, const SyntaxColors &colors, QTextDocument *document);
protected:
    void highlightBlock(const QString &text) override;
};
```

- `Kind`, `Rule { Kind kind; QRegularExpression pattern; }` and
  `Language` (its name, its extensions, its special file names, its
  rules in the order they are applied) are declared in `Highlighter.h`,
  because the constructor and `languageFor` hand out a `Language`. Only
  the table itself — a static array of 14 groups (15 if Makefile gets
  its own entry) — stays in `Highlighter.cpp`, in the anonymous
  namespace behind an accessor.
- `forFile` finds the `Language` and returns
  `new Highlighter(language, Theme::syntaxColors(), document)` — the
  highlighter is a child of the **document**, so it lives exactly as
  long as the text widget, which lives as long as the window. The window
  keeps no pointer of its own (the simplest shape that satisfies
  REQ-VIEW-012). The implementer may change the factory's name or
  signature if a simpler shape fits; what must hold is the contract of
  REQ-VIEW-003: known type -> highlighter on that document, unknown ->
  `nullptr`.
- Colors are copied at construction (five `QColor`s), not read from
  `Theme` per line.
- The five kinds and nothing more. The language chooses which kinds it
  uses (JSON has no keywords worth a rule beyond `true`/`false`/`null`).

Rejected: a subclass per language (14 classes for a table of data, 15 if
Makefile gets its own entry); `KSyntaxHighlighting` (declined with the owner).

## §C Decision 2: how "the first color wins" is made true

Qt's `setFormat()` overwrites. Order alone would let a keyword rule paint
over a comment that was found first. So `highlightBlock` does:

1. an occupancy array of the line's length (`QVector<bool>` or a
   `QByteArray` of `char`), all "free";
2. for each rule in order: every match whose positions are all free
   gets its kind, and those positions become "taken"; a match that
   overlaps a taken position is skipped as a whole;
3. one `setFormat()` call per accepted match, with a `QTextCharFormat`
   that sets only the foreground brush (weight and font are left alone,
   so the fixed-pitch font and the text scale stay);
4. multi-line constructs are handled first, through the block state
   (REQ-VIEW-006): the state says whether the line starts inside a
   block comment / triple-quoted string / HTML comment; the rule that
   closes it marks from column 0.

Words: keywords are matched as whole words (`\b`), so `iffy` and
`classroom` are not keywords. Numbers: integer, float, hex; in CSS with
a unit (`12px`).

## §D Decision 3: `SyntaxColors` in `Theme`

```cpp
struct SyntaxColors { QColor keyword, string, comment, number, preprocessor; };
SyntaxColors syntaxColors();   // namespace Theme, beside accent()/muted()/hover()
```

Chosen by `g_dark` (`src/app/Theme.cpp:245`) — nothing else; a named
scheme is light or dark by its flag in `kSchemes`. Starting values, guarded by
the contrast test (AC-008). The WCAG contrast of these figures was
computed for all nine `base` colors: all pass 4.5:1; the tightest are
`solarized-light` with number at 4.51:1 and string at 4.75:1. AC-008
applies `Theme::apply` with an explicit `Mode` for every scheme
(`Mode::Light` for `default`, `Mode::Dark` for `default-dark`):

| Kind | Dark set | Light set |
|---|---|---|
| keyword | `#c678dd` | `#a626a4` |
| string | `#98c379` | `#2f7d32` |
| comment | `#9aa1ab` | `#59626e` |
| number | `#d19a66` | `#986801` |
| preprocessor | `#56b6c2` | `#0b7285` |

If AC-008 fails for a scheme, the color is darkened or lightened until
it passes; the contrast rule is the fixed part, the values are not.

## §E File-by-file plan (file:line before the edit)

| Site | Today | After |
|---|---|---|
| `src/viewer/Highlighter.h`, `.cpp` (new) | — | `Highlighter` per §B-§C: `Kind`, `Rule`, `Language` in the header, the table of 14 groups (15 if Makefile gets its own entry) in the .cpp, `languageFor`, `forFile`, `highlightBlock`; includes `<QSyntaxHighlighter>`, `<QTextDocument>`, `<QRegularExpression>`, `"app/Theme.h"` |
| `src/app/Theme.h:38-42` | `accent()`, `muted()`, `hover()` | above them `struct SyntaxColors { ... };`; below `hover()` `SyntaxColors syntaxColors();` |
| `src/app/Theme.cpp:28-57` | `colorsFor(bool dark)` | beside it `SyntaxColors syntaxFor(bool dark)` with the two sets; `:366` — `SyntaxColors syntaxColors() { return syntaxFor(g_dark); }` |
| `src/viewer/ViewerWindow.cpp:99` | `setPlainText(decode(bytes, &m_encoding));` | after it: `Highlighter::forFile(m_path, m_text->document());` (`#include "viewer/Highlighter.h"`); the result is not stored (§B). The call sits inside the `if (m_isText)` block, after `setPlainText` (`:99`) and before `document()->setModified(false)` (`:120`), so the modified flag is cleared with the highlighter already there |
| `CMakeLists.txt:58` | `src/viewer/ViewerWindow.cpp` | `src/viewer/Highlighter.cpp`, `src/viewer/Highlighter.h` inserted before it |
| `tests/viewer.cpp:41-53` | 9 slots | 14 new slots (§F) |
| `README.md:85` | the `F3`/`F4` bullet | one sentence at its end: "A file of a known type (C/C++, CMake, Markdown, JSON, INI/TOML, shell, Python, JavaScript/TypeScript, Rust, HTML, CSS, XML, YAML, Dockerfile) is shown in color, in the colors of the theme." |

**`CMakeLists.txt` carries uncommitted changes** from `SPEC-CLIP-001`
(the clipboard sources at `:50-51`, the `clipboard` test at `:143-144`,
and more). The edit here is strictly additive: two lines inserted before
`src/viewer/ViewerWindow.cpp`. Nothing is moved, re-sorted or re-indented;
`git diff` of that file must show the clipboard changes plus exactly
these two lines. Re-read the file right before the edit.

## §F Milestones (RED -> GREEN)

Rules for every milestone: write the test first, build, record the
failure (`progress.md` §E.2), then the code. A compile error is accepted
as the first RED for a new API; for AC-003 (M2), AC-001 and AC-005 (M4)
add empty declarations first and record a failing assertion before the
body. AC-004 and AC-010 have no other RED: their negative assertions
hold before the wiring exists, so the compile error for `forFile` is
their whole RED. The positive assertion of AC-004 (exactly one
highlighter on a `.cpp`) is the real guard and is written in M4 (a
settled correction of the run brief), so every milestone is fully
green; its negative part is written in M2.

### M0 — Probe (before any test; `research.md` §9)

A throw-away program outside the repository, offscreen: does
`layout()->formats()` after `rehighlight()` show the ranges set by a
`highlightBlock` in a `QPlainTextEdit`? Does a plain document show none?
Is `rehighlight()` synchronous? Does
`document()->findChildren<QSyntaxHighlighter *>()` find a highlighter
whose subclass declares no `Q_OBJECT` of its own (it should, through the
base class)? Record the answers in `progress.md`.
The test helpers below assume yes / none / `processEvents()` needed; if
the probe says otherwise, the helper is adjusted, not the criteria.

### M1 — `Theme::syntaxColors` (REQ-VIEW-011, §E; AC-007, AC-008)

1. `git status --porcelain` recorded (the clipboard work, untracked),
   and `shasum -a 256` of every file of that work — the modified ones
   (`CMakeLists.txt` excluded, this SPEC adds to it) and the untracked
   ones (`src/ops/Clipboard.*`, `tests/clipboard.cpp`, the two icons) —
   saved outside the repository as `clipboard.sha256`. Untracked files
   never appear in `git diff`, so a checksum is the only proof they
   were not touched.
2. RED: `lightAndDarkGiveDifferentSyntaxColors` and
   `syntaxColorsAreReadableOnEveryScheme` in `tests/viewer.cpp`.
   Build fails: no `Theme::syntaxColors`.
3. GREEN: `SyntaxColors` + `syntaxFor(bool)` + `syntaxColors()` per §D.
4. Build, run: `Totals: 13 passed` (11 + 2; the run started from 11
   passing slots, not the 9 this plan was written against).

### M2 — `Highlighter`, resolution and the simple rules (REQ-VIEW-003, 004, 005; AC-003, 004, 006)

RED: the three tests. AC-001 needs the wiring of M4 and is written
there. A bare highlighter is built in a test as
`Highlighter(*Highlighter::languageFor("a.cpp"), Theme::syntaxColors(), doc)`;
`languageFor` returning `nullptr` for an unknown path is the RED of
AC-006. Shared helpers in the anonymous namespace of
`tests/viewer.cpp`:

- `coloredTexts(const QTextDocument *, int line)` — the texts of the
  colored ranges of a block, with their colors, as a
  `QList<QPair<QString, QColor>>`;
- `rangesOf(doc, line, QColor)` — the texts colored in that color;
- `TempTheme` — RAII: applies a scheme in its constructor, restores
  `"default"` + `Mode::System` in its destructor.

The `Fixture` (`tests/viewer.cpp:14-33`) keeps `notes.txt`; the new
tests write files of their own names under `f.root.path()`.

GREEN: `Highlighter.h/.cpp` with C/C++ fully and the other languages of
the table with their comment, string, keyword and number rules. Expected:
`Totals: 16 passed` (13 + 3).

### M3 — Lines that span, Markdown, malformed input (REQ-VIEW-006, 007, 009; AC-002, 009, 011, 012, 013)

RED first, then GREEN with the block-state logic of §C step 4 and the
Markdown rules (the fence lines only, the interior plain — D1; a
quote that never closes ends at its line — D3). Expected: `Totals: 21
passed` (16 + 5).

### M4 — Viewer and saving (REQ-VIEW-001, 002, 008, 010, 012; AC-001, AC-004's positive assertion, AC-005, AC-010, AC-014)

RED: the tests, in this order.

| Test | Notes |
|---|---|
| `keywordsAndCommentsAreColoredInCppInViewAndEdit` | AC-001: a real `ViewerWindow` in both modes; empty `forFile` first, a failing assertion recorded |
| `aLargeFileOpensAndIsColoredInTime` | AC-014: `QTRY_VERIFY_WITH_TIMEOUT` 5 s is a liveness bound; the `QElapsedTimer` value is logged with `qInfo()` and recorded in `progress.md` |
| `aHighlightedFileSavesTheSameBytes` | AC-005: the same content as `code.cpp` and as `code.txt`, the same edit by cursor position, both saved; the bytes are equal to each other and to the expected literal. AC-005a: Latin-1 content with `\r\n`, as at `tests/viewer.cpp:220-230`; an ASCII letter is appended; `\xE9` kept, no `\xEF` introduced |
| `aFileThatIsNotTextGetsNoHighlighter` | a `photo.cpp` holding a zero byte (`Fixture(QByteArray("text first\x00 then not", 20))` pattern, `:200-215`): `isText()` false, no highlighter on the document, placeholder text |

GREEN: `ViewerWindow.cpp:99` per §E (the call inside the `if (m_isText)`
block, before `:120`). Expected: `Totals: 25 passed` (21 + 4, AC-004's
positive assertion included).

### M5 — Build and verification

1. `cmake --build build` — exit 0 (reconfigure picks up the new sources).
3. `QT_QPA_PLATFORM=offscreen ./build/bin/test_viewer` — `23 passed`.
4. `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`
   — all registered tests pass (17 programs; no new one).
5. `git diff --name-only -- src tests CMakeLists.txt README.md` — the
   files of §J **plus** the files of the uncommitted clipboard work;
   check that nothing of that work changed: `shasum -a 256 -c
   clipboard.sha256` passes for every file listed (taken in M1 step 1;
   `CMakeLists.txt` is not in it — step 6 is its check). A `git diff`
   cannot show this for the untracked files, which is why a checksum
   is used.
6. `git diff -- CMakeLists.txt` shows the two new lines besides the
   clipboard lines.
7. `git diff -- src/viewer/ViewerWindow.cpp | grep '^-[^-]'` prints
   nothing (no removed line).
8. Record evidence in `progress.md` §E.2 and the §E.3 signal.

## §G Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| Viewer tests | `QT_QPA_PLATFORM=offscreen ./build/bin/test_viewer 2>&1 \| grep Totals` | `25 passed, 0 failed, 0 skipped` |
| Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | `0 tests failed out of 17` |
| Additive CMake | `git diff -- CMakeLists.txt \| grep '^-[^-]'` | nothing |
| Viewer edit | `git diff -- src/viewer/ViewerWindow.cpp \| grep '^-[^-]'` | nothing |
| Save untouched | `! git diff -- src/viewer/ViewerWindow.cpp \| grep -q 'save()'` | exit 0 |
| Scope | `git diff --name-only -- src tests CMakeLists.txt README.md` | §J + the clipboard files, unchanged |

## §H Hazards and their handling

- **H-1 The formats probe (M0) may answer differently.** Handled in M0:
  the helpers are adapted before a test is written; the criteria stay.
- **H-2 `isModified()` after attaching.** The attach is placed before
  `document()->setModified(false)` (`ViewerWindow.cpp:120`), so the
  flag is cleared after the highlighter exists whatever Qt does.
  AC-001 asserts `!isModified()`; if it fails, that is a finding to
  record, not a place to move.
- **H-3 One very long line.** A minified `.js` of one megabyte is one
  block; every rule runs over it. The regexes avoid nested unbounded
  quantifiers (REQ-VIEW-009), but the linear cost is real. Measure in
  the run phase with such a line; if it is slow, skip rules whose first
  character is not in the line (`QRegularExpression::match` on a
  pre-checked character set is not needed: use `QString::contains` on
  the opening characters first). Not a test criterion.
- **H-4 Large files and `kSniffBytes`.** Implementation note, no
  decision needed: `kSniffBytes` (`ViewerWindow.cpp:25`) is only the
  size of the binary check; the file is read whole today (`:96`) and
  stays so. Highlighting adds no read of the file. It does add one
  pass over the document when the window opens (`rehighlight()` colors
  the whole document, after a zero timer); after that only changed
  lines are colored again. AC-014 measures the pass.
- **H-5 A highlighter on a Latin-1 file.** Positions are positions in
  the decoded string, never in the file. Nothing writes them back.
- **H-6 `Makefile` under the shell entry.** It gets comments, strings
  and `$(...)`/`${...}` variables colored; targets stay plain. Accepted
  (`research.md` §8). The implementer may split it into its own entry
  (then 15 groups; AC-006 reads its names from the test's list, so
  nothing else changes).
- **H-7 Case of names.** Names are compared without regard to case too
  (`makelists`, `cmakelists.txt` on macOS). The file name is tried
  first and wins over an extension, as REQ-VIEW-003 says: a `.txt`
  that is called `CMakeLists.txt` is CMake. AC-006a covers `MAIN.CPP`
  and `CMAKELISTS.TXT`.
- **H-8 Line numbers shift** after M1 (Theme.cpp) and in
  `CMakeLists.txt` once the clipboard work moves; re-read before each
  edit.
- **H-9 Theme tests leak.** Every test that changes the theme uses
  `TempTheme`; a failing assertion in the middle still restores (the
  destructor runs when the helper goes out of scope).

## §I Residual risks (not fixed here)

- An open window keeps its colors after a theme change (out of scope,
  `spec.md` §G): e.g. a window opened under a light scheme shows light
  colors on a dark base until reopened.
- Rule-based misses: comments are applied before strings, so a comment
  marker inside a single-line string takes the positions first and the
  overlapping string match is skipped whole (`//` in a URL inside a
  string colors as a comment from the marker on). Unusual files color
  imperfectly, never wrongly enough to mislead.
- `.moai/project/product.md` is updated in the sync phase, not here.

## §J Files to modify

- `[ADD] src/viewer/Highlighter.h`, `src/viewer/Highlighter.cpp`
- `[MODIFY] CMakeLists.txt` (`:58`, additive only)
- `[MODIFY] src/app/Theme.h`, `src/app/Theme.cpp`
- `[MODIFY] src/viewer/ViewerWindow.cpp`
- `[MODIFY] tests/viewer.cpp` (+14)
- `[MODIFY] README.md` (`:85`, one sentence)
- Not modified: `ViewerWindow.h`, `ViewerWindow::save()`, `decode()`,
  the non-text branch, any other test program, `resources/`.

## §K MX tag plan

Depth: standard (one new class, two existing functions change).

- `@MX:WARN` above `Highlighter::highlightBlock`: order alone does not
  make "first wins"; the occupancy array does (§C). Never call
  `setFormat()` outside an accepted match.
- `@MX:NOTE` above the language table: rule-based, not a parser; add a
  language by adding an entry, not a class.
- `@MX:WARN` above the block-state handling: the state numbers are
  per-language; `-1` means "not inside anything".
- `@MX:NOTE` above `Theme::syntaxColors`: chosen by `g_dark` only; the
  contrast rule (4.5:1) is checked by AC-008.
- `@MX:WARN` above `forFile` in `ViewerWindow`: the highlighter is a
  child of the document; do not delete it by hand, and do not make a
  second one for the same document.
- `@MX:TODO` at `Makefile` in the table: its own entry if targets
  should be colored (H-6).

## §L Git environment

`git-strategy.yaml` has `branch_creation.auto_enabled: false`: late-branch,
nothing is created at plan time. A branch is switched to manually at PR
time if wanted (`git switch -c feat/SPEC-VIEW-001-highlighting`). Note:
the working tree holds the uncommitted clipboard work; branching now
would carry it along. Not a decision for this plan.

## §M Exclusions ("What NOT to build")

- A highlighter setting or switch; live recoloring on theme change;
  parser-level accuracy; more languages; folding, navigation, bracket
  matching, line numbers.
- Any change to `save()`, `decode()`, the read path, the non-text
  branch, or another test program.
- Anti-patterns: a subclass per language; reading `Theme` on every
  line; a regex with nested unbounded quantifiers; `setFormat` for a
  whole line and then "fixing" it; a new test executable; a test that
  changes the theme and does not restore it; rewriting or re-sorting
  `CMakeLists.txt`.
