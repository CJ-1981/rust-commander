# SPEC-OPS-002 — Progress

## Plan-phase record

- **Tier:** M (the roadmap brief's estimate, kept after the plan:
  about 900-1000 lines over 13 files, plan.md §A). **Route:** A
  (main-direct). **Mode:** tdd (RED -> GREEN -> REFACTOR, test by
  test).
- **Origin:** the OPS-002 brief of stage B in
  `.moai/plans/roadmap.md`. The SPEC ID is the proposed one: the
  roadmap's "In progress" row of this session names `OPS-002`, and the
  folder now exists under that ID — nothing to add to the roadmap's
  "Crossing out" section.
- **Interview:** the owner did not answer the four questions of
  2026-12-05 (`interview.md`). The recorded answers are the
  orchestrator's recommended defaults, taken so the plan could go on;
  they are this SPEC's decisions and are listed for confirmation in
  plan.md §A and "Decisions for the owner to confirm".
- **Decisions taken as defaults (binding until the review gate):** one
  non-modal operations window replacing the per-job dialog, opened by
  the 400 ms rule or a Window menu item; the estimate as text only, at
  most twice a second; trash without progress; Tier M. Two further
  decisions the brief left to this plan: the window closes by itself
  when the last job ends (plan.md §B, with the rejected alternative),
  and the brief's "a button while jobs exist" is out of scope
  (plan.md §B).
- **Design route:** the SPEC declares a UI surface, so the conditional
  design route (`spec-workflow.md` § Conditional Design Route) may
  insert a design phase; recorded as owner decision 6 in plan.md. The
  artifact set stays Tier M.
- **Dependency:** the run may start only after SPEC-OPS-001 is
  committed to `main`; that SPEC is in its run phase in
  `WT-ops-pause` and has committed nothing, so this SPEC builds on
  OPS-001's SPEC text (plan.md H-1). `SPEC-CLASH-001`'s plan (in this
  checkout, uncommitted) also touches `OperationRunner.h`; its
  constraint — no new member inside the answer group at
  `src/ops/OperationRunner.h:80-84` — is respected here: this SPEC's
  queue and window members go elsewhere in the class.
- **Worktree / branch:** none created. Plan runs in the main checkout.
  `SPEC-OPS-001`, `SPEC-THUMB-001` and `SPEC-WORK-001` are in their
  run phases in sibling worktrees; `SPEC-CLASH-001` and this SPEC are
  planned in this checkout.
- **Phase 1 — SKIP.** No worktree, no branch. The run phase starts
  from `main` at the HEAD it finds, with a clean source tree apart
  from `.moai/state/` routing files.
- **Phase 4 mode selection — solo (`serial`).** One implementer; the
  files depend on each other (the interface, then the engine, then the
  window). Recommended invocation, after OPS-001 lands:
  `/moai run SPEC-OPS-002 --solo`.
- **Where the brief and the code disagreed, the code won:**
  - The brief's check-first said "the test helpers that wait on
    `OperationRunner::finished` will change with a persistent window" —
    from the code, `finished` is emitted once per job end and is
    independent of any window (`src/ops/OperationRunner.cpp:175`), so
    the spy in `tests/panewidget.cpp:79` keeps working. What changes is
    OPS-001's `findChild<QProgressDialog>` slot (plan.md H-2).
  - The brief's check-first said "time left needs `tick` to keep
    timestamps" — the runner already keeps clock points for its reports
    (`src/ops/OperationRunner.cpp:43-63`, `:74-75`), so the timestamps
    come from there and `FileOps` keeps none (plan.md §D).
  - The brief's "a button while jobs exist" is decided out of scope
    (plan.md §B).
- **Release label:** `phase` is `"v0.4.0 target"`, not OPS-001's
  `"v0.3.1 target"`: `v0.3.1` is tagged and released (git tags), and
  SPEC-CLASH-001, authored the same day, carries the same newer label.
- **Line numbers:** every citation read in this phase from the working
  tree at `a837234` (2026-12-05); no audit has confirmed them yet.
- **Baselines:** nobody has run the suite for this SPEC. The figures
  used (operationrunner 9 slots / 11 printed, fileops 24, mainwindow
  38, panewidget 41) come from OPS-001's recorded run-start baseline
  and from counting `tests/operationrunner.cpp:96-108` in this tree;
  plan.md §G derives its totals from them and the run re-reads
  everything (H-1, H-2).

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set (Tier M): spec.md, plan.md, acceptance.md,
  spec-compact.md, progress.md.
- SPEC ID check (Bash): `SPEC-OPS-002` -> `PASS` (verbatim output of
  `[[ "$ID" =~ ^SPEC(-[A-Z][A-Z0-9]*)+-[0-9]{3}$ ]] && echo PASS`;
  directory `.moai/specs/SPEC-OPS-002/`, which held `interview.md`
  only; unique in `.moai/specs/`).
- Requirements: 11 (REQ-OPS2-001..011); Tier M ceiling 16.
- Acceptance criteria: 12 (AC-001..012); Tier M ceiling 16. Every
  requirement has at least one criterion; no criterion without a
  requirement (acceptance.md §D.3).
- `[NEEDS CLARIFICATION]` markers: none. Six decisions are recorded
  under plan.md "Decisions for the owner to confirm" instead.
- Frontmatter: the canonical 12 fields + `tier: M` +
  `depends_on: [SPEC-OPS-001]`; `phase` is a release label
  (`"v0.4.0 target"`), not a stage.
- Audit: iteration 1 FAIL at 0.81 (threshold 0.80) on one blocking
  defect (D1, the expected `test_operationrunner` total counting
  OPS-001's skipping slot as passing) plus five minor findings (D2-D6);
  all applied in spec.md 0.2.0 and the sibling documents.
- plan_complete_at: 2026-12-05T09:52:16Z
- plan_status: audit-ready

## §E.2 Run-phase Evidence

Worktree `WT-ops-window` at `rust-commander-spec-ops-002`; all changes
left uncommitted as instructed. TDD (RED -> GREEN -> REFACTOR),
milestones M1-M5 in plan.md §L order.

### Measured before-counts (start of run, clean build)

| Program | Command (from the worktree root) | Measured baseline |
|---|---|---|
| `test_operationrunner` | `QT_QPA_PLATFORM=offscreen ./build/bin/test_operationrunner` | `Totals: 19 passed, 0 failed, 1 skipped, 0 blacklisted` |
| `test_operationrunner` | same with `RC_TEST_TRASH=1` | `Totals: 20 passed, 0 failed, 0 skipped, 0 blacklisted` |
| `test_fileops` | `QT_QPA_PLATFORM=offscreen ./build/bin/test_fileops` | `Totals: 24 passed, 0 failed, 1 skipped, 0 blacklisted` |
| `test_fileops` | same with `RC_TEST_TRASH=1` | `Totals: 25 passed, 0 failed, 0 skipped, 0 blacklisted` |
| `test_mainwindow` | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow` | `Totals: 42 passed, 0 failed, 0 skipped, 0 blacklisted` |
| `test_panewidget` | `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget` | `Totals: 44 passed, 0 failed, 0 skipped, 0 blacklisted` |

### Totals re-derived from the measured baselines (plan §G corrected)

- `test_operationswindow` (new, 8 slots + 2 Qt cases):
  `10 passed, 0 failed, 1 skipped` / `11 passed, 0 failed, 0 skipped`
  with `RC_TEST_TRASH=1` — as the plan derived.
- `test_operationrunner`: 20 passed, 0 failed, 1 skipped / 21 passed,
  0 failed, 0 skipped with trash — as the plan derived; **21 passed,
  0 failed, 1 skipped / 22 passed, 0 failed, 0 skipped** after the review
  fixes added the `enqueueingFromDoneHandsTheRowOverFirst` slot (below).
- `test_fileops`: 25 passed, 0 failed, 1 skipped / 26 passed, 0 failed,
  0 skipped with trash — as the plan derived.
- `test_mainwindow`: **43** (plan said 39; its 38 baseline was stale —
  the tree has 42), confirmed.
- `test_panewidget`: **44** (plan said 41; the tree has 44), unchanged,
  confirmed.

### Milestones: RED -> GREEN

- **M1 (bytes in tick).** RED (verbatim compiler output):
  `tests/fileops.cpp:54:39: error: only virtual member functions can be
  marked 'override'` — the slot and `Recorder` written against the
  byte-carrying tick that did not exist. GREEN: `FileOps::Progress` gains
  a byte-carrying virtual with a forwarding default (see Deviations 2),
  `Engine` gains `m_doneBytes`/`m_totalBytes` fed at begin, add, the fast
  copy and the chunk loop; `Bridge` passes them through. One test-side
  correction: the stopped-copy sub-assertion first ran against the first
  copy's leftover target (it stopped at the overwrite question, not at a
  chunk); the stopped copy now runs first, on a fresh target. AC-009
  green: `Totals: 25 passed, 0 failed, 1 skipped`.
- **M2 (id and queue API).** RED (verbatim compiler output):
  `error: no member named 'WaitingJob' in 'OperationRunner'` +
  `no member named 'waitingJobs'` + `no member named 'cancelQueued'`
  (4 errors; `tests/operationswindow.cpp` created here with the AC-007
  runner-level slot; `operationswindow` appended to `APP_TESTS`).
  GREEN: `Job.id` from a counter in `enqueue`, `WaitingJob` (public),
  `waitingJobs()`, `cancelQueued(id)` (Done with an empty error,
  `finished` once), signal `jobStarted(quint64)`.
- **M3 (the window).** RED (verbatim compiler output):
  `fatal error: 'ops/OperationsWindow.h' file not found` in both test
  programs. GREEN: `OperationsWindow` + the runner rewired (the dialog
  and its hand-placed pause row removed). Two defects found by the new
  slots and fixed: (a) the running row's title label had no objectName —
  AC-001 crashed reading a null `QLabel`; (b) the window had no
  `Qt::Window` flag — as a plain child widget it never mapped under the
  hidden offscreen parent (the old `QProgressDialog` was a `Qt::Dialog`
  top-level), so `isVisible()` stayed false and a later read hit freed
  memory (SIGSEGV). Crash-report backtraces read for both.
- **M4 (the estimate).** RED (verbatim failures):
  `'hasDigits(texts.last())' returned FALSE. (no speed and time left
  after a second of reports)` and `'hasDigits(estimate->text())'
  returned FALSE. (no estimate after a second of reports)`. GREEN: the
  sample ring (at least two samples spread over 1000 ms, samples older
  than 6 s drop off), the 500 ms recompute gate, and the line
  `"%1/s, about %2 left"`. H-3 checks (plan §L) — a temporary probe slot
  ran both shapes on the real runner and was removed after:
  `PROBE big file: "1,2 GB/s, about 1 s left"`;
  `PROBE many files (20000): "9,2 kB/s, about 5 s left"` (bytes arrive
  per file end; the line stays honest, no invented figures).
- **Review fixes (post-review warning F1 and clean-up F3).** The
  finished handler tore the window down after `job.done`; the dialog it
  replaced was torn down before its callbacks, so a Done callback that
  enqueues work would find its new job's row wiped and the window
  deleted mid-queue. RED first (verbatim failure):
  `'rowAtDone.isEmpty()' returned FALSE. (the row still said 'Deleting'
  when Done ran; it must be handed over first)` — the new slot
  `enqueueingFromDoneHandsTheRowOverFirst` reads the running row inside
  the Done callback. GREEN: the window teardown (`jobEnded` and the
  delete-at-empty) moved before `job.done`; the @MX:NOTE travels with
  it. The slot's other assertions (the callback's enqueued copy ends
  with an empty error and its file, the window gone at the queue's end,
  nothing busy) pass before and after the fix — they pin the flow; only
  the row-at-Done assertion is order-sensitive, because the wipe the
  old order made was repaired within the same handler invocation, with
  no event pump between, and is otherwise unobservable. F3: the comment
  in `stopWhileHeldEndsTheJobAsBefore` (and its inline note) reworded —
  Esc and the close button now only hide the operations window; only
  Stop stops. AC-006 was NOT given a Stop press: its Given pins exactly
  three jobs and the fixed press sequence Pause, Pause all, Resume,
  Resume all; inserting Stop would need a fourth queued job (a changed
  Given) or would drop a pinned claim, and Stop-while-held is already
  exercised by OPS-001's `stopWhileHeldEndsTheJobAsBefore` through the
  same runner entry (`cancel()`). The Stop button's click->`cancel()`
  wiring stays a person's check (below).
- **Flake found and fixed during the review re-verification.** One
  `RC_TEST_TRASH=1` run of `test_operationswindow` failed
  `closingTheWindowKeepsTheWorkGoing` (`'again->findChild<QProgressBar
  *>()->value() > valueBefore' returned FALSE`): on a fast disk the
  2 GiB copy could end inside the 200 ms hidden wait, and the read
  raced the job's own `jobEnded()` (which resets the bar to 0) while
  the window was still findable (its `deleteLater` unprocessed). The
  plan's own remedy: the slot's file grew to 3 GiB, and the guard that
  reports a destroyed window stays. Six further trash runs green.
- **M5 (menu, trash row, gates).** AC-008 RED (verbatim failure):
  `Actual (title): ""` vs `"Moving to the Trash"` — `jobStarted` was
  emitted before the window's rows were fed, so the AC-008 spy saw the
  previous job's row. GREEN: `run()` feeds the window first, then emits.
  AC-003 RED (verbatim failure):
  `Actual (menus.at(viewAt + 1)->text()): "&Help"` — no Window menu.
  GREEN: `MainWindow::Actions` gains `operations` (created without an
  icon, `NoRole`, disabled at start), a Window menu between View and
  Help, and enable-state wiring on `jobStarted`/`finished` +
  `isBusy()`. One more fix inside the AC-003 slot itself (test-side,
  not product code): the pane's debounced refresh had not picked up the
  400 new files when the marks were taken, so the slot now waits for the
  listing to hold 403 rows before `selectAll()`.

### Acceptance criteria

- AC-001: PASS — `test_operationswindow`
  `theWindowOpensItselfForALongJob` —
  `QT_QPA_PLATFORM=offscreen ./build/bin/test_operationswindow`
- AC-002: PASS — `test_operationswindow`
  `theWindowDoesNotShowForSmallWorkAndNothingIsLeftOpen` — same command
- AC-003: PASS — `test_mainwindow` `theWindowMenuItemFollowsTheJobs` —
  `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow`
- AC-004: PASS — `test_operationswindow`
  `closingTheWindowKeepsTheWorkGoing` — same command as AC-001
- AC-005: PASS — `test_operationswindow`
  `theWindowClosesWhenTheLastJobEnds` — same command as AC-001
- AC-006: PASS — `test_operationswindow`
  `thePauseControlsOfOps001LiveInTheWindow` — same command as AC-001
- AC-007: PASS — `test_operationswindow`
  `cancellingAQueuedJobEndsWithoutRunning` — same command as AC-001
- AC-008: PASS with `RC_TEST_TRASH=1` — `test_operationswindow`
  `aTrashJobIsListedWithoutABar` —
  `RC_TEST_TRASH=1 QT_QPA_PLATFORM=offscreen ./build/bin/test_operationswindow`;
  SKIPPED without it (QSKIP, `Totals: 10 passed, 0 failed, 1 skipped`)
- AC-009: PASS — `test_fileops` `tickCarriesTheBytesAlongsideTheUnits` —
  `QT_QPA_PLATFORM=offscreen ./build/bin/test_fileops`
- AC-010: PASS — `test_operationswindow`
  `theEstimateLineRefreshesAtMostTwiceASecond` — same command as AC-001
- AC-011: PASS — `test_operationswindow`
  `theEstimateStaysOutWhenItCannotBeMade` — same command as AC-001
- AC-012: PASS — `test_operationrunner`
  `goingAwayWithTheWindowOpenDoesNotHang` —
  `QT_QPA_PLATFORM=offscreen ./build/bin/test_operationrunner`

12 of 12 PASS (AC-008 needs `RC_TEST_TRASH=1`).

### Final verbatim Totals lines

Programs that changed (last run of each):

```
QT_QPA_PLATFORM=offscreen ./build/bin/test_operationswindow
Totals: 10 passed, 0 failed, 1 skipped, 0 blacklisted, 14092ms
RC_TEST_TRASH=1 QT_QPA_PLATFORM=offscreen ./build/bin/test_operationswindow
Totals: 11 passed, 0 failed, 0 skipped, 0 blacklisted, 14561ms
QT_QPA_PLATFORM=offscreen ./build/bin/test_operationrunner
Totals: 21 passed, 0 failed, 1 skipped, 0 blacklisted, 5848ms
RC_TEST_TRASH=1 QT_QPA_PLATFORM=offscreen ./build/bin/test_operationrunner
Totals: 22 passed, 0 failed, 0 skipped, 0 blacklisted, 6505ms
QT_QPA_PLATFORM=offscreen ./build/bin/test_fileops
Totals: 25 passed, 0 failed, 1 skipped, 0 blacklisted, 83ms
RC_TEST_TRASH=1 QT_QPA_PLATFORM=offscreen ./build/bin/test_fileops
Totals: 26 passed, 0 failed, 0 skipped, 0 blacklisted, 110ms
QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow
Totals: 43 passed, 0 failed, 0 skipped, 0 blacklisted, 2872ms
```

Unchanged, re-read: `test_panewidget`
`Totals: 44 passed, 0 failed, 0 skipped, 0 blacklisted, 4205ms`.

Stability (§H): five consecutive runs each of `test_operationswindow`
(`10 passed, 0 failed, 1 skipped`; times 12.4-18.2 s) and
`test_operationrunner` (`20 passed, 0 failed, 1 skipped`) — exit 0 each.
After the review fixes: three runs each with and without
`RC_TEST_TRASH=1` — `test_operationrunner` `21 passed, 0 failed,
1 skipped` / `22 passed, 0 failed, 0 skipped`, `test_operationswindow`
`10 passed, 0 failed, 1 skipped` / `11 passed, 0 failed, 0 skipped` —
exit 0 each (the one failure that started the AC-004 flake fix is
recorded above; six further trash runs green after it).

Full suite:

```
RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120
100% tests passed, 0 tests failed out of 18
Total Test time (real) =  42.19 sec
```

Scope checks (§D.5), re-run after the review fixes: `git diff
--name-only -- src tests CMakeLists.txt` lists the ten modified files;
with the three new ones (`src/ops/
OperationsWindow.h`, `src/ops/OperationsWindow.cpp`,
`tests/operationswindow.cpp`) the set is exactly plan §K's thirteen.
`git diff --stat -- src/app/Dialogs.* src/panels src/tools src/viewer`
is empty. The `src/ops/FileOps.cpp` diff was reviewed to touch only the
byte counters and the `tick` pass-through (§D.4).

### OPS-001 slot adapted (H-2)

`theWindowShowsAtOnceAndTheButtonsFollow` (and, of necessity, the
helpers it shares) were adapted to the operations window; every original
assertion is kept: the window is found within 400 ms (via the hold), the
file line starts with "Paused", the buttons read "Resume"/"Pause all"
and follow the state both ways, the bar's value is unchanged across
200 ms while held, the window stays visible across Resume, and
Resume all ends the job. The `QProgressDialog`-typed `waitPaused` and
`buttonWithText` helpers are retyped to `OperationsWindow`/`QWidget`
(five more OPS-001 slots call `waitPaused`; their logic is unchanged).
Its fixture grew to a 512 MiB file so the checks after the Resume run
under a job that is still alive. `tests/operationrunner.cpp` no longer
includes `QProgressDialog`.

### Corrections of stale plan figures

- Baselines: `test_mainwindow` 42 (plan assumed 38), `test_panewidget`
  44 (plan assumed 41) — other SPECs landed in between; expected totals
  re-derived to 43 and 44 and confirmed by the runs above.
- Citations: every plan.md `file:line` was re-read in the tree before
  its edit (H-1/H-7); none of the cited line numbers matched.
- The 256 MiB sparse-copy premise of the AC Givens is stale on this
  machine (see Deviation 3): a probe measured 154 ms for 256 MiB,
  376 ms for 512 MiB, 906 ms for 1024 MiB, with several-fold variance
  between runs (one 3 GiB copy took over 15 s under disk pressure).

### Deviations from the plan

1. **The window is deleted, not kept hidden, when the last job ends**
   (plan §B says "hidden, not destroyed; the next queue reuses it").
   AC-003, AC-005 and AC-012 all require `findChild` to find nothing
   under the parent after the last job ends and after the runner is
   gone; a kept window would be found there. The window is `deleteLater`'d
   when the queue empties and deleted in the destructor; a fresh queue
   makes a fresh window. The @MX:NOTE at the site records this.
2. **The bytes travel in a second, forwarding virtual** rather than the
   3-arg tick's signature growing (plan §F row 1: "the signature gains
   bytesDone and bytesTotal"). The frozen `NoProgress`
   (`src/tools/DuplicatesWindow.cpp:110`) implements `Progress`, and
   plan §K and the §D.5 frozen-code check forbid touching `src/tools`;
   a signature change would have forced a change there. The 3-arg tick
   stays pure; implementers that want the bytes override the 5-arg
   (the `Bridge` and `Recorder` do); the 5-arg defaults to forwarding.
3. **AC Given file sizes bumped where the copy must outlast a timed
   read or the show delay**: AC-001 uses 2048 MiB (the one pure
   delay-path slot), AC-004 1024 MiB, AC-006 3072 MiB; AC-005, AC-007
   and AC-008 keep the ACs' 256 MiB (wait-based or spy-based, no timed
   read). OPS-001's adapted slot uses 512 MiB. Reason: a 256 MiB sparse
   copy finishes in ~154 ms here, under the 400 ms show delay, and the
   speed varies several-fold between runs; the plan's own hazard
   philosophy (OPS-001 H-1) is "bigger file, not longer wait". The
   ACs' assertions are unchanged.
4. **AC-004/005/006/007/008/012 open the window through the hold**
   (`pause()` shows it at once, per OPS-001 REQ-OPS-002, then
   `resume()`) instead of waiting out the show delay. Their Givens say
   "a copy running with its window open" without naming the opener; the
   hold-open removes every dependence on copy duration (the runner's
   remaining size is the test's runway). AC-001 remains the one test of
   the delay path itself. Helper: `runUnderTheWindow(Fixture &)`.
5. **`setWaiting` removes old rows from the window's children at once**
   (hide + unparent + `deleteLater`): a dropped row must not be listed
   a moment longer (AC-007's row count), and `deleteLater` alone kept
   the ghost rows among the children until the next pump; plain
   `delete` is unsafe because this runs inside a Cancel button's own
   clicked signal.
6. **The pause functions push the button texts to the window directly**
   (`setHoldState` from `pause`/`pauseAll`/`releaseHeld`): while a job
   is held no report may come, so nothing else would move "Pause" to
   "Resume" after a press (AC-006 reads the texts after pressing while
   held).
7. **`run()` feeds the window before emitting `jobStarted`**: AC-008's
   spy reads the row on the signal and must see the new job's row, not
   the previous one. Caught as a genuine RED (title was `""`).
8. **`showProgress` guards on `!m_watcher`** (a stale queued report must
   not open a window over finished work) and a user-closed window is
   not re-shown by reports (only creation shows it; the menu item is
   the way back) — the plan's §B wording ("open or raise it") read
   against REQ-OPS2-003.
9. No new dependencies; no files outside plan §K's list; no SPEC body
   documents edited.

### Person's checks after the run (§D.4; offscreen tests cannot show these)

- `Esc` and the window's close button: both hide the window and the
  work goes on; only Stop stops (the window maps Esc to close via
  `keyPressEvent`; no offscreen test presses it).
- The window's look on macOS and Windows: row heights, the estimate
  line's fit, the waiting rows' width on narrow windows (the window has
  a 360 px minimum width; no geometry is remembered).
- The macOS menu bar: the "&Window" menu's placement and that the
  "&Operations" item stays in it (Cocoa may recognise a Window-titled
  menu; the action carries `NoRole`).
- The estimate's figures for plausibility on a real copy (the tests
  judge presence and cadence, not accuracy); note the many-small-files
  case is coarse (bytes arrive per file end, plan §J).
- A trash job's row (title, no bar) over a real Trash move.


## §E.3 Run-phase Audit-Ready Signal

- run_status: implemented
- run_evidence_committed_at: 2026-12-05
- run_branch: WT-ops-window, code at `315a6f9`
- acceptance_criteria: 12 of 12 PASS (AC-008 with `RC_TEST_TRASH=1`;
  skipped without it)
- independent_review: PASS 95/100, no critical finding; the warning
  fixed with a regression test (`enqueueingFromDoneHandsTheRowOverFirst`)

## §E.4 Sync-phase Audit-Ready Signal

- `main` merged into `WT-ops-window` (`e900de2`): one textual conflict
  in `MainWindow.cpp`, both sides kept; the new test fixture follows
  CLASH-001's answer type.
- Suite on the merged branch, measured by the orchestrator:
  `100% tests passed, 0 tests failed out of 18`, 42.98 s. Each of the
  five programs three times, no failure: `test_operationswindow`
  `10 passed, 0 failed, 1 skipped` (with `RC_TEST_TRASH=1` 11 passed),
  `test_operationrunner` `23 passed, 0 failed, 1 skipped` (24 passed),
  `test_fileops` `47 passed, 0 failed, 1 skipped` (48 passed),
  `test_mainwindow` 52 passed, `test_panewidget` 48 passed.
- Documents updated on the branch (`cdb74de`): `README.md` (the file
  operations paragraph and the paste paragraph),
  `.moai/project/product.md`, `.moai/project/structure.md`.
- SPEC documents corrected on `main`: plan.md §B (the window is
  destroyed, not hidden), §G (the totals measured at each step), §M;
  spec-compact.md; the AC table of spec.md set to PASS; status
  implemented.
- Not verified by any test: how the window looks on a real screen, and
  `Esc` and close there; no test clicks Stop in the new program (the
  wiring is one connection, and stopping a held job is covered in
  `test_operationrunner` through the same call).

## Plan audit

- plan-audit iteration 1: FAIL, 0.81
  (`.moai/reports/plan-audit/SPEC-OPS-002-review-1.md`); the blocking
  defect D1 and the optional findings D2-D6 applied in 0.2.0 by
  manager-spec on the orchestrator's re-delegation.

- run-phase evidence committed: code on `WT-ops-window` at `315a6f9` (13 files, the list of plan.md §K); this evidence committed on `main`
- independent review: `.moai/reports/SPEC-OPS-002-run-review-1.md`, PASS 95/100 (Functionality 95, Security 100, Craft 90, Consistency 95), no critical finding; its one warning fixed with a regression test
