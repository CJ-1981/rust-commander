# SPEC-CLASH-001 — Independent Sync-Phase Quality Audit (sync-auditor, review 1)

Date: 2026-12-05. Auditor: sync-auditor (independent; judged what is on disk and in
git, not the run's reasoning). Audited state: `main` at `f7925be` (merged at
`afbe4ec`); the SPEC's own change read as `git diff 5e98737 7f49fed -- src tests`
(branch base to the last code commit), `git show 9b7dbbc` (docs), `git show 140a83b`
(merge resolution), and the current files.

Verdict: PASS

## Evaluation Report

SPEC: SPEC-CLASH-001
Overall Verdict: PASS

### Dimension Scores

| Dimension | Score | Verdict | Evidence |
|-----------|-------|---------|----------|
| Functionality (40%) | 100/100 | PASS | `cmake --build build` exit 0; `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` verbatim: `100% tests passed, 0 tests failed out of 17` (Total Test time (real) = 31.37 sec). Per binary, verbatim `Totals:` — `test_fileops`: `Totals: 44 passed, 0 failed, 0 skipped, 0 blacklisted, 270ms`; `test_dialogs`: `Totals: 9 passed, 0 failed, 0 skipped, 0 blacklisted, 636ms`; `test_operationrunner`: `Totals: 21 passed, 0 failed, 1 skipped, 0 blacklisted, 6330ms` (the skip is SPEC-OPS-001's trash test without `RC_TEST_TRASH`, pre-existing); `test_panewidget`: `Totals: 44 passed, 0 failed, 0 skipped, 0 blacklisted, 5493ms`. All 16 requirements found implemented as written (file:line table below); all 26 ACs hold on a real test each, AC-026 by review, judged acceptable. |
| Security (25%) | 100/100 | PASS | Destructive-path audit: Replace's `fs::remove_all` (`src/ops/FileOps.cpp:514`, `:644`) runs only after `decideAboutFolder` returned Replace — the question is answered first (`:506`, `:615`); no path removes the source (`placement` at `:248-278` fails Same/Inside via `fs::equivalent`, which resolves symlinks, before `copyEntry`/`moveEntry` run; pinned by `reviewAFolderIsNotCopiedIntoItselfThroughAnAlias` and `...ThroughAnotherCase`); `remove_all` on a symlink name removes the link, not the target (`aSymlinkAtTheNameIsAskedTheOldWay` asserts the link target untouched). Symlink-or-file at a folder name goes to the file question (`:499`, `:589` check `!fs::is_symlink`). A typed Rename name cannot escape the destination folder: the only production source of a Rename answer, `GuiDialogs::askForNewName` (`src/app/Dialogs.cpp:133-156`), rejects path separators via `isAllowedName` (`src/ops/FileOps.cpp:937-941`) and `.`/`..` via the trailing-dot rule (`:942-944`), and checks taken-ness with `fs::exists(fs::symlink_status(...))` (`:150`), so no follow. Grep probes: no secrets, no shell/exec, no `system()`; error paths carry `std::error_code` messages. |
| Craft (20%) | 90/100 | PASS | 19 new engine tests + 3 dialog tests + 2 runner tests, each asserting the criterion itself (file contents, directory entry lists before/after, ask counts, thread of the ask). The two destructive paths have tests that pin the exact bound (`theEngineFailsAfterThreeReasks`: four asks then a non-empty error, entry list unchanged; `replaceOnCopyRemovesTheDestinationFirst`: marker gone, source intact). Gap (not a failure): no coverage toolchain exists in the repository, so the 85% Craft threshold is unverifiable — reported as a gap, never as a PASS. Error handling: the empty-error user-stopped contract is documented (`src/ops/FileOps.h:77`) and kept on both Cancel paths; every failure sets a non-empty error. No debugging leftovers in the SPEC diff (grep for qDebug/qWarning/qInfo/TODO/FIXME over `git diff 5e98737 7f49fed -- src tests`: empty). |
| Consistency (15%) | 100/100 | PASS | Scope: `git diff --stat 5e98737 7f49fed` lists exactly the 12 files of plan §J; `git diff --stat 5e98737 7f49fed -- src/panels src/app/MainWindow.cpp src/app/MainWindow.h CMakeLists.txt` is empty (frozen code untouched). Names and comment style match the surrounding code (`decideAboutFolder`, `askMerge`, `askForNewName`, `nextFreeName`, the `Folder` enum beside `Target`). All new user-facing strings go through `tr()` in both `Dialogs.cpp` and `FileOps.cpp`; the shortcut strings follow the existing `"X, Ctrl+X"` spelling. The five planned @MX tags are present with REASON lines on the WARNs and the ANCHOR (table below), and all five are true. Docs (README.md:79, `.moai/project/product.md`, `.moai/project/structure.md`) describe the merged behaviour with no claim the code does not back. |

Overall score: 98/100 (0.40·100 + 0.25·100 + 0.20·90 + 0.15·100). Must-pass
dimensions (Functionality, Security) both pass — the firewall holds; no blocking
finding.

## Requirements REQ-CLASH-001..016 — where each lives

| REQ | Implemented at | Notes |
|---|---|---|
| 001 | `src/app/Dialogs.cpp:80-127` | seven answers + standard Cancel; Return = Replace (`:102-104`), Esc = Cancel |
| 002 | `src/ops/FileOps.cpp:306-312`, `:358-361` | KeepBoth rewrites the path to `nextFreeName`; clearTarget returns Free without removing; no flag set |
| 003 | `src/ops/FileOps.cpp:313-319` | Rename rewrites the path to `parent/answer.name` after the existence re-check |
| 004 | `src/app/Dialogs.cpp:133-156` | `isAllowedName` (`:146`) + `fs::exists(fs::symlink_status(...))` (`:150`); reason becomes the next label (`:141-142`); cancel → `Answer{Cancel}` (`:143-145`) → `fail(error, {})` (`FileOps.cpp:303-305`), nothing written |
| 005 | `src/ops/FileOps.cpp:294-329` | `++renameReasks > 3` → non-empty error (`:320-322`); four asks total, three re-asks |
| 006 | `src/ops/FileOps.cpp:367-403` | asked once per cleaned destination per job (`:379-391`); Merge/Replace/Skip/Cancel only |
| 007 | `src/ops/FileOps.cpp:506-509`, `:615-639` | Merge keeps today's path; on a move the bare `fs::remove(from)` (`:638`, `:612`) fails silently when something inside was skipped |
| 008 | `src/ops/FileOps.cpp:510-519`, `:640-648` | `fs::remove_all(to)` after the answer, before anything is written; move falls through to the whole-item rename/copy |
| 009 | `src/ops/FileOps.cpp:520-521`, `:649-650` | Skip returns true; the move's Skip returns without `fs::remove(from)` |
| 010 | `src/ops/FileOps.cpp:303-305`, `:399-401` | both Cancel paths are `fail(error, {})` — empty error |
| 011 | `src/ops/FileOps.cpp:966-984` | last-dot split (`dot > 0`, so `.gitignore` stays whole), n from 2, first free by `fs::exists(fs::symlink_status(...))` (`:980`) |
| 012 | `src/app/Dialogs.cpp:88-101`, `:161-190` | K/Ctrl+K, N/Ctrl+N beside R/S/A/L; folder question Merge default (Return), Esc = Cancel |
| 013 | `src/ops/FileOps.cpp:499`, `:589` | `is_directory(to) && !is_symlink(to)` guards the folder question; a link or file goes to `clearTarget` and the file question |
| 014 | `src/tools/ChecksumWindow.cpp:1221-1225` | reads `answer.choice`; only Overwrite/OverwriteAll save |
| 015 | `src/ops/OperationRunner.cpp:447-476` | the `Answer` (choice + name) crosses `m_mutex`/`m_answerGiven`; abandon → Cancel (`:451-453`, `:474-475`) |
| 016 | `src/ops/FileOps.cpp:282-287`, `:371-376` | the flags short-circuit both questions; KeepBoth/Rename/Merge set none |

## AC-001..AC-026 — each on a real test

Every AC's named test exists in the named binary (all verified by reading the test
bodies, not just the slot declarations) and its assertions prove the criterion
itself, not a weaker neighbour:

- AC-001 `keepBothWritesTheNextFreeName` (tests/fileops.cpp:847): three clashes,
  three asks, `report 2/3/4.pdf` per answer, original bytes kept — proves 002, 011
  and the no-"all" clause of 016 (a fourth clash would still be asked).
- AC-002 `keepBothPutsAFolderBesideAFileOfTheSameName` (:881), AC-003
  `keepBothNamesADotfileWhole` (:905), AC-004 `aCaseOnlyDifferenceCountsAsTaken`
  (:928, QSKIP only on a case-sensitive volume — ran on this APFS volume),
  AC-005 `keepBothSkipsNumbersThatAreTaken` (:953), AC-006
  `replaceAllStillOverwritesAfterItIsChosen` (:977, asked==1 pins that Keep both
  behind the flag is never reached) — all prove their criteria.
- AC-007 `renameWritesTheTypedName` (:1010), AC-010
  `aCancelAfterARenameWritesNothing` (:1033, entry-list before/after equality),
  AC-011 `theEngineReasksWhenTheNameIsTakenInBetween` (:1062), AC-012
  `theEngineFailsAfterThreeReasks` (:1088, four asks, non-empty error, entry list
  unchanged) — prove 003/004/005 at the exact bound.
- AC-008 `aTakenNameIsAskedForAgain` (tests/dialogs.cpp:142) and AC-009
  `anInvalidNameIsAskedForAgain` (:200) drive the real modal and the real
  `QInputDialog`: box still up after Return, the reason shown is the engine's /
  validator's own, Esc answers Cancel to the caller.
- AC-013..AC-021 (`tests/fileops.cpp:1126-1451`): each proves its criterion —
  notably AC-015 asserts the marker inside the destination is gone (the deletion
  happened) while the source survives; AC-017 asserts the move's Skip leaves the
  source folder in place (`:1287`); AC-020 asserts the folder-question record is
  empty and the link's target survives; AC-021 pins that neither flag records a
  folder ask and later file targets follow the flag.
- AC-022 `theOverwriteKeysSitOnItsButtons` (tests/dialogs.cpp:116, extended) and
  AC-023 `theFolderQuestionKeysSitOnItsButtons` (:247) pin captions, letters,
  default button, Return and Esc.
- AC-024 `aRenameAnswerCarriesTheNameAcrossTheThread` (tests/operationrunner.cpp:393)
  and AC-025 `theFolderQuestionIsAskedOnTheGuiThread` (:415) assert the GUI thread
  of the ask and that the answer (name included) drove the job;
  `reviewGoesAwayWhileAQuestionIsWaiting` (:191, destructor < 1 s, worker got
  Cancel) stays green.
- AC-026 — by review, as `acceptance.md` §D.4 declares. Verified on disk:
  `src/tools/ChecksumWindow.cpp:1221-1225` reads `answer.choice` and treats every
  answer but Overwrite/OverwriteAll as "do not save"; compile-checked by every
  build. Acceptable: the seam is a one-line change and no GUI test harness exists
  for the window; building one would be disproportionate.

## Threading audit (OperationRunner)

`askGuiThreadQuestion` (`src/ops/OperationRunner.cpp:447-476`) is correct:

- No deadlock, no lost wake-up: the worker resets `m_answered` under `m_mutex`
  (`:449-455`) before queueing; the GUI lambda stores `m_answer` and sets
  `m_answered` under the same mutex, then notifies (`:464-469`); the worker waits
  with the predicate `m_answered || m_abandoned` (`:473-474`), so a notify that
  arrives before the wait, or the destructor's `m_abandoned` + notify
  (`:196-215`), can never be missed (predicate re-check under the mutex).
- The final read of `m_answer` happens while the `unique_lock` is still held
  (`:473-475`) — no unlocked read.
- No lock-order problem: `m_mutex` and `m_holdMutex` are never nested.
  `holdIfHeld` (`:319-367`) takes only `m_holdMutex`; the question hand-off takes
  only `m_mutex`; the destructor takes each in turn, never together.
- No dialog under a mutex: the GUI lambda calls `m_dialogs.askOverwrite` /
  `askMerge` before taking `m_mutex` (`:459-463`); the worker's `wait` releases
  `m_mutex` while waiting, so the store section is never blocked by the dialog.
- The abandon path: the destructor sets `m_closing`/`m_cancelled`, then
  `m_abandoned` under `m_mutex`, notifies both condition variables (each under
  its own mutex, sequentially), then `waitForFinished`. A worker waiting in the
  hand-off wakes to Cancel; a worker that asks later returns Cancel immediately
  (`:451-453`); a queued lambda that runs late answers Cancel via the
  `m_closing` check (`:460-461`). The SPEC-OPS-001 hold lives entirely under
  `m_holdMutex` and `FileOps` never sees it; the WARN at `:317` ("never take
  m_mutex here") is honoured — `holdIfHeld` never touches `m_mutex`.

## Destructive-path audit (FileOps)

- Replace on a folder removes the destination only after the question is answered
  (`decideAboutFolder` at `:506`/`:615` precedes `fs::remove_all` at `:514`/`:644`).
  With an "all" flag in force there is no ask, but the user chose that flag on an
  earlier target of the same job (REQ-CLASH-016 as planned).
- No path removes the source: `Engine::placement` (`:248-278`) rejects
  Same (`fs::equivalent`, case- and alias-proof) and Inside (every ancestor of the
  destination checked with `fs::equivalent`, so a symlinked or case-aliased
  ancestor is caught) before `copyEntry`/`moveEntry` run; `remove_all` at the top
  of a path never follows a symlink.
- Stop/error right after a Replace leaves the destination deleted or partial —
  exactly hazard H-3, stated in the plan, marked by the `@MX:WARN` at
  `src/ops/FileOps.cpp:511-512`. The chunked-copy stop still removes the half
  file (`:452-456`).
- Keep both / Rename cannot overwrite, follow a symlink, or escape: the namer
  tests freeness with `symlink_status` (`:980`); a name taken between naming and
  write fails the write with the file system's error (H-5/R-3, as planned); a
  typed name is validated where it is typed (see Security above).

## Behaviour preservation

- The three existing tests now answer Merge to the new folder question
  (`mergesIntoAFolderOfTheSameName` :185/:198, `movingIntoAFolderOfTheSameName`
  :346/:358/:372, `reviewCrossVolumeMoveKeepsWhatWasSkipped` :597/:609). The
  change is legitimate: before the SPEC a folder meeting a folder merged
  silently, so without an explicit Merge the move stopped at the question and
  `reviewCrossVolumeMoveKeepsWhatWasSkipped` would pass vacuously. Their
  file-question scripts and every assertion are unchanged — the same merge
  semantics (skipped file stays on both sides, overwritten file replaced, source
  folder gone only when nothing inside was skipped) are pinned as before, now via
  the explicit answer.
- The other pre-existing tests (`overwriteChoices`, `copiesFilesAndFolders`,
  F5/F6 cross-volume, symlink-ask, missing-source) assert what they asserted;
  `test_panewidget` at 44 passed confirms the pane behaviour is untouched.

## @MX tags (plan §K)

| Plan | Present at | REASON | True |
|---|---|---|---|
| WARN on the hand-off | `src/ops/OperationRunner.h:75-76` | yes | yes |
| WARN on the Replace branch | `src/ops/FileOps.cpp:511-512` | yes | yes |
| ANCHOR on `nextFreeName` | `src/ops/FileOps.cpp:964-965` | yes | yes |
| NOTE on the empty-error contract | `src/ops/FileOps.h:77` | n/a (NOTE) | yes |
| NOTE at `m_answer` | `src/ops/OperationRunner.h:102`, above the group | n/a (NOTE) | yes — moved there by the merge resolution of `140a83b`, as `progress.md` §E.4 records |

## Docs

- `README.md:79` — the seven file answers, the `report 2.pdf` naming, the
  folder Merge/Replace/Skip/Cancel question, "deletes the folder that is there
  first, and there is no undo for it", deeper folders silent — all match the code.
- `.moai/project/product.md` — the clash-prompt list matches; `.moai/project/
  structure.md` — `askMerge` in the Dialogs seam, `nextFreeName` and the widened
  `Existing`/`Answer` in the FileOps row, the `Answer`-carrying hand-off in the
  threading section — all match the merged code.

## Findings

- F1 [Low] [optional] `src/ops/FileOps.cpp:314` — the engine's Rename branch
  trusts the name the answer carries: `target.parent_path() / toPath(answer.name)`
  is not re-checked with `isAllowedName`, so a prompt implementation that returned
  a name containing a separator would write outside the destination folder.
  Production cannot reach this (the only production prompt,
  `GuiDialogs::askForNewName`, validates where the name is typed, which is what
  REQ-CLASH-004 requires and what the SPEC's §A goal "the engine still checks it
  before it writes" implements as the existence re-check). Required fix (if
  wanted): one `FileOps::isAllowedName(answer.name)` guard in `decide`'s Rename
  case, treating a refusal as a re-ask. Confidence: high that the gap exists,
  high that it is unreachable in production.
- F2 [Low] [optional] `src/ops/FileOps.cpp:977` — `nextFreeName` loops without an
  upper bound; a folder holding `report 2` … `report N` with no gap costs one
  existence check per candidate. This is exactly what plan §E.1-A specifies;
  the cost is bounded by the number of numbered siblings. Required fix (if
  wanted): an upper bound (e.g. 9999) returning the last candidate or failing.
  Confidence: high (observed by reading); no user-visible failure path.
- F3 [Info] [optional] AC-026 is verified by review only (`acceptance.md` §D.4);
  judged acceptable — the call site is correct on disk and compile-checked by
  every build. If the checksum window ever gains more logic, a
  `tests/checksumwindow.cpp` driving `saveChecksumFile` through the scripted
  `Dialogs` would close the gap.
- F4 [Info] [optional] Coverage is not measurable in this repository (no coverage
  toolchain configured); the Craft threshold is therefore verified by assertion
  strength and totals, not by a coverage figure. A `bctest`/llvm-cov setup would
  close it.

All findings are optional; none is blocking; none affects a requirement the SPEC
states.

## Recommendations

- None required. F1's one-line guard is the only change worth considering, and
  only if a second, non-GUI implementation of `OverwritePrompt` is ever planned.

## Verification commands observed (verbatim)

- `cmake --build build` → exit 0.
- `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` →
  `100% tests passed, 0 tests failed out of 17` / `Total Test time (real) = 31.37 sec`.
- `test_fileops` → `Totals: 44 passed, 0 failed, 0 skipped, 0 blacklisted, 270ms`
- `test_dialogs` → `Totals: 9 passed, 0 failed, 0 skipped, 0 blacklisted, 636ms`
- `test_operationrunner` → `Totals: 21 passed, 0 failed, 1 skipped, 0 blacklisted, 6330ms`
- `test_panewidget` → `Totals: 44 passed, 0 failed, 0 skipped, 0 blacklisted, 5493ms`
- `git diff --stat 5e98737 7f49fed` → exactly the 12 files of plan §J; frozen-code
  diff (`src/panels`, `MainWindow.*`, `CMakeLists.txt`) empty.
