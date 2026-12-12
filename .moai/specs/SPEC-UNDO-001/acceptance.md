# SPEC-UNDO-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Draft of 2026-12-05; run on 2026-12-05 and re-run without
the Trash tests on 2026-12-12. §E records where the run differs from this
draft.

All commands run from the repository root (the branch of `plan.md` §L).
The scope check for this SPEC:

`git diff --name-only -- src tests CMakeLists.txt`

All tests run on the offscreen platform. Tests that touch the real Trash
run only with `RC_TEST_TRASH=1` (`tests/fileops.cpp:453-455` convention,
kept) — and since D5, undoing a real copy is a Trash operation, so the
copy-undo tests are gated too; the totals are stated with and without
the variable. There are no
before-counts yet: the run records the real figures of `test_undojournal`,
`test_fileops`, `test_operationrunner`, `test_panewidget`,
`test_multirename` and `test_mainwindow` in `progress.md` §E.2 before the
first edit, and every total below is judged as "before + N new"
(`plan.md` §F).

"Undo runs" below means: the app-level undo command is triggered as the
user triggers it (the action's `trigger()`), and the job is awaited with
`QTRY_COMPARE_WITH_TIMEOUT` on the runner's `finished`, as
`tests/operationrunner.cpp` waits today.

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `tests/undojournal.cpp` `stepsAreKeptInTheOrderTheyArePushedAndTrimmedAtTen`: a fresh journal, 13 one-record steps "S1".."S13" pushed (the stack holds "S4".."S13") | a 14th step "S14" is pushed; the stacks are read; then, in its own scenario: the newest step is undone and a new step is pushed | the push trimmed "S4", so the history holds exactly 10 steps, "S5".."S14", and `undoText()` names "S14"; in the second scenario the push cleared the redo (`canRedo()` false), and the stack was not trimmed because the undo had left it nine steps (as written for the run: the first draft's numbers were not reachable) | REQ-UNDO-001, REQ-UNDO-002 |
| AC-002 | `test_operationrunner.cpp` `aStepStopsWhereAComposedJobStops`: a composed job through the runner's `run(title, work, done)` — its work wraps the Bridge's progress in a counting stopper and copies many files into an empty target | the job runs to its stop; the pushed step is read | the step holds exactly the records of the finished items — one Copied record per file written, and nothing for the rest (what the undo of such a partial step does is AC-015's and AC-006's business) | REQ-UNDO-002 |
| AC-003 | `test_fileops.cpp` `theRecorderSeesEveryItemAndTheNameActuallyWritten`: a copy of two files, the second clashing at the target, a scripted prompt answering Keep both for it (the merged SPEC-CLASH-001 answer) | the copy runs with a journal recorder attached | the recorder holds two Copied records in order; the second's `to` is `report 2.pdf` under the target folder — the name actually written, not the asked-for `report.pdf`; the first's `to` is the plain name | REQ-UNDO-003, REQ-UNDO-004 |
| AC-004 | `test_undojournal.cpp` `aTrashedRecordIsRestoredByNameAndContent`: a step holding `Trashed(a/one.txt, trash/x)` where `trash` is an ordinary folder the test moved the file into | undo runs | `a/one.txt` exists again with its original bytes; `trash/x` is gone | REQ-UNDO-004, REQ-UNDO-005 |
| AC-005 | `test_fileops.cpp` `undoOfATrashPutsTheFilesBack` (skipped without `RC_TEST_TRASH=1`): a source folder with a file and a subfolder, trashed through `FileOps::trash` with the recorder attached | the step is undone | the file and the subfolder are back at their original paths with their contents; they are no longer in the Trash; the journal's redo holds the step | REQ-UNDO-005 |
| AC-006 | `undoOfACopySendsTheCopiesToTheTrashAndNothingElse` (skipped without `RC_TEST_TRASH=1`: undoing a copy is a Trash operation, D5): a copy of two files into a target that also holds an older file of its own | undo runs | both copies are in the Trash (each record holds where it went); nothing was deleted; the older file and the target folder are untouched; the sources are still there | REQ-UNDO-006 |
| AC-007 | `undoOfACopiedFolderSendsOnlyWhatTheCopyMadeToTheTrash` (skipped without `RC_TEST_TRASH=1`): a folder copied into an empty target; then, fresh, a folder copied onto a folder of the same name holding one file, that file answered Overwrite | each undo runs | the whole copied tree is in the Trash, the folder shells removed while empty, and nothing else changed in the empty target; in the merge case the overwritten file is back (restored from the Trash), the added entries are in the Trash, and the folder itself and the other original contents are still there | REQ-UNDO-006 |
| AC-008 | `test_undojournal.cpp` `aMovedRecordGoesBackAsAMove`: a step holding `Moved(a/one.txt, b/one.txt)` with the file at `b` | undo runs; then again with `b/one.txt`'s name taken by another file | the file is back at `a` with its bytes and gone from `b`; in the taken case the item is reported, nothing moved | REQ-UNDO-007 |
| AC-009 | `test_fileops.cpp` `aCrossVolumeMoveRecordsOneMovedRecord`: a move with `MoveOptions{renameOnSameVolume=false}` (the copy + delete path of `src/ops/FileOps.cpp:680-687`, forced on one volume) | the move runs; the recorder's step is read; undo runs | the step holds exactly one Moved record per moved entry — no Created and no Copied beside it, though the engine ran `copyEntry` (the `m_moving` guard); the file is back at the source with its bytes; it is gone from the target | REQ-UNDO-007 |
| AC-010 | `test_panewidget.cpp` `undoOfARenameGivesTheNameBack`: a pane, the rename dialog scripted to a new name | the rename runs; the test drives the journal directly — `stepForUndo()`, the executor, `commitUndo()` — because a pane test has no `MainWindow` (the app-level path is AC-016's) | the name is back on disk and in the listing; the journal's step was the rename's; redo puts the new name back | REQ-UNDO-008 |
| AC-011 | `undoOfANewFolderRemovesItWhileItIsEmpty`: a new folder made through the pane; then, fresh, a new folder into which a file is written before the undo | each undo runs, driven directly as in AC-010 | the empty folder is gone; the folder with a file inside stays and the item is reported through `told` | REQ-UNDO-008 |
| AC-012 | `aReplacedFileIsBackAfterOneUndoPress` (skipped without `RC_TEST_TRASH=1`): a copy onto `report.pdf` at the target, answered Overwrite | the copy runs, then **one** undo press | during the step the old file was moved to the Trash, not destroyed (the Trashed record says where); after that single press the old bytes are at `report.pdf` and the replacement is in the Trash — no second press needed (finding 1) | REQ-UNDO-009 |
| AC-013 | `aReplacedFolderIsBackAfterOneUndoPress` (skipped without `RC_TEST_TRASH=1`): a folder copied onto a folder of the same name, the merged folder question answered Replace (SPEC-CLASH-001) | the copy runs, then **one** undo press | the old folder and every file that was in it are back; the replacement tree is in the Trash — one press, no second (finding 1) | REQ-UNDO-009 |
| AC-014 | `test_undojournal.cpp` `aMarkedStepIsSkippedAndSaidSo`: a history of two steps, the newest carrying a `NotUndoable` record | `undoText()` is read; undo runs; undo runs again | the first undo changes nothing on disk, says the step cannot be undone and why, and takes the step off the history with no redo entry; the second undo reaches the step under it and undoes it | REQ-UNDO-010 |
| AC-015 | `anItemThatCannotBeUndoneIsReportedAndTheStepCanBeRetried`, `aPartialUndoThenRedoReappliesBothRecords` and `aStepThatReversesNothingIsDropped`, all in `test_undojournal.cpp`: a step of two records, the first's way blocked — in variants: its target name taken; the trashed item deleted from its trash path; the Trash refusing the item (D5); and the half-undone copy step, whose first record is marked undone (its `c` holds the fake trash path) and whose remaining records are `Created` | undo runs; the obstacle is cleared; undo runs again — every pass marks the records it reversed and the step keeps all of them; then the third function: a step whose every remaining item fails (the gone-trash variant, nothing else in it) | each first undo: the blocked item is reported, the rest is reversed and marked, the step keeps BOTH records, `canRedo()` stays false; in the mix variant the retry skips the marked record and handles the rest from the records alone; the second undo marks the last record and moves the whole step to redo — and Redo then re-applies **both** records and clears both marks, so no truncated step is ever re-applied (audit-2 finding 1). The all-failing step: the reports are told, the step is dropped from the history with no redo entry, and the next undo reaches the step under it (D8) | REQ-UNDO-011 |
| AC-016 | `test_mainwindow.cpp` `undoRunsAsAnOperationAndRefreshesBothPanes`: a window, a move of a file into the other pane's folder (a move's undo is a rename, so this stays ungated; undoing a real copy is AC-006's gated business) | undo is triggered; the runner's `finished` is spied | the spy counted a job; both panes' listings show the state before the move; the job ran with the progress machinery (the same code path as any operation, with Stop) | REQ-UNDO-012 |
| AC-017 | `test_undojournal.cpp` `undoNeverOverwrites`: a `Trashed` record whose original path is taken by a newer file (fake trash folder, the record hand-made) | undo runs | the item is reported as failed; the newer file at the original path keeps its bytes; nothing was overwritten; the step keeps the record for a retry | REQ-UNDO-012 |
| AC-018 | `test_mainwindow.cpp` `redoAppliesTheStepAgainAndANewStepClearsIt`: a move, undone (ungated, as AC-016) | redo runs; then a second move is made | the file is back at the target and gone from the source; after the second operation Redo is disabled (`canRedo()` false) | REQ-UNDO-013 |
| AC-019 | `test_undojournal.cpp` `nothingProtectedIsRemoved`: a step holding a `Created` record at a fake home folder | undo runs | the item fails with the engine's own words ("never deleted"); nothing at the fake home was removed | REQ-UNDO-014 |
| AC-020 | `theEditMenuOpensWithUndoAndRedo`: a window | the Edit menu's actions are read; the two actions' keys, roles and shortcut contexts are read | the menu holds 10 items: `actions().undo`, `actions().redo`, a separator (index 2), the clipboard three at `mid(3, 3)` (the pointers compared), a second separator (index 6), the three text copies at `mid(7, 3)`; the keys are `QKeySequence::Undo` / `QKeySequence::Redo`; both have `QAction::NoRole`; both are actions of both panes' file lists with `Qt::WidgetWithChildrenShortcut` | REQ-UNDO-015 |
| AC-021 | `undoAndRedoNameTheStepAndFollowTheHistory`: a window with an empty history | the actions are read; a move runs; they are read again; undo runs; again (a move step, ungated as AC-016) | empty: both disabled, texts "Undo" and "Redo"; after the move: Undo enabled with text containing the step's operation word ("Move"), Redo disabled; after the undo: Redo enabled and named, Undo disabled | REQ-UNDO-015 |
| AC-022 | `theEditorKeepsItsOwnUndo`: an editor open on a file (F4, `ViewerWindow::editor()`, `src/viewer/ViewerWindow.h:26`) | text is typed; `pressSequence(w, "Ctrl+Z")` is pressed in the editor; the journal and the runner are inspected | the text undo happened (the typed characters are gone from the document); no operation ran; the journal holds no step and `canUndo()` is unchanged | REQ-UNDO-015, REQ-UNDO-016 |
| AC-023 | `test_multirename.cpp` `aBatchGoesIntoTheJournalUndoesThroughItAndOutlivesItsWindow`: a window opened on files, two batches renamed one after the other; then a copy pushed by the pane while the window stands open (the flip is live: the window follows `UndoJournal::changed()`) | the window's Undo button is clicked (it undoes the second batch through the journal); the button's enabled state is read with the copy step newest and again with a fresh batch step newest — it flips by itself, without the window being touched; then the window is closed and the app-level undo runs | the first undo gives the second batch's names back and the window kept no list of its own; with the copy step newest the button disabled itself (`topStepIsBatchRename()` false), with the batch step newest it enabled itself again; the app-level undo, with the window gone, still gives the first batch's names back | REQ-UNDO-017 |
| AC-024 | `test_mainwindow.cpp` `deleteForGoodLeavesNoStep`: one file moved, another erased for good (a move step, so this stays ungated) | the history is read; undo runs | the history holds one step (the move); the undo moves the file back; the erased file stays gone and no record of it exists | REQ-UNDO-018 |

## §D.1 Edge Cases

- **AC-015** carries the blocked-undo variants in one function (taken
  name, gone trash item, the Trash refusing the item — D5's cause — and
  the half-undone copy step): the pattern under test is one — check,
  report, continue, keep the step — and the mix variant shows the retry
  reading what is left from the records alone (`c` filled = already in
  the Trash, skipped; `c` empty = still to send). The second function,
  `aStepThatReversesNothingIsDropped`, pins D8's escape: a pass that
  reverses nothing drops the step, so the history cannot jam forever
  behind a step whose items are gone for good.
- **AC-007**'s merge case is the deepest interaction in the SPEC: the
  step holds a Trashed record (the overwritten file) and several Copied
  and Created records written onto or inside the overwritten path; the
  walk pairs them by recorded paths — the replacement's records are
  reversed first, then the restore — so that **one press** brings the
  old file back (finding 1). It is the test that fails if anyone
  "simplifies" the walk back to a plain reverse (which needs two
  presses) or drops the pairing (which fails the restore on the first
  press).
- **AC-017** changed shape with D5: the never-overwrite rule governs the
  way back, not the way to the Trash (a copy the user has since edited
  rides to the Trash with its newer bytes — that is the point of D5).
  What is pinned here is the restore that refuses a taken path; it is
  shown with a fake trash folder, so it stays ungated.
- **AC-023** pins three facts in one slot on purpose: the window's button
  goes through the journal (its own `m_batches` is gone), the button is
  enabled only while a batch step is newest (D7), and a batch
  outlives the window (the journal holds it).
- **AC-012** is where the `pathInTrash` probe (M0) shows: if the
  environment does not fill it, the test is skipped by the same
  `RC_TEST_TRASH` gate plus a recorded probe note, and REQ-UNDO-010's
  marking machinery is what the fileops assertions fall back to.
- **AC-016, AC-018 and AC-024** use a move step on purpose: a move's
  undo and redo are renames, so the operation machinery, the redo
  clearing and the no-record-for-erase rule are shown without the real
  Trash. Undoing a real copy is AC-006's and AC-007's gated business.
- **AC-021**'s texts: the exact wording of the operation word ("Undo
  Copy", "Undo Move", "Undo Trash", "Undo Rename", "Undo New folder",
  "Undo Batch rename") is asserted as `startsWith("Undo")` plus
  containing the step title, not byte-for-byte, so the sync phase can
  polish wording without touching the test.

## §D.2 Severity

- AC-005, AC-012, AC-013, AC-017, AC-019: Critical (restores of things
  the user thinks are destroyed; "never overwrites" and "never removes
  anything protected" are the rules that keep undo from destroying
  work).
- AC-002, AC-003, AC-006, AC-007, AC-008, AC-009, AC-014, AC-015,
  AC-016, AC-018, AC-023, AC-024: High.
- AC-001, AC-004, AC-010, AC-011, AC-020, AC-021, AC-022: Medium.

## §D.3 Traceability

- REQ-UNDO-001: AC-001.
- REQ-UNDO-002: AC-001, AC-002.
- REQ-UNDO-003: AC-003.
- REQ-UNDO-004: AC-003, AC-004, AC-005.
- REQ-UNDO-005: AC-004, AC-005.
- REQ-UNDO-006: AC-006, AC-007.
- REQ-UNDO-007: AC-008, AC-009.
- REQ-UNDO-008: AC-010, AC-011.
- REQ-UNDO-009: AC-012, AC-013.
- REQ-UNDO-010: AC-014.
- REQ-UNDO-011: AC-015.
- REQ-UNDO-012: AC-016, AC-017.
- REQ-UNDO-013: AC-018.
- REQ-UNDO-014: AC-019.
- REQ-UNDO-015: AC-020, AC-021, AC-022.
- REQ-UNDO-016: AC-022.
- REQ-UNDO-017: AC-023.
- REQ-UNDO-018: AC-024.

## §D.4 Indirect Verification

- **The Trash-unavailable branch of REQ-UNDO-010** (the
  `supportsMoveToTrash()` false case and a failing trash move inside
  `clearTarget`) has no offscreen test: the offscreen macOS platform
  supports the Trash, and the failure cannot be injected through the
  public API. The journal-side behaviour (a marked step is skipped and
  said so, AC-014) is tested directly; the engine-side branch is
  compile-checked by every build and verified by inspection in the run,
  which says so in `progress.md` §E.2. The same holds for the undo-side
  Trash refusal of a copied record (D5): the item-fails-and-is-reported
  behaviour is AC-015's variant at the journal level; the
  `moveToTrash` failure itself is the platform's, covered by the same
  inspection.
- **Windows**: unprobed in the plan phase (`research.md` §11); every
  Windows-side claim in this SPEC is a documentation fact. The first
  Windows build probes before it is trusted; nothing in the suite
  asserts Windows behaviour.
- **Stop during an undo job** (the progress window's Stop on a reversal)
  is covered by AC-002's shape at the journal level (a partial step) and
  by the runner's existing stop tests; no separate GUI test presses Stop
  inside an undo — the machinery is the runner's, already tested.
- **The reports' wording** (what `tell` says for a failed item) is
  asserted only as non-empty and mentioning the path; the words are the
  run's to polish.

## §D.5 Quality Gate

- Build: `cmake --build build`, exit 0. No lint/format toolchain exists
  in this repository.
- Before-counts: recorded in `progress.md` §E.2 before the first edit;
  every expected total is "before + N new" (`plan.md` §F).
- Test: `test_undojournal` 9, `test_fileops` before + 7,
  `test_operationrunner` before + 1, `test_panewidget` before + 2,
  `test_multirename` before + 1, `test_mainwindow` before + 6 — each
  `0 failed`, skips only where `RC_TEST_TRASH` is unset.
- Suite: `cmake --build build && RC_TEST_TRASH=1 ctest --test-dir build
  --output-on-failure --timeout 120` reports `100% tests passed, 0
  tests failed out of 18` (the list at `CMakeLists.txt:145-146` grows
  from 17 names to 18).
- Scope: `git diff --name-only -- src tests CMakeLists.txt` lists only
  `plan.md` §J's files. The `m_mutex` / `m_holdMutex` groups of
  `OperationRunner.h` keep their members and take no journal call (the
  OPS-001 and CLASH-001 merge shapes stand).

## §D.6 Definition of Done

- [ ] The probe of M0 run and its output recorded (`progress.md` §E.2)
      before any code that reads `pathInTrash`.
- [ ] The real before-counts of the six binaries recorded in
      `progress.md` §E.2 before the first edit.
- [ ] AC-001..AC-024 hold with recorded evidence in `progress.md` §E.2
      (the `RC_TEST_TRASH` tests report `QSKIP` without the variable and
      run with it; the skips are stated with their totals).
- [ ] Expected totals hold (§D.5), the suite gate holds out of 18.
- [ ] The scope check of §D.5 holds.
- [ ] Post-implementation review delivered (potential issues, suggested
      tests, limitations), including the Windows probe note.
- [ ] The sync phase updates `README.md` (the Edit menu, undo and redo
      in the keys table, the test count) and `.moai/project/product.md`.

## §E Where the run differs from the plan

Recorded 2026-12-12 from the implementers' reports and the merged code.

- The Undo and Redo actions are plain `QAction`s, not made with the
  window's `make` helper, which requires an icon. The icon set has no
  undo or redo glyph, so the two menu items show text only (AC-020).
- The suite had 18 programs before this SPEC's, not 17 as the plan
  counted, and has more since (25 on 2026-12-12). The gate is "0 failed
  out of N", with N read from CTest.
- AC-001: the numbers of the redo-clearing scenario as in the row above.
- AC-010 and AC-011: the pane tests drive the journal directly and read
  the failure report from the journal's result, not through a dialog,
  because a pane test has no main window.
- A job given to `OperationRunner::run` pushes a step when its work
  records, with the kind `Other` (AC-002 needs it). Undo and redo push
  nothing because their work never records.
- macOS tells apart equal names in the Trash with a time suffix
  (`f1.txt 21-16-05-829.txt`), not only with " 2". The restore uses the
  recorded path, so it does not matter; a test assertion checks content.
- Six existing multi-rename tests drive the shared history now, because
  the window's own undo list is gone. One assertion changed with D8: a
  step whose one item fails is dropped, where it used to be kept.
- Under `RC_TEST_TRASH=1`: AC-005, AC-006, AC-007, AC-012 and AC-013. They
  passed on 2026-12-05 and were not run again on 2026-12-12.
