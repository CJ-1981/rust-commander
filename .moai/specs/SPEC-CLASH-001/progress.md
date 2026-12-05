# SPEC-CLASH-001 — Progress

## Plan-phase record

- **Tier:** M. **Mode:** tdd (RED -> GREEN per milestone).
- **Approval:** the owner approved the plan by asking for the run
  (2026-12-05). The three decisions (answer type and prompt interface;
  what each answer means in the engine; the Keep both name and the
  dialogs) were given as binding and were designed within, not reopened.
- **Revision:** the documents were revised after plan-audit iteration 1
  (FAIL, 0.85 — `.moai/reports/plan-audit/SPEC-CLASH-001-review-1.md`):
  the merge-move wording corrected to the pinned behaviour (D1), the
  rename name loop given its own §E.1-C (D2), the static counts
  corrected (D3), §0 extended with OPS-002 (D4), the CMakeLists
  citations re-verified (D5), the mutex clause moved to §D Constraints
  (D7), the flag-question alternative marked Rejected (D8),
  `depends_on` as a list (D9), UNDO-001 named as the roadmap's proposal
  (D10). `spec.md` is version 0.2.0.
- **Interview:** skipped. No open question needed one; the readings the
  code and the decisions left open are settled in plan.md §C with their
  reasoning, and the edges are recorded as plan.md §I residual risks.
- **Worktree / branch:** none created at plan time. The run happens in
  a git worktree on its own branch (plan.md §0, §L); the overlap with
  SPEC-OPS-001 at `src/ops/OperationRunner.h:80-84` is handled by the
  rebase rule there.
- **Line numbers:** verified by reading each cited line in the working
  tree on 2026-12-05, re-verified at HEAD `a837234` after the audit
  (first pinned at `ce3369d`; `research.md` was written against
  `8d739e5`; no `src/` or `tests/` cited line moved between the three).
  Two corrections to `research.md` were made while planning:
  `movingIntoAFolderOfTheSameName` is at `tests/fileops.cpp:310`, not
  `:330`; `GuiDialogs::askOverwrite` spans `src/app/Dialogs.cpp:64-101`,
  not `:64-99`. SPEC-VIEW-001's merge moved the `CMakeLists.txt` lines:
  `app_core` spans `:21-84`, the CTest timeout is `:142`, the test list
  `:145-146` (they were `:21-82`, `:140`, `:143-144` in the first
  draft).
- **Baseline:** nobody has run the suite for this SPEC. `research.md`
  §7 has static counts only (fileops 23, operationrunner 9, dialogs 4,
  panewidget 40, mainwindow 38; test functions per binary, re-counted
  at `a837234`); plan.md §F makes the run phase record the real
  before-counts of the four binaries before the first edit, and every
  expected total is written as "before + N new".

## §E.1 Plan-phase Audit-Ready Signal

_<appended by the orchestrator after the plan audit passes>_

- plan_complete_at: 2026-12-05T11:40:00+01:00
- plan_status: audit-ready
- Plan audit: PASS at 0.91 on iteration 3 (Tier M needs 0.80).
  Iteration 1 scored 0.85 and FAIL (D1-D4 blocking, D5-D10 minor);
  iteration 2 scored 0.90 and FAIL on one new defect, D11; iteration 3
  re-audited the D11 delta and found no blocking finding. Reports:
  `.moai/reports/plan-audit/SPEC-CLASH-001-review-{1,2,3}.md`.
- Owner approval: the owner asked for the run on 2026-12-05 ("create
  worktree and /moai run CLASH-001 --solo") after the plan was shown
  with its assumptions unanswered; the run is taken as approval of the
  plan on those assumptions (name style `report 2.pdf`, one folder
  question per folder, a re-ask on a taken name).

## §E.2 Run-phase Evidence

### Baseline (before the first edit)

Built and run in the worktree `rust-commander-spec-clash-001`, branch
`WT-clash-choices`, on 2026-12-05, tree clean at `5e98737`. Qt's totals
count `initTestCase` and `cleanupTestCase` as passed, so these figures are
the static counts plus two, plus one skip in fileops (`trash` needs
`RC_TEST_TRASH=1`; it stays skipped through the run — "0 skipped" below
means no NEW skip):

| Binary | Totals (verbatim) |
|---|---|
| `test_fileops` | `Totals: 24 passed, 0 failed, 1 skipped, 0 blacklisted, 69ms` |
| `test_dialogs` | `Totals: 6 passed, 0 failed, 0 skipped, 0 blacklisted, 475ms` |
| `test_operationrunner` | `Totals: 11 passed, 0 failed, 0 skipped, 0 blacklisted, 1913ms` |
| `test_panewidget` | `Totals: 41 passed, 0 failed, 0 skipped, 0 blacklisted, 4553ms` |

Expected after each milestone = before + the new tests of plan §F:
M1 fileops +6; M2 fileops +4, dialogs +2; M3 fileops +9, dialogs +1;
M4 operationrunner +2, panewidget unchanged. Final: fileops 43 passed
(1 skipped), dialogs 9, operationrunner 13, panewidget 41.

### M1 — the namer and Keep both in the engine

**RED** (a compile error, accepted as the first RED for a new API — the
six tests of plan §F M1 reference `FileOps::Existing::KeepBoth`, which no
implementation declares yet). `cmake --build build`, verbatim:

```
/Users/chimin/Documents/script/rust-commander-spec-clash-001/tests/fileops.cpp:829:42: error: no member named 'KeepBoth' in 'FileOps::Existing'
/Users/chimin/Documents/script/rust-commander-spec-clash-001/tests/fileops.cpp:829:71: error: no member named 'KeepBoth' in 'FileOps::Existing'
/Users/chimin/Documents/script/rust-commander-spec-clash-001/tests/fileops.cpp:830:42: error: no member named 'KeepBoth' in 'FileOps::Existing'
/Users/chimin/Documents/script/rust-commander-spec-clash-001/tests/fileops.cpp:860:42: error: no member named 'KeepBoth' in 'FileOps::Existing'
/Users/chimin/Documents/script/rust-commander-spec-clash-001/tests/fileops.cpp:883:42: error: no member named 'KeepBoth' in 'FileOps::Existing'
/Users/chimin/Documents/script/rust-commander-spec-clash-001/tests/fileops.cpp:909:42: error: no member named 'KeepBoth' in 'FileOps::Existing'
/Users/chimin/Documents/script/rust-commander-spec-clash-001/tests/fileops.cpp:932:42: error: no member named 'KeepBoth' in 'FileOps::Existing'
/Users/chimin/Documents/script/rust-commander-spec-clash-001/tests/fileops.cpp:957:75: error: no member named 'KeepBoth' in 'FileOps::Existing'
/Users/chimin/Documents/script/rust-commander-spec-clash-001/tests/fileops.cpp:958:42: error: no member named 'KeepBoth' in 'FileOps::Existing'
9 errors generated.
```

**GREEN** implementation: the three enum values, `FileOps::Answer` with
its converting constructor, `OverwritePrompt::ask` returning `Answer` +
the new pure `askMerge` (minimal `return Cancel` bodies in `GuiDialogs`
and `Bridge` until M2/M3 bring the real dialogs), `decide` /
`clearTarget` rewritten by Keep both, `FileOps::nextFreeName`, the one
`ChecksumWindow` call site reading `answer.choice`, and the scripted
classes of `tests/helpers.h`, `tests/fileops.cpp`,
`tests/operationrunner.cpp`, `tests/panewidget.cpp` adapted to compile
with unchanged behaviour (converting constructor keeps every existing
`script = {...}` line compiling).

**GREEN** (verbatim `Totals:` of every binary run):

```
test_fileops:         Totals: 30 passed, 0 failed, 1 skipped, 0 blacklisted, 137ms
test_dialogs:         Totals: 6 passed, 0 failed, 0 skipped, 0 blacklisted, 762ms
test_operationrunner: Totals: 11 passed, 0 failed, 0 skipped, 0 blacklisted, 2535ms
test_panewidget:      Totals: 41 passed, 0 failed, 0 skipped, 0 blacklisted, 5757ms
```

fileops = before + 6, the other three unchanged, as expected. REFACTOR:
none needed beyond the plan's shape (the `decide` loop is the one new
structure; `copyEntry` / `moveEntry` take `to` by value so `clearTarget`
can rewrite it — recursion passes fresh temporaries, so by value is the
only spelling that binds).

### M2 — Rename in the engine and the dialog

**Pre-RED correction**: the engine-side Rename loop of `decide` had been
written in M1 (plan §E's "After" column names it there), ahead of its
failing tests. Per the TDD contract it was deleted before M2's RED —
from `decide` (the re-ask loop), from `clearTarget` (the `Rename` ->
`Target::Free` case) — so Rename fell to the default stopped path, and
was re-derived test-first in this milestone's GREEN. The first RED of
the four engine tests was the fixture compile error `no viable
overloaded '='` at `tests/fileops.cpp:1001/1027/1054/1082` (the script
list could not carry a name); fixed mechanically by typing
`Answers::script` as `QList<FileOps::Answer>` (the converting
constructor keeps every earlier `script = {...}` line compiling), and
the RED was then captured at runtime, verbatim:

```
FAIL!  : TestFileOps::renameWritesTheTypedName() 'FileOps::copy({source + "/report.pdf"}, target, answers, progress, &error)' returned FALSE. ()
FAIL!  : TestFileOps::aCancelAfterARenameWritesNothing() Compared values are not the same
FAIL!  : TestFileOps::theEngineReasksWhenTheNameIsTakenInBetween() 'FileOps::copy({source + "/report.pdf"}, target, answers, progress, &error)' returned FALSE. ()
FAIL!  : TestFileOps::theEngineFailsAfterThreeReasks() '!error.isEmpty()' returned FALSE. ()
Totals: 30 passed, 4 failed, 1 skipped, 0 blacklisted, 99ms
```

```
FAIL!  : TestDialogs::theOverwriteKeysSitOnItsButtons() 'keepBoth' returned FALSE. (the Keep both button is missing)
FAIL!  : TestDialogs::aTakenNameIsAskedForAgain() 'nameWasAskedFor' returned FALSE. ()
FAIL!  : TestDialogs::anInvalidNameIsAskedForAgain() 'nameWasAskedFor' returned FALSE. ()
Totals: 5 passed, 3 failed, 0 skipped, 0 blacklisted, 726ms
```

**GREEN**: the Rename loop re-derived in `decide` and `clearTarget` (the
end state is byte-identical to the code M1 had carried ahead; the RED
above is the proof of the test-first derivation, and the git delta of
M2's engine side is therefore empty — the test and dialog side carries
the diff), the two new buttons and the name loop in
`GuiDialogs::askOverwrite` / `askForNewName`, and
`theOverwriteKeysSitOnItsButtons` extended with the two new captions and
letters (AC-022; it keeps its slot). Verbatim `Totals:` of every binary
run:

```
test_fileops:         Totals: 34 passed, 0 failed, 1 skipped, 0 blacklisted, 111ms
test_dialogs:         Totals: 8 passed, 0 failed, 0 skipped, 0 blacklisted, 474ms
test_operationrunner: Totals: 11 passed, 0 failed, 0 skipped, 0 blacklisted, 1843ms
test_panewidget:      Totals: 41 passed, 0 failed, 0 skipped, 0 blacklisted, 4106ms
```

fileops = before + 10, dialogs = before + 2, the other two unchanged, as
expected. No assertion was weakened while stabilising the two real-modal
tests; the drive mechanics alone changed, twice:
- a synthesized plain letter key does not arrive at a button whose
  shortcut is the two-sequence "N, Ctrl+N" (it arms the chord and is
  swallowed, and the next Esc with it — the first attempt hung the modal
  loop for that reason). The tests now click the Rename… button
  directly; the letters themselves stay pinned by
  `theOverwriteKeysSitOnItsButtons`.
- keys sent to the `QInputDialog` are only answered on Return and Esc
  (it is a plain `QDialog` there); the typed name goes to its
  `QLineEdit` child, seeded by `selectAll()` + `keyClicks`, and both
  callbacks fall back null-safely.

### M3 — the folder question

**RED** (runtime failures: the engine merges silently and never calls
`askMerge`, and `GuiDialogs::askMerge` is M1's `return Cancel` stub —
no new API was needed by the tests, so no compile RED). Verbatim:

```
FAIL!  : TestFileOps::mergeOnCopyIsAskedOnceAndMerges() Compared values are not the same
FAIL!  : TestFileOps::mergeOnMoveLeavesSkippedFilesBehind() Compared values are not the same
FAIL!  : TestFileOps::replaceOnCopyRemovesTheDestinationFirst() Compared values are not the same
FAIL!  : TestFileOps::replaceOnMoveMovesTheFolderInWhole() Compared values are not the same
FAIL!  : TestFileOps::skipLeavesBothSidesAlone() Compared values are not the same
FAIL!  : TestFileOps::cancelInTheFolderQuestionStopsTheJob() '!FileOps::copy({source + "/one", source + "/two"}, target, answers, progress, &error)' returned FALSE. ()
FAIL!  : TestFileOps::deeperFoldersMergeSilently() Compared values are not the same
FAIL!  : TestFileOps::anAllAnswerReplacesOrSkipsTheFolderWithoutAsking() Compared values are not the same
Totals: 35 passed, 8 failed, 1 skipped, 0 blacklisted, 121ms
```

```
FAIL!  : TestDialogs::theFolderQuestionKeysSitOnItsButtons() Compared values are not the same
Totals: 8 passed, 1 failed, 0 skipped, 0 blacklisted, 518ms
```

`aSymlinkAtTheNameIsAskedTheOldWay` passes in RED and in GREEN: it
guards today's behaviour (a link at the folder's name gets the file
question) against this milestone's change, exactly as AC-020 words it.

**GREEN**: the folder branches of `copyEntry` / `moveEntry` ask for the
job's own items (`depth == 0`) through `Engine::decideAboutFolder` —
OverwriteAll -> Replace, SkipAll -> Skip, then the answer remembered
under the cleaned destination path, then the question — with Merge
keeping today's path byte for byte, Replace deleting the destination
before anything is written (the move falls through to the whole-item
path, the copy creates the folder fresh), Skip leaving both sides and,
on a move, the source folder untouched, Cancel an empty error;
`GuiDialogs::askMerge` is the small modal of plan §D. Verbatim
`Totals:` of every binary run:

```
test_fileops:         Totals: 43 passed, 0 failed, 1 skipped, 0 blacklisted, 95ms
test_dialogs:         Totals: 9 passed, 0 failed, 0 skipped, 0 blacklisted, 576ms
test_operationrunner: Totals: 11 passed, 0 failed, 0 skipped, 0 blacklisted, 1750ms
test_panewidget:      Totals: 41 passed, 0 failed, 0 skipped, 0 blacklisted, 4487ms
```

fileops = before + 19 and dialogs = before + 3 — the plan's final
figures for both — with the other two binaries unchanged. REFACTOR:
none needed. Two notes for the reviewer:
- The plan names `QStringList m_askedMerge` as the memory of answered
  destinations; the answers themselves need a place, so a parallel
  `QList<FileOps::Existing> m_mergeAnswers` sits beside it (plan gap
  filled, not a decision reopened).
- Three existing tests answer the new folder question with Merge so
  they keep exercising exactly what they pinned before the question
  existed: `mergesIntoAFolderOfTheSameName` and
  `movingIntoAFolderOfTheSameName` (both scenarios each) and the
  reviewer's `reviewCrossVolumeMoveKeepsWhatWasSkipped` — without the
  answer the move stopped at the question and that test passed
  vacuously. Their assertions are unchanged.

### M4 — the GUI-thread hand-off carries a name, and the helpers

**RED** (compile errors — the scripted class cannot yet carry a Rename's
name in its script, and records no thread for the folder question).
`cmake --build build`, verbatim:

```
/Users/chimin/Documents/script/rust-commander-spec-clash-001/tests/operationrunner.cpp:348:22: error: no viable overloaded '='
/Users/chimin/Documents/script/rust-commander-spec-clash-001/tests/operationrunner.cpp:380:24: error: no member named 'mergeAskedOn' in '(anonymous namespace)::ScriptedDialogs'
2 errors generated.
```

**GREEN**: `OperationRunner` widened — `askMergeOnGuiThread` beside
`askOnGuiThread` (plan §E), both delegating to one
`askGuiThreadQuestion(merge, path)` hand-off whose queued lambda
captures the question kind and calls `askOverwrite` or `askMerge`; the
helper is declared after the five-member group with its own comment
(OPS-001 merge stays clean); `Bridge::askMerge` forwards; the abandon
path is untouched. The scripted class of `tests/operationrunner.cpp`
carries `Answer` items in its script and records `mergeAskedOn`;
`tests/panewidget.cpp`'s class keeps its M1 shape (`Answer{Cancel}`,
`askMerge` -> Cancel) with unchanged behaviour. Verbatim `Totals:` of
every binary run:

```
test_operationrunner: Totals: 13 passed, 0 failed, 0 skipped, 0 blacklisted, 1872ms
test_panewidget:      Totals: 41 passed, 0 failed, 0 skipped, 0 blacklisted, 5208ms
test_fileops:         Totals: 43 passed, 0 failed, 1 skipped, 0 blacklisted, 96ms
test_dialogs:         Totals: 9 passed, 0 failed, 0 skipped, 0 blacklisted, 565ms
```

operationrunner = before + 2 and the other three at their final
figures. The existing `reviewGoesAwayWhileAQuestionIsWaiting` kept
passing (AC-025's second half): the destructor still yields Cancel in
under a second.

### AC matrix (final)

Every AC PASS on the branch tip `7f49fed`; the binary and test that
show it:

| AC | Status | Binary :: test |
|---|---|---|
| AC-001 | PASS | `test_fileops` :: `keepBothWritesTheNextFreeName` |
| AC-002 | PASS | `test_fileops` :: `keepBothPutsAFolderBesideAFileOfTheSameName` |
| AC-003 | PASS | `test_fileops` :: `keepBothNamesADotfileWhole` |
| AC-004 | PASS | `test_fileops` :: `aCaseOnlyDifferenceCountsAsTaken` (ran; the QSKIP branch was not taken on this APFS volume) |
| AC-005 | PASS | `test_fileops` :: `keepBothSkipsNumbersThatAreTaken` |
| AC-006 | PASS | `test_fileops` :: `replaceAllStillOverwritesAfterItIsChosen` |
| AC-007 | PASS | `test_fileops` :: `renameWritesTheTypedName` |
| AC-008 | PASS | `test_dialogs` :: `aTakenNameIsAskedForAgain` |
| AC-009 | PASS | `test_dialogs` :: `anInvalidNameIsAskedForAgain` |
| AC-010 | PASS | `test_fileops` :: `aCancelAfterARenameWritesNothing` |
| AC-011 | PASS | `test_fileops` :: `theEngineReasksWhenTheNameIsTakenInBetween` |
| AC-012 | PASS | `test_fileops` :: `theEngineFailsAfterThreeReasks` |
| AC-013 | PASS | `test_fileops` :: `mergeOnCopyIsAskedOnceAndMerges` |
| AC-014 | PASS | `test_fileops` :: `mergeOnMoveLeavesSkippedFilesBehind` |
| AC-015 | PASS | `test_fileops` :: `replaceOnCopyRemovesTheDestinationFirst` |
| AC-016 | PASS | `test_fileops` :: `replaceOnMoveMovesTheFolderInWhole` |
| AC-017 | PASS | `test_fileops` :: `skipLeavesBothSidesAlone` |
| AC-018 | PASS | `test_fileops` :: `cancelInTheFolderQuestionStopsTheJob` |
| AC-019 | PASS | `test_fileops` :: `deeperFoldersMergeSilently` |
| AC-020 | PASS | `test_fileops` :: `aSymlinkAtTheNameIsAskedTheOldWay` (ran on macOS; the Windows QSKIP branch was not taken) |
| AC-021 | PASS | `test_fileops` :: `anAllAnswerReplacesOrSkipsTheFolderWithoutAsking` |
| AC-022 | PASS | `test_dialogs` :: `theOverwriteKeysSitOnItsButtons` (extended: Keep both on `K, Ctrl+K`, Rename… on `N, Ctrl+N`; the four old letters and the default button unchanged) |
| AC-023 | PASS | `test_dialogs` :: `theFolderQuestionKeysSitOnItsButtons` |
| AC-024 | PASS | `test_operationrunner` :: `aRenameAnswerCarriesTheNameAcrossTheThread` |
| AC-025 | PASS | `test_operationrunner` :: `theFolderQuestionIsAskedOnTheGuiThread`; `reviewGoesAwayWhileAQuestionIsWaiting` stays green (destructor < 1 s, worker gets Cancel) |
| AC-026 | PASS (indirect, §D.4) | the adapted `ChecksumWindow::saveChecksumFile` call site compiles with every build and was reviewed in this run: it reads `answer.choice`, honours only Overwrite and OverwriteAll, and treats every other answer, Keep both included, as "do not save" |

ac_pass_count = 26, ac_fail_count = 0. The pre-existing skip in
`test_fileops` (`trash` behind `RC_TEST_TRASH=1`) stayed skipped
through the run; the suite ran it with the flag set and it passed there.

## §E.3 Run-phase Audit-Ready Signal

```yaml
run_complete_at: 2026-12-05T11:58:54+01:00
run_commit_sha: 7f49fed
run_status: complete
ac_pass_count: 26
ac_fail_count: 0
new_warnings_or_lints_introduced: none
total_run_phase_files: 12
m1_to_m4_commit_strategy: one commit per milestone (M1 7331384, M2 9e9aca2, M3 b75c89e, M4 7f49fed)
```

No lint/format toolchain exists in this repository; the only compiler
warnings in the build are the two pre-existing ones in
`tests/mainwindow.cpp` (multi-character constant) and
`tests/compare.cpp` (deprecated `qWarn`), both outside this SPEC's
files.

## §E.4 Sync-phase Audit-Ready Signal

```yaml
sync_complete_at: 2026-12-05T20:45:00+01:00
merge_commit_sha: afbe4ec
sync_docs_commit_sha: 9b7dbbc
status: completed
docs_updated: README.md, .moai/project/product.md, .moai/project/structure.md
independent_sync_audit: PASS, 98/100 (Functionality 100, Security 100, Craft 90, Consistency 100), on the code as merged at afbe4ec; report .moai/reports/quality/SPEC-CLASH-001-sync-review-1.md
```

- **Merge with `main`:** `main` had moved on and held the merged
  `SPEC-OPS-001` (pause and resume), which adds its members at the same
  two places in `src/ops/OperationRunner.h` and its nine tests at the
  same place in `tests/operationrunner.cpp`. `main` was merged into the
  branch (`140a83b`), both conflicts resolved by keeping both sides.
- **Deviation from plan §G:** the `@MX:NOTE` on `m_answer` had been put
  inside the five-member group; it now sits above the group, as the plan's
  check asks.
- **Verified by the orchestrator on `main` after the merge (`afbe4ec`):**
  build exit 0; `test_fileops` `Totals: 43 passed, 0 failed, 1 skipped`;
  `test_dialogs` `Totals: 9 passed, 0 failed, 0 skipped`;
  `test_operationrunner` `Totals: 21 passed, 0 failed, 1 skipped` (nine
  of them SPEC-OPS-001's; its trash test skips outside the suite run);
  `test_panewidget` `Totals: 44 passed, 0 failed, 0 skipped`; suite
  `100% tests passed, 0 tests failed out of 17`.

## §E.5 Follow-up after the owner tried the app

The owner copied one file and saw *Replace all* and *Skip all* on a
question that can be asked once. Asked, they chose to hide the two
buttons for a single plain file. Done outside the SPEC's scope, as its
own branch `WT-clash-single-file` off `main`, tests first.

- **Change:** the engine tells the question whether the job can ask
  again (`OverwritePrompt::ask(target, canAskAgain)`, false when the job
  is one plain file: not several items and no folder among them); the
  question crosses the same hand-off with that flag, and
  `GuiDialogs::askOverwrite` leaves the two buttons out when it is
  false. Both new methods have defaults, so the scripted prompt classes
  of the tests and the checksum window's call site are unchanged.
- **RED:** a compile error, the first RED of a new interface:
  `tests/dialogs.cpp: too many arguments to function call` and
  `tests/fileops.cpp: only virtual member functions can be marked
  'override'`.
- **GREEN:** `test_fileops` `Totals: 46 passed, 0 failed, 1 skipped`
  (three new: `aSingleFileIsAskedWithoutAll`,
  `severalFilesAreAskedWithAll`, `aSingleFolderIsAskedWithAll`);
  `test_dialogs` `Totals: 10 passed, 0 failed, 0 skipped`
  (`aSingleFileIsNotOfferedAll`).
- **Commits:** `0ba85eb` on the branch; merged into `main` at
  `66617ad`. Verified on `main` after the merge: build exit 0, suite
  `100% tests passed, 0 tests failed out of 17`.
- **Not audited independently:** the audit of §E.4 ran on the code as
  merged at `afbe4ec`, before this change.

## Plan audit

- Iteration 1 (FAIL, 0.85): AC-014 claimed a moved source folder is
  always gone; the name loop was cited to the wrong section; two static
  test counts were off by one or two; the overlap section named one
  SPEC where two touch the files. All fixed in 0.2.0.
- Iteration 2 (FAIL, 0.90): every earlier defect resolved; one new
  defect, D11: the overlap section said SPEC-OPS-001 changes no test
  program, while it adds nine slots to `tests/operationrunner.cpp`.
- Iteration 3 (PASS, 0.91): D11 fixed in plan.md §0; nothing else
  moved.
