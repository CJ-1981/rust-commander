# SPEC-OPS-002 — Implementation Plan

Tier M. Route A (main-direct, late-branch: no branch at plan time).
Development mode: `tdd` (`quality.yaml`
`constitution.development_mode`), RED -> GREEN -> REFACTOR, test by
test. Line numbers are those of the working tree at `a837234` on
2026-12-05, every one read in this phase. **The run may start only
after SPEC-OPS-001 is committed to `main`**: that SPEC is in its run
phase in the worktree `WT-ops-pause` and has committed nothing, so the
pause behaviour this plan builds on exists as
`.moai/specs/SPEC-OPS-001/{spec.md,plan.md}` say it will, not as code.
Other sessions commit to this checkout while a SPEC waits, so the run
starts from `main` at the HEAD it finds and re-reads each cited line
first (OPS-001's plan words this as its H-7; it is H-1 here).

## §A Context

See `spec.md`. Thirteen files: two modified in `src/ops/FileOps.*`, two
in `src/ops/OperationRunner.*`, one new window class
`src/ops/OperationsWindow.{h,cpp}`, two in
`src/app/MainWindow.{h,cpp}`, three test programs changed or new
(`tests/operationrunner.cpp`, `tests/mainwindow.cpp`, new
`tests/operationswindow.cpp`), one slot in `tests/fileops.cpp`, and
`CMakeLists.txt` twice (the `app_core` list at `:21-84`, the test list
at `:145-146`). About 900-1000 lines in all — roughly 350 for the
window, 120 in the runner, 40 in FileOps, 20 in MainWindow, and 450 of
tests — inside the Tier M band.

**Interview.** The owner did not answer the interview of 2026-12-05
(`interview.md`). Its four answers are the orchestrator's recommended
defaults, taken so the plan could go on, and are this SPEC's decisions:
the window's shape, the estimate as text only, trash without progress,
Tier M. They are to be confirmed or changed at the plan review gate and
in the run phase. Two further decisions were left to this plan by the
brief: what the window does when the last job ends (§B), and whether
the brief's "a button while jobs exist" is in scope (§B).

## Decisions for the owner to confirm

Each of these is settled here with a default; none is left as an open
clarification marker. All are revisable at the review gate without
touching a requirement's shape:

1. **The window closes by itself when the last job ends** (§B).
   Alternative rejected: it stays open and empty.
2. **No pane button.** The brief's "a button while jobs exist" is out
   of scope; the Window menu item is the single fixed entry point (§B).
3. **`Esc` and the close button no longer stop the job.** Today
   `Esc` in the dialog stops it (`canceled` -> `cancel`,
   `src/ops/OperationRunner.cpp:234`); that connection is dropped —
   stopping is the Stop button only (§B, H-5).
4. **The estimate is text only**, at most twice a second, hidden when
   it cannot be made (§D); no graph.
5. **Trash stays without progress** (§E).
6. **Design route.** The SPEC declares a UI surface (a new window), so
   the conditional design route (`spec-workflow.md` § Conditional
   Design Route) may insert a design phase between the plan audit and
   the run. The artifact set stays Tier M; the orchestrator decides
   with the owner at the review gate.

## §B Decision 1 (most likely to change): the window's shape and lifetime

One new class, `OperationsWindow`, in
`src/ops/OperationsWindow.{h,cpp}`, added to `app_core`
(`CMakeLists.txt:21-84`), owned by the runner and parented to the
runner's parent widget (`m_parentWidget`,
`src/ops/OperationRunner.h:70`). It replaces the per-job
`QProgressDialog` (`m_progress`, `src/ops/OperationRunner.h:73`;
`showProgress`, `src/ops/OperationRunner.cpp:222-237`).

- **Shape.** Non-modal (today's dialog is `Qt::WindowModal`, `:229` —
  the modality call is dropped, and the panes stay usable). The running
  job's row on top: title, file name, bar, Stop, Pause / Resume, and
  the estimate line. Under it, the waiting jobs, oldest first, one
  Cancel per row. Pause all / Resume all for the queue. The pause
  controls move in from the dialog, where OPS-001's plan §D puts them;
  their behaviour — the two flags, the texts — is unchanged, only
  where they live changes. The overwrite question keeps its own modal
  box through `Dialogs`, unchanged.
- **Opening.** Two triggers: the existing 400 ms rule
  (`kShowProgressAfter`, `src/ops/OperationRunner.cpp:17`, applied in
  `Bridge::tick`, `:43-63`) — kept as it is; and the Window menu item
  (`src/app/MainWindow.cpp:460-540` has File, Edit, Go, View, Help — a
  Window menu goes between View and Help, carrying one `QAction` in
  `MainWindow::Actions`, `src/app/MainWindow.h:25-70`). The item is
  enabled while jobs exist and disabled otherwise; it follows one new
  runner signal that says a job started plus the existing `finished`
  (`src/ops/OperationRunner.cpp:175`). Choosing the item shows the
  window even before the delay has passed (REQ-OPS2-002).
- **Closing.** A close (button, `Esc`) hides the window; the runner
  keeps the object; the menu item shows it again. The dialog's
  `canceled` -> `cancel` connection (`:234`) is dropped: closing no
  longer stops the job (H-5, owner decision 3).
- **Lifetime at the end.** When the last job ends — the queue-empty
  decision at the tail of the finished handler,
  `src/ops/OperationRunner.cpp:175-178` — the runner takes the window
  down and clears the rows. The plan said the window would be hidden,
  not destroyed, and reused by the next queue; the run destroys it
  instead and the next job makes a new one. Three criteria (AC-003,
  AC-005, AC-012) ask that no window be found under the parent once
  the queue has ended, which a hidden window cannot give, and the
  requirements only say that it closes by itself. Corrected in the sync
  phase.
- **The pane button is out of scope.** The menu item is always in the
  same place and costs one action; a second surface doubles the
  enable/disable wiring, and the pane tool bars are `PaneWidget`'s
  (frozen) while the key row is MainWindow's (`createKeyRow`,
  `src/app/MainWindow.cpp:542`). Nothing in an acceptance criterion
  needs it; a later SPEC can add it.

Reason for close-at-end: an empty window is dead weight — it would sit
in the Window menu and on screen for the rest of the session, and the
menu item that is its only other door is disabled when there is nothing
to show. "The operations window exists while operations exist" stays
true.

Rejected: staying open and empty — after every queue the user closes a
second window by hand, and the app grows windows that mean nothing.
Rejected: keeping the per-job dialog beside the window — two progress
surfaces for one job, and OPS-001's buttons would live in the wrong
one.

## §C Decision 2: the job id and the queue API

`Job` gains an id (`quint64`, `src/ops/OperationRunner.h:50-56`),
assigned in `enqueue` (`src/ops/OperationRunner.cpp:145-152`) from a
counter that never repeats within the runner's life. The runner exposes
to the window the waiting list (id + title, oldest first) and a
drop-one call, `cancelQueued(id)`.

- The queue changes in exactly two places, both on the GUI thread:
  `enqueue` (`:145-152`) and the finished handler
  (`:161-179`, the watcher's `finished` is a GUI-thread signal).
  `cancelQueued` joins them; the worker never touches the queue.
- A dropped job's end is reported exactly like a stopped job's:
  `Done` with an empty error and `finished` once (today's rule —
  "`error` is empty when all is done, and when the user stopped it",
  `src/ops/OperationRunner.h:28-30`). Consequences ride along as today:
  the paste path ends its cut in `Done`
  (`src/panels/PaneWidget.cpp:1340`) whether the move ran, was stopped
  or was dropped.
- `finished` keeps its meaning (once per job end), so the spies that
  wait on it keep working (`tests/panewidget.cpp:79`,
  `tests/operationrunner.cpp:174`).

Rejected: addressing rows by title or by index — titles repeat
("Copying" twice), indexes shift with every drop; an id is the smallest
thing that cannot be mistaken. Rejected: dropping by making the job
fail — a failed job tells the user (`:169-171`), a dropped one must not.

## §D Decision 3: the raw bytes in tick, and where the estimate is computed

- **The bytes travel in the report.** `FileOps::Progress::tick`
  (`src/ops/FileOps.h:37`) gains bytesDone and bytesTotal beside the
  mixed count (the exact shape — two parameters or a small struct — is
  decided at M1; the mixed count is not reinterpreted: a unit is still a
  byte, a file or a folder, `src/ops/FileOps.cpp:107`). `Engine` keeps
  `m_doneBytes` / `m_totalBytes` beside `m_done` / `m_total`, fed at the
  same points: the measure in `begin` (`:205-212`), `add` (`:223-229`),
  the fast copy (`:328`) and the chunk loop (`:354`); every `tick` call
  site passes them through `Engine::tick` (`:214-221`).
- **The timestamps stay out of FileOps.** The runner already times its
  reports (`Bridge`'s `m_started` / `m_lastUpdate`,
  `src/ops/OperationRunner.cpp:74-75`, steady clock at `:43-63`). The
  window keeps a short ring of (time, bytesDone) samples, fed by each
  report it receives; speed is bytes over the last few seconds; time
  left is remaining bytes divided by it. The twice-a-second cap is a
  clock read per update: the text is recomputed at most every 500 ms.
- **When it shows.** At least two samples spread over about a second,
  bytesTotal > 0, and the job not held (while held no fresh reports
  come, and the line drops — REQ-OPS2-010, REQ-OPS2-011). After a
  resume the ring restarts, so the estimate never straddles a pause.

Rejected: timestamps in `tick` — `FileOps` would learn about time for
one consumer. Rejected: speed in units per second — the brief asks for
bytes per second, and units mix three things. Rejected: a timer in the
window for the cadence — the reports already arrive up to twelve times
a second (the 80 ms throttle, `src/ops/OperationRunner.cpp:18`), so a
gate on each update is enough and no timer exists (§E NFR).

## §E Decision 4: the trash stays without progress

`FileOps::trash` gains no `Progress` (`src/ops/FileOps.h:71-72`), and
the runner's trash lambda keeps ignoring the progress it is handed
(`src/ops/OperationRunner.cpp:131-138`). The window lists a trash job
by its title when it starts (the new job-started signal of §B) and
clears the row when it ends: no bar, no estimate, nothing invented
(REQ-OPS2-007). A trash job alone never opens the window by itself —
no reports arrive, so the delay rule never fires; the menu item shows
it.

## §F File-by-file plan (file:line before the edit; re-read before each edit)

| Site | Today | After |
|---|---|---|
| `src/ops/FileOps.h:37` | `tick(done, total, current)` | the signature gains bytesDone and bytesTotal (shape per M1); the comment at `:35-36` says both counts |
| `src/ops/FileOps.cpp:200-202` | `m_done`, `m_total` on `Engine` | beside them `m_doneBytes`, `m_totalBytes` |
| `src/ops/FileOps.cpp:205-212` | `begin` measures units, reports once | also stores the bytes total |
| `src/ops/FileOps.cpp:214-221` | `tick` passes two counts | passes four |
| `src/ops/FileOps.cpp:223-229` | `add` adds units | adds the bytes too |
| `src/ops/FileOps.cpp:328`, `:354` | bytes added to `m_done` | the same places feed `m_doneBytes` |
| `src/ops/FileOps.cpp:355`, `:396`, `:423`, `:455`, `:473`, `:507`, `:624`, `:641` | the eight `tick` call sites | unchanged calls; new values travel through `Engine::tick` |
| `src/ops/OperationRunner.h:50-56` | `Job {title, work, done}` | + the id |
| `src/ops/OperationRunner.h:73` | `QProgressDialog *m_progress` | `OperationsWindow *m_window` |
| `src/ops/OperationRunner.h:42-47` | `cancel()`, `finished` | after them: `cancelQueued(id)`, the waiting-list reader, the job-started signal |
| `src/ops/OperationRunner.cpp:36-65` | `Bridge::tick`: cancel check, show/throttle | carries the bytes through; OPS-001's hold stays as that SPEC puts it |
| `src/ops/OperationRunner.cpp:86-100` | the destructor | also hides the window and clears the rows first |
| `src/ops/OperationRunner.cpp:145-152` | `enqueue` | assigns the id; tells the window the list changed |
| `src/ops/OperationRunner.cpp:154-189` | `run()` + the finished handler | emits job-started; feeds the window (running row, list); hides the window when the queue is empty (`:175-178`) |
| `src/ops/OperationRunner.cpp:222-247` | `showProgress` / `updateProgress` | the dialog replaced by the window: open or raise it, feed the running row; the `canceled` connection (`:234`) dropped |
| `src/ops/OperationsWindow.{h,cpp}` | — | new: the rows, the bar, the buttons, the waiting list, the estimate line with its sample ring and its gate |
| `src/app/MainWindow.h:25-70` | `Actions` | + the `operations` action |
| `src/app/MainWindow.cpp:460-540` | `createMenus` | a Window menu between View (`:511-530`) and Help (`:532-536`) with the item; its enabled state follows the runner's two signals |
| `tests/operationrunner.cpp:96-108` | 9 slots | +1 slot (AC-012), the fixture at `:52-89` as is |
| `tests/fileops.cpp` | 24 recorded at OPS-001's run start | +1 slot (AC-009), with a recording `Progress` |
| `tests/mainwindow.cpp` | 38 recorded at OPS-001's run start | +1 slot (AC-003) |
| `tests/operationswindow.cpp` | — | new program, 9 slots (§G), fixture as `tests/operationrunner.cpp:52-89` plus a big-file helper (`QFile::resize`, sparse) |
| `CMakeLists.txt:21-84` | the `app_core` list | + `src/ops/OperationsWindow.{h,cpp}` |
| `CMakeLists.txt:145-146` | 17 test names | + `operationswindow` (18) |

## §G Acceptance criteria and the tests

Twelve criteria, full Given-When-Then in `acceptance.md`. The window's
update entry is driven directly where the claim is the estimate or the
gate (AC-010, AC-011), so no test waits on real copy speed; the
long-job tests use a 256 MiB sparse file whose copy reports 256 times
(the pattern of OPS-001's plan §F). Fixed waits appear only where the
claim is "nothing happens".

Programs and slots:

- `test_operationswindow` (new, `tests/operationswindow.cpp`): AC-001,
  AC-002, AC-004, AC-005, AC-006, AC-007, AC-008, AC-010, AC-011 —
  9 slots.
- `test_operationrunner`: +1 slot (AC-012).
- `test_fileops`: +1 slot (AC-009).
- `test_mainwindow`: +1 slot (AC-003).

Expected totals — re-derived from the tree at the start of the run
(H-1, H-2). The numbers below are those measured in the sync phase on
the branch after `main` was merged into it; the plan's own figures
were derived before the run and are kept in the HISTORY of `spec.md`.

Before the run, measured in the worktree: `test_operationrunner`
`19 passed, 0 failed, 1 skipped`, `test_fileops` `24 passed, 0 failed,
1 skipped`, `test_mainwindow` 42 passed, `test_panewidget` 44 passed.
The plan had assumed 38 and 41 for the last two: other SPECs had landed.

After the run, before `main` was merged in: `test_operationrunner`
`21 passed, 0 failed, 1 skipped` (the planned slot and the regression
test of the review fix; with `RC_TEST_TRASH=1` 22 passed),
`test_operationswindow` `10 passed, 0 failed, 1 skipped` (with
`RC_TEST_TRASH=1` 11 passed), `test_fileops` `25 passed, 0 failed,
1 skipped`, `test_mainwindow` 43 passed, `test_panewidget` 44 passed.

After `main` was merged in (other SPECs added their slots):

- `test_operationrunner`: `23 passed, 0 failed, 1 skipped`; with
  `RC_TEST_TRASH=1` `24 passed, 0 failed, 0 skipped`.
- `test_operationswindow`: `10 passed, 0 failed, 1 skipped`; with
  `RC_TEST_TRASH=1` `11 passed, 0 failed, 0 skipped`.
- `test_fileops`: `47 passed, 0 failed, 1 skipped`; with
  `RC_TEST_TRASH=1` `48 passed, 0 failed, 0 skipped`.
- `test_mainwindow`: 52 passed.
- `test_panewidget`: 48 passed.
- Suite: 18 CTest entries; `0 tests failed out of 18`, about 43 s.

The table of §H keeps the plan's figures for the three programs whose
baseline moved; the lines above are the ones that hold.

## §H Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| Runner | `QT_QPA_PLATFORM=offscreen ./build/bin/test_operationrunner 2>&1 \| grep Totals` | `20 passed, 0 failed, 1 skipped` (re-derived, H-1) |
| Runner, trash | `RC_TEST_TRASH=1 QT_QPA_PLATFORM=offscreen ./build/bin/test_operationrunner 2>&1 \| grep Totals` | `21 passed, 0 failed, 0 skipped` |
| Window | `QT_QPA_PLATFORM=offscreen ./build/bin/test_operationswindow 2>&1 \| grep Totals` | `10 passed, 0 failed, 1 skipped` |
| Window, trash | `RC_TEST_TRASH=1 QT_QPA_PLATFORM=offscreen ./build/bin/test_operationswindow 2>&1 \| grep Totals` | `11 passed, 0 failed, 0 skipped` |
| FileOps | `QT_QPA_PLATFORM=offscreen ./build/bin/test_fileops 2>&1 \| grep Totals` | `25 passed, 0 failed, 1 skipped` (re-read) |
| Main window | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow 2>&1 \| grep Totals` | recorded baseline + 1 |
| Stability | five runs each of `test_operationswindow` and `test_operationrunner` | exit 0 each |
| Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | `0 tests failed out of 18` |
| Scope | `git diff --name-only -- src tests CMakeLists.txt` | exactly §K's files |
| Frozen code | `git diff --stat -- src/app/Dialogs.* src/panels src/tools src/viewer` | empty |

## §I Hazards and their handling

- **H-1 The dependency is on the SPEC text.** OPS-001 has committed
  nothing. Handling: the run starts only after OPS-001 is on `main`,
  and re-reads every cited line and OPS-001's landed code first.
- **H-2 OPS-001's window test changes under this SPEC.** Its
  `theWindowShowsAtOnceAndTheButtonsFollow` (plan §F AC-002) finds a
  `QProgressDialog` under the parent, and its expected totals count on
  the dialog's buttons. The dialog is gone here. Handling: the run
  adapts that slot to find the operations window, re-derives OPS-001's
  totals against what actually landed, and records both in
  `progress.md` §E.2.
- **H-3 Bytes move in jumps.** A file up to 8 MiB is copied whole
  (`src/ops/FileOps.cpp:315`) and its bytes land at the end (`:328`);
  only bigger files report in 1 MiB pieces (`:343-360`). A short speed
  window can read zero or spiky. Handling: the estimate uses a few
  seconds of samples and stays out when they are too few (REQ-OPS2-010);
  M4 verifies with a many-small-files job and a one-big-file job.
- **H-4 Qt behaviour from documentation is not probed.** Hiding versus
  deleting the window, action enablement, bar reuse across rows — the
  run confirms whatever it takes from docs on the installed 6.10.3
  (minimum 6.5, `CMakeLists.txt:17`) before relying on it; the roadmap's
  note on SPEC-THUMB-001 is the precedent. No API newer than 6.5.
- **H-5 `Esc` stops no more.** Today the dialog's `Esc` stops the job
  (`canceled` -> `cancel`, `:234`); the connection is dropped (§B).
  Intended — the window closes and the work goes on — but it is a
  habit change; owner decision 3.
- **H-6 The window must not outlive the runner.** Parented to the
  runner's parent, never deleted on close; the destructor hides it and
  clears the rows before it waits for the worker (`:86-100`). AC-012
  pins the case.
- **H-7 The tree moves under the plan.** Other sessions commit while
  the SPEC waits, and line numbers shift after each edit. Re-read
  before each edit.
- **H-8 The CTest timeout is not in force** (`CMakeLists.txt:142`); a
  hanging test is bounded only by `ctest --timeout 120`. The tests use
  `QTRY_*` with a timeout everywhere, and AC-012 bounds the one wait
  that could hang. Making the setting take effect stays out of scope.
- **H-9 The trash row test needs `RC_TEST_TRASH=1`** (the pattern of
  `tests/fileops.cpp:412-413`); without it AC-008 reports `QSKIP`.

## §J Residual risks (not fixed here)

- The estimate for many-small-files jobs stays coarse: bytes arrive per
  file end, not per chunk. A smoother figure would report inside small
  files too — not here.
- A same-volume move reports before anything (`Engine::begin`,
  `src/ops/FileOps.cpp:211`) and then once more after the rename
  (`src/ops/FileOps.cpp:504-507`): between the two its row shows no
  motion and its estimate stays out.
- The window shows only what the queue holds: no history of past jobs,
  no summary line.
- `README.md` and `.moai/project/product.md` are updated in the sync
  phase, not here.

## §K Files to modify

- `[MODIFY] src/ops/FileOps.h` — the `Progress` interface only
- `[MODIFY] src/ops/FileOps.cpp` — the byte accounting only
- `[MODIFY] src/ops/OperationRunner.h`
- `[MODIFY] src/ops/OperationRunner.cpp`
- `[ADD] src/ops/OperationsWindow.h`
- `[ADD] src/ops/OperationsWindow.cpp`
- `[MODIFY] src/app/MainWindow.h`
- `[MODIFY] src/app/MainWindow.cpp`
- `[MODIFY] tests/operationrunner.cpp`
- `[MODIFY] tests/fileops.cpp`
- `[MODIFY] tests/mainwindow.cpp`
- `[ADD] tests/operationswindow.cpp`
- `[MODIFY] CMakeLists.txt`
- Not modified: `Dialogs.*`, `PaneWidget.*`, `FileView.*`, `src/tools`,
  `src/viewer`, `resources`, `README.md`.

## §L Milestones (priority order; RED -> GREEN inside each)

- **M1 — the bytes in tick.** The `Progress` interface and the
  `Engine`'s byte counters (§F rows 1-7); the slot of AC-009 in
  `tests/fileops.cpp`. The bridge passes them on; nothing shows them
  yet.
- **M2 — the id and the queue API.** `Job`'s id, the waiting list,
  `cancelQueued`, the job-started signal; the runner-level half of
  AC-007 asserted through the runner's API.
- **M3 — the window.** `OperationsWindow` with the running row, the
  waiting list, Stop and the pause controls moved in, the lifetime of
  §B; the new program with AC-001, AC-002, AC-004, AC-005, AC-006,
  AC-007, AC-012's window half; OPS-001's window slot re-read and
  adapted (H-2).
- **M4 — the estimate.** The sample ring, the gate, the line; AC-010,
  AC-011; the H-3 checks.
- **M5 — the menu, the trash row, the gates.** The Window menu item
  (AC-003), the trash row (AC-008, `RC_TEST_TRASH=1`), the full suite
  and scope checks of §H.

## §M MX tag plan

Depth: standard (one new class, one interface change, a queue
mutation).

- `@MX:WARN` above `cancelQueued`: `m_queue` is touched only on the
  GUI thread — `enqueue` (`:145-152`) and the watcher's finished
  handler (`:161-179`) both run there; never from the worker.
- `@MX:WARN` above the byte counters in `Engine`: `m_done` stays units
  (bytes + files + folders, `src/ops/FileOps.cpp:107`);
  `m_doneBytes` stays bytes; feeding one into the other silently
  breaks the bar and the hold.
- `@MX:NOTE` above the sample ring in the window: samples restart after
  a resume; while held the line is out (REQ-OPS2-010).
- `@MX:NOTE` above the lifetime reset: the window is destroyed when
  the last job ends (the plan first said hidden; see §B), and the next
  job makes a new one.
- `@MX:WARN` above the dropped `canceled` connection (`:234`): `Esc`
  and the close button close the window without stopping (H-5) — do
  not "restore" it.

## §N Git environment

`git-strategy.yaml` has `branch_creation.auto_enabled: false`
(`.moai/config/sections/git-strategy.yaml:23`): late-branch, nothing is
created at plan time. The SPEC documents and the roadmap row are
committed on `main` at the end of this phase.

## §O Exclusions ("What NOT to build")

- A speed graph; an estimate for byteless jobs or across a resume; a
  remembered geometry; queue reordering, priorities, a second running
  job; per-waiting-job Pause; the pane button; a global shortcut;
  progress for the move to the Trash; the tools' progress;
  `Dialogs`, `PaneWidget`, `FileView`, the context menu; undo;
  `README.md`.
- Anti-patterns: a timer for the estimate cadence; a second progress
  surface for one job; feeding bytes into the unit count; deleting the
  window on close; addressing queue rows by index or title; inventing
  progress for trash; a fixed `qWait` where a `QTRY_*` fits.
