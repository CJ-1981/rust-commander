---
id: SPEC-EDIT-001
title: "Editor: line numbers, find and replace, reload on change"
version: "0.2.0"
status: planned
created: 2026-12-05
updated: 2026-12-05
author: MoAI (orchestrator)
priority: P2
phase: "v0.3.1 target"
module: "src/viewer"
lifecycle: spec-anchored
tier: M
tags: "viewer, editor, line-numbers, find, replace, reload, qfilesystemwatcher, extraselections"
---

# SPEC-EDIT-001 — Editor: line numbers, find and replace, reload on change

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase), from the roadmap brief and this session's research; the interview could not be run in this session, so the brief's open questions carry recommended defaults marked in `plan.md` |
| 2026-12-05 | MoAI (orchestrator) | 0.2.0: plan audit iteration 1 (FAIL at 0.81 against the 0.80 a Tier M SPEC needs) findings applied in place — AC-007's inverted case column rewritten; the reload's own-save comparison rebuilt on the bytes `save()` would write (a CRLF file used to miss it); the margin's visibility switch designed; the reload question's No/Cancel marked for the owner; citations re-pinned to the day's `main`; see `progress.md` |

## §A Overview

The viewer (`F3`) and the editor (`F4`) show a text file as a bare sheet:
no line numbers to point at, nothing to find a word with, and a file
that another program rewrites stays stale on the screen until the window
is closed and opened again. In an editor these three are the floor: a
position has no name without numbers, a long file cannot be worked
without find and replace, and an editor that silently shows yesterday's
bytes invites lost work.

This SPEC gives the window all three, in both modes. **Line numbers**
stand in the left margin of the text, always on for a text file, in the
colors of the scheme in use; the number of the line that holds the
cursor is drawn brighter than the rest. **Find** opens a search bar over
one key: every match of the typed text is washed in the background,
Return and Shift+Return (or the two buttons) walk the matches around the
end, the case-sensitivity and whole-word choices narrow what matches,
and — in the editor only — the bar carries a replace field with Replace
and Replace All that edit the document the normal way, so saving keeps
the file's encoding and line endings. **Reload** watches the open file:
when another program changes it, the window loads the new version and
puts the cursor back on the line it was on; when the user's own text has
unsaved changes, the window asks first whether to keep their version or
load the new one. The window's own save raises no question.

Nothing of what `SPEC-VIEW-001` built is disturbed: the coloring stays
decorative and keeps working after a reload; line numbers, match washes
and reloads never change the text or the modified flag; `save()` writes
the same bytes as before for the same text; a file that is not text is
shown exactly as today — no numbers, no bar, no watching.

### Problem statement

As the user, I want the text window to show me where I am (line
numbers), to take me to what I am looking for (find and replace), and to
stop showing a file that the world has moved past (reload on change), so
that the editor is usable on real files without leaving the app.

### Goals

- Numbers in the margin of both modes, in the scheme's own colors, the
  cursor's line brighter — always on for text, no setting.
- One key opens the find bar; matches stand out; walking them wraps;
  case and whole words are a choice; replace edits the document the
  normal way in the editor and is not offered in the viewer.
- An outside change shows: fresh text, same place, and a question only
  when the user has unsaved work to lose.
- Every protection of `SPEC-VIEW-001` still holds; the bytes written
  are the bytes it promised.

## §B Background

- The window is one bare `QPlainTextEdit` (`ViewerWindow.cpp:73`) — no
  margin today. The whole file is read and decoded at open
  (`ViewerWindow.cpp:95-100`, `decode()` `:41-54`: UTF-8, else Latin-1
  byte for byte); the line ending is remembered (`:101-103`); the text is
  written back by `save()` in the file's own encoding and line endings
  (`:147-178`). `isModified()` is the document's flag when not read-only
  (`:142-145`).
- **There is no find, no replace, no line numbers and no file watching
  in the window today** — grepped and read (`research.md` §2); the
  README's `F3`/`F4` bullet (`README.md:102`) names none either.
- The window takes keys through inline `QAction`s (`ViewerWindow.cpp:133-136`
  is the pattern: Save on `QKeySequence::Save`). Esc closes the window
  from `keyPressEvent` (`:210-217`), so the find field must take Esc
  first when the bar is open.
- Colors: `Theme::accent()`, `muted()`, `hover()` (`Theme.cpp:375-387`) —
  the tokens for "where you are", quiet text and a faint wash. The
  highlighter's five syntax colors are a different mechanism (copied at
  construction, `Theme.cpp:393-396`).
- Questions: `Dialogs::ask` is Yes / No / Cancel (`Dialogs.h:26-27`),
  scripted in the tests (`tests/helpers.h:101-105`).
- The house precedent for watching the file system is `PaneWidget`'s
  directory watcher debounced by a 150 ms single-shot timer
  (`PaneWidget.cpp:129`, `:230-235`) — this SPEC watches the file
  itself, same shape.
- The F3/F4 path opens this window (`MainWindow.cpp:281-282`,
  `showViewer` `:898-905`) and is not changed. `SPEC-THUMB-001`
  (running) adds an image window beside it and touches no file this
  SPEC touches except two adjacent lines of `CMakeLists.txt`
  (`research.md` §7). `SPEC-HEX-001` (not planned) would add a third
  presentation; nothing here designs it.
- Evidence with file:line: `research.md`.

## §C Requirements (GEARS)

Delta markers: `[ADD]` `src/viewer/NumberedTextEdit.h`,
`src/viewer/NumberedTextEdit.cpp`; `[MODIFY]` `src/viewer/ViewerWindow.h`,
`src/viewer/ViewerWindow.cpp`, `CMakeLists.txt`, `tests/viewer.cpp`;
`README.md` in the sync phase. No new test program, no new dependency;
the Qt floor stays 6.5 (`CMakeLists.txt:17`).

Acceptance summary (Given-When-Then in `acceptance.md` §D — twelve
criteria over twelve tests; none run yet):

| AC | REQ | test program · test | status |
|---|---|---|---|
| AC-001 | 001 | viewer · lineNumbersShowInViewAndEdit | planned |
| AC-002 | 002 | viewer · theCursorLinesNumberIsBrighter | planned |
| AC-003 | 001, 011 | viewer · aFileThatIsNotTextShowsNoNumbersAndNoBar | planned |
| AC-004 | 003 | viewer · findOpensAndEscapeGivesTheKeyboardBack | planned |
| AC-005 | 004 | viewer · typingHighlightsEveryMatchAndClearingClearsThem | planned |
| AC-006 | 005 | viewer · nextAndPreviousMoveAndWrap | planned |
| AC-007 | 006 | viewer · caseAndWholeWordsChoicesNarrowTheMatches | planned |
| AC-008 | 007 | viewer · replaceKeepsTheEncodingAndTheEndings | planned |
| AC-009 | 008 | viewer · aFileChangedOutsideReloadsAndKeepsThePlace | planned |
| AC-010 | 009 | viewer · aChangeOutsideAsksWhenThereAreUnsavedChanges | planned |
| AC-011 | 010 | viewer · theWindowsOwnSaveAsksNothing | planned |
| AC-012 | 008, 011 | viewer · theViewerProtectionsHold | planned |

- **REQ-EDIT-001** — While a text file is shown, in the viewer and in the
  editor, the window shall draw the line numbers of the document in the
  left margin of the text, numbered from 1, always and with no setting
  deciding it; the numbers shall be painted in the colors of the scheme
  in use and shall be painting only — no digit of them shall be part of
  the text; and while the file shown is not text, the window shall show
  no numbers.
- **REQ-EDIT-002** — While the cursor stands on a line, the window shall
  paint that line's number in the scheme's accent color, and every other
  number in the quiet color of the same scheme; when the cursor moves to
  another line, the brighter number shall follow it.
- **REQ-EDIT-003** — When the user presses the find key (`Ctrl+F`) while
  a text file is shown, in the viewer and in the editor, the window
  shall show the search bar — a field holding the keyboard, with next
  and previous beside it — and when the user presses Esc while the bar
  has the keyboard, the window shall close the bar, shall run nothing
  and shall give the keyboard back to the text; the window's own
  close-on-Esc shall stay for the moments the text has the keyboard.
- **REQ-EDIT-004** — While the bar's field holds text, the window shall
  wash the background of every match of that text in the file, taken
  without regard to case unless REQ-EDIT-006's choice says otherwise;
  and when the field is emptied, no match shall stay washed. The washes
  shall be painting only: the text and the modified flag shall be as
  they were.
- **REQ-EDIT-005** — When the user presses Return in the field or the
  bar's next button, the window shall move the cursor to the first match
  after it, and to the first match of the file when there is none after;
  when the user presses Shift+Return or the bar's previous button, to
  the first match before it, and to the last match of the file when
  there is none before; and the match the cursor stands on shall be
  marked apart from the other washed matches.
- **REQ-EDIT-006** — The bar shall carry a case-sensitivity choice and a
  whole-word choice; while the case choice is on, the matches of
  REQ-EDIT-004 and REQ-EDIT-005 shall be only those that match letter
  for letter; while the whole-word choice is on, only those where the
  text stands as a whole word; and the two choices shall work together.
- **REQ-EDIT-007** — While the window is the editor (the file is text and
  not read-only), the bar shall also hold a replace field with Replace
  and Replace All: Replace shall change the match the cursor stands on
  into the replace text and step to the next match; Replace All shall
  change every match; the changes shall go through the document the
  normal way, so the modified flag is set and `save()` writes the bytes
  in the file's own encoding and line endings; and while the window is
  the viewer, the bar shall hold no replace field and no replace button.
- **REQ-EDIT-008** — When the file is changed by another program while a
  text file is open and the text has no unsaved change, the window shall
  load the new version — decoded and line-ended the way it loads a file
  at open — shall put the cursor back on the line it stood on, or on the
  last line of the new text when that is shorter, and shall ask nothing.
- **REQ-EDIT-009** — When the file is changed by another program while
  the text has an unsaved change, the window shall ask what to do
  before anything is replaced: loading the new version shall replace the
  text and clear the modified flag, keeping it shall leave the text and
  the flag as they are; and the question shall be asked again for a
  later change of the same file.
- **REQ-EDIT-010** — When the window saves its own text, the change that
  save makes to the file shall raise no reload question and shall change
  no text: the window shall treat the file as it left it.
- **REQ-EDIT-011** — While the numbers, the bar and the watching are in
  place, everything `SPEC-VIEW-001` protects shall still hold:
  `toPlainText()` shall return the text as it was loaded or edited, the
  highlighter shall colour it and no wash or number shall change it,
  `isModified()` shall not become true because of opening, reloading or
  painting, `save()` shall write for the same text the same bytes it
  wrote before this SPEC, a reloaded file shall pass through the same
  decode as at open, the highlighter shall colour the reloaded text, and
  a file that is not text shall be shown as today — the placeholder, no
  numbers, no bar on the find key, and no watching.

## §D Constraints

- Qt 6.5+, C++20, no new library: the gutter is a `QPlainTextEdit`
  subclass, the washes are `extraSelections`, the find is
  `QTextDocument::find`, the watching is `QFileSystemWatcher` — all in
  the modules already linked (`CMakeLists.txt:89`).
- The features live in the window that exists; `MainWindow`, the panes
  and the F3/F4 path are not touched. The window's mode stays two
  values; a third presentation (`SPEC-HEX-001`) is not designed here.
- No new setting is stored (`Settings` untouched); the only question
  asked is the one REQ-EDIT-009 names, through the `Dialogs` the window
  already holds — no dialog code changes; how its three answers map is
  recorded for the owner in `plan.md` §D.
- Tests stay in the existing `tests/viewer.cpp` and run offscreen; the
  reload tests write the file through their own truncating helper (the
  shared `writeFile` does not truncate, `tests/helpers.h:22-26`).
- The run starts from a `main` that may already carry `SPEC-THUMB-001`;
  the only shared file is `CMakeLists.txt`, adjacent lines (plan.md §0).
- CTest times out at 60 s per program (`CMakeLists.txt:146`); the
  watcher's 150 ms debounce fits it with room.

## §E Non-Functional Requirements

- Everything runs on the GUI thread; the only asynchronous pieces are
  the watcher's signal and one 150 ms single-shot timer before a reload
  is decided (the house debounce, `PaneWidget.cpp:129`). No polling, no
  thread.
- The match washes are computed only while the bar is open, once per
  keystroke or per document change while it is open — the same order of
  work as one highlighter pass over the document, measured at 70 ms for
  10,000 lines (`SPEC-VIEW-001/progress.md` §E.2).
- Colors are read at paint time from the `Theme` accessors; nothing
  stores a color, so a scheme change shows on the next repaint of the
  margin or the washes.
- The bar is shown and hidden, never `exec()`ed — the way the tests can
  drive it offscreen (house rule from `SPEC-PALETTE-001` plan §C).

## §F Acceptance Criteria (summary)

Detailed Given-When-Then scenarios: `acceptance.md`.

| AC | Requirement | Test | Status |
|---|---|---|---|
| AC-001 | REQ-EDIT-001 | `test_viewer` `lineNumbersShowInViewAndEdit` | planned |
| AC-002 | REQ-EDIT-002 | `test_viewer` `theCursorLinesNumberIsBrighter` | planned |
| AC-003 | REQ-EDIT-001, REQ-EDIT-011 | `test_viewer` `aFileThatIsNotTextShowsNoNumbersAndNoBar` | planned |
| AC-004 | REQ-EDIT-003 | `test_viewer` `findOpensAndEscapeGivesTheKeyboardBack` | planned |
| AC-005 | REQ-EDIT-004 | `test_viewer` `typingHighlightsEveryMatchAndClearingClearsThem` | planned |
| AC-006 | REQ-EDIT-005 | `test_viewer` `nextAndPreviousMoveAndWrap` | planned |
| AC-007 | REQ-EDIT-006 | `test_viewer` `caseAndWholeWordsChoicesNarrowTheMatches` | planned |
| AC-008 | REQ-EDIT-007 | `test_viewer` `replaceKeepsTheEncodingAndTheEndings` | planned |
| AC-009 | REQ-EDIT-008 | `test_viewer` `aFileChangedOutsideReloadsAndKeepsThePlace` | planned |
| AC-010 | REQ-EDIT-009 | `test_viewer` `aChangeOutsideAsksWhenThereAreUnsavedChanges` | planned |
| AC-011 | REQ-EDIT-010 | `test_viewer` `theWindowsOwnSaveAsksNothing` | planned |
| AC-012 | REQ-EDIT-008, REQ-EDIT-011 | `test_viewer` `theViewerProtectionsHold` | planned |

## §G Out of Scope

### Out of Scope — regular expressions and search power
- A regular-expression mode for the find field. Plain text is the whole
  of the search here; the choice is recorded for the owner with the
  alternative in `plan.md` §F.
- Wildcards, a "find in selection" scope, replace with match parts
  (`\1`), a match counter ("n of m"), search history remembered between
  runs, and any persistence of the case or whole-word choices: the
  choices live as long as the window does.

### Out of Scope — settings and switches
- A setting for the line numbers (they are always on for text files —
  the choice is recorded for the owner in `plan.md` §E), a setting for
  the find key, or any new key in `Settings`.

### Out of Scope — reload beyond the brief
- A diff or a merge of the two versions, a backup of the discarded
  text, a "reload all windows" command, or a marker when the watched
  file is deleted or disappears (the window keeps showing the text it
  has and stops asking; nothing else happens).
- Watching any file but the one the window holds; reloading a file that
  is not text; reloading windows of other tools (the compare window,
  the duplicate finder).

### Out of Scope — neighbours and structure
- Any change to `MainWindow`, the panes, the F3/F4 path, `Settings`,
  `Dialogs`, or the non-text branch of the window (placeholder and the
  "Open it with its application" button stay as they are).
- A hex or any third presentation of a file (`SPEC-HEX-001`'s ground),
  a Markdown preview, spell check, PDF export, bracket matching, a
  column marker, a minimap.
- Find across the open windows of the app (one window searches its own
  file only).

## §H References

- Brief: `.moai/plans/roadmap.md` § "EDIT-001"; the stage D order
  (HEX-001 after EDIT-001) and the gap row ("Line numbers, find and
  replace, reload on external change").
- `research.md` (this folder) — the window anatomy, the nothing-that-
  exists finding, the watcher precedent, the coexistence map, the Qt
  facts to confirm at M0.
- `plan.md`, `acceptance.md`, `spec-compact.md` (this folder).
- `SPEC-VIEW-001` — the highlighting and byte-faithful saving this SPEC
  stands on and must not disturb.
- `SPEC-THUMB-001` — the sibling image window; the two adjacent
  `CMakeLists.txt` lines are the whole overlap.
