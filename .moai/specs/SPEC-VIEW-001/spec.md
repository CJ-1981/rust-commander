---
id: SPEC-VIEW-001
title: "Syntax highlighting in the viewer and editor"
version: "0.1.0"
status: completed
created: 2026-11-29
updated: 2026-12-05
author: MoAI (manager-spec)
priority: P2
phase: "v0.3.1 target"
module: "src/viewer, src/app/Theme"
lifecycle: spec-anchored
tags: "viewer, editor, syntax-highlighting, theme, colors, qsyntaxhighlighter"
tier: M
---

# SPEC-VIEW-001 — Syntax highlighting in the viewer and editor

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-11-29 | MoAI (manager-spec) | Initial draft (plan-phase) |
| 2026-12-05 | MoAI (manager-docs) | Sync phase: status completed; every AC of §F verified (all `pass`); the project documents now name the highlighter. Recorded in `progress.md` §E.4 |

## §A Overview

The viewer (`F3`) and the editor (`F4`) show every text file in one
color. A source file, a script, a style sheet or a `.json` file reads as
a wall of the same letters: keywords, strings and comments do not stand
out.

This SPEC colors the text of a file whose type the app knows. The
coloring appears when the file is opened, in both modes, and follows the
color scheme in use, light or dark. A file of an unknown type (`.txt`, no
extension) looks exactly as today.

The work is a new class, `Highlighter`, built on Qt's own
`QSyntaxHighlighter`. It applies ordered regular expressions: comments
and strings first, then the rest, and the first color at a position
wins. It is not a parser and does not try to be one. Highlighting is
purely decorative: it never changes the text, so saving is untouched and
the bytes written are the same as before.

### Problem statement

As the user, I want a file of a known type to open in color in the
viewer and the editor, in the colors of my theme, so that I can read
code, scripts and config files at a glance without leaving the app.

### Goals

- Color for the files this project itself is made of, for scripts, and
  for web and data files — in `F3` and in `F4`.
- Colors that belong to the active scheme and stay readable on it.
- Nothing else changes: not the text, not saving, not the look of
  unknown files.

## §B Background

- The viewer is one `QPlainTextEdit` (`src/viewer/ViewerWindow.cpp:72`).
  Text is set with `setPlainText(decode(...))` for text files only
  (`:98-99`); other files show a placeholder (`:103-118`).
- `save()` takes `toPlainText()` and writes it back in the file's own
  encoding and line ending (`:142-173`).
- The schemes live in `Theme.cpp`: `Colors`, `colorsFor(bool dark)`,
  `kSchemes[]` (`src/app/Theme.cpp:15-57`, `:192-230`), the flag
  `g_dark` (`:245`) and the accessors `accent()`, `muted()`, `hover()`
  (`:353-366`).
- `QSyntaxHighlighter` is part of Qt GUI, reached through
  `Qt6::Widgets`, which interface-links `Qt6::Gui`; nothing is added to
  the link line (`CMakeLists.txt:83`). It adds character formats to the
  layout and never touches the text.
- Evidence with file:line: `research.md`.

## §C Requirements (GEARS)

Delta markers: `[ADD]` `src/viewer/Highlighter.h`, `src/viewer/Highlighter.cpp`;
`[MODIFY]` `Theme`, `ViewerWindow`, `CMakeLists.txt`, `tests/viewer.cpp`,
`README.md`.

- **REQ-VIEW-001** — When a text file of a known type is opened, in the viewer and in the editor, the `ViewerWindow` shall attach a `Highlighter` for that type to the document, and keywords, strings, comments, numbers and preprocessor/metadata shall be drawn each in its own color, taken from the scheme in use.
- **REQ-VIEW-002** — When the file's type is unknown, the `ViewerWindow` shall attach no highlighter and the text shall look as it does today; while the file is not text (`m_isText` false), the window shall attach no highlighter and shall show it as it does today.
- **REQ-VIEW-003** — The `Highlighter::forFile` shall resolve a path by its file name first (`CMakeLists.txt`, `Makefile`, `Dockerfile`), and failing that by its extension; both are matched without regard to case; it shall return a highlighter for a known type and `nullptr` for any other.
- **REQ-VIEW-004** — The language table of the `Highlighter` shall hold: C/C++ (`.c .cpp .cc .cxx .h .hpp .hh`), CMake (`.cmake`, `CMakeLists.txt`), Markdown (`.md`), JSON (`.json`), INI/TOML (`.ini .toml .cfg .conf .properties`), shell (`.sh .bash .zsh`, `Makefile`), Python (`.py`), JavaScript/TypeScript (`.js .jsx .ts .tsx .mjs`), Rust (`.rs`), HTML (`.html .htm`), CSS (`.css`), XML (`.xml`), YAML (`.yml .yaml`) and `Dockerfile`.
- **REQ-VIEW-005** — The `Highlighter` shall apply the rules of a language in a fixed order — comments, then strings, then preprocessor/metadata, keywords and numbers — and the first color at a position shall win.
- **REQ-VIEW-006** — The `Highlighter` shall carry a block state from one line to the next for `/* ... */` comments in the C-like languages (C/C++, JavaScript/TypeScript, Rust, CSS), for `"""` strings in Python and for `<!-- ... -->` in HTML and XML, and shall let no other construct span lines.
- **REQ-VIEW-007** — The `Highlighter` shall color in Markdown: headings, code spans, the two fence lines of a fenced code block (the lines inside the fence stay plain), links and emphasis markers.
- **REQ-VIEW-008** — The `Highlighter` shall never change the text: `toPlainText()` shall return the text as set, `isModified()` shall not become true because of highlighting, and the bytes `save()` writes shall be the same as without highlighting.
- **REQ-VIEW-009** — When the input is malformed (a comment that never closes; a quote that never closes, which shall end at the end of its line; odd or broken bytes), the `Highlighter` shall color what it can and return; the regular expressions shall be free of patterns that can backtrack without bound (no nested unbounded quantifiers), so highlighting neither crashes nor hangs.
- **REQ-VIEW-010** — The `Highlighter` shall work per line: when a line changes after the file is open, that line and the lines after it whose state depends on it shall be colored again and nothing else; when the file is opened or the highlighter is made, the whole document shall be colored in one pass; and a file of 10,000 lines or more shall open and stay usable.
- **REQ-VIEW-011** — The `Theme::syntaxColors()` shall return a `SyntaxColors` with `keyword`, `string`, `comment`, `number` and `preprocessor`: the dark set while `g_dark` is set, and the light set otherwise; `default` and `solarized-light` shall get the light set, and `default-dark`, `solarized-dark`, `monokai`, `gruvbox-dark`, `dracula`, `nord` and `one-dark` the dark set.
- **REQ-VIEW-012** — The `ViewerWindow` shall keep its highlighter for the lifetime of the window, in the viewer and in the editor.

## §D Constraints

- No new third-party dependency. `KSyntaxHighlighting` was considered
  and declined; Qt Widgets has `QSyntaxHighlighter`.
- Rule-based, not a parser. Accuracy beyond the ordered rules is not a
  goal (see §G).
- Qt 6.5 minimum: no API newer than that.
- `CMakeLists.txt` is modified in the working tree by unrelated work
  (`SPEC-CLIP-001`, uncommitted). The edit is two added lines.
- No new test executable: the tests go into `tests/viewer.cpp`.
- CTest times out at 60 s per test (`CMakeLists.txt:140`).

## §E Non-Functional Requirements

- Highlighting runs on the GUI thread, per line, as Qt lays the line
  out; no thread is added. The cost is bound by REQ-VIEW-010 and AC-014.
- Five token kinds, exactly: keyword, string, comment, number,
  preprocessor/metadata. No per-language extra kinds.
- Colors are read once, when the highlighter is made; a highlighter does
  not read the theme on every line.
- Every syntax color shall have a contrast of at least 4.5:1 against
  the `base` color of its scheme (checked in AC-008).

## §F Acceptance Criteria (summary)

Detailed Given-When-Then scenarios: `acceptance.md`.

| AC | Requirement | Test | Status |
|---|---|---|---|
| AC-001 | REQ-VIEW-001, REQ-VIEW-005, REQ-VIEW-008, REQ-VIEW-012 | `test_viewer` `keywordsAndCommentsAreColoredInCppInViewAndEdit` | pass |
| AC-002 | REQ-VIEW-006, REQ-VIEW-010 | `test_viewer` `aBlockCommentIsColoredAcrossLines` | pass |
| AC-003 | REQ-VIEW-005 | `test_viewer` `aKeywordInsideAStringStaysAString` | pass |
| AC-004 | REQ-VIEW-002 | `test_viewer` `anUnknownTypeHasNoColoredRanges` | pass |
| AC-005 | REQ-VIEW-008 | `test_viewer` `aHighlightedFileSavesTheSameBytes` | pass |
| AC-006 | REQ-VIEW-003, REQ-VIEW-004 | `test_viewer` `everyKnownTypeResolvesToItsLanguage` | pass |
| AC-007 | REQ-VIEW-011 | `test_viewer` `lightAndDarkGiveDifferentSyntaxColors` | pass |
| AC-008 | REQ-VIEW-011, §E | `test_viewer` `syntaxColorsAreReadableOnEveryScheme` | pass |
| AC-009 | REQ-VIEW-009, REQ-VIEW-008 | `test_viewer` `malformedInputIsColoredWithoutHarm` | pass |
| AC-010 | REQ-VIEW-002 | `test_viewer` `aFileThatIsNotTextGetsNoHighlighter` | pass |
| AC-011 | REQ-VIEW-006 | `test_viewer` `aPythonTripleQuoteStringSpansLines` | pass |
| AC-012 | REQ-VIEW-006 | `test_viewer` `anHtmlCommentSpansLines` | pass |
| AC-013 | REQ-VIEW-007 | `test_viewer` `markdownHeadingsCodeAndLinksAreColored` | pass |
| AC-014 | REQ-VIEW-010 | `test_viewer` `aLargeFileOpensAndIsColoredInTime` | pass |
| AC-005a | REQ-VIEW-008 | inside AC-005 (edge case) | pass |
| AC-006a | REQ-VIEW-003 | inside AC-006 (edge case) | pass |
| AC-009a | REQ-VIEW-009 | inside AC-009 (edge case) | pass |

## §G Out of Scope

### Out of Scope — switch
- An on/off switch or setting for highlighting. It is always on for
  known types.

### Out of Scope — live recoloring
- Recoloring a viewer window that is already open when the theme
  changes. The window keeps the colors it was opened with until it is
  reopened.

### Out of Scope — parser accuracy
- Semantic or parser-accurate highlighting: no scope tracking, no
  context-sensitive keywords, no "string inside a comment of a template
  literal". The rules give a good, not a perfect, picture.
- Languages beyond the table of REQ-VIEW-004.
- Folding, code navigation, indentation help, bracket matching, line
  numbers.

### Out of Scope — non-text files
- Any change to how non-text files are treated (the placeholder and the
  "Open it with its application" button stay as they are).

## §H References

- `research.md` — evidence with file:line, Qt facts, and the gaps.
- `plan.md` — decisions, milestones, hazards.
- `acceptance.md` — scenarios and closure gates.
- `SPEC-CLIP-001` — its uncommitted changes touch `CMakeLists.txt`
  (`plan.md` §E).
