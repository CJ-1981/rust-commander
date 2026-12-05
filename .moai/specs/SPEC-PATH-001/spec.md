---
id: SPEC-PATH-001
title: "Copy path and name, Copy name, Copy path"
version: "0.1.0"
status: implemented
created: 2026-11-29
updated: 2026-12-05
author: MoAI (manager-spec, Route A main-direct)
priority: P2
phase: "v0.3.1 target"
module: "src/panels/PaneWidget, src/app/MainWindow"
lifecycle: spec-anchored
tags: "clipboard, copy path, copy name, text, panewidget, mainwindow"
tier: M
depends_on: SPEC-CLIP-001
---

# SPEC-PATH-001 — Copy path and name, Copy name, Copy path

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-11-29 | MoAI (manager-spec) | Initial draft (plan-phase) |
| 2026-12-05 | MoAI (sync) | Implemented on `WT-path-copies`; the context menu shape decided (a submenu) |

## §A Overview

Rust Commander can copy files (`F5`, `Ctrl+C`), but it cannot hand the
*name* of a file to another program. To put a path into a terminal, an
editor, a bug report or a chat, the user reads it off the path field and
types it.

This SPEC adds the three text commands Total Commander has in its Edit
menu. **Copy path and name** puts the full path of each marked item on the
system clipboard as text, **Copy name** puts only the names, and **Copy
path** puts the folder shown in the active pane. The three are reached
from the Edit menu and from the context menu of a file list; they have no
key, as in Total Commander.

They are the item that SPEC-CLIP-001 put out of its own scope ("Copy
path", "Copy name", "Copy as text"). They build on it: the Edit menu, the
context menu list and the rule that the row under the cursor stands for
the marks come from there. They write the text to the **system** clipboard
and leave `FileClipboard` alone, so the one rule of SPEC-CLIP-001 about a
foreign write applies unchanged: a copy of files on the clipboard ends when
the text replaces it, a cut stays.

### Problem statement

As the user, I want the path of the file I am looking at on the clipboard,
with its name or without, so that I can paste it into a terminal, an
editor or a message instead of typing it.

### Goals

- The full paths, or the names, of the marked rows (or of the row under
  the cursor) as text on the system clipboard, one item to a line.
- The folder shown in the active pane as text, without needing a row.
- Reachable from the Edit menu and from the context menu; no key, no
  button, and no change to the bottom row of function keys.
- A cut on the clipboard survives the three; nothing is queued, moved or
  copied.

## §B Background

- The actions of the window are made in `MainWindow::createActions()`
  (`src/app/MainWindow.cpp:163`); the Edit menu is built at `:492-495`
  and the context menu list at `:424-426` (both added by SPEC-CLIP-001).
- The rule "the marked rows, or else the row under the cursor" is written
  out in `PaneWidget::copySelected()` (`src/panels/PaneWidget.cpp:1230`)
  and `cutSelected()` (`:1241`), on `selectedPaths()` (`:412`) and
  `cursorPath()` (`:417`), which are both empty while the listing on show
  is not the folder shown (`showsTheFoldersRows()`, `:407`).
- `PaneWidget::directory()` (`:399`) is the folder of the current tab.
- Precedent for the text: `SearchWindow` puts its results on the system
  clipboard with `setText(texts.join('\n'))` (`src/tools/SearchWindow.cpp:711`).
- `FileClipboard::systemClipboardChanged()` drops an own copy when the
  system clipboard no longer holds the published URLs (REQ-CLIP-013,
  `src/ops/Clipboard.cpp`).
- Full evidence: `research.md`. Its line numbers are those of a working
  tree that another session was still changing (see its head note).

## §C Requirements (GEARS)

Delta markers: `[MODIFY]` `PaneWidget`, `MainWindow`, `tests/panewidget.cpp`,
`tests/mainwindow.cpp`. No new file, no new icon, no new dependency.

- **REQ-PATH-001** — When Copy path and name runs while the active pane shows the listing of its folder, the pane shall put on the system clipboard as text the full path of each marked row, top to bottom, or of the row under the cursor when nothing is marked, one path to a line, with no trailing line break and nothing added around a path.
- **REQ-PATH-002** — When Copy name runs under the same condition, the pane shall put the names of those rows as text, in the same order and form, and nothing of their folders.
- **REQ-PATH-003** — When Copy path runs, the pane shall put the folder shown in the active pane on the system clipboard as text, whether or not a row is marked or under the cursor.
- **REQ-PATH-004** — While the active pane has nothing marked and no row under its cursor, or while its listing is not that of the folder shown, the window shall keep Copy path and name and Copy name disabled; Copy path shall stay enabled.
- **REQ-PATH-005** — When one of the three writes its text to the system clipboard, the `FileClipboard` shall follow its own rule for a write by another: a copy it holds shall be dropped, a cut it holds shall stay with its rows dimmed; the three shall hand nothing to the `FileClipboard` and shall queue no operation.
- **REQ-PATH-006** — The window shall offer the three in the Edit menu after Cut, Copy and Paste, behind a separator, and in the context menu of the file list after Paste; the three shall have no shortcut, no tool bar button and no icon, a tool tip equal to their text and the menu role `NoRole`, and the bottom row of function-key buttons shall not change.

## §D Constraints

- `src/ops/Clipboard.{h,cpp}` is not modified. The interaction with the
  file clipboard is REQ-CLIP-013 as it is.
- `FileOps`, `OperationRunner`, `FileView` and `FileModel` are not modified.
- The tool bar row (`MainWindow.cpp:432-456`) and `createKeyRow()` are not
  changed.
- Qt 6.5 minimum: `QClipboard::setText()` only.
- CTest times out at 60 s per test (`CMakeLists.txt:140`).
- Line separator `\n`, as `SearchWindow` uses (`src/tools/SearchWindow.cpp:711`);
  paths are copied as the model spells them, with no quotes added.

## §E Non-Functional Requirements

- No new thread and no new signal: each of the three runs on the GUI
  thread in one call and returns.
- The system clipboard is written once per command and never read by this
  SPEC.

## §F Acceptance Criteria (summary)

Detailed Given-When-Then scenarios: `acceptance.md`.

| AC | Requirement | Test | Status |
|---|---|---|---|
| AC-001 | REQ-PATH-001 | `test_panewidget` `copyPathsPutsThePathsOfTheMarkedRowsOnTheClipboard` | pass |
| AC-002 | REQ-PATH-001, REQ-PATH-002 | `test_panewidget` `theRowUnderTheCursorStandsInForTheMarks` | pass |
| AC-003 | REQ-PATH-002 | `test_panewidget` `copyNamesPutsOnlyTheNamesOnTheClipboard` | pass |
| AC-004 | REQ-PATH-003 | `test_mainwindow` `copyPathPutsTheFolderShownInTheActivePaneOnTheClipboard` | pass |
| AC-005 | REQ-PATH-004 | `test_mainwindow` `withNothingToWorkOnTheTextCopiesAreDisabledButCopyPathIsNot` | pass |
| AC-006 | REQ-PATH-006 | `test_mainwindow` `theEditMenuAndTheContextMenuOfferTheThreeWithoutKeysOrButtons` | pass |
| AC-007 | REQ-PATH-005 | `test_mainwindow` `aCopyOnTheFileClipboardIsDroppedByTheTextAndACutStays` | pass |

The second half of REQ-PATH-004 (the stale listing) has no test of its
own: no listing can be held back deterministically offscreen. It is
covered indirectly, as `acceptance.md` §D.4 sets out.

## §G Out of Scope

### Out of Scope — keys and buttons
- A shortcut for any of the three; a tool bar button; a change to the
  bottom row of function-key buttons.

### Out of Scope — other text forms
- Quoting of paths with spaces or quotes; escaping for a shell; a
  trailing line break; CRLF line ends; the Unix and the Windows path
  forms Total Commander offers in options; "Copy as text" (file contents).

### Out of Scope — other sources
- The path of a folder in the folder tree, of a tab, of an entry of the
  hotlist or of a search result: the three act on the file list of the
  active pane only.

### Out of Scope — related code
- Any change to `FileClipboard`, `FileOps`, `OperationRunner`,
  `FileView`, `FileModel`, the tool bar row, or `README.md` (the sync
  phase updates it).
- Folding the five copies of the "marks, else the cursor row" rule into
  one helper.

## §H References

- `research.md` — evidence with file:line, and the tests run for the
  "before" totals.
- `plan.md` — decisions, TDD milestones, hazards.
- `acceptance.md` — scenarios and closure gates.
- `SPEC-CLIP-001` — the file clipboard this SPEC builds on; REQ-CLIP-013
  is what happens to a copy after a text copy; its §G names these three
  commands as out of its scope.
