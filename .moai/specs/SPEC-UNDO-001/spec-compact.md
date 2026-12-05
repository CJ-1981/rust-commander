# SPEC-UNDO-001 (compact)

Full text: `spec.md`, `plan.md`, `acceptance.md`, `research.md`.

## Requirements

- REQ-UNDO-001 — One undo history for both panes and the multi-rename
  tool, wholly in memory; nothing on disk; dropped at quit.
- REQ-UNDO-002 — One step per operation, a record per completed item
  appended as it is done (a stopped or paused job keeps what was done);
  at most 10 steps, oldest dropped first.
- REQ-UNDO-003 — Records are trashed (original, path in Trash), copied
  (from, to, and the Trash path once the undo has moved it there),
  moved (from, to), renamed (path, old, new), created (path),
  or a not-undoable marker; the path recorded is the one actually
  written (Keep both / Rename rewrite it).
- REQ-UNDO-004 — `FileOps` reports each item as it is done through an
  optional recorder beside `Progress` and `OverwritePrompt`, null by
  default; a trashed item is reported with `moveToTrash`'s
  `pathInTrash`.
- REQ-UNDO-005 — Undo of a trashed record moves the item from its trash
  path back to its original path.
- REQ-UNDO-006 — Undo of a copied record moves what the copy wrote to
  the Trash and records where it went — never deletes it; when the
  Trash refuses, the item fails and the file stays. A copied folder is
  recorded as the folder created plus its entries, so a merge leaves
  everything that was there before; the created folders are removed
  outright while still empty.
- REQ-UNDO-007 — A move is one moved record per entry, however carried
  out; undo of a moved record moves back — creating missing source
  folders, so a merged move's emptied shell comes back with its files —
  rename or copy-across-volumes alike, the destination copy removed only
  after the way back is verified.
- REQ-UNDO-008 — Undo of the pane's rename gives the old name back; of a
  new folder, removes it while empty (fails when something is inside).
- REQ-UNDO-009 — A replaced file or folder goes to the Trash before the
  remove, recorded; one undo press brings the old target back, the
  replacement Trash-homed first, so no moment leaves the old destroyed
  while the replacement is gone for good.
- REQ-UNDO-010 — Trash unavailable or failed: remove as before and mark
  the step not undoable; a marked step is skipped, not a block — Undo
  takes it off the history, says it cannot be undone and why, makes no
  redo entry, and the next Undo reaches the step under it.
- REQ-UNDO-011 — An item that cannot be undone (moved since, name taken,
  gone from the Trash, the Trash unavailable or refusing) is reported,
  the rest continues, the step keeps ALL its records with the reversed
  ones marked, so a retry skips the marks and finishes the step whole
  (the `MultiRenameWindow::undo()` pattern); a partial undo creates no
  redo entry; a pass that reverses nothing drops the step with the
  reports (D8).
- REQ-UNDO-012 — Undo and redo run on the worker thread through
  `OperationRunner` (progress, Stop, both panes refreshed) and overwrite
  nothing.
- REQ-UNDO-013 — Redo re-applies EVERY record of a step from its records
  and clears the marks — an undone copy moves back from its Trash path,
  never a re-copy from the source — so a step finished by a retry is
  re-applied whole; a new step clears the redo; a partial redo keeps the
  step on the redo side, a pass that re-applies nothing drops it with
  the reports (D8).
- REQ-UNDO-014 — Nothing `isProtected` holds is ever removed by undo or
  redo.
- REQ-UNDO-015 — Undo and Redo at the top of the Edit menu,
  `QKeySequence::Undo` / `Redo`, texts naming the step ("Undo Move"),
  disabled when their side is empty, `NoRole`,
  `WidgetWithChildrenShortcut` on the two file lists.
- REQ-UNDO-016 — In the viewer and the editor, the keys undo the text
  and undo no file.
- REQ-UNDO-017 — Each multi-rename batch is one step in the same
  history; the window's Undo button undoes through the journal and is
  enabled only while the newest step is a batch rename; the window keeps
  no list of its own, so a batch outlives the window.
- REQ-UNDO-018 — Delete for good (its warning stands), an editor save, a
  new file, a Duplicates-window removal, an overwritten checksum file:
  nothing is recorded.

## Acceptance criteria

Scope check: `git diff --name-only -- src tests CMakeLists.txt`. Tests
that touch the real Trash need `RC_TEST_TRASH=1`. Expected totals are
"before + N new" against counts the run records first (undojournal 9,
fileops +7, operationrunner +1, panewidget +2, multirename +1,
mainwindow +6).

- AC-001 (REQ-001, 002) `test_undojournal` `stepsAreKeptInTheOrderTheyArePushedAndTrimmedAtTen`.
- AC-002 (REQ-002) `test_operationrunner` `aStepStopsWhereAComposedJobStops`.
- AC-003 (REQ-003, 004) `test_fileops` `theRecorderSeesEveryItemAndTheNameActuallyWritten` (Keep both).
- AC-004 (REQ-004, 005) `test_undojournal` `aTrashedRecordIsRestoredByNameAndContent` (fake trash folder).
- AC-005 (REQ-005) `test_fileops` `undoOfATrashPutsTheFilesBack` (`RC_TEST_TRASH=1`).
- AC-006 (REQ-006) `test_fileops` `undoOfACopySendsTheCopiesToTheTrashAndNothingElse` (`RC_TEST_TRASH=1`; undoing a copy is a Trash operation, D5).
- AC-007 (REQ-006) `test_fileops` `undoOfACopiedFolderSendsOnlyWhatTheCopyMadeToTheTrash` (`RC_TEST_TRASH=1`; tree and merge case).
- AC-008 (REQ-007) `test_undojournal` `aMovedRecordGoesBackAsAMove` (taken name variant).
- AC-009 (REQ-007) `test_fileops` `aCrossVolumeMoveRecordsOneMovedRecord` (`renameOnSameVolume=false`; one record, then the restore).
- AC-010 (REQ-008) `test_panewidget` `undoOfARenameGivesTheNameBack` (the journal driven directly — no `MainWindow` in a pane test).
- AC-011 (REQ-008) `test_panewidget` `undoOfANewFolderRemovesItWhileItIsEmpty` (file-inside variant; driven directly).
- AC-012 (REQ-009) `test_fileops` `aReplacedFileIsBackAfterOneUndoPress` (`RC_TEST_TRASH=1`).
- AC-013 (REQ-009) `test_fileops` `aReplacedFolderIsBackAfterOneUndoPress` (`RC_TEST_TRASH=1`).
- AC-014 (REQ-010) `test_undojournal` `aMarkedStepIsSkippedAndSaidSo`.
- AC-015 (REQ-011) `test_undojournal` `anItemThatCannotBeUndoneIsReportedAndTheStepCanBeRetried` plus `aPartialUndoThenRedoReappliesBothRecords` plus `aStepThatReversesNothingIsDropped` (taken name; gone trash item; Trash refusing; the half-undone copy mix; the redo that re-applies both records after a retried partial undo; the D8 drop — fake trash throughout).
- AC-016 (REQ-012) `test_mainwindow` `undoRunsAsAnOperationAndRefreshesBothPanes` (a move step, ungated).
- AC-017 (REQ-012) `test_undojournal` `undoNeverOverwrites` (a Trashed record whose original path is taken; fake trash, ungated).
- AC-018 (REQ-013) `test_mainwindow` `redoAppliesTheStepAgainAndANewStepClearsIt` (a move step, ungated).
- AC-019 (REQ-014) `test_undojournal` `nothingProtectedIsRemoved`.
- AC-020 (REQ-015) `test_mainwindow` `theEditMenuOpensWithUndoAndRedo` (keys, `NoRole`, shortcut context).
- AC-021 (REQ-015) `test_mainwindow` `undoAndRedoNameTheStepAndFollowTheHistory`.
- AC-022 (REQ-015, 016) `test_mainwindow` `theEditorKeepsItsOwnUndo`.
- AC-023 (REQ-017) `test_multirename` `aBatchGoesIntoTheJournalUndoesThroughItAndOutlivesItsWindow` (button gated to batch steps).
- AC-024 (REQ-018) `test_mainwindow` `deleteForGoodLeavesNoStep` (a move step, ungated).

## Files to modify

- [ADD] `src/ops/UndoJournal.h`, `src/ops/UndoJournal.cpp`,
  `tests/undojournal.cpp`.
- [MODIFY] `src/ops/FileOps.{h,cpp}` — the `Recorder` interface, the
  per-item call sites, the Trash-first replace, the `trash()`
  `pathInTrash` fix.
- [MODIFY] `src/ops/OperationRunner.{h,cpp}` — the recorder through the
  job, the step sink, one public `run(title, work, done)`.
- [MODIFY] `src/app/MainWindow.{h,cpp}` — the journal, the two actions,
  the Edit menu, `undoLast`/`redoLast`.
- [MODIFY] `src/panels/PaneWidget.{h,cpp}` — recording of rename and
  new folder.
- [MODIFY] `src/tools/MultiRenameWindow.{h,cpp}` — the batch into the
  journal; `m_batches` and its `undo()` removed.
- [MODIFY] `CMakeLists.txt` (`:50-57`, `:145-146`); tests: `fileops`,
  `operationrunner`, `mainwindow`, `multirename`, `panewidget`.
- Not modified: `Dialogs.*`, `FileView.*`, `FileModel.*`, `viewer/*`,
  other tools, `resources/`, the key row, the tool bar row, the context
  menu list, `README.md` (sync phase).

## Exclusions (What NOT to Build)

- A persisted journal, more than 10 steps, a history window, per-item
  undo, "undo all".
- Undo of delete for good, an editor save, a new file, the Duplicates
  window's removals, a checksum overwrite; Finder "Put Back"
  integration.
- Any change to the clash answers (SPEC-CLASH-001's), the progress
  window's shape (SPEC-OPS-001's), `Dialogs`, `FileView`, `FileModel`,
  the viewer, `resources/`, the key row, the tool bar row, the context
  menu list.
