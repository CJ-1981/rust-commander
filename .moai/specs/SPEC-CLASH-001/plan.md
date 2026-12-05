# SPEC-CLASH-001 — Implementation Plan

Tier M. Development mode: `tdd` (`quality.yaml`
`constitution.development_mode`), applied as RED -> GREEN per milestone.
Line numbers are those of the working tree on 2026-12-05, re-verified at
HEAD `a837234` after the plan audit (first pinned at `ce3369d`; no
`src/` or `tests/` line moved between the two; `CMakeLists.txt` moved,
see §E). The two places where `research.md` drifted are recorded in
`progress.md`.

## §0 Precondition

- One writer at a time: the roadmap's "In progress" table carries this
  SPEC; the run phase updates the row before it starts.
- The run happens in a git worktree on its own branch, created when the
  run starts — not at plan time, and not in this checkout.
- Overlaps, read from the In-progress table at this revision
  (2026-12-05, HEAD `a837234`). Every SPEC in the table that touches a
  file of §J is named; the ones that do not are marked so.
  - **SPEC-OPS-001** (in the table as `run`, its own worktree
    `rust-commander-spec-ops-001`): in `src/` it changes
    `src/ops/OperationRunner.{h,cpp}` only — a second mutex group
    beside the answer members at `:80-84` (its plan §E), a notify in the
    destructor (`:86-100`) and a hold check at the top of `Bridge::tick`.
    It also adds nine test slots to `tests/operationrunner.cpp` (its
    plan §E, §F and §J), a file this SPEC edits too, so the two overlap in
    that test file as well. This SPEC changes `m_answer`'s type at `:84`
    in place, adds no member inside the group, and widens the lambda at
    `:193-220`. Whoever runs second rebases onto the other's branch
    before starting; the expected conflicts, if any, are that one line
    at `:84` and the test-slot list of `tests/operationrunner.cpp`.
  - **OPS-002** (in the table as `plan` in this checkout;
    `.moai/specs/SPEC-OPS-002/` exists with its `interview.md`, no plan
    yet): its brief targets the same `src/ops/OperationRunner.{h,cpp}`
    (the queue and the progress window; `Job` at `:50-56`),
    `FileOps::Progress::tick` (`src/ops/FileOps.h:31-38` — the header
    this SPEC edits, elsewhere in it), and "the test helpers that wait
    on `OperationRunner::finished`" (its interview names
    `tests/operationrunner.cpp:174-319` and `tests/panewidget.cpp:79` —
    the two binaries whose scripted prompt classes this SPEC adapts).
    The roadmap's CLASH-001 brief advises planning after OPS-002 "so the
    two agree on where the prompt lives". With no OPS-002 plan yet the
    overlap is by file, not by line: the OperationRunner and FileOps
    lines this SPEC edits (`:65`, `:84`, `:193-220`; the enum and
    `Engine`) are not the ones the interview names. The rule is the
    same: whoever runs second rebases on the other's result first, and
    the run phase re-reads OPS-002's plan before the first edit if it
    exists by then.
  - **SPEC-WORK-001** and **SPEC-THUMB-001** (both `run` in their own
    worktrees): Workspaces (`src/app/Settings.*`, a menu) and the
    thumbnail path (`src/panels/FileModel.*`, `FileView.*`) touch no
    file of §J. No overlap.
- Nothing else in the table touches `src/ops/FileOps.*`,
  `src/app/Dialogs.*`, `src/tools/ChecksumWindow.cpp`, `tests/helpers.h`
  or the four test programs of §J. Of those, only `tests/operationrunner.cpp`
  is touched by another SPEC in the table (SPEC-OPS-001, above);
  `tests/fileops.cpp`, `tests/dialogs.cpp` and `tests/panewidget.cpp`
  are this SPEC's alone.

## §A Context

See `spec.md` §A-§B and `research.md`. The change is one enum and one
struct in `FileOps.h`, a widened prompt interface (`ask` returns a
choice plus an optional name; one new virtual for the folder question),
the namer as a free function in `FileOps`, the folder branch of
`Engine::copyEntry` / `Engine::moveEntry` learning to ask, the hand-off
in `OperationRunner` carrying a name, the two dialogs in `Dialogs.cpp`,
one call site in `ChecksumWindow.cpp`, and the four scripted prompt
classes of the tests. No new file, no new test binary, no menu, no
`PaneWidget`.

Roadmap: this SPEC is Stage B "File operations"
(`.moai/plans/roadmap.md:97`), an Epic-like grouping — OPS-001, OPS-002,
CLASH-001, UNDO-001, "the clash choices are a prerequisite for sync" —
not a Sprint. The CLASH-001 brief is at `roadmap.md:156-165`. The
frontmatter's `depends_on: SPEC-CLIP-001` is conceptual: CLIP-001 made
the scripted prompt helpers of `tests/helpers.h` the shape every test
suite shares, and its paste path is one of the callers this SPEC covers.

## §B Decision 1 (most likely to change): the answer type and the prompt interface

- `FileOps::Existing` gains three values: `KeepBoth`, `Rename`, `Merge`.
  `Merge` comes only from the folder question; the file question never
  returns it.
- A small struct carries the name a Rename typed:
  `struct Answer { Existing choice = Existing::Cancel; QString name; }`
  with a converting constructor `Answer(Existing, QString = {})`. The
  converting constructor is what keeps every existing scripted line
  (`answers.script = {FileOps::Existing::Overwrite}` and friends at
  `tests/fileops.cpp:164-758`, `tests/operationrunner.cpp:118-238`)
  compiling unchanged: an `Existing` converts to an `Answer` with an
  empty name.
- `OverwritePrompt::ask(const QString &target)` returns `Answer`. One
  new pure virtual beside it: `Existing askMerge(const QString &folder)`,
  which returns only Merge, Overwrite (Replace), Skip or Cancel — the
  existing enum values carry the folder answers, no new folder enum.
- `Dialogs::askOverwrite` returns `Answer`; `Dialogs::askMerge` is the
  new pure virtual; `GuiDialogs` implements both.
- `OperationRunner::askOnGuiThread` returns `Answer`; a private
  `askMergeOnGuiThread(folder)` sits beside it. Both funnel into the one
  queued hand-off: the lambda captures the path and which question it
  is, calls `m_dialogs.askOverwrite` or `m_dialogs.askMerge`, and stores
  the `Answer` under `m_mutex`. `m_answer`'s type at
  `OperationRunner.h:84` widens to `FileOps::Answer` — a one-line change
  inside the `:80-84` group, no line added, so OPS-001's insertion
  beside it merges. If the run phase ends up wanting a further member,
  it is declared after the group with its own comment, never inside.
  The mutex keeps guarding only the two short hand-offs and is never
  held while a dialog is up; the abandon path
  (`OperationRunner.cpp:86-100`, destructor -> Cancel) is unchanged.
- Rename is offered on every file question, whatever sits at the target
  (a file, a link, a folder occupied by a file); it is not offered on
  the folder question. The dialog stays dumb: it does not inspect what
  is at the target, so no per-type button sets.

Rejected: a separate `MergeChoice` enum (a second four-value enum to
keep in step with `Existing` forever); a `bool merge` out-parameter on
`ask` (the folder question is a different dialog, not a flag); carrying
the name in a side channel (a second mutex would race with the first).

## §C Decision 2: what each answer means in the engine

- Keep both: nothing existing is touched; the engine computes
  `FileOps::nextFreeName(folder, name)` and writes the item under it.
  It sets no "all" flag, so the next clash is asked again (REQ-CLASH-016).
- Rename: the engine re-checks the typed name with
  `fs::exists(fs::symlink_status(...))` — the file system's own terms,
  so a case-only difference counts as taken on APFS and NTFS. Taken:
  ask again, at most three times; still taken after the third re-ask:
  fail with a non-empty error, nothing written. Cancel inside the
  dialog's loop arrives as `Answer{Cancel}` and stops the job with an
  empty error.
- Folder meets folder (a real directory at the target, not a symlink):
  asked once per destination folder, per job. Merge is today's path,
  byte for byte. Replace is `fs::remove_all(destination)` **before
  anything is written** — the destination is deleted and there is no
  undo — then the source is copied in, or on a move it goes over whole
  through the existing rename-on-same-volume path. Skip returns at
  once: both sides stay as they are, and on a move
  `fs::remove(from)` (`FileOps.cpp:487`) does not run. Cancel is
  `fail(error, {})`: the job stops with an empty error.
- Folders deeper inside (`depth > 0`) keep merging silently; only the
  job's own items trigger the question. A symlink or a file at the
  folder's name goes to `clearTarget` and the file question, as today.
- The "all" flags stay per job, as today, and keep short-circuiting in
  `decide`. Chosen reading of the decisions, applied to the folder
  branch: with OverwriteAll in force the folder is Replaced without
  asking, with SkipAll it is Skipped — the flags govern every target of
  the job, and "Replace all and Skip all, once chosen, are not
  interrupted" then holds for folders too. Rejected alternative (the
  folder question asked despite a flag): a single clash must not re-open
  a job the user has already ruled on, and AC-021 pins the no-ask
  behaviour; if the owner wants the ask anyway, that is a requirement
  change (REQ-CLASH-006/016), not an implementer's choice.
- The question and its answer are remembered per destination folder
  (`QStringList m_askedMerge` in `Engine`, cleaned absolute paths). A
  second source item that meets the same destination follows the stored
  answer instead of asking again. This edge is recorded as residual
  risk R-2, not tested.
- `clearTarget` takes the destination by reference so `decide` can
  rewrite it: Keep both and Rename replace the file name and return
  `Target::Free`; the write path below is otherwise untouched.

## §D Decision 3: the Keep both name, and the two dialogs

- The namer is `QString FileOps::nextFreeName(const QString &folder,
  const QString &name)`, declared beside `isAllowedName`
  (`FileOps.h:86`) and defined after it (`FileOps.cpp:761-795`). It is
  the one place that computes "name 2"; the engine reaches it and the
  dialog can. `PaneWidget::unusedName` is NOT reused (no extension
  split) and NOT changed.
- The file question keeps its box and its five buttons and gains two:
  Keep both (`K, Ctrl+K`) and Rename… (`N, Ctrl+N`), the letters R, S,
  A and L being taken. Button order: Replace, Skip, Keep both, Rename…,
  Replace all, Skip all, with the standard Cancel; Return stays on
  Replace, Esc on Cancel. Rename… closes the box (any button click ends
  a `QMessageBox::exec`) and runs the name loop of §E.1-C in a
  `QInputDialog`; cancelling the loop is `Answer{Cancel}` — the job
  stops with an empty error.
- The folder question is its own small modal (`GuiDialogs::askMerge`):
  title "Already there", text saying a folder with this name is already
  there, the folder path as the informative text; buttons Merge
  (default, so Return), Replace (`R, Ctrl+R`), Skip (`S, Ctrl+S`) and
  the standard Cancel (Esc).

## §E File-by-file plan (file:line before the edit)

| Site | Today | After |
|---|---|---|
| `src/ops/FileOps.h:14-20` | `Existing`: five answers | beside them `KeepBoth`, `Rename`, `Merge`, with a comment that Merge comes only from the folder question |
| `src/ops/FileOps.h:22` | `MoveOptions` follows the enum | before it: `struct Answer { Existing choice = Existing::Cancel; QString name; }` with the converting constructor `Answer(Existing, QString = {})` |
| `src/ops/FileOps.h:41-46` | `ask` returns `Existing` | returns `FileOps::Answer`; new pure `virtual Existing askMerge(const QString &folder) = 0;` |
| `src/ops/FileOps.h:86` | `isAllowedName` declaration | beside it: `QString nextFreeName(const QString &folder, const QString &name);` |
| `src/ops/FileOps.cpp:198-202` | Engine members: the two "all" bools, `m_done`, `m_totals` | beside the bools: `QStringList m_askedMerge` (destinations the folder question was answered for; one job) |
| `src/ops/FileOps.cpp:263-288` | `decide` switches on five answers; the flags short-circuit; Cancel is `fail(error, {})` | widened: `KeepBoth` computes `nextFreeName` and rewrites the path, `Rename` re-checks the name and re-asks (at most three times, then a non-empty error); the flags keep short-circuiting; `Merge` never arrives here |
| `src/ops/FileOps.cpp:290-306` | `clearTarget(fs::path to)` asks, removes on Overwrite (`fs::remove_all` at `:300`) | takes `fs::path &to` so `decide` can rewrite the name; the rest as today |
| `src/ops/FileOps.cpp:399-421` | copy's folder branch merges silently (`merge = true` at `:404`) | flags first (OverwriteAll -> Replace, SkipAll -> Skip), then the stored answer for the destination, else `m_prompt->askMerge`; Merge keeps `:404`'s path; Replace -> `fs::remove_all` + `create_directory` and the contents go in; Skip -> return true |
| `src/ops/FileOps.cpp:468-489` | move's folder branch merges silently; `fs::remove(from)` at `:487` | same question; Replace -> `fs::remove_all` and fall through to the whole-item path (rename on the same volume); Skip -> return true without `fs::remove(from)`; Merge keeps today's path including `:487` |
| `src/ops/FileOps.cpp:761-795` | `isAllowedName` | after it: `nextFreeName` per §E.1-A |
| `src/app/Dialogs.h:31` | `askOverwrite` returns `Existing` | returns `FileOps::Answer`; new pure `virtual Existing askMerge(const QString &folder) = 0;` |
| `src/app/Dialogs.cpp:64-101` | `askOverwrite`: five buttons, R/S/A/L, default Replace | two more buttons, Keep both (`K, Ctrl+K`) and Rename… (`N, Ctrl+N`); Rename… runs the validation loop of §E.1-C; new `GuiDialogs::askMerge` per §D; `#include <filesystem>` and the `toPath` spelling of the target's folder for the existence check |
| `src/ops/OperationRunner.h:65` | `askOnGuiThread` returns `Existing` | returns `FileOps::Answer`; beside it `FileOps::Existing askMergeOnGuiThread(const QString &folder);` |
| `src/ops/OperationRunner.h:80-84` | `m_mutex`, `m_answerGiven`, `m_answered`, `m_abandoned`, `m_answer` | `m_answer`'s type at `:84` becomes `FileOps::Answer` — one line changed, none added inside the group (OPS-001 inserts its second group here); any further member goes after the group with its own comment |
| `src/ops/OperationRunner.cpp:67-70` | `Bridge::ask` forwards to `askOnGuiThread` | returns `Answer`; new `Bridge::askMerge` override forwards to `askMergeOnGuiThread` |
| `src/ops/OperationRunner.cpp:193-220` | the queued lambda calls `m_dialogs.askOverwrite(target)` and stores an `Existing` | the lambda captures the path and the question kind, calls `askOverwrite` or `askMerge`, stores an `Answer` under `m_mutex`; mutex never held while a dialog is up; the abandon path (`:86-100`) unchanged |
| `src/tools/ChecksumWindow.cpp:1217-1222` | `answer != Overwrite && answer != OverwriteAll` -> do not save | reads `answer.choice`; the rule and the words stay; every other answer, Keep both included, is "do not save" |
| `tests/helpers.h:110-119` | `ScriptedDialogs::askOverwrite` pops an `Existing` | returns `Answer` (script items convert); new `askMerge` override with its own script list and a `mergeTargets` record |
| `tests/fileops.cpp:22-37` | `Answers::ask` pops an `Existing` | returns `Answer`; new `askMerge` override; the eleven existing `script = {...}` lines (`:164`, `:178`, `:207`, `:215`, `:222`, `:231`, `:321`, `:332`, `:567`, `:747`, `:758`) keep compiling through the converting constructor |
| `tests/dialogs.cpp:33-43`, `:109-124` | the overwrite modal test asserts four captions and letters | `overwriteClosedWithEscape` returns `Answer`; the test asserts the two new captions and letters too; new folder-question test beside it |
| `tests/operationrunner.cpp:21-49` | scripted dialogs pop an `Existing` | `askOverwrite` returns `Answer`, new `askMerge`; the existing scripts (`:118`, `:205`, `:238`) unchanged |
| `tests/panewidget.cpp:40-62` | scripted dialogs return `Existing::Cancel` | returns `Answer{FileOps::Existing::Cancel}`; no behaviour change |
| `CMakeLists.txt:145-146` | 17 test names | unchanged — no new source or test file |

## §E.1 The two algorithms

A. The Keep both name — `FileOps::nextFreeName(folder, name)`:

1. Split the name at its last dot; when there is no dot, or the only dot
   is the first character, base = the whole name and there is no
   extension (`.gitignore` stays whole; `.config.json` splits as
   `.config` + `.json`).
2. For n = 2, 3, 4, …: candidate = `base n` + extension
   (`report 2.pdf`). The first candidate that is free wins.
3. Free means `!fs::exists(fs::symlink_status(folder/candidate))`: the
   file system's own terms, so a candidate that differs only by case
   from something there counts as taken on APFS and NTFS.
4. Nothing is created; the function only names. The engine writes under
   the name it got.

B. The folder question — the folder branch of `Engine::copyEntry` /
   `Engine::moveEntry`:

1. A real directory at the target (`fs::is_directory(to)` and not
   `fs::is_symlink(to)`) is what triggers it; a symlink or a file goes
   to `clearTarget` and the file question, as today.
2. With OverwriteAll in force: Replace, no ask. With SkipAll: Skip, no
   ask (§C).
3. Otherwise, when the destination is not in `m_askedMerge`: ask
   (`m_prompt->askMerge`), remember the answer under the cleaned
   destination path.
4. Merge: today's path — the contents go in one by one, each existing
   file asked about by `clearTarget`, deeper folders silent; on a move
   the source folder is gone only when nothing in it was skipped (the
   bare `fs::remove(from)` at `:487` fails silently on a non-emptied
   folder, and what was skipped stays behind with it;
   `tests/fileops.cpp:320-325` pins this).
5. Replace: `fs::remove_all(destination)` before anything is written;
   the copy creates the folder and fills it; the move falls through to
   the whole-item path.
6. Skip: return at once — nothing on either side is touched; on a move
   `fs::remove(from)` does not run.
7. Cancel: `fail(error, {})` — the job stops with an empty error.
8. Rename is not offered here; `askMerge` returns only Merge, Overwrite
   (Replace), Skip, Cancel.

C. The rename name loop — `GuiDialogs::askOverwrite`, after Rename… is
   clicked (REQ-CLASH-004; the engine-side bound is REQ-CLASH-005):

1. The box has closed (any button click ends a `QMessageBox::exec`); a
   `QInputDialog` asks for the name over the same parent, seeded with
   the target's file name. The folder every check below runs against is
   the folder of the target path the question carries.
2. A name is accepted only when `FileOps::isAllowedName` allows it; when
   the validator refuses, its reason is shown (the label changes) and
   the loop asks again.
3. A name is accepted only when nothing with that name exists in that
   folder — existence as the file system reports it,
   `fs::exists(fs::symlink_status(...))`, so a case-only difference
   counts as taken where the file system ignores case (H-4); when it is
   taken, that is said and the loop asks again.
4. The loop has no ask count: it is the user typing. The engine's bound
   (at most three re-asks, then a non-empty error) starts only after
   the dialog has answered.
5. Cancel (or `Esc`) in the loop answers `Answer{Cancel}`: the job stops
   with an empty error and nothing has been written.

## §F Milestones (RED -> GREEN)

Rules for every milestone: write the test first, build, record the
failure in `progress.md` §E.2, then the code. A compile error is
accepted as the first RED for a new API.

Before the first edit, the run phase builds and runs the binaries this
SPEC touches — `test_fileops`, `test_dialogs`, `test_operationrunner`
and `test_panewidget` (its scripted class changes shape) — and records
the real before-counts in `progress.md` §E.2. Nobody has run the suite
for this SPEC: `research.md` §7 has static counts only, re-counted at
HEAD `a837234` (fileops 23, operationrunner 9, dialogs 4, panewidget 40,
mainwindow 38), and the recorded figures of SPEC-CLIP-001 differ from a
static count. Every expected total below
is written as "before + N new" against the recorded figures, never
against the static counts.

### M1 — the namer and Keep both in the engine (AC-001..006)

RED: six tests in `tests/fileops.cpp`:

| Test | Notes |
|---|---|
| `keepBothWritesTheNextFreeName` | a file clash answered Keep both twice in one job -> `report 2.pdf`, then `report 3.pdf`; the original is untouched |
| `keepBothPutsAFolderBesideAFileOfTheSameName` | source folder `photos`, a FILE named `photos` at the target -> the folder is written as `photos 2` |
| `keepBothNamesADotfileWhole` | `.gitignore` -> `.gitignore 2`, not `.gitignore 2.gitignore` |
| `aCaseOnlyDifferenceCountsAsTaken` | `report.txt` at the target, source `REPORT.TXT`: the question comes up on a case-insensitive system and Keep both writes `REPORT 2.TXT`; QSKIP on a case-sensitive system |
| `keepBothSkipsNumbersThatAreTaken` | `report 2.txt` already there -> `report 3.txt` |
| `replaceAllStillOverwritesAfterItIsChosen` | script `[OverwriteAll]`, two clashes -> one ask, both overwritten; Keep both never reached |

GREEN: the enum values, `Answer`, the prompt interface, `decide` /
`clearTarget`, `nextFreeName`. Expected: `test_fileops`
`Totals: <before + 6> passed, 0 failed, 0 skipped`.

### M2 — Rename in the engine and the dialog (AC-007..012, AC-022)

RED, `tests/fileops.cpp` (the script items carry names):

| Test | Notes |
|---|---|
| `renameWritesTheTypedName` | script `[{Rename, "moved.txt"}]` -> written as `moved.txt` |
| `aCancelAfterARenameWritesNothing` | script `[{Rename, <taken>}, Cancel]` -> two asks, empty error, nothing written, nothing existing touched |
| `theEngineReasksWhenTheNameIsTakenInBetween` | script `[{Rename, <taken>}, {Rename, "free.txt"}]` -> two asks, written under `free.txt` |
| `theEngineFailsAfterThreeReasks` | script four times `{Rename, <taken>}` -> four asks, error non-empty, nothing written |

RED, `tests/dialogs.cpp` (the real modal, zero-timer pattern of
`tests/dialogs.cpp:28-40`): `aTakenNameIsAskedForAgain` and
`anInvalidNameIsAskedForAgain` — find the box, type into its edit,
Return; the box is still up; Esc -> the call returns Cancel.

GREEN: the `Answer` widening everywhere, the two buttons and the name
loop in `Dialogs.cpp`; `theOverwriteKeysSitOnItsButtons` extended with
the two new captions and letters (AC-022; it keeps its slot, so it does
not raise the count). Expected: `test_fileops` `before + 10`,
`test_dialogs` `before + 2`, each `0 failed, 0 skipped`.

### M3 — the folder question (AC-013..021, AC-023)

RED, `tests/fileops.cpp`, nine tests: `mergeOnCopyIsAskedOnceAndMerges`
(two clashing folder items -> two questions; files inside asked one by
one), `mergeOnMoveLeavesSkippedFilesBehind` (a skipped inner file stays
on both sides, and the source folder stays with it — the folder is gone
only when nothing inside was skipped, as `tests/fileops.cpp:320-325`
pins for today's engine),
`replaceOnCopyRemovesTheDestinationFirst` (the old contents are gone,
the source is copied in),
`replaceOnMoveMovesTheFolderInWhole`,
`skipLeavesBothSidesAlone` (copy: both sides untouched; move: the source
folder stays),
`cancelInTheFolderQuestionStopsTheJob` (empty error),
`deeperFoldersMergeSilently` (a `sub` inside both sides is not asked
about),
`aSymlinkAtTheNameIsAskedTheOldWay` (a link at the folder's name gets
the file question; QSKIP on Windows, where a link needs a privilege),
`anAllAnswerReplacesOrSkipsTheFolderWithoutAsking` (OverwriteAll ->
replaced, one ask fewer; a fresh job with SkipAll -> skipped).

RED, `tests/dialogs.cpp`: `theFolderQuestionKeysSitOnItsButtons` — the
captions Merge, Replace, Skip (+ standard Cancel), Return = Merge as the
default button, Esc = Cancel, `R, Ctrl+R` and `S, Ctrl+S` on Replace and
Skip.

GREEN: the folder branches of `copyEntry` / `moveEntry`,
`m_askedMerge`, `GuiDialogs::askMerge`. Expected: `test_fileops`
`before + 19`, `test_dialogs` `before + 3`.

### M4 — the GUI-thread hand-off carries a name, and the helpers (AC-024..026)

RED, `tests/operationrunner.cpp`:
`aRenameAnswerCarriesTheNameAcrossTheThread` (scripted dialogs; the
copy of a clashing name answered `[{Rename, "kept.txt"}]`; the file is
written as `kept.txt` and `askedOn` is the GUI thread) and
`theFolderQuestionIsAskedOnTheGuiThread` (a merge script; `askMerge`'s
record shows the GUI thread).

GREEN: `OperationRunner` widened, the four scripted classes adapted.
`tests/panewidget.cpp`'s class returns `Answer{Cancel}` and its
existing tests keep their behaviour; the existing
`reviewGoesAwayWhileAQuestionIsWaiting`
(`tests/operationrunner.cpp:130-148`) keeps passing: the destructor
still yields Cancel in under a second. Expected: `test_operationrunner`
`before + 2`, `test_panewidget` its recorded before-count, each
`0 failed, 0 skipped`. Then the sweep of §G.

## §G Self-Verification

| Check | Command | Expected |
|---|---|---|
| Before-counts | the four binaries run before the first edit | the real figures recorded in `progress.md` §E.2 |
| Build | `cmake --build build` | exit 0 |
| FileOps | `QT_QPA_PLATFORM=offscreen ./build/bin/test_fileops 2>&1 \| grep Totals` | `<fileops before + 19> passed, 0 failed, 0 skipped` |
| Dialogs | `QT_QPA_PLATFORM=offscreen ./build/bin/test_dialogs 2>&1 \| grep Totals` | `<dialogs before + 3> passed, 0 failed, 0 skipped` |
| Runner | `QT_QPA_PLATFORM=offscreen ./build/bin/test_operationrunner 2>&1 \| grep Totals` | `<runner before + 2> passed, 0 failed, 0 skipped` |
| Pane | `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget 2>&1 \| grep Totals` | its recorded before-count, `0 failed, 0 skipped` |
| Suite | `cmake --build build && RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | `100% tests passed, 0 tests failed out of 17` |
| Scope | `git diff --name-only -- src tests` | exactly the files of §J |
| Panes and menus | `git diff --stat -- src/panels src/app/MainWindow.cpp src/app/MainWindow.h` | empty |
| OPS-001 group | `git diff -- src/ops/OperationRunner.h` | the `:80-84` group keeps its five members; no line added between `m_mutex` and `m_answer` |

## §H Hazards and their handling

- **H-1 The SPEC-OPS-001 rebase.** Both SPECs change
  `OperationRunner.{h,cpp}`. This SPEC's change there is one hand-off:
  `m_answer`'s type at `:84` and the lambda at `:193-220`; no member is
  added inside the `:80-84` group. Whoever runs second rebases (§0);
  the expected conflict is that one line.
- **H-1a The OPS-002 rebase.** OPS-002 (in the table as `plan`, no plan
  document yet) targets the same `OperationRunner.{h,cpp}`, the same
  `FileOps.h`, and the `finished`-waiting helpers of
  `tests/operationrunner.cpp` and `tests/panewidget.cpp` (§0). By line,
  nothing it names collides with this SPEC's edits; by file, everything
  does. Same rule as H-1: whoever runs second rebases, and reads the
  other's plan first if it exists by then.
- **H-2 Replace on a folder is destructive and has no undo.** The
  destination is deleted before anything is written. The question says
  plainly what Replace does; the SPEC states it (REQ-CLASH-008); the
  `@MX:WARN` of §K marks the line. Reversal is UNDO-001's business.
- **H-3 A Stop or an error after a Replace leaves nothing at the
  destination.** Already true today for files: after an Overwrite answer
  the old target is gone, and a stopped chunked copy removes the half
  file (`src/ops/FileOps.cpp:343-360`, `tests/fileops.cpp:486-518`).
  Accepted; the job's error is shown as today.
- **H-4 Case-only differences.** A case-only name difference must count
  as taken for Keep both and Rename wherever the file system says so.
  One primitive everywhere — `fs::exists(fs::symlink_status(...))` — in
  the namer, the dialog loop and the engine re-check. On a
  case-sensitive system a case-different name is genuinely free; AC-004
  QSKIPs there.
- **H-5 The name taken between question and write.** The engine
  re-checks a Rename and re-asks, at most three times, then fails with
  a non-empty error (REQ-CLASH-005). A Keep both name taken in between
  fails the write with the file system's error, as a target taken in
  between does today; not a re-ask case.
- **H-6 The progress window's label shows only a file name**
  (`src/ops/OperationRunner.cpp:246`). A kept-both item shows under its
  new name; the old name is not shown. Accepted; not changed here.
- **H-7 SPEC-PATH-001's menu comparisons.** Its tests compare the
  Edit-menu and context-menu action lists. This SPEC adds no menu item
  and touches no `PaneWidget` / `MainWindow` code; §G's panes-and-menus
  check guards it.
- **H-8 Line numbers shift** as the run edits `FileOps.cpp`,
  `Dialogs.cpp` and `CMakeLists.txt` (VIEW-001's merge moved the test
  block by two lines between the first draft and the audit); re-read
  before each edit.
- **H-9 The scripted classes change signature.** The converting
  constructor of `Answer` keeps the eleven existing script lines in
  `tests/fileops.cpp` and the three in `tests/operationrunner.cpp`
  compiling unchanged; the totals must not move. If a line does not
  compile, the fix is in the test file, not in the product code.
- **H-10 The real-modal rename tests are the flakiest.** Key events into
  a modal: use the zero-timer pattern of `tests/dialogs.cpp:28-40`, one
  `QTRY_*` where the box must come back, and no fixed `qWait`.
- **H-11 The permissions of a kept-both file.** A kept-both item is
  written by the same `copyFile` / move path as any other, so its
  permissions come from the source, as today
  (`src/ops/FileOps.cpp:324`, `:361`); nothing is inherited from the
  target it sits beside. No separate handling; AC-001 compares content,
  not modes.

## §I Residual risks (not fixed here)

- R-1: the folder question's Skip has no memory across jobs; the next
  job asks again. Intended ("all" answers are per job).
- R-2: two source items meeting the same destination folder follow the
  stored answer; a second Replace deletes what the first source wrote.
  An edge of the once-per-folder rule; not tested.
- R-3: a Keep both name taken between the naming and the write fails
  the item with the file system's error; no re-ask. The window is
  human-scale; accepted.
- R-4: `README.md` and `.moai/project/product.md` are updated in the
  sync phase, not here.

## §J Files to modify

- `[MODIFY] src/ops/FileOps.h`, `src/ops/FileOps.cpp`
- `[MODIFY] src/app/Dialogs.h`, `src/app/Dialogs.cpp`
- `[MODIFY] src/ops/OperationRunner.h`, `src/ops/OperationRunner.cpp`
- `[MODIFY] src/tools/ChecksumWindow.cpp` (the one call site at `:1217-1222`)
- `[MODIFY] tests/helpers.h`, `tests/fileops.cpp`, `tests/dialogs.cpp`,
  `tests/operationrunner.cpp`, `tests/panewidget.cpp`
- Not modified: `src/panels/*` (PaneWidget, FileView, FileModel),
  `src/app/MainWindow.*`, every menu, `CMakeLists.txt`, `resources/`,
  `src/tools/*` other than `ChecksumWindow.cpp`, `README.md` (sync
  phase).

## §K MX tag plan

Depth: standard (one enum + one struct, one engine branch, one
hand-off, two dialogs).

- `@MX:WARN` above `OperationRunner::askOnGuiThread` (the hand-off):
  the mutex guards only the two short hand-offs and is never held while
  a dialog is up; the answer now carries a name; the destructor's
  abandon path must keep yielding Cancel.
- `@MX:WARN` above the Replace branch (the `fs::remove_all` of the
  destination folder): the destination is deleted before anything is
  written and there is no undo; a Stop after it leaves nothing at the
  destination.
- `@MX:ANCHOR` on `FileOps::nextFreeName`: the one place that computes
  "name 2"; `PaneWidget::unusedName` deliberately does not split the
  extension — do not merge the two.
- `@MX:NOTE` on the empty-error contract: an empty `*error` from
  `FileOps::copy` / `move` means the user stopped it; both Cancel paths
  (the file question and the folder question) keep it, and the prompt
  paths of `ChecksumWindow` and the tests keep showing a non-empty one.
- `@MX:NOTE` at `m_answer` (`OperationRunner.h:84`): the type widened
  in place; new members stay out of the `:80-84` group for OPS-001.

## §L Git environment

The run happens in a git worktree on its own branch, created when the
run starts (e.g. `git worktree add ../rust-commander-spec-clash-001 -b
feat/SPEC-CLASH-001-clash-choices`). The SPEC documents the run writes
(`progress.md`, a changed `acceptance.md`) go to `main` from the main
checkout, committed by path, never on the branch (the SPEC take-on
rule). If SPEC-OPS-001 has run by then, rebase the branch onto its
result before the first edit (§0, H-1).

## §M Exclusions ("What NOT to build")

- Undo; a saved clash setting or default answer; "Merge all" /
  "Replace all"; any menu, tool bar, key-row or `PaneWidget` change; a
  new choice in the checksum window; questions for nested folders;
  configurable name patterns.
- Anti-patterns: reusing `PaneWidget::unusedName` for the Keep both
  name (no extension split); holding `m_mutex` while a dialog is up;
  sniffing what sits at the target in the dialog to pick buttons;
  adding a member inside the `OperationRunner.h:80-84` group; a second
  four-value enum for the folder answers; a fixed `QTest::qWait` where
  a `QTRY_*` fits.
