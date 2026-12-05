---
id: SPEC-CLASH-001
title: "Keep both, Rename and a folder Merge choice on a clash"
version: "0.4.0"
status: completed
created: 2026-12-05
updated: 2026-12-05
author: CJ-1981
priority: P2
phase: "v0.4.0 target"
module: "src/ops"
lifecycle: spec-anchored
tags: "clash, overwrite, keep both, rename, merge, dialogs, fileops, operationrunner, checksum"
tier: M
depends_on: [SPEC-CLIP-001]
---

# SPEC-CLASH-001 — Keep both, Rename and a folder Merge choice on a clash

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | CJ-1981 (manager-spec) | Initial draft (plan-phase) |
| 2026-12-05 | CJ-1981 (manager-spec) | Revision after plan audit 1 (FAIL, 0.85): the merge-move wording corrected to the pinned behaviour (the source folder is gone only when nothing in it was skipped); §E.1-C added for the rename name loop; static test counts corrected (panewidget 40, mainwindow 38); §0 extended with OPS-002; CMakeLists citations re-verified at HEAD `a837234`; the mutex clause of REQ-CLASH-015 moved to §D Constraints; `depends_on` as a list; UNDO-001 named as the roadmap's proposal |
| 2026-12-05 | CJ-1981 (ZCode orchestrator) | Run phase complete (four milestones, one commit each), merged into `main` at `afbe4ec`; every acceptance criterion pass, status completed |
| 2026-12-05 | CJ-1981 (ZCode orchestrator) | Follow-up after the owner tried the app (`0ba85eb`, merged `66617ad`): Replace all and Skip all are offered only while the job can ask again, so a single plain file gets five buttons. REQ-CLASH-001 amended; four tests added. Independent sync audit PASS, 98/100, on the code as merged at `afbe4ec` |


## §A Overview

When a copy or move in Rust Commander meets something with the same name
at the target, the app asks Replace, Skip, Replace all, Skip all or
Cancel — and nothing else. A folder that meets a folder of the same name
is never asked about at all: the contents merge silently
(`src/ops/FileOps.cpp:399-421`, `:468-489`). The user who does not want
to lose the old file can only rename it by hand first, and the user who
meant to replace a whole folder has no way to say so.

This SPEC adds the three answers a file manager needs on a clash:
**Keep both** writes the new item under the next free numbered name
(`report.pdf` beside `report.pdf` becomes `report 2.pdf`), **Rename…**
lets the user type the name, and a folder that meets a folder is asked
about with **Merge / Replace / Skip / Cancel** instead of merging
silently. Every copy and move (F5, F6, paste, drop) goes through the one
`OperationRunner` and its one prompt, so one change covers all of them.

### Problem statement

As the user, I want to decide what happens when the copy or move hits a
name that is already there — keep both, give the new item a name of my
own, merge a folder into its twin, or replace the twin outright — so
that I never have to cancel a job, rename things by hand, and start
over.

### Goals

- Keep both and Rename… beside the five answers the file question has
  today; the keys that exist stay as they are.
- A typed name is validated where the user types it, and the engine
  still checks it before it writes.
- An explicit Merge or Replace when a folder meets a folder of the same
  name; folders deeper inside keep merging silently.
- The answers mean the same thing on F5, F6, paste and drop, because
  they are answered in one place.

## §B Background

- The answer type is `FileOps::Existing { Cancel, Skip, Overwrite,
  SkipAll, OverwriteAll }` (`src/ops/FileOps.h:14-20`); the seam is
  `OverwritePrompt::ask(target)` (`src/ops/FileOps.h:41-46`), which
  receives the target path only and returns a choice, never a name.
- `Dialogs::askOverwrite` (`src/app/Dialogs.h:31`) is the app's prompt;
  `GuiDialogs::askOverwrite` (`src/app/Dialogs.cpp:64-101`) is a modal
  `QMessageBox` with Replace, Skip, Replace all, Skip all and a standard
  Cancel; the letters R, S, A and L are taken (each also with Ctrl);
  Return is Replace and Esc is Cancel. Tests subclass `Dialogs` and
  answer from a script (`tests/helpers.h:110-119`).
- The worker thread asks through `OperationRunner::askOnGuiThread`
  (`src/ops/OperationRunner.cpp:193-220`): the question is queued to the
  GUI thread, the answer is stored under `m_mutex` and the worker waits
  on `m_answerGiven`. The answer slot is `m_answer`
  (`src/ops/OperationRunner.h:84`). The destructor abandons a question
  nobody answers into Cancel (`src/ops/OperationRunner.cpp:86-100`).
- A fresh `Engine` is made per copy and move (`src/ops/FileOps.cpp:648-662`);
  its `decide` (`:263-288`) short-circuits on the two "all" bools
  (`:198-199`) and marks a Cancel with an **empty** error string —
  everywhere in the engine, an empty `error` means the user stopped it.
  `clearTarget` (`:290-306`) removes an existing target with
  `fs::remove_all` before anything is written (`:300`).
- Folder onto same-named folder merges silently on copy (`:399-421`) and
  on move (`:468-489`); afterwards a bare `fs::remove(from)` (`:487`)
  tries to remove the source folder — it succeeds only when nothing in
  it was skipped, and fails silently otherwise, so what was skipped
  stays behind with its folder (`tests/fileops.cpp:320-325`).
  A symlink or a file at the folder's name is never treated as a merge
  (`:402`, `:468`).
- Every copy and move goes through the one `OperationRunner` owned by
  `MainWindow` (`src/app/MainWindow.cpp:84`): F5 and F6, paste and drop
  (`src/panels/PaneWidget.cpp:1181-1384`). `ChecksumWindow::saveChecksumFile`
  calls the prompt directly and honours only Overwrite and OverwriteAll
  (`src/tools/ChecksumWindow.cpp:1217-1222`).
- The nearest thing to a "name 2" helper is `PaneWidget::unusedName`
  (`src/panels/PaneWidget.cpp:984-997`): it adds " 2" without splitting
  an extension, for the New folder and New file dialogs. The strict
  cross-platform name validator is `FileOps::isAllowedName`
  (`src/ops/FileOps.cpp:761-795`).
- Full evidence: `research.md`.

## §C Requirements (GEARS)

Delta markers: `[MODIFY]` `src/ops/FileOps.{h,cpp}`,
`src/app/Dialogs.{h,cpp}`, `src/ops/OperationRunner.{h,cpp}`,
`src/tools/ChecksumWindow.cpp`, `tests/helpers.h`, `tests/fileops.cpp`,
`tests/dialogs.cpp`, `tests/operationrunner.cpp`, `tests/panewidget.cpp`.
No new source file, no new test binary, no build change.

- **REQ-CLASH-001** — When a copy or move comes to a target that exists and no "all" answer is in force, the question shall offer Replace, Skip, Keep both, Rename… and Cancel, and also Replace all and Skip all while the job can ask again (several items, or a folder, whose files can each clash), and shall keep Return for Replace and Esc for Cancel.
- **REQ-CLASH-002** — When the answer to the file question is Keep both, the engine shall write the item under the next free numbered name in the target folder, shall leave everything that is already there untouched, and shall set no "all" answer.
- **REQ-CLASH-003** — When the answer to the file question is Rename, the engine shall write the item under the name the answer carries.
- **REQ-CLASH-004** — When a name is typed for a Rename, the dialog shall accept it only when `FileOps::isAllowedName` allows it and nothing with that name exists in the target folder, decided by the file system itself (`fs::exists(fs::symlink_status(...))`, so that a name that differs only by case counts as taken where the file system ignores case); when it refuses a name it shall say why and ask again, and when the user cancels there, the job shall stop with an empty error and nothing shall have been written.
- **REQ-CLASH-005** — When the engine comes to write a Rename answer and finds the name taken anyway (it was taken between the question and the write), it shall ask again, at most three times, and shall then fail the job with a non-empty error, nothing existing having been touched.
- **REQ-CLASH-006** — When a folder of a copy or move meets a real directory of the same name at the target (not a symlink) and neither "all" answer is in force, the engine shall ask about that folder once per job, with the answers Merge, Replace, Skip and Cancel and no "all" answers of its own.
- **REQ-CLASH-007** — When Merge is answered, the engine shall do what it does today: the contents go into the existing folder, each existing file inside is asked about one by one, and folders deeper inside keep merging silently without a question; on a move the source folder is gone only when nothing in it was skipped — what was skipped stays behind with its folder.
- **REQ-CLASH-008** — When Replace is answered, the engine shall remove the destination folder with `fs::remove_all` before anything is written — the destination as it stands is deleted, and there is no undo — and shall then copy or move the source into the free name; on a move the source goes over whole.
- **REQ-CLASH-009** — When Skip is answered, the engine shall leave that folder and its contents alone on both sides and shall go on with the job's other items; on a move the source folder is gone only when nothing in it was skipped — what was skipped stays behind with its folder.
- **REQ-CLASH-010** — When Cancel is answered in either question, the engine shall stop the job with an empty error, as it does today; an empty `error` from `FileOps::copy` and `FileOps::move` shall keep meaning that the user stopped it.
- **REQ-CLASH-011** — When the engine computes the next free numbered name for a Keep both, it shall work from the item's own name: `report.pdf` becomes `report 2.pdf`, then `report 3.pdf`; a folder `photos` becomes `photos 2`; a name that starts with a dot and has no other dot (`.gitignore`) becomes `.gitignore 2`; otherwise the number goes after the base and before the last extension; it shall start at 2, shall take the first free name, and shall test freeness the way REQ-CLASH-004 does, so that a name that differs only by case counts as taken where the file system ignores case.
- **REQ-CLASH-012** — The file question shall carry the two new buttons beside the five it has, Keep both on the letter K and Rename… on the letter N (the letters R, S, A and L stay as they are), with Return = Replace and Esc = Cancel unchanged; the folder question shall be its own small modal with Merge, Replace, Skip and Cancel, with Return = Merge and Esc = Cancel.
- **REQ-CLASH-013** — When a symlink or a file sits at a folder's target name, the engine shall ask about it the way it asks about any existing target (the file question), and the folder question shall not be offered.
- **REQ-CLASH-014** — When `ChecksumWindow::saveChecksumFile` asks about an existing checksum file, it shall honour only Overwrite and OverwriteAll and shall treat every other answer, Keep both included, as "do not save".
- **REQ-CLASH-015** — When the worker thread asks and the GUI thread answers, the name a Rename answer carries shall cross the same mutex and condition-variable hand-off as the choice, and a question abandoned by the destructor shall still yield Cancel to the worker.
- **REQ-CLASH-016** — The "all" answers shall stay per job and shall stand once chosen: while one is in force neither question shall be asked again, OverwriteAll shall act on a folder clash as Replace and SkipAll as Skip, and neither a Keep both, a Rename nor a Merge answer shall set an "all" answer.

## §D Constraints

- One writer at a time: the run happens in a git worktree on its own
  branch (plan.md §0, §L). SPEC-OPS-001 and OPS-002 also change
  `src/ops/OperationRunner.*` (plan.md §0 names the overlaps);
  whoever runs second rebases.
- The `m_mutex` / `m_answer` member group at
  `src/ops/OperationRunner.h:80-84` gains no new member inside it:
  `m_answer`'s type changes in place, anything new is declared after the
  group with its own comment, so SPEC-OPS-001's second group merges
  cleanly.
- The question hand-off keeps its shape: the mutex guards only the two
  short store and wait sections and is never held while a dialog is up
  (`src/ops/OperationRunner.cpp:193-220`). No criterion of its own
  verifies this — `cancel()` never takes the mutex, so no test can
  discriminate — it is checked by inspection in the run and through the
  <1 s abandon test (AC-025); see `acceptance.md` §D.4.
- No menu item, tool bar button or key is added; `PaneWidget`,
  `FileView`, `FileModel`, `MainWindow` and `createKeyRow()` are not
  modified (SPEC-PATH-001's tests compare the menu action lists).
- `PaneWidget::unusedName` is not reused and not changed; the namer is
  FileOps's own (it has to split the extension).
- Qt 6.5 minimum, CMake only; the dialogs are members of `app_core`
  (`CMakeLists.txt:21-84`), so a change inside `Dialogs.cpp` needs no
  build change. The test list at `CMakeLists.txt:145-146` stays at 17
  names.
- CTest times out at 60 s per test (`CMakeLists.txt:142`).

## §E Non-Functional Requirements

- No new thread: the questions cross the existing mutex and
  condition-variable hand-off, and the mutex is never held while a
  dialog is up.
- The namer does no I/O beyond one existence check per candidate,
  starting at " 2"; it lists no directory.
- The folder question is asked at most once per destination folder per
  job.
- No dialog is ever shown from the worker thread.

## §F Acceptance Criteria (summary)

Detailed Given-When-Then scenarios: `acceptance.md`. The expected test
totals are "before + N new" against before-counts the run phase records
first; no baseline is stated as fact here.

| AC | Requirement | Test | Status |
|---|---|---|---|
| AC-001 | REQ-CLASH-002, REQ-CLASH-011, REQ-CLASH-016 | `test_fileops` `keepBothWritesTheNextFreeName` | pass |
| AC-002 | REQ-CLASH-002, REQ-CLASH-011 | `test_fileops` `keepBothPutsAFolderBesideAFileOfTheSameName` | pass |
| AC-003 | REQ-CLASH-011 | `test_fileops` `keepBothNamesADotfileWhole` | pass |
| AC-004 | REQ-CLASH-011 | `test_fileops` `aCaseOnlyDifferenceCountsAsTaken` | pass |
| AC-005 | REQ-CLASH-011 | `test_fileops` `keepBothSkipsNumbersThatAreTaken` | pass |
| AC-006 | REQ-CLASH-002, REQ-CLASH-016 | `test_fileops` `replaceAllStillOverwritesAfterItIsChosen` | pass |
| AC-007 | REQ-CLASH-003 | `test_fileops` `renameWritesTheTypedName` | pass |
| AC-008 | REQ-CLASH-004 | `test_dialogs` `aTakenNameIsAskedForAgain` | pass |
| AC-009 | REQ-CLASH-004 | `test_dialogs` `anInvalidNameIsAskedForAgain` | pass |
| AC-010 | REQ-CLASH-004 | `test_fileops` `aCancelAfterARenameWritesNothing` | pass |
| AC-011 | REQ-CLASH-005 | `test_fileops` `theEngineReasksWhenTheNameIsTakenInBetween` | pass |
| AC-012 | REQ-CLASH-005 | `test_fileops` `theEngineFailsAfterThreeReasks` | pass |
| AC-013 | REQ-CLASH-006, REQ-CLASH-007 | `test_fileops` `mergeOnCopyIsAskedOnceAndMerges` | pass |
| AC-014 | REQ-CLASH-006, REQ-CLASH-007 | `test_fileops` `mergeOnMoveLeavesSkippedFilesBehind` | pass |
| AC-015 | REQ-CLASH-006, REQ-CLASH-008 | `test_fileops` `replaceOnCopyRemovesTheDestinationFirst` | pass |
| AC-016 | REQ-CLASH-006, REQ-CLASH-008 | `test_fileops` `replaceOnMoveMovesTheFolderInWhole` | pass |
| AC-017 | REQ-CLASH-006, REQ-CLASH-009 | `test_fileops` `skipLeavesBothSidesAlone` | pass |
| AC-018 | REQ-CLASH-006, REQ-CLASH-010 | `test_fileops` `cancelInTheFolderQuestionStopsTheJob` | pass |
| AC-019 | REQ-CLASH-007 | `test_fileops` `deeperFoldersMergeSilently` | pass |
| AC-020 | REQ-CLASH-013 | `test_fileops` `aSymlinkAtTheNameIsAskedTheOldWay` | pass |
| AC-021 | REQ-CLASH-006, REQ-CLASH-016 | `test_fileops` `anAllAnswerReplacesOrSkipsTheFolderWithoutAsking` | pass |
| AC-022 | REQ-CLASH-001, REQ-CLASH-012 | `test_dialogs` `theOverwriteKeysSitOnItsButtons` (extended: the two new captions and letters) | pass |
| AC-023 | REQ-CLASH-012 | `test_dialogs` `theFolderQuestionKeysSitOnItsButtons` | pass |
| AC-024 | REQ-CLASH-015 | `test_operationrunner` `aRenameAnswerCarriesTheNameAcrossTheThread` | pass |
| AC-025 | REQ-CLASH-015 | `test_operationrunner` `theFolderQuestionIsAskedOnTheGuiThread`; the existing `reviewGoesAwayWhileAQuestionIsWaiting` stays green | pass |
| AC-026 | REQ-CLASH-014 | indirect: the adapted call site compiles and is reviewed (§D.4) | pass |

## §G Out of Scope

### Out of Scope — undo
- Undo of a Replace, of a Keep both, of a Rename or of anything else in
  this SPEC. Undo is the roadmap's proposed UNDO-001, not planned yet
  (Stage B brief in `.moai/plans/roadmap.md`; it names CLASH-001 as a
  prerequisite).

### Out of Scope — settings and defaults
- A saved clash setting, a default answer, an "always do this" box, a
  per-folder memory of what was answered.

### Out of Scope — more "all" answers
- "Merge all" and "Replace all" for folder clashes; any "all" form of
  Keep both or Rename.

### Out of Scope — menus, panes and the checksum window
- Any menu item, tool bar button, key or key-row change; any change to
  `PaneWidget`, `FileView`, `FileModel`, `MainWindow` or the menus.
- Any new choice in the checksum window: `saveChecksumFile` keeps its
  two answers and treats the rest as "do not save".

### Out of Scope — nested folders
- A question for folders that meet folders deeper inside a merged or
  replaced folder; they keep merging silently.

### Out of Scope — name styles
- Configurable Keep both patterns, appending to the name instead of
  numbering, and locale-aware number spelling.

## §H References

- `research.md` — evidence with file:line (sweeps of 2026-12-05).
- `plan.md` — decisions, the two algorithms, TDD milestones, hazards.
- `acceptance.md` — scenarios, quality gate, definition of done.
- `spec-compact.md` — the same SPEC, short.
- `SPEC-OPS-001` — the sibling plan that adds a second mutex group
  beside the answer members at `src/ops/OperationRunner.h:80-84`.
- `.moai/plans/roadmap.md` — Stage B "File operations"; the CLASH-001
  brief; UNDO-001 builds on this SPEC.
