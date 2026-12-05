# SPEC-VIEW-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Draft of 2026-11-29. Every criterion ran on 2026-12-05 in the run phase
(`test_viewer` 25 passed, 0 failed, on the offscreen platform); the evidence
lives in `progress.md` §E.2.

All commands run from the repository root. The scope check for this SPEC:

`git diff --name-only -- src tests CMakeLists.txt README.md`

All tests are slots of `test_viewer` (`tests/viewer.cpp`) and run on the
offscreen platform. "Colored range" means an entry of
`QTextDocument::findBlock(n)->layout()->formats()`; a test reads its
text and its `format.foreground().color()`. The theme tests restore
`"default"` + `Mode::System` before they return.

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `keywordsAndCommentsAreColoredInCppInViewAndEdit`: `code.cpp` with `int main() {\n    // say it\n    return 0;\n}\n` | a `ViewerWindow` is opened on it in `Mode::View` and, in a fresh window, in `Mode::Edit`; the ranges of lines 0-2 are read; `isModified()` is read | in both windows `int` and `return` are colored in `Theme::syntaxColors().keyword`, `// say it` in `.comment`, `0` in `.number`, no range covers `main`, `(`, `)`; `isText()` is true, `isModified()` is false, the view is read-only and the editor is not | REQ-VIEW-001, REQ-VIEW-005, REQ-VIEW-008, REQ-VIEW-012 |
| AC-002 | `aBlockCommentIsColoredAcrossLines`: a document with `int a; /* starts\nstill inside\nends */ int b;` and a C++ highlighter | `rehighlight()` runs and the ranges of the three lines are read; then a new document with `int a;
int b;
` and a C++ highlighter gets `/*` inserted at the end of line 0 through a `QTextCursor`, the events are processed, line 1 is read, the insertion is undone, the events are processed, line 1 is read again | line 1 is one colored range of kind comment from column 0 to its end; on line 2 `ends */` is comment and `int` is keyword; line 0 has `/* starts` comment after `int a;`; after the insertion line 1 is comment-colored from column 0; after the undo line 1 has `int` keyword-colored and no comment-colored range | REQ-VIEW-006, REQ-VIEW-010 |
| AC-003 | `aKeywordInsideAStringStaysAString`: a document with `const char *s = "if (x) return";` and a C++ highlighter | `rehighlight()` runs; the ranges are read | `if`, `(`, `x`, `)` and `return` all lie inside one range colored `.string`; no keyword-colored range exists inside the quotes; `const` and `char` outside are keyword | REQ-VIEW-005 |
| AC-004 | `anUnknownTypeHasNoColoredRanges`: a `notes.txt` with `int main() { return 0; } // c` | a `ViewerWindow` is opened in `Mode::Edit`; the ranges of all blocks are read; the document's `QSyntaxHighlighter` children are counted; `Highlighter::forFile(path, doc)` is called on a fresh document; then a second window is opened on a `code.cpp` and its document's `QSyntaxHighlighter` children are counted | no block has a colored range; the document has no `QSyntaxHighlighter` child; `forFile` returned `nullptr`; `toPlainText()` is the file's text; `isModified()` is false; the `.cpp` window's document has exactly one `QSyntaxHighlighter` child and line 0 has a keyword-colored range | REQ-VIEW-002 |
| AC-005 | `aHighlightedFileSavesTheSameBytes`: `code.cpp` and `code.txt` with the same content | each is opened in `Mode::Edit`; in both the cursor goes to position 5 and `insertPlainText("x")` runs; both are saved; the bytes are compared | the two files hold the same bytes, and those are the content with `x` inserted at byte 5; the `.cpp` window has colored ranges and the `.txt` window has none | REQ-VIEW-008 |
| AC-006 | `everyKnownTypeResolvesToItsLanguage`: a table of paths — one per extension and one per special name of REQ-VIEW-004 | `Highlighter::languageFor(path)` is called for each, and for `a.txt`, `noext`, `CMakeLists.txt.bak`, `README` | each known path resolves to the entry whose name the test's own list gives for it (one name per language of REQ-VIEW-004, `Dockerfile` included; the list lives in the test, no count is asserted); the four unknown paths give `nullptr` | REQ-VIEW-003, REQ-VIEW-004 |
| AC-007 | `lightAndDarkGiveDifferentSyntaxColors`: `Theme::apply(Mode::Light, "default")`, then `Theme::apply(Mode::Dark, "default-dark")`, with `Theme::syntaxColors()` read under each | the two sets are compared kind by kind; then each of the nine names of `kSchemes` is applied in turn and `Theme::syntaxColors()` is compared against the light and the dark set | keyword, string and comment differ between the light and the dark set; every scheme gets exactly one of the two sets, chosen by the scheme's own darkness, and all five of its colors match that set; the theme is restored (`"default"` + `System`) after the test | REQ-VIEW-011 |
| AC-008 | `syntaxColorsAreReadableOnEveryScheme`: each of the nine names of `kSchemes` is applied in turn with an explicit `Mode` (`Mode::Light` for `default`, `Mode::Dark` for `default-dark`, the scheme's own mode for the rest) | for each scheme the five colors of `Theme::syntaxColors()` and `QApplication::palette()->base()` are read; the contrast ratio (WCAG relative luminance, lighter + 0.05 over darker + 0.05) is computed | for every scheme each of the five colors has a ratio of at least 4.5:1 against `base`; the five colors are not all equal; the theme is restored | REQ-VIEW-011, §E |
| AC-009 | `malformedInputIsColoredWithoutHarm`: a document whose text is `int a; /* never closes\nint b;\n` | a C++ highlighter is made; `rehighlight()` runs; the ranges and the text are read; the same with `"unterminated\nint c;\n`, with an empty document, with one line of 100,000 `x` and with all 256 byte values as Latin-1 text | the call returns in every case (no crash; the test finishes); the text of each document is unchanged; on the first, line 1 is comment-colored from column 0 to its end (a block comment spans lines until it closes); on the second, line 0 is string-colored from the quote to the end of the line, and on line 1 `int` is keyword-colored and `c` is plain (a quote that never closes ends at its line) | REQ-VIEW-009, REQ-VIEW-008 |
| AC-010 | `aFileThatIsNotTextGetsNoHighlighter`: a `photo.cpp` holding `text first\0 then not` | a `ViewerWindow` is opened in `Mode::View` | `isText()` is false; the document has no `QSyntaxHighlighter` child (`findChildren`); the text is the "(Not a text file" placeholder; the file on disk is unchanged | REQ-VIEW-002 |
| AC-011 | `aPythonTripleQuoteStringSpansLines`: a document with `s = """line one\nline two # x""" + 1` and a Python highlighter | `rehighlight()` runs; the ranges are read | `"""line one` and the whole of line 1 (`line two # x"""`, the `#` included) are string-colored; `+` and `1` on line 1 are plain and number-colored; no comment-colored range exists | REQ-VIEW-006 |
| AC-012 | `anHtmlCommentSpansLines`: a document with `<p>a</p> <!-- starts\nends --> <b>x</b>` and an HTML highlighter | `rehighlight()` runs; the ranges are read | `<!-- starts` and `ends -->` are comment-colored; `p` and `b` are keyword-colored; no range covers `a` or `x` | REQ-VIEW-006 |
| AC-013 | `markdownHeadingsCodeAndLinksAreColored`: a document with `# Title\n\nSome *em* and \`code\` and [link](http://x).\n\n\`\`\`cpp\nint y;\n\`\`\`\n` and a Markdown highlighter | `rehighlight()` runs; the ranges are read | `# Title` is a heading-colored range (keyword); `` `code` `` and the two fenced lines (the ```cpp line and the closing ``` line) are comment-colored; the interior line `int y;` has no colored range (no state spans the fence); the whole of `[link](http://x)` is string-colored; the `*` of `*em*` are keyword-colored; `Some`, `and` and `em` are plain | REQ-VIEW-007 |
| AC-014 | `aLargeFileOpensAndIsColoredInTime`: a `big.cpp` of 10,000 lines, each `int i<N> = <N>; // line <N>` | a `ViewerWindow` is opened in `Mode::View`; a `QElapsedTimer` is started before the constructor; `QTRY_VERIFY_WITH_TIMEOUT` (5 s) waits for line 0 to have a keyword-colored range; the elapsed time is recorded with `qInfo()`; line 0 and line 9,999 are read | the window is built, `isText()` is true, both lines have a keyword-colored and a comment-colored range; the 5 s is a liveness bound only (Qt colors the whole document in one pass, after a zero timer), the recorded time is what is judged in the review | REQ-VIEW-010 |

## §D.1 Edge Cases

- **AC-005a** (REQ-VIEW-008) inside `aHighlightedFileSavesTheSameBytes`:
  given a `latin.cpp` holding `caf\xE9\r\nx\r\n` and a `latin.txt` with
  the same bytes, when the same ASCII letter is appended to each and both
  are saved, then both files hold the same bytes as each other, with
  `\r\n` line endings; the `\xE9` is kept and no `\xEF` was introduced.
- **AC-006a** (REQ-VIEW-003) inside `everyKnownTypeResolvesToItsLanguage`:
  given `MAIN.CPP`, `Makefile`, `MAKEFILE` and `CMAKELISTS.TXT`, when
  resolved, then each resolves to its language (case does not matter;
  the name wins over the `.txt` extension).
- **AC-009a** (REQ-VIEW-009) inside `malformedInputIsColoredWithoutHarm`:
  given a shell line that ends in a lone `\` and a shell line holding an
  odd number of `"` (neither spans lines in shell), when highlighted,
  then the next line is colored by its own text (a broken construct
  never colors the rest of the file unless the language says it spans
  lines; a Python `"""` does span, per REQ-VIEW-006 and AC-011).

## §D.2 Severity

- AC-005, AC-005a: Critical (saving must write the same bytes; a wrong
  byte is lost work).
- AC-001, AC-004, AC-009, AC-010, AC-014: High.
- AC-002, AC-003, AC-006, AC-007, AC-008, AC-011, AC-012, AC-013:
  Medium.

## §D.3 Traceability

- REQ-VIEW-001: AC-001.
- REQ-VIEW-002: AC-004, AC-010.
- REQ-VIEW-003: AC-006 (edge AC-006a).
- REQ-VIEW-004: AC-006.
- REQ-VIEW-005: AC-001, AC-003.
- REQ-VIEW-006: AC-002, AC-011, AC-012.
- REQ-VIEW-007: AC-013.
- REQ-VIEW-008: AC-001, AC-005 (edge AC-005a), AC-009.
- REQ-VIEW-009: AC-009 (edge AC-009a).
- REQ-VIEW-010: AC-002 (the inserted `/*` and its undo), AC-014.
- REQ-VIEW-011: AC-007, AC-008.
- REQ-VIEW-012: AC-001.

## §D.4 Indirect Verification

- How the colors look to the eye on each scheme is not visible
  offscreen; AC-008 checks the numbers (contrast), AC-001/AC-007 the
  wiring. A manual look on macOS in light and dark belongs to the review.
- AC-014's 5 s is a liveness bound: attaching a highlighter starts an
  initial pass over the whole document through a zero timer (an
  explicit `rehighlight()` is synchronous). The measured
  time is recorded in `progress.md` and judged in the review; the bound
  is lowered if the time is far below it.
- A theme change while a window is open is out of scope (`spec.md` §G);
  not checked.
- `Makefile` colors as a shell file (comments, strings, variables);
  targets stay plain. Not a criterion. The language count is therefore
  14 groups (15 if Makefile gets its own entry); no test counts them.

## §D.5 Quality Gate

- Build: exit 0. No lint/format toolchain exists in this repository.
- Test: `test_viewer` with its new total; the full CTest suite green
  after `cmake --build build` (17 programs, no new one).
- Scope: `git diff --name-only -- src tests CMakeLists.txt README.md`
  lists the files of `plan.md` §J and, unchanged, the files of the
  uncommitted clipboard work; `ViewerWindow::save()`, `decode()` and the
  non-text branch are not among the changed lines.
- `CMakeLists.txt`: the diff holds the two added lines and no removed
  line.

## §D.6 Definition of Done

- [ ] AC-001..AC-014 pass with recorded evidence in `progress.md` §E.2.
- [ ] Expected total holds on macOS: `test_viewer` 25 passed, 0 failed,
  0 skipped (the figure before this SPEC: 11).
- [ ] `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`
  reports `100% tests passed, 0 tests failed out of 17`.
- [ ] `CMakeLists.txt` gained exactly two lines for this SPEC.
- [ ] Post-implementation review delivered (potential issues, suggested
  tests, limitations), including the measured time of AC-014 and the
  cost of one very long line (`plan.md` H-3).
- [ ] The sync phase updates `.moai/project/product.md` and the test
  counts in `README.md`.
