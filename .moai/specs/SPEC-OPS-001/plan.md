# SPEC-OPS-001 — Implementation Plan

Tier S. Route A (main-direct, late-branch: no branch at plan time).
Development mode: `tdd` (`quality.yaml` `constitution.development_mode`),
RED -> GREEN -> REFACTOR, test by test. Line numbers are those of the
working tree on 2026-12-05; the plan audit of iteration 1 confirmed
every citation against the tree at `08568c6`. Other sessions commit to
this checkout, so the run phase does not start from a commit named here:
it starts from `main` at the HEAD it finds and re-reads each cited line
first (H-7). The exploration this plan rests on was read-only and is
summarised in `spec.md` §B.

## §A Context

See `spec.md`. Three files: `src/ops/OperationRunner.h`,
`src/ops/OperationRunner.cpp`, `tests/operationrunner.cpp`. Estimated
150-250 lines of product code and about 200 lines of tests. Nothing
outside `src/ops/` changes: the buttons go into the `QProgressDialog`
the runner already makes (`showProgress`,
`src/ops/OperationRunner.cpp:222-237`).

## §B Decision 1 (most likely to change): where the job is held

In the worker, at the top of `Bridge::tick`
(`src/ops/OperationRunner.cpp:36-65`), before the first cancel check:

1. If the job is held and the window has not been told yet, post one
   update that says so, without the 400 ms delay and the 80 ms throttle
   (`kShowProgressAfter`, `kUpdateProgressEvery`, `.cpp:17-18`).
2. Wait on a new condition variable until the job is no longer held,
   **or** `m_cancelled` is set, **or** `m_closing` is set (the
   destructor sets both, `.cpp:86-100`).
3. Return `false` when the wait ended because of a cancel, and the
   result of today's code otherwise.

Reasons:

- The report is where today's cancel is applied, so the hold lands in
  the same places: before anything is done (`Engine::begin`,
  `src/ops/FileOps.cpp:211`), after each entry (`:396`), after each
  1 MiB chunk (`:343-360`).
- The worker holds no mutex while it works. The wait uses its own
  mutex (not `m_mutex` of the overwrite answer, `.h:80-84`) and
  releases it while waiting, so the overwrite question keeps working
  if a hold and a question meet. No thread ever holds both mutexes, so
  there is no lock order to get wrong.
- `FileOps` is not modified and never learns of the hold.

Rejected: holding on the GUI thread by not answering something — the
worker never asks the GUI thread for permission to go on, so there is
nothing to withhold; a hold inside `FileOps` — modifies frozen code for
what is a queue concern.

## §C Decision 2: what Pause all is

Two flags on the runner, written on the GUI thread: **held** (this job)
and **hold all** (the queue). "Pause all" sets both. "Resume" clears
*held*. "Resume all" clears both. At the start of a job (`run()`,
`.cpp:156`, where `m_cancelled` is reset) *held* is set to the value of
*hold all*, so the next job starts held and its window comes up at once
(Decision 1 step 1). When a job ends, *held* is cleared, and when the
queue is empty then (`.cpp:176-178`) *hold all* is cleared too. So
`isPaused()` is false whenever no job runs.

So "Resume" under Pause all lets the running job finish while the next
one still starts held (REQ-OPS-006), and there is no state in which the
queue is held with nothing on screen to release it.

Rejected: a "do not start the next job" flag — after a Stop the queue
would be held with no window, and the user would have no button to
press.

## §D Decision 3: the buttons

Two `QPushButton`s in the `QProgressDialog`, above its Stop button:
**Pause** (text becomes **Resume** while the job is held) and **Pause
all** (text becomes **Resume all** while *hold all* is on). They are
made in `showProgress`, their texts set in `updateProgress`
(`.cpp:239-247`), which every update goes through. The label while held:
"Paused: " and the file's name; the bar keeps its value.

Stop, `Esc` and the close button stay what they are (`canceled` ->
`cancel`, `.cpp:234`): while held they wake the wait (Decision 1 step
2) and the job stops with an empty error, the partial file removed by
`FileOps` (`src/ops/FileOps.cpp:356-358`). Closing the main window runs
the destructor, which sets the same flags and waits for the worker
(`.cpp:86-100`): the job ends the same way.

Public additions to `OperationRunner` (`src/ops/OperationRunner.h`):
`void pause(); void pauseAll(); void resume(); void resumeAll();`
`bool isPaused() const; bool isHoldAll() const;` — the first four are
what the buttons call and what the tests call; no signal, no slot for
the window is public.

## §E File-by-file plan (file:line before the edit)

| Site | Today | After |
|---|---|---|
| `src/ops/OperationRunner.h:42` | `void cancel();` | after it: `pause()`, `pauseAll()`, `resume()`, `resumeAll()`, `isPaused()`, `isHoldAll()` with a comment that a hold takes effect at the next report |
| `src/ops/OperationRunner.h:80-84` | `m_mutex`, `m_answerGiven`, `m_answered`, `m_abandoned`, `m_answer` | beside them, a second group: `std::mutex m_holdMutex; std::condition_variable m_released; bool m_held = false; bool m_holdAll = false;` — GUI thread writes under `m_holdMutex`, worker reads under it |
| `src/ops/OperationRunner.h:73` | `QProgressDialog *m_progress` | `QPushButton *m_pauseButton = nullptr;`, `QPushButton *m_pauseAllButton = nullptr;` |
| `src/ops/OperationRunner.cpp:36-38` | `Bridge::tick` starts with the cancel check | `if (!m_runner->holdIfHeld()) return false;` first; a new private `bool holdIfHeld()` with Decision 1's three steps |
| `:86-100` | destructor sets `m_closing`, `m_cancelled`, notifies `m_answerGiven` | also `m_released.notify_all()` (under `m_holdMutex`, as the answer does under `m_mutex`) |
| `:154-156` | `run()` resets `m_cancelled` | `m_held = m_holdAll` under `m_holdMutex` |
| `:161-179` | watcher `finished` handler | before the chain to the next job: `m_held = false`; if the queue is empty, `m_holdAll = false` |
| `:222-237` | `showProgress` | make the two buttons and insert them above the Stop button; connect them to the four new functions |
| `:239-247` | `updateProgress` | label "Paused: %1" while held; button texts from `isPaused()` / `isHoldAll()` |
| new | — | `pause()`, `pauseAll()`, `resume()`, `resumeAll()`, `holdIfHeld()`, `releaseHeld()` (sets the flag, notifies) |
| `tests/operationrunner.cpp:96-108` | 9 slots | 9 new slots (§F) and a helper `bigFile(folder, name)` (256 MiB, `QFile::resize`, sparse) |

How the buttons are inserted: `QProgressDialog` is a `QDialog` whose
layout is a box; `qobject_cast<QBoxLayout *>(m_progress->layout())`
and `insertWidget(count - 1, button)` puts them above Stop. The audit
of iteration 1 found this sound from the Qt sources it knows (the
dialog's layout is a top-to-bottom box whose last item is the row with
the cancel button) but could not check it on the installed Qt 6.10.3:
check it first in M1 (hazard H-2).

## §F Acceptance criteria and the tests (RED -> GREEN)

Nine new test slots. Fixture as today (`tests/operationrunner.cpp:52-89`):
a temporary folder, a parent widget, `ScriptedDialogs`, a runner. A job
that lasts: `bigFile` makes a 256 MiB file with `QFile::resize`; its
copy reports 256 times. Every new test waits with
`QTRY_COMPARE_WITH_TIMEOUT` / `QTRY_VERIFY_WITH_TIMEOUT` as the others
do. A fixed wait appears only where the claim is "nothing happens".

- **AC-001** — Given a copy of a big file is running, when `pause()` is
  called right after it is queued, then `isPaused()` becomes true and
  after 300 ms the Done count is still 0; when `resume()` is called,
  then `isPaused()` is false, the Done count reaches 1 with an empty
  error, and the copy has the size of the original.
  `pauseHoldsAJobUntilItIsResumed`
- **AC-002** — Given a running copy, when `pause()` is called at once,
  then within 400 ms a `QProgressDialog` is found under the parent
  (`findChild`),
  its label starts with "Paused", its buttons read "Resume" and "Pause
  all", and the bar's value is the same 200 ms later. When `resume()`
  is called, the buttons read "Pause" and "Pause all" while the window
  is still open; when `pauseAll()` is called, they read "Resume" and
  "Resume all". `theWindowShowsAtOnceAndTheButtonsFollow`
- **AC-003** — Given a held copy, when `cancel()` is called (what Stop,
  `Esc` and the close button do), then the Done count reaches 1 with an
  empty error, `finished` is emitted once, and the partial copy does not
  exist. `stopWhileHeldEndsTheJobAsBefore`
- **AC-004** — Given two big copies are queued and the first is held
  under `pauseAll()`, when `resume()` is called, then the first ends
  (Done count 1) and the second is held: `isPaused()` true, Done count
  still 1 after 300 ms. When `resumeAll()` is called, then the Done
  count reaches 2, `isHoldAll()` is false and `isPaused()` is false.
  `resumeUnderPauseAllReleasesTheRunningJobOnly`
- **AC-004a** — Given `pauseAll()` is on, when two jobs are queued and
  the first cannot report (two files to the Trash; `RC_TEST_TRASH=1`,
  else `QSKIP` as `tests/fileops.cpp:412-413` does), then the first
  ends without being held and the second (a big copy) starts held.
  `aJobWithoutProgressIsNotHeld`
- **AC-005** — Given `pauseAll()` was pressed during a one-job queue
  and that job ended while held (Stop), when a new copy is queued, then
  it is not held (`!isPaused()` right after the call, Done count 1).
  `pauseAllEndsWithTheQueue`
- **AC-006** — Given a held copy, when the GUI thread is watched, then
  a 5 ms `QTimer` heartbeat on it keeps counting (the pattern of
  `runsTheWorkElsewhere`,
  `tests/operationrunner.cpp:185-196`). `theGuiStaysFreeWhileAJobIsHeld`
- **AC-007** — Given a runner on the heap holds a copy, when it is
  deleted, then `delete` returns within 5 s and nothing hangs (the
  pattern of `reviewGoesAwayWhileBusy`, `:151-168`).
  `goingAwayWhileHeldDoesNotHang`
- **AC-008** — Given the overwrite question of a copy is up and its
  `whenAsked` hook calls `pause()` on the GUI thread, when the question
  is answered with Overwrite, then the job is held (`isPaused()`, Done
  count 0 after 300 ms) and ends after `resume()`.
  `aPauseAskedDuringTheOverwriteQuestionTakesEffectAfterIt`

RED: the nine slots, written with the public functions; the build fails
on the missing members. For AC-001, AC-004 and AC-007 the declarations
are added first so that a failing assertion is recorded before the body
is written. GREEN: `OperationRunner` per §B-§E.

Expected: `test_operationrunner` `Totals: 19 passed, 0 failed, 1 skipped`
(9 existing and 8 new test slots, plus the two cases Qt's test framework
counts on its own, `initTestCase` and `cleanupTestCase`; the baseline
run printed 11 for the 9 existing slots. AC-004a is the one skipped).
With `RC_TEST_TRASH=1`: `20 passed, 0 failed, 0 skipped`. The other 16
programs keep their totals: none of them changes, and the window's
behaviour for a user who never presses Pause is the same as before
(`test_panewidget` 41 at the last run of `SPEC-CLIP-001`; re-read at the
start of the run).

## §G Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| Runner | `QT_QPA_PLATFORM=offscreen ./build/bin/test_operationrunner 2>&1 \| grep Totals` | `19 passed, 0 failed, 1 skipped` |
| Runner, trash | `RC_TEST_TRASH=1 QT_QPA_PLATFORM=offscreen ./build/bin/test_operationrunner 2>&1 \| grep Totals` | `20 passed, 0 failed, 0 skipped` |
| Stability | five runs of `test_operationrunner` | exit 0 each |
| Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | `0 tests failed out of 17` |
| Scope | `git diff --name-only -- src tests CMakeLists.txt resources` | exactly the three files of §J |
| Frozen code | `git diff --stat -- src/ops/FileOps.cpp src/ops/FileOps.h src/app src/panels src/tools` | empty |

## §H Hazards and their handling

- **H-1 The big-file tests can race.** A 256 MiB copy takes a few
  tenths of a second; if it ended before `pause()` the test fails.
  Handling: `pause()` is called right after the job is queued, before
  the first `QTRY`, and the first report comes before anything is done.
  If a run still shows the race, make the file 512 MiB, not the wait
  longer.
- **H-2 The buttons' place in the window.** Inserting into the layout
  of a stock `QProgressDialog` is sound from the Qt sources the audit
  knew, not from the installed Qt (§E). Handling: AC-002 checks the
  texts, not the pixels; a look at the real window on macOS and Windows
  is a person's (progress.md §E.3). If the layout is not a
  `QBoxLayout`, fall back to `addWidget` (the buttons below Stop).
- **H-3 Trash shows no window.** A job to the Trash reports nothing, so
  it shows no window today and cannot be paused (REQ-OPS-008). The
  hold stays on for the next job. Not changed here; a progress report
  for trash belongs to OPS-002 or its own SPEC.
- **H-4 A hold and the overwrite question.** The question is asked
  from the worker and answered on the GUI thread; a hold asked while it
  is up takes effect after the answer (AC-008). The two waits use two
  mutexes, so neither can block the other.
- **H-5 `Esc` while held.** `QProgressDialog` treats `Esc` as cancel.
  A held job is stopped, not resumed, by `Esc` — intended (REQ-OPS-004).
- **H-6 Disk space.** The big-file tests need about 1.5 GB free in the
  temporary folder (sparse originals, full copies, removed per test).
- **H-7 The tree moves under the plan.** Other sessions commit to this
  checkout while the SPEC waits for its run; line numbers shift after
  each edit too. Re-read before each edit.
- **H-8 The CTest timeout is not in force.** `CTEST_TEST_TIMEOUT`
  (`CMakeLists.txt:140`) is not applied to the tests, so a hanging
  test is bounded only by `--timeout 120`. The tests use `QTRY_*` with
  a timeout everywhere, and AC-007 bounds the one wait that could
  hang. Making the setting take effect is out of scope.

## §I Residual risks (not fixed here)

- A same-volume move reports once, before the rename: it can be held
  only before it starts, and its window never shows unless Pause all
  is on.
- Pause has no shortcut and no entry outside the progress window.
- `README.md` and `.moai/project/product.md` are updated in the sync
  phase, not here.

## §J Files to modify

- `[MODIFY] src/ops/OperationRunner.h`
- `[MODIFY] src/ops/OperationRunner.cpp`
- `[MODIFY] tests/operationrunner.cpp`
- Not modified: `FileOps.*`, `Dialogs.*`, `MainWindow.*`,
  `PaneWidget.*`, `CMakeLists.txt`, `README.md`.

## §K MX tag plan

Depth: lightweight (one class changes, no new public API besides six
functions).

- `@MX:WARN` above `OperationRunner::holdIfHeld()`: the wait must wake
  on cancelled and closing, and must release its mutex while waiting;
  never use `m_mutex` here (H-4).
- `@MX:NOTE` above the reset in `run()`: *held* starts as *hold all*;
  this is what makes the next job start held.
- `@MX:NOTE` above `pauseAll()` / `resumeAll()`: the two flags and
  their meaning (§C).
- `@MX:WARN` above the layout insert in `showProgress`: stock dialog
  layout, verify on a real window (H-2).

## §L Git environment

`git-strategy.yaml` has `branch_creation.auto_enabled: false`:
late-branch, nothing is created at plan time. The SPEC documents and
the roadmap row are committed on `main` at the end of this phase.

## §M Exclusions ("What NOT to build")

- The operations window; a closable progress window; cancelling one
  waiting job; speed and time left (OPS-002).
- A shortcut for Pause; a setting; a change to `FileOps`; a question
  before the main window closes; making the CTest timeout take effect.
- Anti-patterns: waiting on the GUI thread for the worker; a wait that
  only Resume wakes; a hold flag read without its mutex; a fixed
  `qWait` where a `QTRY_*` fits; a test that leaves 256 MiB behind.
