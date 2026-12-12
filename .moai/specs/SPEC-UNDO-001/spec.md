---
id: SPEC-UNDO-001
title: "Undo and redo for file operations"
version: "0.2.0"
status: completed
created: 2026-12-05
updated: 2026-12-12
author: MoAI (manager-spec)
priority: P1
phase: "v0.5.0 target"
module: "src/ops/UndoJournal, src/ops/FileOps, src/ops/OperationRunner, src/app/MainWindow, src/tools/MultiRenameWindow"
lifecycle: spec-anchored
tags: "undo, redo, journal, history, trash, restore, fileops, operationrunner, mainwindow, multirename"
tier: L
depends_on: [SPEC-OPS-001, SPEC-CLASH-001]
---

# SPEC-UNDO-001 — Undo and redo for file operations

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (manager-spec) | Initial draft (plan-phase) |
| 2026-12-05 | MoAI (manager-spec) | Revision for the owner's decisions D5-D7 (binding): undo of a copy moves what the copy wrote to the Trash and redo moves it back from there (the Copied record carries the trash path); a step marked not undoable is skipped, not a block; the multi-rename window's Undo button is enabled only while the newest step is a batch rename. AC-006 and AC-007 under `RC_TEST_TRASH=1`; AC-017 reshown with a fake Trash; AC-016, AC-018 and AC-024 use a move step so they stay ungated |
| 2026-12-05 | MoAI (manager-spec) | Revision after plan audit 1 (FAIL, 0.68; findings applied): rebaselined on `main` at `f7925be` with both dependencies merged; the replace pair walked replacements-first so one press restores the old file (REQ-UNDO-009 reworded to the intent); a cross-volume move is one Moved record (`m_moving` guard; REQ-UNDO-007); D8 recorded — a pass that reverses nothing drops the step (REQ-UNDO-011/013); `OperationRunner::run` carries a recorder; the trash failure reason from the instance overload (`qfile.h:217`); the multi-rename undo through one `setUndoTrigger` wired to `undoLast()`; the copy-back behind a never-asking prompt; the journal takes a `home`; the Edit-menu arithmetic of H-9 fixed (10 items); AC-001/010/011 scenarios made writable |
| 2026-12-05 | MoAI (manager-spec) | Revision after plan audit 2 (PASS, 0.87; the eight findings applied): the partial-undo state is a per-record `undone` mark — the step keeps all its records, a retry skips the marked ones, a full undo carries the whole marked step to redo and redo re-applies every record and clears the marks (REQ-UNDO-011/013; `c` is data only); the step sink carries `Step::Kind`; AC-001's sequence fixed; the multi-rename button follows `UndoJournal::changed()` live; the trash reason call that succeeds records `Trashed(path, {})` with the step not undoable; `renameAll` pushes a non-empty batch; redo's cross-volume move-back mirrors the undo copy-back; citations re-read at `main` `320b4c5` |
| 2026-12-12 | MoAI (orchestrator) | Run and merge recorded: M1-M5 on `WT-undo-history` (`7d149bb`, `9c745f1`, `7b64f6f`, `03a35eb`, `36278c1`), merged into `main` at `2c67140` on 2026-12-05. Status completed. The README correction and the evidence: `progress.md` §E.2-§E.4; the differences between the plan and the code: `acceptance.md` §E. The independent code review of the merged code was never completed — see `progress.md` §E.3 |

## §A Overview

Rust Commander trashes, copies, moves, renames and creates folders, and
every one of those acts is final. The one undo that exists is inside the
multi-rename window and covers only its own batches. A file that a copy
replaced is destroyed outright (`fs::remove_all`,
`src/ops/FileOps.cpp:365`);
a trashed file is gone even though the Trash still holds it, because
nothing in the app knows where in the Trash it went. The roadmap counts
"Undo" and "Put Back" among the working-with-files gaps
(`.moai/plans/roadmap.md:74`); SPEC-CLIP-001 and SPEC-CLASH-001 both
handed undo to this SPEC.

This SPEC adds a journal beside `OperationRunner`. Every operation the
main window and the multi-rename tool carry out records, item by item as
the work happens, what it did to which path. **Undo** reverses the last
step; **Redo** re-applies it. Ten steps are kept, in memory only, for the
session. A file that a copy or move replaces is no longer destroyed: it
goes to the Trash first, and undo brings it back from there — which is
undo's answer to "Put Back".

### Problem statement

As the user, I want to undo my last file operations — a trash, a copy, a
move, a rename, a new folder, a batch rename — and redo them again, so
that a mistaken Delete or a copy onto the wrong folder costs me one
`Cmd+Z` instead of the file.

### Goals

- Undo and Redo commands in the Edit menu, with the platform keys, that
  name the step they would act on ("Undo Move").
- Ten steps of history for everything the window and the multi-rename
  tool do: trash, copy, move, rename, new folder, batch rename — including
  what a clash answer wrote (a Keep-both name, a Rename).
- A replaced file or folder survives in the Trash, and undo restores it
  from there.
- What a copy wrote is undone into the Trash, not deleted — so a copied
  file the user edited after the copy is still in the Trash, not gone.
- An undo that cannot finish an item says so, finishes the rest, and can
  be pressed again; it never overwrites anything and never deletes
  anything that was there before the operation it reverses.

## §B Background

- The engine has no per-item report: `FileOps::copy` / `move` /
  `remove` / `trash` take `Progress` and `OverwritePrompt` and return one
  error string (`src/ops/FileOps.h:84-95`); the runner's `Job::work`
  signature has the same two seams (`src/ops/OperationRunner.h:62-64`).
  What was written, replaced or renamed is not recorded anywhere; the
  enqueue methods discard even the `Totals`
  (`src/ops/OperationRunner.cpp:218-254`).
- `FileOps::trash` calls `QFile::moveToTrash(path, &reason)`
  (`src/ops/FileOps.cpp:851`). In the installed Qt the parameter is
  `pathInTrash` — the item's path in the Trash
  (`qfile.h:218` of Qt 6.10.3) — not an error string; the function
  misnames it and prints it as one (`:852`). Nothing in the repository
  can put a trashed file back today; the trash test asserts only
  disappearance (`tests/fileops.cpp:459-487`, skipped unless
  `RC_TEST_TRASH=1`).
- The GUI-thread quick ops call `FileOps::makeFolder` / `makeFile` /
  `rename` directly (`src/panels/PaneWidget.cpp:1017`, `:1042`, `:1062`);
  the bulk operations are enqueued (`:1091-1093`, `:1189`, `:1198`,
  `:1384-1386`, `:1422-1424`).
- The only undo today is `MultiRenameWindow::undo()`
  (`src/tools/MultiRenameWindow.cpp:879-933`): batches of `{path,
  oldName}` records (`MultiRenameWindow.h:163`), walked in reverse,
  failures kept for a retry (`:924-927`). The window is non-modal
  (`MultiRenameWindow.cpp:315-321`).
- Both dependencies are merged on `main`. SPEC-CLASH-001 (merge
  `afbe4ec`) rewrites the engine's targets: `decide` and `clearTarget`
  take the target by reference, `copyEntry`/`moveEntry` take it by value
  (`src/ops/FileOps.cpp:200`, `:202`), and a Keep-both or Rename answer
  replaces the name before the write (`decide`, `:280-339`) — so the
  path asked about is no longer the path written. Its folder Replace
  deletes the destination before anything is written (`:514`, `:644`,
  behind the `@MX:WARN` at `:511-512` that names UNDO-001). SPEC-OPS-001
  (merge `9f479c0`) can hold a job between two items indefinitely
  (`holdIfHeld`, `src/ops/OperationRunner.cpp:139`), so what is done
  must stay journaled while the job is paused.
- The Edit menu is `MainWindow.cpp:562-569`; the clipboard actions there
  carry `QAction::NoRole` and `Qt::WidgetWithChildrenShortcut`
  (`:256-264`, `:244`), which is what keeps `Ctrl+C`/`X`/`V` the text
  fields' own. The viewer/editor is a separate top-level window with
  `QPlainTextEdit`'s own text undo (`src/viewer/ViewerWindow.cpp:64`,
  `:73`). Full evidence: `research.md`.

## §C Requirements (GEARS)

Delta markers: `[ADD]` `src/ops/UndoJournal.{h,cpp}`, `tests/undojournal.cpp`;
`[MODIFY]` `src/ops/FileOps.{h,cpp}`, `src/ops/OperationRunner.{h,cpp}`,
`src/app/MainWindow.{h,cpp}`, `src/panels/PaneWidget.{h,cpp}`,
`src/tools/MultiRenameWindow.{h,cpp}`, `CMakeLists.txt`, `tests/fileops.cpp`,
`tests/operationrunner.cpp`, `tests/mainwindow.cpp`, `tests/multirename.cpp`,
`tests/panewidget.cpp`.

- **REQ-UNDO-001** — When the app runs, the window shall keep one undo
  history for the file operations of both panes and of the multi-rename
  tool, wholly in memory; it shall write nothing of it to disk or
  settings, and it shall drop the whole history when the app quits.
- **REQ-UNDO-002** — When a recorded operation runs, the journal shall
  hold it as one step that carries a record for every item the operation
  completed, appended as each item is done — so that a stopped, paused or
  failed operation holds exactly what was done — and the history shall
  hold at most 10 steps, dropping the oldest one first.
- **REQ-UNDO-003** — When the journal records an item, the record shall
  be one of: trashed (original path, path in the Trash), copied (from,
  to, and the path in the Trash once the undo has moved it there), moved
  (from, to), renamed (path, old name, new name), created (path), or a
  marker that the step cannot be undone; and where a clash answer
  rewrites the target (Keep both, Rename), the record shall carry the
  path actually written, not the path asked about.
- **REQ-UNDO-004** — When a bulk operation completes an item, `FileOps`
  shall report it through an optional recorder object passed beside
  `Progress` and `OverwritePrompt`, null by default so that no caller
  changes; a trashed item shall be reported with the path
  `QFile::moveToTrash` names `pathInTrash`.
- **REQ-UNDO-005** — When undo reverses a trashed record, it shall move
  the item from its recorded path in the Trash back to its original path,
  and shall treat a taken original path as an item that fails.
- **REQ-UNDO-006** — When undo reverses a copied record, it shall move
  what the copy wrote to the Trash and record where it went — it shall
  never delete it, and when the Trash is unavailable or refuses the move,
  the item shall fail and the file shall stay where it is; a copied
  folder shall be recorded as the folder the copy created plus every
  entry written into it, folders inside included, so that undo moves
  exactly the operation's own output to the Trash and nothing that was
  there before — and a copy that merged into an existing folder shall
  leave that folder, and everything that was in it before, in place. The
  folders the copy created are removed outright while they are still
  empty, for there is nothing in them to lose.
- **REQ-UNDO-007** — A move shall be recorded as exactly one moved
  record per moved entry, however the engine carried it out (a rename on
  the same volume, or a copy across volumes followed by a delete); when
  undo reverses a moved record, it shall move the item back to the
  source path, creating any folder of the source path that is not there
  (the emptied shell of a merged move comes back with its files), and a
  move that was a copy across volumes goes back the same way, with the
  copy at the destination removed only after the way back is verified.
- **REQ-UNDO-008** — When undo reverses the pane's single rename, it
  shall give the item its old name back; when it reverses a new folder,
  it shall remove that folder while it is still empty, and shall fail the
  item with a report when anything has been put inside since.
- **REQ-UNDO-009** — When a copy or move is about to remove an existing
  target — a file asked about in `clearTarget`, or a folder a Replace
  answer removes whole — the old target shall first be moved to the Trash
  and recorded as trashed; and one undo press shall bring the old target
  back, with the replacement put in the Trash first, so that no moment of
  the undo leaves the old target destroyed while the replacement is gone
  for good: between the two, whatever is not yet back is in the Trash.
- **REQ-UNDO-010** — When `QFile::supportsMoveToTrash()` is false, or the
  move of an old target to the Trash fails, the old target shall be
  removed as before and the step shall be marked not undoable; when Undo
  reaches a marked step, it shall take the step off the history, shall
  say that the step cannot be undone and why, and shall make no redo
  entry for it, so that the next Undo reaches the step under it.
- **REQ-UNDO-011** — When an item of a step cannot be undone (the item
  has moved since, the name is taken, the trashed item is no longer in
  the Trash, the Trash is unavailable or refuses the item), undo shall
  report that item, shall carry on with the rest
  of the step, and — when at least one item of the pass was reversed —
  shall keep the step in the history keeping **all** of its records, the
  reversed ones marked, so that Undo can be pressed again and finishes
  the step whole — the pattern of
  `MultiRenameWindow::undo()` (`src/tools/MultiRenameWindow.cpp:879-933`);
  a partial undo shall create no redo entry; and when a pass reverses
  nothing (every remaining item fails for good), undo shall say so with
  the reports and drop the step from the history, no redo entry, so that
  the next Undo reaches the step under it.
- **REQ-UNDO-012** — When Undo or Redo is triggered, the reversal shall
  run as an operation on the worker thread through `OperationRunner`,
  with its progress window and its Stop, what is done shall stay done
  when it is stopped, and both panes shall refresh when it is over; the
  reversal shall overwrite nothing: an item whose way back is taken shall
  fail for that item alone.
- **REQ-UNDO-013** — When a step has been undone, Redo shall re-apply
  **every record** of it from the records (trash the restored item
  again, move an undone copy back from the Trash path its record
  carries — never a re-copy from the source, which may be long gone —
  move, rename, create again) and clear the records' marks, so that a
  step finished by a retry is re-applied whole, not truncated; when a
  new step is pushed by a new operation, the redo shall be cleared; a
  redo that cannot finish an item shall behave as Undo does in
  REQ-UNDO-011 — kept on the redo side for a retry when at least one
  item was re-applied, dropped with the reports when a pass re-applies
  nothing.
- **REQ-UNDO-014** — When undo or redo would remove an item that
  `FileOps::isProtected` protects (`src/ops/FileOps.cpp:986-1007`), that
  item shall fail with the engine's own words, and nothing protected shall
  be removed.
- **REQ-UNDO-015** — The window shall offer Undo and Redo at the top of
  the Edit menu (`src/app/MainWindow.cpp:562-569`), with
  `QKeySequence::Undo` and `QKeySequence::Redo`, menu text that names the
  step when there is one ("Undo Move", "Redo Copy"), each disabled while
  its side of the history is empty, both with `QAction::NoRole`, and both
  with the `Qt::WidgetWithChildrenShortcut` context on the two panes' file
  lists, as the Cut and Paste actions have.
- **REQ-UNDO-016** — While the keyboard is in the viewer or the editor,
  `Cmd+Z` / `Ctrl+Z` shall undo the text and shall undo no file
  operation: the viewer and editor windows keep their own text undo.
- **REQ-UNDO-017** — When the multi-rename tool renames a batch, the
  window shall push the batch into the same history as one step of
  renamed records; its Undo button shall undo through the journal, and
  shall be enabled only while the newest step of the history is a batch
  rename, so that it can never undo a step of another kind; and the
  window shall keep no second list of its own — what can be given back is
  held by the journal alone, so a batch outlives the window.
- **REQ-UNDO-018** — When an operation is one the history does not hold,
  nothing shall be recorded and nothing shall be undoable: delete for
  good (whose question already says "This can't be undone.",
  `src/panels/PaneWidget.cpp:1153`), an editor save, a new file, a
  removal in the Duplicates window, and an overwritten checksum file.

## §D Constraints

- **The run starts from `main` at the HEAD the plan records** (`320b4c5`
  or later), which carries both dependencies, merged: SPEC-OPS-001
  (merge `9f479c0`) and SPEC-CLASH-001 (merge `afbe4ec`). If `main` has
  moved on, the plan's §0.1 table is re-read before the first edit.
- The journal records; it never asks. An undo and a redo run without a
  question dialog: a taken way is a failed item, not a prompt.
- The recorder is called on the thread the engine runs on (the worker's,
  for the bulk operations) and buffers into the job's own recorder object;
  it takes neither `m_mutex` nor `m_holdMutex` (SPEC-OPS-001's `@MX:WARN`
  at `src/ops/OperationRunner.cpp:317` stands).
- The existing error contract stands: an empty error still means the user
  stopped it (`src/ops/FileOps.h:75-76`); undo and redo report per-item
  failures through the journal, not by failing the whole job.
- `createKeyRow()` (`src/app/MainWindow.cpp:619-651`), the tool bar row
  (`:502-525`) and the context menu list (`:493-496`) are not changed; no
  button is added to any pane.
- The trash tests keep the `RC_TEST_TRASH=1` convention
  (`tests/fileops.cpp:464-466`); every test that touches the real Trash
  — and, since D5, every test that undoes a real copy — skips without
  it.
- Qt 6.5 minimum: `QFile::moveToTrash` with `pathInTrash` and
  `supportsMoveToTrash` are in Qt 6.5 (`CMakeLists.txt:17`).
- CTest times out at 60 s per test (`CMakeLists.txt:142`); the suite runs
  offscreen (`:151`).

## §E Non-Functional Requirements

- No new thread: the journal's records are appended on the threads the
  operations already run on, and undo and redo run on the runner's
  existing worker thread.
- The journal holds paths only — no file contents, no file handles; ten
  steps of path strings.
- The undo of a step does no more file-system work than the step's records
  name: one reversal per record, no re-measuring, no directory walks
  beyond what a copied-back move needs.
- The records cross from the worker to the GUI thread once per job, with
  the job's result; no polling.

## §F Acceptance Criteria (summary)

Detailed Given-When-Then scenarios: `acceptance.md`. Expected totals are
written as "before + N new" against before-counts the run records first;
nobody has run the suite for this SPEC in the plan phase.

| AC | Requirement | Test | Status |
|---|---|---|---|
| AC-001 | REQ-UNDO-001, REQ-UNDO-002 | `test_undojournal` `stepsAreKeptInTheOrderTheyArePushedAndTrimmedAtTen` | met; re-run on `main` 2026-12-12 |
| AC-002 | REQ-UNDO-002 | `test_operationrunner` `aStepStopsWhereAComposedJobStops` | met; re-run on `main` 2026-12-12 |
| AC-003 | REQ-UNDO-003, REQ-UNDO-004 | `test_fileops` `theRecorderSeesEveryItemAndTheNameActuallyWritten` | met; re-run on `main` 2026-12-12 |
| AC-004 | REQ-UNDO-004, REQ-UNDO-005 | `test_undojournal` `aTrashedRecordIsRestoredByNameAndContent` (fake trash folder) | met; re-run on `main` 2026-12-12 |
| AC-005 | REQ-UNDO-005 | `test_fileops` `undoOfATrashPutsTheFilesBack` (`RC_TEST_TRASH=1`) | met on 2026-12-05 with `RC_TEST_TRASH=1`; not run since |
| AC-006 | REQ-UNDO-006 | `test_fileops` `undoOfACopySendsTheCopiesToTheTrashAndNothingElse` (`RC_TEST_TRASH=1`) | met on 2026-12-05 with `RC_TEST_TRASH=1`; not run since |
| AC-007 | REQ-UNDO-006 | `test_fileops` `undoOfACopiedFolderSendsOnlyWhatTheCopyMadeToTheTrash` (`RC_TEST_TRASH=1`) | met on 2026-12-05 with `RC_TEST_TRASH=1`; not run since |
| AC-008 | REQ-UNDO-007 | `test_undojournal` `aMovedRecordGoesBackAsAMove` | met; re-run on `main` 2026-12-12 |
| AC-009 | REQ-UNDO-007 | `test_fileops` `aCrossVolumeMoveRecordsOneMovedRecord` | met; re-run on `main` 2026-12-12 |
| AC-010 | REQ-UNDO-008 | `test_panewidget` `undoOfARenameGivesTheNameBack` | met; re-run on `main` 2026-12-12 |
| AC-011 | REQ-UNDO-008 | `test_panewidget` `undoOfANewFolderRemovesItWhileItIsEmpty` | met; re-run on `main` 2026-12-12 |
| AC-012 | REQ-UNDO-009 | `test_fileops` `aReplacedFileIsBackAfterOneUndoPress` (`RC_TEST_TRASH=1`) | met on 2026-12-05 with `RC_TEST_TRASH=1`; not run since |
| AC-013 | REQ-UNDO-009 | `test_fileops` `aReplacedFolderIsBackAfterOneUndoPress` (`RC_TEST_TRASH=1`) | met on 2026-12-05 with `RC_TEST_TRASH=1`; not run since |
| AC-014 | REQ-UNDO-010 | `test_undojournal` `aMarkedStepIsSkippedAndSaidSo` | met; re-run on `main` 2026-12-12 |
| AC-015 | REQ-UNDO-011 | `test_undojournal` `anItemThatCannotBeUndoneIsReportedAndTheStepCanBeRetried`, `aPartialUndoThenRedoReappliesBothRecords` and `aStepThatReversesNothingIsDropped` | met; re-run on `main` 2026-12-12 |
| AC-016 | REQ-UNDO-012 | `test_mainwindow` `undoRunsAsAnOperationAndRefreshesBothPanes` (a move step) | met; re-run on `main` 2026-12-12 |
| AC-017 | REQ-UNDO-012 | `test_undojournal` `undoNeverOverwrites` (fake trash folder) | met; re-run on `main` 2026-12-12 |
| AC-018 | REQ-UNDO-013 | `test_mainwindow` `redoAppliesTheStepAgainAndANewStepClearsIt` (a move step) | met; re-run on `main` 2026-12-12 |
| AC-019 | REQ-UNDO-014 | `test_undojournal` `nothingProtectedIsRemoved` | met; re-run on `main` 2026-12-12 |
| AC-020 | REQ-UNDO-015 | `test_mainwindow` `theEditMenuOpensWithUndoAndRedo` | met; re-run on `main` 2026-12-12 |
| AC-021 | REQ-UNDO-015 | `test_mainwindow` `undoAndRedoNameTheStepAndFollowTheHistory` | met; re-run on `main` 2026-12-12 |
| AC-022 | REQ-UNDO-015, REQ-UNDO-016 | `test_mainwindow` `theEditorKeepsItsOwnUndo` | met; re-run on `main` 2026-12-12 |
| AC-023 | REQ-UNDO-017 | `test_multirename` `aBatchGoesIntoTheJournalUndoesThroughItAndOutlivesItsWindow` | met; re-run on `main` 2026-12-12 |
| AC-024 | REQ-UNDO-018 | `test_mainwindow` `deleteForGoodLeavesNoStep` (a move step) | met; re-run on `main` 2026-12-12 |

## §G Out of Scope

### Out of Scope — not recorded, not undoable
- Delete for good: it stays final; the history simply does not hold it.
- New file (the roadmap brief does not list it; it is a near-empty file
  `makeFile` makes — undoing it has no content to lose, but it stays out
  of this SPEC's history with the other non-recorded writes).
- The Duplicates window's removals, the checksum-file overwrite, the
  editor's save: each keeps its own warning or dialog; none is recorded.

### Out of Scope — persistence and scale
- A history that survives a restart, a saved journal, a "reopen closed
  step" list.
- More than 10 steps, a configurable depth, a history window that lists
  the steps.

### Out of Scope — undo of things this SPEC does not touch
- Undo inside the viewer/editor beyond what `QPlainTextEdit` already does.
- Undo of a change another program made, of a sync (no sync exists), of a
  search result, of a tab or a pane action.
- Finder's own "Put Back" integration (reading the Trash's `.DS_Store`
  put-back records): the restore here moves the file back itself.

### Out of Scope — related code
- The function-key row, the tool bar row, the context menu list, the
  progress window's shape (SPEC-OPS-001's), the clash answers
  (SPEC-CLASH-001's), `README.md` (the sync phase updates it).

## §H References

- `research.md` — evidence with file:line, the `pathInTrash` correction,
  the merged dependencies, hazards.
- `plan.md` — decisions, the data model, where the recorder is called,
  milestones, the re-check table, hazards.
- `acceptance.md` — scenarios, quality gate, definition of done.
- `spec-compact.md` — the same SPEC, short.
- `SPEC-OPS-001` — pause/resume; the second mutex group the recorder must
  not touch.
- `SPEC-CLASH-001` — the clash answers; the rewritten engine targets this
  SPEC records instead of the asked-for paths.
- `.moai/plans/roadmap.md:177-184` — the UNDO-001 brief.
