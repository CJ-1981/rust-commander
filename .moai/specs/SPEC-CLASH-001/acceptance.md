# SPEC-CLASH-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Written on 2026-12-05. Every criterion was run in the run phase; the
evidence is in `progress.md` §E.2 (AC-026 by review of the call site).

All commands run from the repository root (the worktree of plan.md §L).
The scope checks for this SPEC:

`git diff --name-only -- src tests`
`git diff --stat -- src/panels src/app/MainWindow.cpp src/app/MainWindow.h`

The second must be empty: PaneWidget, MainWindow and the menus are not
modified, so SPEC-PATH-001's action-list comparisons stay valid.

There are no before-counts yet: the run phase records the real figures
of `test_fileops`, `test_dialogs`, `test_operationrunner` and
`test_panewidget` in `progress.md` §E.2 before the first edit, and every
total below is judged as "before + N new" (plan.md §F).

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `tests/fileops.cpp` `keepBothWritesTheNextFreeName`: a copy with `report.pdf` clashing at the target, a scripted prompt | Keep both is answered; a second `report.pdf` from another source folder clashes and Keep both is answered again | the target holds the original, `report 2.pdf` and `report 3.pdf`; the original's bytes are unchanged; the job ends with an empty error; a third clash is still asked about (no "all" answer was set); the scripted prompt recorded one target path per ask | REQ-CLASH-002, REQ-CLASH-011, REQ-CLASH-016 |
| AC-002 | `keepBothPutsAFolderBesideAFileOfTheSameName`: source folder `photos`, a FILE named `photos` at the target | Keep both is answered | the target holds the file `photos` and the folder `photos 2` with the source's contents inside | REQ-CLASH-002, REQ-CLASH-011 |
| AC-003 | `keepBothNamesADotfileWhole`: a copy of a file named `.gitignore` clashing at the target | Keep both is answered | the new file is `.gitignore 2` (the name stays whole; no extension is invented) | REQ-CLASH-011 |
| AC-004 | `aCaseOnlyDifferenceCountsAsTaken`: `report.txt` at the target, the source named `REPORT.TXT` (skipped on a case-sensitive system, where there is no clash — `QSKIP`) | the copy runs | on a case-insensitive system the question comes up and Keep both writes `REPORT 2.TXT`; nothing is overwritten | REQ-CLASH-011 |
| AC-005 | `keepBothSkipsNumbersThatAreTaken`: `report.txt` and `report 2.txt` at the target | Keep both is answered | the new file is `report 3.txt` (the first free number wins); `report 2.txt` is untouched | REQ-CLASH-011 |
| AC-006 | `replaceAllStillOverwritesAfterItIsChosen`: two clashing files, script `[OverwriteAll]` | the copy runs | one ask total; both targets hold the sources' bytes; no second question was recorded | REQ-CLASH-002, REQ-CLASH-016 |
| AC-007 | `renameWritesTheTypedName`: a clashing copy, script `[{Rename, "moved.txt"}]` | the copy runs | the target holds the original and `moved.txt` with the source's bytes; no file under the clashing name | REQ-CLASH-003 |
| AC-008 | `test_dialogs.cpp` `aTakenNameIsAskedForAgain`: the real file question on a target whose folder holds the typed name (zero-timer finds the modal) | the name is typed and Return pressed; then Esc | after Return the box is still up (asked again); the dialog's answer to the caller is Cancel; the reason shown mentions the name being there | REQ-CLASH-004 |
| AC-009 | `anInvalidNameIsAskedForAgain`: the real file question | a name `isAllowedName` refuses (e.g. containing `/`) is typed and Return pressed; then Esc | after Return the box is still up and the reason shown is the validator's; the answer to the caller is Cancel | REQ-CLASH-004 |
| AC-010 | `aCancelAfterARenameWritesNothing`: a clashing copy, script `[{Rename, <taken>}, Cancel]` | the copy runs | two asks recorded; the error is empty (the user stopped it); the target folder is exactly as before; nothing existing was touched | REQ-CLASH-004 |
| AC-011 | `theEngineReasksWhenTheNameIsTakenInBetween`: script `[{Rename, <taken>}, {Rename, "free.txt"}]` | the copy runs | two asks; the file is written as `free.txt`; empty error | REQ-CLASH-005 |
| AC-012 | `theEngineFailsAfterThreeReasks`: script four times `{Rename, <taken>}` | the copy runs | four asks recorded; the copy returns false with a non-empty error; the target folder is exactly as before | REQ-CLASH-005 |
| AC-013 | `mergeOnCopyIsAskedOnceAndMerges`: two source folders each clashing at the target, each holding a fresh file and a file that exists there too | the folder question is answered Merge for both | two folder asks recorded (one per folder, none per sub-folder); each fresh file is copied in; each existing file was asked about by the file question and lands per its answer; empty error | REQ-CLASH-006, REQ-CLASH-007 |
| AC-014 | `mergeOnMoveLeavesSkippedFilesBehind`: a clashing move whose inner file is answered Skip | the move runs | the skipped file is on both sides (its source copy and its destination copy, both unchanged); the source folder is still there with the skipped file inside — on a move the source folder is gone only when nothing in it was skipped, because the bare `fs::remove(from)` (`src/ops/FileOps.cpp:487`) fails silently on the non-emptied folder, exactly what `tests/fileops.cpp:320-325` pins today; empty error | REQ-CLASH-006, REQ-CLASH-007 |
| AC-015 | `replaceOnCopyRemovesTheDestinationFirst`: a clashing folder with a marker file inside at the target | Replace is answered | the marker is gone; the destination holds the source's contents; the source folder is still in place | REQ-CLASH-006, REQ-CLASH-008 |
| AC-016 | `replaceOnMoveMovesTheFolderInWhole`: a clashing move | Replace is answered | the destination holds the source's contents and nothing of the old ones; the source is gone; on the same volume the folder moved whole | REQ-CLASH-006, REQ-CLASH-008 |
| AC-017 | `skipLeavesBothSidesAlone`: a clashing copy and, fresh, a clashing move, both answered Skip | each runs | copy: the destination folder and the source folder are both exactly as before; move: the source folder is still there (not removed), the destination as before; both jobs end with an empty error | REQ-CLASH-006, REQ-CLASH-009 |
| AC-018 | `cancelInTheFolderQuestionStopsTheJob`: two clashing folder items, the first answered Cancel | the copy runs | no file and no folder was written or deleted; the error is empty; the second folder was never asked about | REQ-CLASH-006, REQ-CLASH-010 |
| AC-019 | `deeperFoldersMergeSilently`: both sides hold `sub` with files inside, answered Merge at the top | the copy runs | the top folder was asked about once; `sub` was not asked about (the folder-question record has one entry) and its files merged in; only the inner files that exist were asked about | REQ-CLASH-007 |
| AC-020 | `aSymlinkAtTheNameIsAskedTheOldWay`: a symlink to another folder sits at the folder's target name (QSKIP on Windows, where a link needs a privilege) | the copy runs | the file question came up (the file-question record has the entry; the folder-question record has none); Overwrite removes the link and the folder is copied in; the link's target is untouched | REQ-CLASH-013 |
| AC-021 | `anAllAnswerReplacesOrSkipsTheFolderWithoutAsking`: a clashing folder, script `[OverwriteAll]`; a fresh job with script `[SkipAll]` | each runs | with OverwriteAll: no folder ask recorded, the destination replaced; with SkipAll: no folder ask recorded, both sides untouched; in both, later file targets follow the flag without asking | REQ-CLASH-006, REQ-CLASH-016 |
| AC-022 | `theOverwriteKeysSitOnItsButtons` (extended): the real file question (zero-timer inspects, Esc closes) | the buttons are read | the four old captions and letters are as today (`R`, `S`, `A`, `L`, each also with Ctrl), Replace is still the default button; the two new buttons exist with the captions Keep both and Rename… and the shortcuts `K, Ctrl+K` and `N, Ctrl+N` | REQ-CLASH-001, REQ-CLASH-012 |
| AC-023 | `theFolderQuestionKeysSitOnItsButtons`: the real folder question | the buttons are read; Return, then a fresh box closed with Esc | the captions are Merge, Replace, Skip (+ a standard Cancel); Merge is the default button; Return answers Merge; Esc answers Cancel; Replace and Skip carry `R, Ctrl+R` and `S, Ctrl+S` | REQ-CLASH-012 |
| AC-024 | `test_operationrunner.cpp` `aRenameAnswerCarriesTheNameAcrossTheThread`: a runner with scripted dialogs, a clashing copy, script `[{Rename, "kept.txt"}]` | the job runs to `finished` | the target holds `kept.txt` with the source's bytes; the dialog was asked on the GUI thread (`askedOn`); the error is empty | REQ-CLASH-015 |
| AC-025 | `theFolderQuestionIsAskedOnTheGuiThread`: a clashing folder, merge script; plus the existing `reviewGoesAwayWhileAQuestionIsWaiting` | the job runs; then a runner is destroyed while a question waits | `askMerge` was asked on the GUI thread and its answer drove the job; the destructor still returns within a second and the worker got Cancel | REQ-CLASH-015 |
| AC-026 | the adapted `ChecksumWindow::saveChecksumFile` (`src/tools/ChecksumWindow.cpp:1217-1222`) | reviewed against the rule | it reads `answer.choice`, honours only Overwrite and OverwriteAll, and treats every other answer as "do not save"; no GUI test drives this path today (§D.4) | REQ-CLASH-014 |

## §D.1 Edge Cases

- **AC-004** runs only where the file system ignores case (macOS APFS
  and Windows NTFS by default); elsewhere it reports `QSKIP`, because a
  case-only difference is no clash there.
- **AC-012** pins the exact bound: the first Rename answer plus up to
  three re-asks — four asks, then the failure. Four taken names are the
  shortest script that shows the bound.
- **AC-010** is the cancel in the middle of a re-ask chain: the job
  stops with an empty error and the target folder is byte-for-byte as
  before.
- **AC-001** folds in the twice-per-job case: the second Keep both must
  number up (`report 3`), not collide with the first.
- **AC-020** and AC-004 carry `QSKIP` branches; on macOS neither skips.
- **AC-017** covers Skip on both a copy and a move in one test, because
  the two differ in exactly one line: `fs::remove(from)` must not run
  on the move.

## §D.2 Severity

- AC-015, AC-016, AC-010, AC-012: Critical (Replace deletes the
  destination before writing; a mis-carried Rename writes under a wrong
  or colliding name).
- AC-001, AC-002, AC-005, AC-006, AC-007, AC-011, AC-013, AC-014,
  AC-017, AC-018, AC-021, AC-024: High.
- AC-003, AC-004, AC-008, AC-009, AC-019, AC-020, AC-022, AC-023,
  AC-025, AC-026: Medium.

## §D.3 Traceability

- REQ-CLASH-001: AC-022.
- REQ-CLASH-002: AC-001, AC-002, AC-006.
- REQ-CLASH-003: AC-007.
- REQ-CLASH-004: AC-008, AC-009, AC-010.
- REQ-CLASH-005: AC-011, AC-012.
- REQ-CLASH-006: AC-013, AC-014, AC-015, AC-016, AC-017, AC-018,
  AC-021.
- REQ-CLASH-007: AC-013, AC-014, AC-019.
- REQ-CLASH-008: AC-015, AC-016.
- REQ-CLASH-009: AC-017.
- REQ-CLASH-010: AC-018.
- REQ-CLASH-011: AC-001, AC-002, AC-003, AC-004, AC-005.
- REQ-CLASH-012: AC-022, AC-023.
- REQ-CLASH-013: AC-020.
- REQ-CLASH-014: AC-026.
- REQ-CLASH-015: AC-024, AC-025.
- REQ-CLASH-016: AC-001, AC-006, AC-021.

## §D.4 Indirect Verification

- **REQ-CLASH-014 (ChecksumWindow)** has no GUI test: `tests/checksum.cpp`
  covers the hashing library, not the window, and no test drives the
  save path today. Building one is out of scope. The adapted call site
  is compile-checked by every build and reviewed in the run; the review
  says so in `progress.md` §E.2.
- **The abandon bound** (< 1 s) is wall-clock in the existing
  `reviewGoesAwayWhileAQuestionIsWaiting`; the margin is generous and
  machine-dependent.
- **The mutex clause of REQ-CLASH-015** (now a constraint of `spec.md`
  §D, not a criterion): `OperationRunner::cancel()` never takes the
  mutex — it sets an atomic flag (`src/ops/OperationRunner.cpp:140-143`)
  — so no test through `cancel()` can tell a held mutex from a free one.
  The queued lambda locks the mutex only around its two short store and
  wait sections (`src/ops/OperationRunner.cpp:195-201`, `:208-219`);
  that shape is verified by inspection during the run, and the
  destructor's brief lock is what the <1 s abandon test (AC-025) drives
  from the outside.
- **Case sensitivity**: the taken-ness branch of AC-004 runs on macOS
  and Windows; on a case-sensitive system the test skips and the rule
  is covered only by reading (the primitive is the file system's own).
- **The progress label** showing a kept-both name (plan.md H-6) is a
  person's look on macOS after the run, not a test.

## §D.5 Quality Gate

- Build: `cmake --build build`, exit 0. No lint/format toolchain exists
  in this repository.
- Before-counts: recorded in `progress.md` §E.2 before the first edit;
  every expected total is "before + N new" (plan.md §F).
- Test: `test_fileops` (before + 19), `test_dialogs` (before + 3),
  `test_operationrunner` (before + 2), `test_panewidget` (its recorded
  before-count, unchanged behaviour), each `0 failed, 0 skipped`, skips
  only where a platform forbids a link or a case-sensitive system
  forbids the case-only case.
- Suite: `cmake --build build && RC_TEST_TRASH=1 ctest --test-dir build
  --output-on-failure --timeout 120` reports `100% tests passed, 0
  tests failed out of 17` (no new test binary; the list at
  `CMakeLists.txt:145-146` stays at 17 names).
- Scope: `git diff --name-only -- src tests` lists only plan.md §J's
  files. `git diff --stat -- src/panels src/app/MainWindow.cpp
  src/app/MainWindow.h` is empty — PaneWidget, MainWindow and the menus
  are not modified, so SPEC-PATH-001's action-list comparisons stay
  valid. `src/ops/OperationRunner.h:80-84` keeps its five members and
  no line is added inside the group (the SPEC-OPS-001 merge stays
  clean).

## §D.6 Definition of Done

- [ ] The real before-counts of `test_fileops`, `test_dialogs`,
  `test_operationrunner` and `test_panewidget` recorded in
  `progress.md` §E.2 before the first edit.
- [ ] AC-001..AC-026 hold with recorded evidence in `progress.md` §E.2
  (AC-004 and AC-020 may report `QSKIP` where the platform says so).
- [ ] Expected totals hold: `test_fileops` before + 19, `test_dialogs`
  before + 3, `test_operationrunner` before + 2, `test_panewidget`
  unchanged — each with 0 failed.
- [ ] The suite gate holds: `0 tests failed out of 17`.
- [ ] The scope and frozen-code checks of §D.5 hold.
- [ ] Post-implementation review delivered (potential issues, suggested
  tests, limitations).
- [ ] The sync phase updates `README.md` where it describes the
  overwrite question, and `.moai/project/product.md`.
