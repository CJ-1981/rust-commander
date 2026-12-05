# SPEC-VIEW-001 (compact)

Full text: `spec.md`, `plan.md`, `acceptance.md`, `research.md`.

## Requirements

- REQ-VIEW-001 — When a text file of a known type is opened, in the viewer and in the editor, the `ViewerWindow` shall attach a `Highlighter` to the document, and keywords, strings, comments, numbers and preprocessor/metadata shall each be drawn in the color of the scheme in use.
- REQ-VIEW-002 — When the file's type is unknown, or while the file is not text, the window shall attach no highlighter and the text shall look as today.
- REQ-VIEW-003 — `Highlighter::forFile` shall resolve a path by file name first (`CMakeLists.txt`, `Makefile`, `Dockerfile`), then by extension, both without regard to case; `nullptr` for any other.
- REQ-VIEW-004 — The language table (14 groups, 15 if Makefile gets its own entry) shall hold C/C++, CMake, Markdown, JSON, INI/TOML, shell (+ `Makefile`), Python, JavaScript/TypeScript, Rust, HTML, CSS, XML, YAML and `Dockerfile`, with the extensions named in `spec.md`.
- REQ-VIEW-005 — The rules shall run in a fixed order — comments, strings, preprocessor/metadata, keywords, numbers — and the first color at a position shall win.
- REQ-VIEW-006 — A block state shall span lines only for `/* */` (C-like), `"""` (Python) and `<!-- -->` (HTML/XML); nothing else spans lines.
- REQ-VIEW-007 — Markdown: headings, code spans, the two fence lines (the lines inside stay plain), links, emphasis markers.
- REQ-VIEW-008 — Highlighting shall never change the text, shall not set the modified flag, and `save()` shall write the same bytes as without it.
- REQ-VIEW-009 — On malformed input the highlighter shall color what it can and return; a quote that never closes ends at its line; no regex may backtrack without bound.
- REQ-VIEW-010 — Work per line: a changed line and its dependents are colored again; opening colors the whole document in one pass; a file of 10,000 lines or more shall open and stay usable.
- REQ-VIEW-011 — `Theme::syntaxColors()` shall give the dark set while `g_dark` is set, else the light set.
- REQ-VIEW-012 — The highlighter shall live as long as the window, in both modes.

## Acceptance criteria

Scope check: `git diff --name-only -- src tests CMakeLists.txt README.md`. All tests are slots of `test_viewer`, offscreen.

- AC-001 (REQ-001, 005, 008, 012) `keywordsAndCommentsAreColoredInCppInViewAndEdit`: `int`, `return`, comment, `0` colored in both modes; `main` plain; not modified.
- AC-002 (REQ-006, 010) `aBlockCommentIsColoredAcrossLines`, plus an inserted `/*` recolors the next line, and undo restores it.
- AC-003 (REQ-005) `aKeywordInsideAStringStaysAString`.
- AC-004 (REQ-002) `anUnknownTypeHasNoColoredRanges`: `.txt` window and `forFile` -> `nullptr`; a `.cpp` window has exactly one highlighter.
- AC-005 (REQ-008) `aHighlightedFileSavesTheSameBytes`: `.cpp` and `.txt`, same edit, same bytes.
- AC-006 (REQ-003, 004) `everyKnownTypeResolvesToItsLanguage`: table-driven against a list of expected names in the test; four unknown paths -> `nullptr`.
- AC-007 (REQ-011) `lightAndDarkGiveDifferentSyntaxColors`.
- AC-008 (REQ-011, §E) `syntaxColorsAreReadableOnEveryScheme`: 4.5:1 against `base` on all nine schemes.
- AC-009 (REQ-009, 008) `malformedInputIsColoredWithoutHarm`: unterminated comment/string, empty, 100,000-char line, all bytes.
- AC-010 (REQ-002) `aFileThatIsNotTextGetsNoHighlighter`: `photo.cpp` with a zero byte.
- AC-011 (REQ-006) `aPythonTripleQuoteStringSpansLines`.
- AC-012 (REQ-006) `anHtmlCommentSpansLines`.
- AC-013 (REQ-007) `markdownHeadingsCodeAndLinksAreColored`.
- AC-014 (REQ-010) `aLargeFileOpensAndIsColoredInTime`: 10,000 lines, first and last line colored (`QTRY`, 5 s is a liveness bound; the time is recorded).
- Edge: AC-005a (Latin-1 + CRLF saved byte-identically), AC-006a (`MAIN.CPP`, `MAKEFILE`, `CMAKELISTS.TXT`), AC-009a (a lone `\` or odd `"""` does not color the rest).

## Files to modify

- [ADD] `src/viewer/Highlighter.h`, `src/viewer/Highlighter.cpp` — `Highlighter`, `Kind`, `Language`, the table, `forFile`.
- [MODIFY] `CMakeLists.txt` (`:58`, two added lines; the file has uncommitted clipboard changes).
- [MODIFY] `src/app/Theme.{h,cpp}` — `SyntaxColors`, `syntaxColors()`.
- [MODIFY] `src/viewer/ViewerWindow.cpp` (`:99`, one call).
- [MODIFY] `tests/viewer.cpp` (+14).
- [MODIFY] `README.md` (`:85`, one sentence).

## Exclusions (What NOT to Build)

- An on/off setting; recoloring an open window on theme change; parser-level accuracy; more languages; folding, navigation, bracket matching, line numbers.
- Any change to `save()`, `decode()`, the read path, the non-text branch, another test program.
