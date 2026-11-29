---
id: SPEC-CLIP-001
title: "Clipboard copy, cut and paste for files"
version: "0.1.0"
status: draft
created: 2026-11-29
updated: 2026-11-29
author: MoAI (manager-spec)
priority: P1
phase: "v0.3.1 target"
module: "src/ops/Clipboard, src/panels/PaneWidget, src/app/MainWindow"
lifecycle: spec-anchored
tags: "clipboard, copy, cut, paste, panewidget, mainwindow, filemodel"
tier: M
---

# SPEC-CLIP-001 — Clipboard copy, cut and paste for files

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-11-29 | MoAI (manager-spec) | Initial draft (plan-phase) |
| 2026-11-29 | MoAI (manager-develop) | Run-phase follow-up: the paste rules compare real paths (REQ-CLIP-016, AC-017; `FileView::realPath`); `NoRole` on Cut, Copy, Paste and the `F5` action (AC-018; resolves H-4, deviation 4 superseded). Recorded in `progress.md` §E.2 |

## §A Overview

Rust Commander copies and moves between its two panes (`F5`, `F6`, drag
and drop), but it has no clipboard: files cannot be copied into a third
folder, from a tab to another tab of the same pane, or to and from Finder
and Explorer. Folders such as the user's own `Downloads` and `Documents`
are only reachable by navigating.

This SPEC adds the three clipboard commands as they work in every file
manager: **Copy** puts the marked items on a clipboard so that a later
**Paste** copies them into the folder of the active pane, **Cut** does the
same for a move, and the clipboard crosses the app boundary in both
directions (files copied in Finder or Explorer can be pasted here, and
files copied here can be pasted there). The work itself is not new: a
paste runs through the same `OperationRunner::copy` / `OperationRunner::move`
as `F5` and `F6`, so progress, Stop, the overwrite question and the refresh
of both panes come with it.

### Problem statement

As the user, I want to copy or cut files in one folder and paste them in
another — in either pane, in another tab, or in Finder or Explorer — with
the keys `Ctrl+C`, `Ctrl+X`, `Ctrl+V`, so that I can move files between
any two folders without putting them side by side first.

### Goals

- Copy, Cut and Paste for the marked rows (or the row under the cursor) of
  the active pane, by key, by the Edit menu, by the context menu and by a
  Paste button in each pane's tool bar row.
- The app's own clipboard and the system clipboard: a Copy is shared with
  other programs, and a Paste takes what another program copied.
- No file is ever moved twice, pasted into itself, or asked for twice.

## §B Background

- The actions of the window are made in `MainWindow::createActions()`
  (`src/app/MainWindow.cpp:157`); `F5`/`F6` call `PaneWidget::copyToOtherPane()`
  / `moveToOtherPane()` (`src/panels/PaneWidget.cpp:1170`, `:1181`), which
  end in `MainWindow::transfer` (`src/app/MainWindow.cpp:679`).
- The selection rule to share: `PaneWidget::hasWork()` and the three
  functions that fall back to the row under the cursor
  (`src/panels/PaneWidget.cpp:1043-1046`, `:1172-1175`).
- The rule that a folder cannot go into itself exists twice: the drag code
  (`FileView::isAtOrInside` / `targetInsideDragged`,
  `src/panels/FileView.cpp:52-78`) and `FileOps`
  (`src/ops/FileOps.cpp:257`, messages at `:543`, `:572`).
- Full evidence, including a probe of the offscreen clipboard: `research.md`.

## §C Requirements (GEARS)

Delta markers: `[ADD]` `src/ops/Clipboard.{h,cpp}`; `[MODIFY]` `MainWindow`,
`PaneWidget`, `FileView`, `FileModel`, `CMakeLists.txt`, `resources/`, two
test programs; `[ADD]` `tests/clipboard.cpp`.

- **REQ-CLIP-001** — When `Ctrl+C`, `Ctrl+X` or `Ctrl+V` is pressed with the keyboard in a file list, the window shall copy to the clipboard, cut, or paste the marked rows of the active pane, or the row under its cursor when nothing is marked.
- **REQ-CLIP-002** — While the keyboard is in a text field (the path field, the filter, the command line, the viewer or editor, the quick search), the window shall leave `Ctrl+C`, `Ctrl+X` and `Ctrl+V` to the field, and shall copy, cut or move no file.
- **REQ-CLIP-003** — While the active pane has nothing to copy or cut, the window shall keep Copy and Cut disabled.
- **REQ-CLIP-004** — When Copy runs, the `FileClipboard` shall hold the paths as a copy, and shall publish them as local-file URLs to the system clipboard so that other programs can paste them; the copy shall stay on the clipboard after a paste.
- **REQ-CLIP-005** — When Cut runs, the `FileClipboard` shall hold the paths as a cut, shall publish nothing to the system clipboard, and shall replace what it held before; while the paths are cut, the `FileModel` shall draw their icons dimmed (about 40% opacity).
- **REQ-CLIP-006** — When `Esc` is pressed in a file list with a cut on the clipboard, the pane shall clear the cut; when the clipboard holds a copy, `Esc` shall leave it as it is.
- **REQ-CLIP-007** — When Paste runs, the pane shall take as target the folder under the cursor when that folder is the only selected item, and otherwise the folder shown in the pane.
- **REQ-CLIP-008** — When Paste runs, the `FileClipboard` shall hand out the paths of the app's own clipboard when it holds something, and otherwise the local-file URLs on the system clipboard; while neither holds anything, Paste shall be disabled.
- **REQ-CLIP-009** — When an item of a paste no longer exists (a dangling link still counts as existing), the pane shall leave it out; when some were left out, it shall tell the user how many, and when all were, it shall tell the user and run nothing.
- **REQ-CLIP-010** — When an item of a paste is the target folder itself or lies inside it (cleaned paths compared), the pane shall tell the user, in the words the drag code and `FileOps` use, that a folder cannot go into itself, and shall run nothing.
- **REQ-CLIP-011** — When an item of a paste is already in the target folder, the pane shall leave it out; when all were, it shall tell the user that they are already in this folder and shall run nothing.
- **REQ-CLIP-012** — When a paste has passed the rules above, the pane shall queue it through `OperationRunner::copy` (a copy) or `OperationRunner::move` (a cut); the Done callback of a cut shall clear that cut whatever the outcome, and a copy shall stay on the clipboard.
- **REQ-CLIP-013** — When `QClipboard::dataChanged` reports that the system clipboard no longer holds what the app published for its own copy, the `FileClipboard` shall drop that copy; a cut shall not be affected, and a signal that leaves the published URLs on the clipboard shall drop nothing.
- **REQ-CLIP-014** — The window shall offer Cut, Copy and Paste in an Edit menu between File and Go, in the context menu of the file list, and as a Paste button in each pane's tool bar row that is enabled only while there is something to paste; the bottom row of function-key buttons shall not change.
- **REQ-CLIP-015** — The `F5` action shall keep the text "Copy"; the new Copy and the `F5` action shall carry tool tips that say which is the clipboard and which is the other pane.
- **REQ-CLIP-016** — When the rules of REQ-CLIP-010 and REQ-CLIP-011 compare paths, they shall compare what the paths name, symbolic links followed, so that the same folder spelled another way (as another program's clipboard spells it) is told apart neither more nor less than by its real name; a path that names nothing there shall be compared cleaned, as before. Case shall not matter on Windows.

## §D Constraints

- `FileOps` is not modified (`src/ops/FileOps.cpp` is frozen). All safety
  rules are applied before anything is queued.
- `OperationRunner` is not modified; `Done` (`src/ops/OperationRunner.h:30`)
  and `finished()` (`:47`) are used as they are.
- `createKeyRow()` (`src/app/MainWindow.cpp:509`) is not changed.
- The new dependency of `PaneWidget` is optional (a setter), because the
  tests build panes with `PaneWidget pane{dialogs, runner}`
  (`tests/panewidget.cpp:72`).
- Qt 6.5 minimum: no API newer than that.
- CTest times out at 60 s per test (`CMakeLists.txt:138`).

## §E Non-Functional Requirements

- No new thread: the clipboard logic runs on the GUI thread; the file work
  stays on the runner's worker thread.
- Reading the system clipboard happens once per paste and once per
  `dataChanged`, not on every repaint.

## §F Acceptance Criteria (summary)

Detailed Given-When-Then scenarios: `acceptance.md`.

| AC | Requirement | Test | Status |
|---|---|---|---|
| AC-001 | REQ-CLIP-004, REQ-CLIP-012 | `test_panewidget` `aCopiedItemIsPastedAsACopyAndCanBePastedAgain` | pass |
| AC-002 | REQ-CLIP-005, REQ-CLIP-012 | `test_panewidget` `aCutItemIsMovedAndTheCutIsOver` | pass |
| AC-003 | REQ-CLIP-007 | `test_panewidget` `pasteGoesToTheFolderUnderTheCursorWhenItIsTheOnlyOneSelected` | pass |
| AC-004 | REQ-CLIP-010 | `test_panewidget` `aFolderIsNotPastedIntoItself` | pass |
| AC-005 | REQ-CLIP-011 | `test_panewidget` `whatIsAlreadyInTheFolderIsLeftOut` | pass |
| AC-006 | REQ-CLIP-009 | `test_panewidget` `aSourceThatIsGoneIsSkippedAndReported` | pass |
| AC-007 | REQ-CLIP-008 | `test_panewidget` `filesFromTheSystemClipboardArePastedWhenOurOwnIsEmpty` | pass |
| AC-008 | REQ-CLIP-006 | `test_panewidget` `escapeClearsACutButNotACopy` | pass |
| AC-009 | REQ-CLIP-003, REQ-CLIP-008 | `test_mainwindow` `withNothingToWorkOnCopyCutAndPasteAreDisabled` | pass |
| AC-010 | REQ-CLIP-014, REQ-CLIP-015 | `test_mainwindow` `theEditMenuHoldsCutCopyAndPasteAndF5StaysTheOtherPane` | pass |
| AC-011 | REQ-CLIP-014 | `test_mainwindow` `theContextMenuOffersCutCopyAndPaste` | pass |
| AC-012 | REQ-CLIP-014 | `test_mainwindow` `thePaneToolbarHasAPasteButtonAndTheKeyRowStaysAsItIs` | pass |
| AC-013 | REQ-CLIP-001 | `test_mainwindow` `ctrlCXAndVActOnTheActivePaneFromTheFileList` | pass |
| AC-014 | REQ-CLIP-002 | `test_mainwindow` `ctrlCXAndVEditTheTextOfAFieldAndPasteNoFiles` | pass |
| AC-015 | REQ-CLIP-004, REQ-CLIP-005 | `test_clipboard` `aCopyIsPutOnTheSystemClipboardAndACutIsNot` | pass |
| AC-016 | REQ-CLIP-013 | `test_clipboard` `aCopyReplacedByAnotherProgramIsDroppedButACutStays` | pass |
| AC-002a | REQ-CLIP-012 | `test_panewidget` `aCutIsOverWhenItsPasteIsStopped` (edge case) | pass |
| AC-006a | REQ-CLIP-009 | inside AC-006 (edge case) | pass |
| AC-008a | REQ-CLIP-006, REQ-CLIP-002 | inside AC-008 (edge case) | pass |
| AC-017 | REQ-CLIP-016 | `test_panewidget` `pathsAreToldApartByWhatTheyAreNotByHowTheyAreSpelled` | pass |
| AC-018 | REQ-CLIP-014, REQ-CLIP-015 | `test_mainwindow` `noneOfCopyCutPasteAndF5HasAMenuRole` | pass |

## §G Out of Scope

### Out of Scope — undo
- No undo of a paste, a cut or a move.

### Out of Scope — text clipboard helpers
- "Copy path", "Copy name", "Copy as text" to the clipboard.

### Out of Scope — other paste kinds
- "Paste as symlink" (no fuzzy matching, no link-paste).
- Finder's `Cmd+Option+V` move-paste (pasting a copy as a move).

### Out of Scope — system-wide cut
- A "cut" flag for other programs: no `Preferred DropEffect`, no promised
  files. A Cut is app-internal; pasting a cut into another program is not
  offered.

### Out of Scope — related code
- Any change to `FileOps`, to `OperationRunner`, to the `F5`/`F6` path
  (`MainWindow::transfer`, `copyToOtherPane`, `moveToOtherPane`), to the
  bottom function-key row, or to `README.md` (the sync phase updates it).

## §H References

- `research.md` — evidence with file:line, and the offscreen clipboard probe.
- `plan.md` — decisions, TDD milestones, hazards.
- `acceptance.md` — scenarios and closure gates.
- `SPEC-UI-001` — the folder tree proxy this SPEC builds on (same `PaneWidget`).
