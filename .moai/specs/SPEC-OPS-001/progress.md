# SPEC-OPS-001 — Progress

## Plan-phase record

- **Tier:** S (chosen by the owner on 2026-12-05, with the scope cut
  to pause and resume). **Route:** A (main-direct). **Mode:** tdd (RED ->
  GREEN -> REFACTOR, test by test).
- **Origin:** the first item of `.moai/plans/roadmap.md` without a SPEC
  (stage B, OPS-001). The SPEC ID is the proposed one: nothing to add
  to the roadmap's "Crossing out" section.
- **Scope change:** the roadmap brief for OPS-001 had five parts. Two
  are here (pause and resume, Pause all); the other three are the brief
  of OPS-002, added to the roadmap in this phase.
- **Interview:** skipped. The brief names the modules and the functions
  (clarity above the skip threshold). Four decisions were asked instead:
  the tier, what Pause acts on, the window, and quitting with jobs open.
- **Decisions of the owner (binding, 2026-12-05):** the tier and the
  scope are Tier S with the scope cut; Pause acts on the running job
  and on the queue (Pause all); closing the main window with jobs open
  stays as it is (no question).
- **Design:** skipped (no new screen; two buttons in an existing
  window).
- **Worktree / branch:** none created. Plan runs in the main checkout.
  `SPEC-VIEW-001` and `SPEC-PATH-001` are in their run phase in sibling
  worktrees; `SPEC-CLASH-001` and `WORK-001` are in their plan phase in
  this checkout. This SPEC touches `src/ops/OperationRunner.*` and
  `tests/operationrunner.cpp` only.
- **Phase 1 — SKIP.** No worktree, no branch. The run phase starts from
  `main` at the HEAD it finds (other sessions commit while the SPEC
  waits), with a clean source tree apart from `.moai/state/` routing
  files.
- **Phase 4 mode selection — solo (`serial`).** One implementer, three
  files that depend on each other. Recommended invocation:
  `/moai run SPEC-OPS-001 --solo`.
- **Where the brief and the code disagreed, the code won:** the
  progress window is made in `OperationRunner::showProgress`
  (`src/ops/OperationRunner.cpp:222-237`), not in `Dialogs`; there are
  no timestamps beyond the show delay and the update throttle; nothing
  of pause, speed or time left exists.
- **Line numbers:** read from the working tree by a read-only
  exploration, then every citation confirmed by the plan audit of
  iteration 1 at `08568c6`.

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set (Tier S): spec.md, plan.md (AC in spec.md §F and
  plan.md §F), spec-compact.md, progress.md.
- SPEC ID check (Bash): `SPEC-OPS-001` -> `PASS` (directory
  `.moai/specs/SPEC-OPS-001/`, unique).
- Requirements: 8 (REQ-OPS-001..008); ceiling 8 for Tier S.
- Acceptance criteria: 8 (+1 edge case: AC-004a); ceiling 8.
- `[NEEDS CLARIFICATION]` markers: none. Two candidates are recorded as
  hazards instead, because they cannot be seen offscreen: plan.md §H-2
  (where the two buttons land in the stock `QProgressDialog`) and §H-8
  (the CTest timeout that is set but not applied).
- Audit: iteration 1 FAIL at 0.81 (threshold 0.75) on six blocking
  defects of the 0.1.0 draft: over the Tier S budget (10 requirements,
  11 criteria), a test mapping that differed between the documents,
  the test count and totals wrong, AC-003 not observable as sequenced,
  the CTest timeout mis-cited, a stale baseline. All six applied in
  0.2.0.
- Audit: iteration 2 PASS at 1.00 (threshold 0.75); no blocking or
  major finding left.
- plan_complete_at: 2026-12-05T09:30:33Z
- plan_status: audit-ready

## §E.2 Run-phase Evidence

Run in the worktree `/Users/chimin/Documents/script/rust-commander-spec-ops-001`
(branch `WT-ops-pause`), offscreen, Release build. Mode: tdd.

- **Baseline (before the change):** `test_operationrunner` `Totals: 11
  passed, 0 failed, 0 skipped` (9 slots + the two framework cases);
  `test_panewidget` 41/0/0; `test_mainwindow` 38/0/0.
- **RED 1 — the nine slots written, build fails on the missing members.**
  Verbatim first errors (20 errors in all, ending in `fatal error: too
  many errors emitted, stopping now`):

  ```
  tests/operationrunner.cpp:393:14: error: no member named 'pause' in 'OperationRunner'
    393 |     f.runner.pause();
        |     ~~~~~~~~ ^
  tests/operationrunner.cpp:394:40: error: no member named 'isPaused' in 'OperationRunner'
    394 |     QTRY_COMPARE_WITH_TIMEOUT(f.runner.isPaused(), true, 2000);
  ```

- **RED 2 — declarations added (empty bodies), build green, assertions
  fail.** Verbatim (test_operationrunner, default env):

  ```
  FAIL!  : TestOperationRunner::pauseHoldsAJobUntilItIsResumed() Compared values are not the same
     Actual   (f.runner.isPaused()): 0
     Expected (true)               : 1
  FAIL!  : TestOperationRunner::theWindowShowsAtOnceAndTheButtonsFollow() '(dialog = f.window.findChild<QProgressDialog *>()) != nullptr' returned FALSE. ()
  FAIL!  : TestOperationRunner::stopWhileHeldEndsTheJobAsBefore() Compared values are not the same
     Actual   (f.runner.isPaused()): 0
     Expected (true)               : 1
  FAIL!  : TestOperationRunner::resumeUnderPauseAllReleasesTheRunningJobOnly() 'f.runner.isHoldAll()' returned FALSE. ()
  SKIP   : TestOperationRunner::aJobWithoutProgressIsNotHeld() set RC_TEST_TRASH=1 to put test files into the real Trash
  FAIL!  : TestOperationRunner::pauseAllEndsWithTheQueue() 'f.runner.isHoldAll()' returned FALSE. ()
  FAIL!  : TestOperationRunner::theGuiStaysFreeWhileAJobIsHeld() Compared values are not the same
     Actual   (f.runner.isPaused()): 0
     Expected (true)               : 1
  FAIL!  : TestOperationRunner::goingAwayWhileHeldDoesNotHang() Compared values are not the same
     Actual   (runner->isPaused()): 0
     Expected (true)              : 1
  FAIL!  : TestOperationRunner::aPauseAskedDuringTheOverwriteQuestionTakesEffectAfterIt() Compared values are not the same
     Actual   (f.runner.isPaused()): 0
     Expected (true)               : 1
  Totals: 11 passed, 8 failed, 1 skipped, 0 blacklisted, 35168ms
  ```

  AC-002's RED also recorded (first run of the stubs): "the requested
  timeout (400 ms) was too short, 450 ms would have been sufficient this
  time" — the window only came up at the stock 400 ms show delay, which
  is exactly what REQ-OPS-002 removes.

- **GREEN totals per test** (`Totals: 19 passed, 0 failed, 1 skipped`
  by default; AC-004a PASS with `RC_TEST_TRASH=1`, giving `20 passed,
  0 failed, 0 skipped`):

  | AC | Test | Result |
  |---|---|---|
  | AC-001 | `pauseHoldsAJobUntilItIsResumed` | PASS |
  | AC-002 | `theWindowShowsAtOnceAndTheButtonsFollow` | PASS |
  | AC-003 | `stopWhileHeldEndsTheJobAsBefore` | PASS |
  | AC-004 | `resumeUnderPauseAllReleasesTheRunningJobOnly` | PASS |
  | AC-004a | `aJobWithoutProgressIsNotHeld` | SKIP default, PASS with `RC_TEST_TRASH=1` |
  | AC-005 | `pauseAllEndsWithTheQueue` | PASS |
  | AC-006 | `theGuiStaysFreeWhileAJobIsHeld` | PASS |
  | AC-007 | `goingAwayWhileHeldDoesNotHang` | PASS (destructor 0 ms) |
  | AC-008 | `aPauseAskedDuringTheOverwriteQuestionTakesEffectAfterIt` | PASS |

- **plan.md §G self-verification, real results:**

  | Check | Command | Expected | Actual |
  |---|---|---|---|
  | Build | `cmake --build build` | exit 0 | exit 0, no warnings |
  | Runner | `QT_QPA_PLATFORM=offscreen ./build/bin/test_operationrunner \| grep Totals` | `19 passed, 0 failed, 1 skipped` (corrected; the worktree's plan.md says 17) | `Totals: 19 passed, 0 failed, 1 skipped, 0 blacklisted, 4701ms` |
  | Runner, trash | `RC_TEST_TRASH=1 ...` | `20 passed, 0 failed, 0 skipped` (corrected; plan.md says 18) | `Totals: 20 passed, 0 failed, 0 skipped, 0 blacklisted, 6534ms` |
  | Stability | five runs | exit 0 each | five runs exit 0 (4.7-4.9 s each), after the fixes listed below |
  | Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | 0 failed of 17 | `100% tests passed, 0 tests failed out of 17` |
  | Scope | `git diff --name-only -- src tests CMakeLists.txt resources` | the three files of §J | exactly `src/ops/OperationRunner.cpp`, `src/ops/OperationRunner.h`, `tests/operationrunner.cpp` |
  | Frozen code | `git diff --stat -- src/ops/FileOps.* src/app src/panels src/tools` | empty | empty |
  | Neighbours | `test_panewidget`, `test_mainwindow` | 41/0/0, 38/0/0 | 41/0/0 and 38/0/0 — unchanged |

- **Deviations from plan.md (each with its reason):**

  1. **`holdIfHeld` takes the report's values and the Bridge's window
     flags** — `holdIfHeld(done, total, current, bool &told, bool &shown)`
     — where plan.md §E wrote a bare `holdIfHeld()`. Decision 1 step 1
     needs the report's values to post the update, and the "told"/"shown"
     state lives on the Bridge (per job), so they are passed in.
     Mechanical; the plan's three steps are unchanged.
  2. **The buttons are placed by a `PauseProgressDialog` subclass, not by
     a layout insert.** plan.md §E/H-2 assumed the stock `QProgressDialog`
     layout is a `QBoxLayout` with `addWidget` as the fallback. On the
     installed Qt 6.10.3 the dialog has **no layout object at all**
     (`layout()` returns null even after `show()` — verified offscreen and
     in the Qt 6.10.3 source: children are positioned by hand in
     `QProgressDialogPrivate::layout()`, re-run from `resizeEvent` and on
     style change, and the label is stretched over whatever height the
     window has, so no resize can open a slot). A first attempt that grew
     the window and moved the Stop button looped forever (stack overflow,
     caught by the tests as a SIGSEGV). The subclass now re-places label,
     bar, pause row and Stop from their size hints right after the stock
     layout runs (row between bar and Stop, centred where the stock style
     centres the cancel button), and grows the window once to fit the row.
     AC-002 checks texts, not pixels (H-2); the real window on macOS and
     Windows is still a person's check.
  3. **`cancel()` wakes the hold wait** (`notify_all` on `m_released`
     under `m_holdMutex`). plan.md §D states Stop/Esc/close wake the wait
     while held, but §E's file-by-file plan did not list the change to
     `cancel()`. Required for REQ-OPS-004; without it a held job would
     not wake on Stop.
  4. **The `told` flag also resets when the hold ends** (right after the
     wait), not only on unheld reports. Without it, a Resume followed
     quickly by Pause all (before the worker's next unheld report) let the
     second hold wait silently with a stale window — caught by AC-002
     failing deterministically.
  5. **The Bridge's `m_shown` is set when the hold-tell posts its update.**
     The tell bypasses the show delay, so tick's own "shown" logic would
     otherwise post a second `showProgress` right after a Resume, orphaning
     the first window (caught by AC-002).
  6. **`updateProgress` is re-entrancy-safe.** Qt 6.10.3's
     `QProgressDialog::setValue()` calls `QCoreApplication::processEvents()`
     while the dialog is modal (verified in the Qt source); the job can
     therefore end "inside" `setValue`, the finished handler nulls
     `m_progress`, and the next line would dereference null. The function
     now works on a local pointer and stops when the window is no longer
     the one the report belongs to. Found via an ASAN build after the
     first GREEN runs crashed (SIGSEGV) in roughly 1 of 3 runs.
  7. **Stale hold-updates are dropped** (`if (m_closing || !m_watcher)
     return` in the tell lambda). A hold-update posted by the worker can be
     delivered after its job ended; without the guard it would open a
     window for a dead job — a path stock code never had, because its
     updates only ever called `updateProgress`, whose null guard made a
     stale update harmless.
  8. **plan.md §F/§G expected totals were 2 too low** (17/18): corrected
     per the orchestrator's note to 19/20 — the worktree's plan predates
     the fix made on main. All totals above use the corrected numbers.

- **Files changed (run phase):** `src/ops/OperationRunner.h`,
  `src/ops/OperationRunner.cpp`, `tests/operationrunner.cpp`. Committed
  once: `6317165` `feat(ops): SPEC-OPS-001 pause and resume for file
  operations` (608 insertions, 10 deletions). `progress.md` is written
  but left uncommitted, per instructions.

## §E.3 Run-phase Audit-Ready Signal

```yaml
run_complete_at: 2026-12-05T10:30:21Z
run_commit_sha: 63171657ffed2b734af89be0d09108a46213f1ba
run_status: complete
ac_pass_count: 8            # AC-001..AC-008 (AC-004a counted; PASS with RC_TEST_TRASH=1)
ac_fail_count: 0
preserve_list_post_run_count: 0   # tdd; no DDD preserve list
l44_pre_commit_fetch: not-run     # worktree has origin, but nothing was fetched/pushed; branch stays local
l44_post_push_fetch: not-run      # nothing pushed (no push allowed in the run phase)
new_warnings_or_lints_introduced: false
cross_platform_build:
  macos_arm64: built-and-tested   # Qt 6.10.3, offscreen; 5 stable runs + 8 ASAN runs
  windows: not-built              # needs a person or CI
tests:
  test_operationrunner_default: "19 passed, 0 failed, 1 skipped"
  test_operationrunner_trash: "20 passed, 0 failed, 0 skipped"
  ctest_suite: "100% tests passed, 0 tests failed out of 17"
  test_panewidget: "41 passed, 0 failed, 0 skipped"   # unchanged
  test_mainwindow: "38 passed, 0 failed, 0 skipped"   # unchanged
total_run_phase_files: 3
m1_to_mN_commit_strategy: single-commit (M1 only; conventional subject `feat(ops): ...`)
mx_tags_written:
  - "@MX:WARN OperationRunner::holdIfHeld (wake on cancelled/closing, release the mutex while waiting, never m_mutex)"
  - "@MX:NOTE OperationRunner::run (held starts as holdAll — the next job starts held)"
  - "@MX:NOTE OperationRunner::pauseAll (the two flags and who clears what)"
  - "@MX:WARN PauseProgressDialog::placeRow (hand-rolled placement over the stock layout; real-window check)"
not_verified_needs_a_person:
  - "The real progress window on macOS and Windows: where the Pause / Pause all row lands between the bar and the Stop button (plan.md H-2; placed by hand because Qt 6.10's QProgressDialog has no layout), and that Esc/Stop still read right on a real window modality."
  - "The window's growth by one row on first show, at real sizes and with long file names in the label."
  - "Windows build and run of the suite (only macOS arm64 was built)."
  - "A real move of files to the Trash showing REQ-OPS-008's behaviour outside the RC_TEST_TRASH=1 test."
```

### Orchestrator verification (2026-12-05, after the implementer's report)

Repeated by the orchestrator in the worktree at `6317165`, Release,
offscreen, not taken from the implementer's report:

| Check | Result |
|---|---|
| `cmake --build build` | exit 0 |
| `test_operationrunner`, default | `Totals: 19 passed, 0 failed, 1 skipped, 0 blacklisted, 4965ms` |
| `test_operationrunner`, `RC_TEST_TRASH=1` | `Totals: 20 passed, 0 failed, 0 skipped, 0 blacklisted, 5421ms` |
| Five runs of `test_operationrunner` | exit 0 each |
| `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | exit 0, `100% tests passed, 0 tests failed out of 17`, 24.01 s |
| `git diff --stat main...HEAD` | the three files, 608 insertions, 10 deletions |
| Frozen code (`FileOps.*`, `src/app`, `src/panels`, `src/tools`, `CMakeLists.txt`) | empty |

Not done in the run phase: the coverage figure (no coverage tooling is
set up for this project), and an independent quality review of the code
(the `sync-auditor` pass of the run workflow).

**The deviation that matters — deviation 2.** The plan's way of adding
the buttons (insert them into the stock `QProgressDialog`'s layout) does
not work on Qt 6.10: the dialog has no layout object. The implementer
placed them by hand, in a subclass that re-computes the geometry of the
stock label, bar and Stop button after each stock layout pass
(`PauseProgressDialog::placeRow`). The tests show the texts and the
behaviour, not the pixels. Whether this holds on a real window, on the
other themes and text sizes of the app, and on Windows is not verified.

## §E.4 Sync-phase Audit-Ready Signal

- sync_complete_at: 2026-12-05
- sync_commit_sha: bb90cf6 (docs on the branch), merge 9f479c0 on `main`
- sync_status: complete
- Docs: `README.md` (the paragraph on file operations), `.moai/project/product.md`, `.moai/project/structure.md` (two bullets in the threading model). No `CHANGELOG.md` exists in the repository.
- Quality review (sync-auditor role, run by a general-purpose agent): PASS, 93/100 — Functionality 95, Security 96, Craft 82, Consistency 95. No critical or blocking finding. The report is `.moai/reports/sync-audit/SPEC-OPS-001-review.md` in the worktree, not tracked.
- Warnings of that review, not fixed (the owner asked for sync then merge; both are small code changes outside the sync phase):
  1. `showProgress` calls `updateProgress` (whose `setValue` pumps the event loop) and then uses `m_progress` without the re-check that `updateProgress` has. No reachable ordering was found; hardening.
  2. The pause row is placed once; when the second button's text grows from "Pause all" to "Resume all" the row keeps its width, so the text may clip. The owner saw the window on a real screen and found it right; whether "Resume all" clips was not specifically checked.
- Suggestions: drop a hold-tell whose job is already cancelled; a regression test for the re-entrancy guard in `updateProgress`; if/else instead of a ternary as a statement in the two click lambdas; skip the tell post when closing.
- frontmatter: spec.md `in-progress -> completed` on `main`
- Before the merge: `main` was merged into the branch (`b700e62`) so the docs were edited on current text; the combined tree was rebuilt and the suite run again — `0 tests failed out of 17`, `test_operationrunner` 19/0/1.
- Not verified: Windows; the "Resume all" text width on a real window; the style-change branch of the progress window; a coverage figure.

## Plan audit

- plan-audit iteration 1: FAIL, 0.81 (`.moai/reports/plan-audit/SPEC-OPS-001-review-1.md`);
  the six blocking defects applied in spec.md 0.2.0 and plan.md
- plan-audit iteration 3 (delta, run-phase gate): PASS, 1.00
  (`.moai/reports/plan-audit/SPEC-OPS-001-review-3.md`) on the two
  reworded scenarios; it still confirmed the totals below as they were
- **Correction after the audits (by the orchestrator, from the baseline
  run in the worktree, 2026-12-05):** `test_operationrunner` prints
  `11 passed` before any change, not 9: Qt's test framework counts
  `initTestCase` and `cleanupTestCase`. The expected totals in plan.md
  §F, §G and spec-compact.md were therefore 2 low and are corrected to
  `19 passed, 0 failed, 1 skipped` (`20 passed, 0 failed, 0 skipped`
  with `RC_TEST_TRASH=1`). No audit has seen this correction.
- Baseline at run start (Release, offscreen): `test_operationrunner`
  11/0/0, `test_panewidget` 41/0/0, `test_mainwindow` 38/0/0,
  `test_fileops` 24/0/1 (passed/failed/skipped)
- plan-audit iteration 2: PASS, 1.00 (`.moai/reports/plan-audit/SPEC-OPS-001-review-2.md`)
- Phase 12 (GitHub issue): skipped, no `--issue` flag
- Phase 13 (git): late-branch, no branch created, nothing pushed
- Phase 14 (MX tags): lightweight plan in plan.md §K

## Run-phase gate

- audit_verdict: PASS
- audit_report: .moai/reports/plan-audit/SPEC-OPS-001-review-3.md
- audit_at: 2026-12-05
- auditor_version: plan-auditor (run by a general-purpose agent reading `.claude/agents/moai/plan-auditor.md`; no plan-auditor agent type in this runtime)
- Tier S: one audit pass at the gate; the PASS is final
- Worktree: `../rust-commander-spec-ops-001`, branch `WT-ops-pause`, from `main` at `f601198`
- Build: Release, `CMAKE_PREFIX_PATH=/Users/chimin/Qt/6.10.3/macos` (the first configure without it found no Qt)
