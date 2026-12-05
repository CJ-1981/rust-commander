---
id: SPEC-OPS-002
title: "Operations window: the queue, speed and time left"
version: "0.2.2"
status: implemented
created: 2026-12-05
updated: 2026-12-05
author: MoAI (orchestrator)
priority: P1
phase: "v0.4.0 target"
module: "src/ops/OperationRunner"
lifecycle: spec-anchored
tags: "operations, queue, progress, speed, time left, operationrunner"
tier: M
depends_on: [SPEC-OPS-001]
---

# SPEC-OPS-002 — Operations window: the queue, speed and time left

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase) |
| 2026-12-05 | MoAI (orchestrator) | Plan audit iteration 1 (0.81, FAIL) applied: the expected `test_operationrunner` total corrected for OPS-001's skipping slot (D1, blocking); the queue-empty decision and the same-volume move prose fixed (D2, D3); REQ-OPS2-003/006 name the operation-end notification instead of the signal (D4); AC-003's fixture pinned at 400 files (D5); AC-012 additionally mapped to REQ-OPS2-004 (D6) (0.2.0) |
| 2026-12-05 | MoAI (orchestrator) | Run phase: implemented on `WT-ops-window` (`315a6f9`), independent review PASS at 95/100, 12 of 12 acceptance criteria PASS; status in-progress. The expected totals in plan.md and the plan's "hidden, not destroyed" wording are left for the sync phase to reconcile (0.2.1) |
| 2026-12-05 | MoAI (orchestrator) | Sync phase: status implemented. plan.md's "hidden, not destroyed" wording and its expected totals corrected to what was measured, before and after `main` was merged into the branch (0.2.2) |

## §A Overview

A copy, move or removal that takes a moment shows a progress window with
a Stop button. The window is made per job (`showProgress`,
`src/ops/OperationRunner.cpp:222-237`): it shows one bar, it stops one
job, and closing it or pressing `Esc` stops the work. The user cannot
see what waits behind the running job, cannot drop one waiting job
without stopping the running one, cannot close the window while the
work goes on, and is never told how fast the copy goes or how long it
will take.

This SPEC replaces that per-job dialog with **one operations window**:
the running job on top with its bar, the waiting jobs listed under it,
Stop and the Pause controls of SPEC-OPS-001 on the running job, Pause
all and Resume all for the queue, and a Cancel on each waiting job.
Closing the window leaves the work going; a Window menu item brings it
back; the window closes by itself when the last job ends. The running
job's row carries one line of text with the bytes per second and about
how long is left.

The owner did not answer the interview of 2026-12-05 (`interview.md`);
the four answers recorded there are the orchestrator's recommended
defaults, taken so the plan could go on. plan.md §A lists them as the
decisions of this SPEC and adds the one the brief left open (what the
window does when the last job ends), with its rejected alternative.

### Problem statement

As the user, I want one place that shows the whole queue of file
operations — what runs, what waits, how fast, how long — where I can
drop a waiting job or close the window without losing the work, so that
a long afternoon of copying does not mean ten identical dialogs.

### Goals

- One window for the whole queue; the per-job dialog goes away.
- Close it, reopen it, drop a waiting job: the running job never
  notices.
- Speed and time left, as text, only when they can be known.
- Nothing changes for work that is over in a moment (the show delay
  stays).

## §B Background

- The queue is FIFO and one job runs at a time: `enqueue` appends while
  the runner is busy (`src/ops/OperationRunner.cpp:145-152`), `isBusy()`
  is the existence of a watcher (`src/ops/OperationRunner.h:35`), and
  the next job is taken in the watcher's finished handler
  (`src/ops/OperationRunner.cpp:176-178`).
- A job is a title, the work and the end callback
  (`src/ops/OperationRunner.h:50-56`) — it has no id, so nothing today
  can address one waiting job.
- The window is a stock `QProgressDialog` made in `showProgress`
  (`src/ops/OperationRunner.cpp:222-237`), window-modal (`:229`), closed
  at the job's end (`:165-168`); `Esc` and the close button reach
  `cancel` through its `canceled` signal (`:234`). Its bar goes 0-1000
  and its label is the file's name (`:239-247`).
- Reports come through `FileOps::Progress::tick(done, total, current)`
  (`src/ops/FileOps.h:37`), which mixes bytes with one unit per file and
  folder (`:35-36`; the sum at `src/ops/FileOps.cpp:107`, added at
  `:223-229`). The first report comes before anything is done
  (`Engine::begin`, `src/ops/FileOps.cpp:205-212`), then after every
  entry and every 1 MiB of a file larger than 8 MiB
  (`src/ops/FileOps.cpp:343-360`, the limit at `:22`). The raw bytes are
  counted separately and only returned at the end (`Totals`,
  `src/ops/FileOps.h:49-53`).
- No report carries a time. The runner keeps clock points only for the
  400 ms show delay and the 80 ms update throttle
  (`src/ops/OperationRunner.cpp:17-18`, `:43-63`).
- `FileOps::trash` takes no `Progress` (`src/ops/FileOps.h:71-72`), and
  the runner's trash job ignores the progress it is handed
  (`src/ops/OperationRunner.cpp:131-138`): a trash job shows no window
  and cannot be paused (SPEC-OPS-001 REQ-OPS-008).
- The main window owns the runner (`src/app/MainWindow.cpp:84`) and
  refreshes both panes on its `finished` (`:121-124`); `finished` is
  emitted once per job end (`src/ops/OperationRunner.cpp:175`). Its
  menus are File, Edit, Go, View and Help
  (`src/app/MainWindow.cpp:460-540`) — there is no Window menu.
- The panes start their jobs on the runner
  (`src/panels/PaneWidget.cpp:1089-1091`, `:1187`, `:1196`,
  `:1340-1342`, `:1378-1380`) and hold it by reference
  (`src/panels/PaneWidget.h:41`).
- The tests spy `finished` and wait on it (`tests/panewidget.cpp:79`,
  the waits at `:716` and the like; `tests/operationrunner.cpp:174`).
  `tests/operationrunner.cpp` carries nine slots (`:96-108`);
  `test_operationrunner` prints 11 passed today (nine slots plus the two
  cases Qt's test framework counts on its own — found by the OPS-001
  baseline run, recorded in its `progress.md`).
- SPEC-OPS-001 is in its run phase in a worktree and has committed
  nothing. It adds Pause / Resume / Pause all / Resume all as buttons of
  that dialog, applies the hold between two reports, and clears the two
  flags *held* and *hold all* when the queue empties
  (`.moai/specs/SPEC-OPS-001/spec.md` §C, `plan.md` §B-§D). This SPEC is
  planned against that text, not against its code.
- The tools (Checksums, Search, Duplicates, Properties) do not use the
  runner and are not affected.

## §C Requirements (GEARS)

Delta markers: `[MODIFY]` `src/ops/FileOps.h`, `src/ops/FileOps.cpp`,
`src/ops/OperationRunner.h`, `src/ops/OperationRunner.cpp`,
`src/app/MainWindow.h`, `src/app/MainWindow.cpp`,
`tests/operationrunner.cpp`, `tests/fileops.cpp`,
`tests/mainwindow.cpp`, `CMakeLists.txt`; `[ADD]`
`src/ops/OperationsWindow.h`, `src/ops/OperationsWindow.cpp`,
`tests/operationswindow.cpp`.

- **REQ-OPS2-001** — When a job reports after the show delay that keeps small jobs from opening a window, the runner shall open one non-modal operations window in place of the per-job progress dialog: the running job in a row on top with its bar and the name of the file at work, the jobs waiting behind it listed under it in the order they were queued; while the window is open the panes shall stay usable.
- **REQ-OPS2-002** — While jobs exist, the main window shall offer a Window menu item that shows the operations window, and the item shall be disabled when no job exists; when the item is chosen while the window is hidden, the window shall be shown, whether or not the running job has passed the show delay.
- **REQ-OPS2-003** — When the operations window is closed while jobs exist, the runner shall carry on as when the window is open: the running job runs to its end, the waiting jobs follow, and every end is reported as today (the end callback, and an operation-end notification once per job); the window shall be showable again from the menu item until the last job ends.
- **REQ-OPS2-004** — When the last job of the queue ends, the operations window shall close by itself, so that nothing is left open over finished work.
- **REQ-OPS2-005** — The operations window shall carry, on the running job's row, Stop and the Pause controls of SPEC-OPS-001 (Pause / Resume, Pause all / Resume all, acting as that SPEC says), and on each waiting job's row a Cancel; the per-job progress dialog shall not come back.
- **REQ-OPS2-006** — When the Cancel of a waiting job is chosen, the runner shall drop that job from the queue: it shall never start, nothing of it shall be done, its end shall be reported the way a stopped job's end is reported (end callback with an empty error, the operation-end notification once), and the running job and every other waiting job shall go on as they were.
- **REQ-OPS2-007** — When a job that reports no progress (a move to the Trash) runs or waits, the operations window shall list it as a row without a bar and shall invent no progress for it; the move to the Trash shall keep reporting nothing, as it does today.
- **REQ-OPS2-008** — While a copy, move or removal reports progress, every report shall carry, beside the mixed unit count it carries today, the bytes done and the bytes there are to do; the mixed count shall keep its meaning for the bar, the hold and the stop.
- **REQ-OPS2-009** — While the running job reports bytes, the operations window shall show, in the running job's row, one line of text with the bytes per second and about how long is left, refreshed at most twice a second; there shall be no graph and no other new element.
- **REQ-OPS2-010** — When no estimate can be made, the window shall leave the speed and the time left out rather than show a number: before the first seconds of the job's reports have gathered, while the job is held, and when the job's bytes total is zero or unknown.
- **REQ-OPS2-011** — While the running job is held, the window shall stay open and keep answering, the bar shall not move, and the estimate line shall drop out until the job goes on; Stop shall still stop the job from the window, as SPEC-OPS-001 says.

## §D Constraints

- The dependency is on the SPEC, not on code: OPS-001's run is in a
  worktree and has committed nothing (`.moai/plans/roadmap.md`, In
  progress). The run of this SPEC may start only after OPS-001 is
  committed to `main`, and it re-reads every cited line first — other
  sessions commit to this checkout while a SPEC waits, as OPS-001's plan
  words it under its H-7.
- `src/ops/FileOps.cpp` changes only where the report must carry the raw
  bytes; `src/ops/FileOps.h` changes only the `Progress` interface;
  trash gains no `Progress`.
- `Dialogs`, `PaneWidget`, `FileView` and the tools are not modified; no
  criterion needs them. The overwrite question keeps its modal box
  through `Dialogs`, unchanged.
- `MainWindow` is modified for the Window menu only; nothing is added to
  the Edit menu or to the context menu of a file list, so
  SPEC-PATH-001's menu comparisons (its acceptance.md AC-006) stay
  valid.
- Qt 6.5 minimum (`CMakeLists.txt:17`), installed 6.10.3; no API newer
  than 6.5. Behaviour taken from Qt documentation and not probed is
  named as such (plan.md H-4), per the note on SPEC-THUMB-001 in
  `.moai/plans/roadmap.md`.
- Tests are Qt Test programs run offscreen; a new program is registered
  in the test list at `CMakeLists.txt:145-146`, as every other test is.
- `CMakeLists.txt:142` sets `CTEST_TEST_TIMEOUT` to 60, but nothing
  applies it; the bound that holds is `ctest --timeout 120`. Every new
  test stays well under that.
- Security and privacy: nothing here touches credentials, the network
  or file content beyond the operations the app already runs; there is
  no new security or privacy surface.
- Tier M: about 900-1000 lines over 13 files (plan.md §A), inside the
  300-1000 / 5-15 band.

## §E Non-Functional Requirements

- A press of Cancel on a waiting job takes effect at once, on the GUI
  thread, without waiting for the running job's next report.
- The estimate's arithmetic reads only samples the window already has;
  it never blocks and never touches the disk.
- No new thread and no new timer: updates ride the reports (the 80 ms
  throttle stays, `src/ops/OperationRunner.cpp:18`), the list rides job
  start and end events, and the twice-a-second cap is a check on each
  update, not a clock of its own.
- A job that was held and resumed ends with the same result as one that
  was not (SPEC-OPS-001's rule stands).

## §F Acceptance Criteria (summary)

Full Given-When-Then scenarios: `acceptance.md`. The expected totals are
derived in plan.md §G and re-read from the tree at the start of the run.

| AC | Requirement | Test | Status |
|---|---|---|---|
| AC-001 | REQ-OPS2-001 | `test_operationswindow` `theWindowOpensItselfForALongJob` | PASS |
| AC-002 | REQ-OPS2-001, REQ-OPS2-004 | `test_operationswindow` `theWindowDoesNotShowForSmallWorkAndNothingIsLeftOpen` | PASS |
| AC-003 | REQ-OPS2-002 | `test_mainwindow` `theWindowMenuItemFollowsTheJobs` | PASS |
| AC-004 | REQ-OPS2-003 | `test_operationswindow` `closingTheWindowKeepsTheWorkGoing` | PASS |
| AC-005 | REQ-OPS2-004 | `test_operationswindow` `theWindowClosesWhenTheLastJobEnds` | PASS |
| AC-006 | REQ-OPS2-005, REQ-OPS2-011 | `test_operationswindow` `thePauseControlsOfOps001LiveInTheWindow` | PASS |
| AC-007 | REQ-OPS2-006 | `test_operationswindow` `cancellingAQueuedJobEndsWithoutRunning` | PASS |
| AC-008 | REQ-OPS2-007 | `test_operationswindow` `aTrashJobIsListedWithoutABar` (edge case, skipped without `RC_TEST_TRASH=1`) | PASS |
| AC-009 | REQ-OPS2-008 | `test_fileops` `tickCarriesTheBytesAlongsideTheUnits` | PASS |
| AC-010 | REQ-OPS2-009 | `test_operationswindow` `theEstimateLineRefreshesAtMostTwiceASecond` | PASS |
| AC-011 | REQ-OPS2-010 | `test_operationswindow` `theEstimateStaysOutWhenItCannotBeMade` | PASS |
| AC-012 | REQ-OPS2-003, REQ-OPS2-004, REQ-OPS2-005 | `test_operationrunner` `goingAwayWithTheWindowOpenDoesNotHang` (edge case) | PASS |

## §G Out of Scope

### Out of Scope — the estimate
- A speed graph, a spark line, any drawn history of the rate.
- An estimate for a job that reports no bytes; a per-file breakdown of
  the time left; an estimate carried across a Resume (it starts over
  from the resume).

### Out of Scope — the window's comfort
- Remembering the window's geometry or visibility in `Settings`.
- Reordering the queue by dragging, priorities, more than one running
  job.
- Pause or Cancel for a whole queue kept across an app restart; a
  per-waiting-job Pause (only the queue-wide Pause all of SPEC-OPS-001
  exists).
- A button in the pane tool bars or the key row that shows the window:
  the menu item is the one fixed entry point (plan.md §B).
- A global shortcut to open the window.

### Out of Scope — related code
- Progress for the move to the Trash (REQ-OPS2-007 keeps it out); the
  tools' own progress (Checksums, Search, Duplicates, Properties).
- `Dialogs`, `PaneWidget`, `FileView`, the context menu; the answers of
  the overwrite question (CLASH-001 owns those).
- Undo of a dropped waiting job (UNDO-001's brief covers undo).
- `README.md` and the project documents (the sync phase updates them).

## §H References

- `plan.md` — the decisions (window, ids, bytes, estimate), the
  file-by-file table, hazards, the MX plan.
- `acceptance.md` — the Given-When-Then scenarios, the quality gate.
- `spec-compact.md` — the same SPEC, short.
- `.moai/specs/SPEC-OPS-001/spec.md` and `plan.md` — the Pause controls
  this window carries and the hold they act through; the run waits for
  that SPEC to be committed to `main`.
- `.moai/plans/roadmap.md` — the OPS-002 brief (stage B); the note that
  Qt behaviour from documentation is confirmed before it is relied on.
- `.moai/specs/SPEC-OPS-002/interview.md` — the four unanswered
  questions and the defaults taken.
