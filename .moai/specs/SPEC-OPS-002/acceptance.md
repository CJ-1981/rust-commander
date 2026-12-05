# SPEC-OPS-002 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Draft of 2026-12-05; no criterion has been run yet.

All commands run from the repository root. The scope checks for this
SPEC:

`git diff --name-only -- src tests CMakeLists.txt`
`git diff --stat -- src/app/Dialogs.* src/panels src/tools src/viewer`

The second must be empty: `Dialogs`, `PaneWidget`, the panels, the
tools and the viewer are not modified. The first lists exactly plan.md
§K's thirteen files.

The totals of plan.md §G are expectations derived from OPS-001's SPEC
text, whose code is not on `main` yet. The run phase records the real
before-counts of `test_operationrunner`, `test_operationswindow` (new,
so its before-count is 0 slots), `test_fileops`, `test_mainwindow` and
`test_panewidget` in `progress.md` §E.2 before the first edit, re-derives
the totals, and every total below is judged then.

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `test_operationswindow` `theWindowOpensItselfForALongJob`: the fixture of `tests/operationrunner.cpp:52-89` (temporary folder, a window, scripted dialogs, a runner), a 256 MiB sparse source (`QFile::resize`), its copy queued | the job runs past the show delay | exactly one operations window is found under the fixture window (`findChild`); its modality is `Qt::NonModal`; the top row carries the job's title and the file's name, and its bar's value is larger on a later read; the fixture window keeps answering while the window is open (a 5 ms heartbeat keeps counting, the pattern of `tests/operationrunner.cpp:185-188`) | REQ-OPS2-001 |
| AC-002 | `theWindowDoesNotShowForSmallWorkAndNothingIsLeftOpen`: the fixture, a copy of three tiny files | the job runs to its end | at no point during the run is an operations window found under the fixture (checked after a fixed wait that covers the 400 ms delay plus slack, then at the end); `finished` fired once; nothing is left open after it | REQ-OPS2-001, REQ-OPS2-004 |
| AC-003 | `test_mainwindow` `theWindowMenuItemFollowsTheJobs`: a `MainWindow` fixture, a copy of 400 small files queued through its pane — enough to outlast the 400 ms delay, the fixture pattern of `tests/operationrunner.cpp:173` (the trigger pattern of `tests/mainwindow.cpp:306`) | the new Window menu's actions are read while the job runs; the item is triggered at once, within the show delay; the menu is read again after the job ends | the menu bar holds a Window menu between View and Help; while jobs exist its item is enabled; the trigger shows an operations window under the main window even though the delay has not passed; after the last job ends the item is disabled (`!isEnabled()`) and the window is gone (no `findChild` hit) without anyone closing it | REQ-OPS2-002 |
| AC-004 | `closingTheWindowKeepsTheWorkGoing`: the fixture, a 256 MiB copy running with its window open | the window is closed (`close()`); the row is read again 200 ms later; the window is shown again; the job runs to its end | the bar's value grew while the window was hidden (a read after the close is larger than one before it); the job ends with an empty error, the Done count is 1 and `finished` fired once; the reopened window shows the running row again while the job runs | REQ-OPS2-003 |
| AC-005 | `theWindowClosesWhenTheLastJobEnds`: the fixture, a single 256 MiB copy with its window open | the job ends | the window is gone (`findChild` null at the `QTRY` that observes the Done count reach 1), closed by nobody's hand; the empty-error and `finished`-once claims of AC-004 hold here too | REQ-OPS2-004 |
| AC-006 | `thePauseControlsOfOps001LiveInTheWindow`: the fixture, a 256 MiB copy running with its window open and two more copies queued | Pause and Pause all are pressed (the buttons found and clicked); the button texts are read; then Resume, then Resume all | `isPaused()` and `isHoldAll()` are true after the presses; the buttons read "Resume" and "Resume all"; the bar's value is the same 200 ms later and the estimate line carries no digits; the running row has Stop and no Cancel button, and each waiting row has Cancel and neither Stop nor Pause; after Resume the job ends and the next starts held; after Resume all all Done counts reach their ends and both flags are false | REQ-OPS2-005, REQ-OPS2-011 |
| AC-007 | `cancellingAQueuedJobEndsWithoutRunning`: the fixture, a 256 MiB copy running with its window open, two small copies queued behind it (their Done counted, `finished` spied) | the Cancel of the first waiting row is pressed | the dropped job's Done fires with an empty error and `finished` advances by one while the running job still runs (its Done count still 0); nothing of the dropped job appears at the target; the other waiting row is still listed and still runs to its end afterwards; the running job ends normally; in total `finished` fired once per job, including the dropped one | REQ-OPS2-006 |
| AC-008 | `aTrashJobIsListedWithoutABar`: `RC_TEST_TRASH=1` (else `QSKIP`, the pattern of `tests/fileops.cpp:412-413`); the fixture, a 256 MiB copy running with its window open, two files queued to the Trash behind it | the trash job runs | a row titled as the trash job is listed with no bar at any point in its life, and the estimate line never appears for it; the row is gone when the job ends; the files are in the Trash | REQ-OPS2-007 |
| AC-009 | `test_fileops` `tickCarriesTheBytesAlongsideTheUnits`: a recording `FileOps::Progress` over a direct `FileOps::copy` of one 32 MiB file (over the 8 MiB limit of `src/ops/FileOps.cpp:22`) | the copy runs, then a second copy is stopped by a report returning `false` | every report carries the units and the bytes: the bytes total equals the file's size, bytesDone rises monotonically to that size, and the units total equals the same size plus the one file (the mixed count of `src/ops/FileOps.cpp:107`); the stopped copy leaves no partial file behind | REQ-OPS2-008 |
| AC-010 | `theEstimateLineRefreshesAtMostTwiceASecond`: the fixture window's update entry driven directly, reports with rising bytesDone every 50 ms for 1.1 s | the burst arrives; the line's text is read after each driven update | the line shows a speed and a time left (its text carries digits where before the burst it carried none); at most 3 distinct texts appear over the burst — the first text plus at most two recomputes, one per 500 ms gate | REQ-OPS2-009 |
| AC-011 | `theEstimateStaysOutWhenItCannotBeMade`: the same driven window | (a) two updates arrive closer together than a second; (b) the reports say the job is held (what the runner tells the window, as OPS-001's held update does); (c) updates arrive with a bytes total of 0 | in all three cases the line carries no digits (the speed and the time left are left out, not shown as 0); when (b) ends with fresh reports spread over a second, the line returns | REQ-OPS2-010 |
| AC-012 | `test_operationrunner` `goingAwayWithTheWindowOpenDoesNotHang`: the fixture, a runner on the heap, its 256 MiB copy running with the window open (the pattern of `tests/operationrunner.cpp:151-168`) | the runner is deleted | `delete` returns within 5 s; once events are pumped, no operations window is left under the parent (`findChild` null); nothing hangs | REQ-OPS2-003, REQ-OPS2-004, REQ-OPS2-005 |

## §D.1 Edge Cases

- **AC-008** runs only with `RC_TEST_TRASH=1`; without it the slot
  reports `QSKIP` (`tests/fileops.cpp:412-413`'s pattern).
- **AC-012** is the one wall-clock bound (5 s, generous and
  machine-dependent); every other wait is a `QTRY_*` with a timeout.
- **AC-002**'s negative claim ("no window") is proven with a fixed wait
  that covers the 400 ms delay plus slack — the one place a fixed wait
  is the only way to prove absence.
- **AC-010**'s count has a one-recompute tolerance: the first text plus
  at most two recomputes in 1.1 s.
- **AC-003**'s "within the show delay" trigger lands on the same
  event-loop turn as the copy call, so it cannot miss the 400 ms window
  on a slow machine.
- **AC-007** is the edge that names the contract "a dropped job is
  reported like a stopped job" (`src/ops/OperationRunner.h:28-30`).

## §D.2 Severity

- AC-007, AC-012: Critical (a wrong drop runs or loses a job; a hang at
  close).
- AC-001, AC-004, AC-005, AC-006, AC-009: High.
- AC-002, AC-003, AC-008, AC-010, AC-011: Medium.

## §D.3 Traceability

- REQ-OPS2-001: AC-001, AC-002.
- REQ-OPS2-002: AC-003.
- REQ-OPS2-003: AC-004, AC-012.
- REQ-OPS2-004: AC-002, AC-005, AC-012.
- REQ-OPS2-005: AC-006, AC-012.
- REQ-OPS2-006: AC-007.
- REQ-OPS2-007: AC-008.
- REQ-OPS2-008: AC-009.
- REQ-OPS2-009: AC-010.
- REQ-OPS2-010: AC-011.
- REQ-OPS2-011: AC-006, AC-011.

No requirement without a criterion, no criterion without a requirement.

## §D.4 Indirect Verification

- **`Esc` and the close button** no longer stop the job (plan.md H-5):
  AC-004 proves closing keeps the work going and AC-006 proves Stop
  works from the window; the key itself is a person's check after the
  run, recorded in `progress.md` §E.2. No offscreen test presses `Esc`
  on this window.
- **The window's look** — row heights, the estimate line's fit, the
  waiting list's width on narrow windows — is a person's look on macOS
  and Windows after the run, as OPS-001's H-2 was; AC-001..AC-007 read
  state, not pixels.
- **The estimate's number** (AC-010) is judged for presence and
  cadence, not for accuracy: whether the shown seconds are close is not
  machine-checkable offscreen.
- **The FileOps.cpp diff** is reviewed in `progress.md` §E.2 to touch
  only the byte counters and the pass-through; no command expresses
  that.

## §D.5 Quality Gate

- Build: `cmake --build build`, exit 0. No lint/format toolchain exists
  in this repository.
- Before-counts: recorded in `progress.md` §E.2 before the first edit;
  every expected total is re-derived then (plan.md §G).
- Totals: `test_operationrunner` 20 passed 0 failed 1 skipped /
  21 passed 0 failed 0 skipped with `RC_TEST_TRASH=1` (re-derived;
  OPS-001's `aJobWithoutProgressIsNotHeld` is the skipping slot),
  `test_operationswindow` 10 passed 0 failed 1 skipped / 11 passed
  0 failed 0 skipped with `RC_TEST_TRASH=1`, `test_fileops` 25 passed
  0 failed 1 skipped (re-read), `test_mainwindow` recorded baseline + 1
  (re-read), `test_panewidget` its recorded baseline, unchanged
  behaviour.
- Suite: `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure
  --timeout 120` reports `100% tests passed, 0 tests failed out of 18`
  (the new entry comes from the list at `CMakeLists.txt:145-146`).
- Scope: `git diff --name-only -- src tests CMakeLists.txt` lists only
  plan.md §K's files. `git diff --stat -- src/app/Dialogs.* src/panels
  src/tools src/viewer` is empty. The `src/ops/FileOps.cpp` diff
  touches only the byte counters and the `tick` pass-through (§D.4).

## §D.6 Definition of Done

- [ ] The real before-counts of the five binaries recorded in
  `progress.md` §E.2 before the first edit, and plan.md §G's totals
  re-derived against OPS-001's landed code.
- [ ] AC-001..AC-012 hold with recorded evidence in `progress.md`
  §E.2 (AC-008 may report `QSKIP` without `RC_TEST_TRASH=1`).
- [ ] OPS-001's `theWindowShowsAtOnceAndTheButtonsFollow` adapted and
  green (plan.md H-2), recorded in §E.2.
- [ ] The suite gate holds: `0 tests failed out of 18`.
- [ ] The scope and frozen-code checks of §D.5 hold.
- [ ] Post-implementation review delivered (potential issues, suggested
  tests, limitations).
- [ ] The sync phase updates `README.md` and
  `.moai/project/product.md` where they describe the progress window.
