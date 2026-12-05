---
id: SPEC-OPS-001
title: "Pause and resume for file operations"
version: "0.2.1"
status: completed
created: 2026-12-05
updated: 2026-12-05
author: MoAI (orchestrator)
priority: P1
phase: "v0.3.1 target"
module: "src/ops/OperationRunner"
lifecycle: spec-anchored
tags: "operations, queue, pause, resume, progress, operationrunner"
tier: S
---

# SPEC-OPS-001 — Pause and resume for file operations

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase) |
| 2026-12-05 | MoAI (orchestrator) | Plan audit iteration 1 (0.81, FAIL) applied: 10 requirements and 11 criteria merged into the Tier S budget (8 and 8, plus one edge case); the CTest timeout line corrected; citations widened (0.2.0) |
| 2026-12-05 | MoAI (orchestrator) | Sync phase: README, product.md and structure.md updated on the branch; independent code review PASS at 93; merged into `main` (`9f479c0`); status completed, the §F column set to pass |
| 2026-12-05 | MoAI (orchestrator) | Run-phase start: the expected test totals in plan.md and spec-compact.md corrected (Qt's test framework counts two cases beyond the slots), found by the baseline run and not by an audit (0.2.1) |

## §A Overview

Every file operation runs through `OperationRunner`, one at a time, and
the ones that take a moment show a progress window with a Stop button.
The window can only stop: there is no way to hold a copy for a minute and
let it go on afterwards, which is what a user wants when the disk is
needed for something else.

This SPEC adds **Pause** and **Resume** to that window, for the running
job, and **Pause all**, which also starts every job that is waiting in
the queue held. Stop, `Esc` and closing the window keep their meaning.

The roadmap brief for OPS-001 was larger. The owner cut it on
2026-12-05 to this, as a Tier S SPEC: the operations window, speed and
time left, the list of waiting jobs, cancelling one waiting job and a
window that can be closed while the work goes on are now the brief of
OPS-002 in `.moai/plans/roadmap.md`.

### Problem statement

As the user, I want to pause a copy or a move that is in progress, and
the jobs waiting behind it, so that the disk is free for something else
without losing what is done and without queuing everything again.

### Goals

- Pause and Resume for the running job, Pause all and Resume all for
  the job and its queue, by buttons in the progress window.
- Nothing of today changes for a user who never presses them.
- A held job never hangs the app: Stop still stops it, and closing the
  main window still ends it.

## §B Background

- The queue, the worker and the cancel flag are in
  `src/ops/OperationRunner.{h,cpp}`. The progress window is a stock
  `QProgressDialog` made there per job (`showProgress`,
  `src/ops/OperationRunner.cpp:222-237`), not in `Dialogs` as the
  roadmap brief said.
- The worker reports through `FileOps::Progress::tick(done, total,
  current)` (`src/ops/FileOps.h:31-38`); a `false` return stops the
  job. The first report comes before anything is done
  (`Engine::begin`, `src/ops/FileOps.cpp:211`), then after every entry
  (`src/ops/FileOps.cpp:396`) and every 1 MiB of a file larger than
  8 MiB (`src/ops/FileOps.cpp:343-360`).
- No mutex is held around the file work. `m_mutex`
  (`src/ops/OperationRunner.h:80-84`) guards only the answer to the
  overwrite question, and the worker's wait for it releases the mutex.
- `FileOps::trash` takes no `Progress` (`src/ops/FileOps.h:71-72`): a
  trash job reports nothing and shows no window today.
- The tools (Checksums, Search, Duplicates, Properties) do not use the
  runner and are not affected.

## §C Requirements (GEARS)

Delta markers: `[MODIFY]` `src/ops/OperationRunner.h`,
`src/ops/OperationRunner.cpp`, `tests/operationrunner.cpp`.

- **REQ-OPS-001** — When Pause is pressed in the progress window of a running job, the `OperationRunner` shall hold the job at its next progress report, with what is done kept, and the button shall read Resume.
- **REQ-OPS-002** — While a job is held, the window shall stay open and keep answering, say so ("Paused: " and the name of the file), the bar shall not move, and the window shall be shown at once, without the delay that keeps small jobs from showing one.
- **REQ-OPS-003** — When Resume is pressed, the `OperationRunner` shall let the job go on from where it was held, and the job shall end as if it had never been held.
- **REQ-OPS-004** — When Stop is pressed, `Esc` is pressed or the window is closed while a job is held, the job shall stop as it does today: what is copied so far of the current file is removed, the Done callback gets an empty error, and `finished` is emitted once; when the main window is closed while a job is held, the app shall end the job the same way and close without hanging.
- **REQ-OPS-005** — When Pause all is pressed, the `OperationRunner` shall hold the running job and start every job that follows in the queue held as well; the second button shall read Resume all.
- **REQ-OPS-006** — When Resume is pressed while Pause all is on, the `OperationRunner` shall release the running job only, and the jobs that follow shall still start held; when Resume all is pressed, it shall release the running job and start the jobs that follow unheld.
- **REQ-OPS-007** — When a job ends and the queue is empty, the `OperationRunner` shall clear Pause all and the hold, so that a job queued later runs unheld.
- **REQ-OPS-008** — When a job reports no progress (a job that moves files to the Trash), the `OperationRunner` shall not hold it: the job runs as it does today, and a Pause all that is on stays on for the jobs that follow.

## §D Constraints

- `FileOps` is not modified. The hold is applied in the runner, between
  two reports, where today's cancel is applied.
- `Dialogs`, `MainWindow`, `PaneWidget` and the tools are not modified;
  the buttons live in the window the runner already makes.
- The GUI thread never waits for the worker while a job runs; the one
  place it does is the runner's destructor, when the app closes, and
  that must end without hanging (REQ-OPS-004). The worker's wait while
  held is woken by Resume, by Stop and by the destructor.
- `CMakeLists.txt:140` sets `CTEST_TEST_TIMEOUT` to 60, but nothing
  applies it to the tests; the bound that holds is the plan's own
  `ctest --timeout 120`. Every new test stays well under that.
- Qt 6.5 minimum: no API newer than that.
- Tier S: three files change; no new test program.

## §E Non-Functional Requirements

- A press of Pause takes effect at the next report, that is within one
  chunk of 1 MiB or one entry of the job.
- A job that was held and resumed ends with the same result as one that
  was not: same bytes, same error, same callbacks.
- No new thread and no new timer.

## §F Acceptance Criteria (summary)

Detailed Given-When-Then scenarios: `plan.md` §F. All are in
`tests/operationrunner.cpp` (`test_operationrunner`), offscreen.

| AC | Requirement | Test | Status |
|---|---|---|---|
| AC-001 | REQ-OPS-001, REQ-OPS-003 | `pauseHoldsAJobUntilItIsResumed` | pass |
| AC-002 | REQ-OPS-002 | `theWindowShowsAtOnceAndTheButtonsFollow` | pass |
| AC-003 | REQ-OPS-004 | `stopWhileHeldEndsTheJobAsBefore` | pass |
| AC-004 | REQ-OPS-005, REQ-OPS-006 | `resumeUnderPauseAllReleasesTheRunningJobOnly` | pass |
| AC-004a | REQ-OPS-008 | `aJobWithoutProgressIsNotHeld` (edge case, skipped without `RC_TEST_TRASH=1`) | pass |
| AC-005 | REQ-OPS-007 | `pauseAllEndsWithTheQueue` | pass |
| AC-006 | REQ-OPS-002 | `theGuiStaysFreeWhileAJobIsHeld` | pass |
| AC-007 | REQ-OPS-001, REQ-OPS-004 | `goingAwayWhileHeldDoesNotHang` (edge case) | pass |
| AC-008 | REQ-OPS-001 | `aPauseAskedDuringTheOverwriteQuestionTakesEffectAfterIt` (edge case) | pass |

## §G Out of Scope

### Out of Scope — the operations window
- One window that lists the running and the waiting jobs.
- A progress window that can be closed while the work goes on.
- Cancelling one waiting job without stopping the running one.

### Out of Scope — speed and time left
- Bytes per second, a speed graph, time left.

These four are the brief of OPS-002 in the roadmap.

### Out of Scope — related code
- `FileOps`, `Dialogs`, `MainWindow`, `PaneWidget`, the tools' own
  progress (Checksums, Search, Duplicates), a shortcut for Pause,
  a setting, making the CTest timeout take effect, `README.md` (the
  sync phase updates it).
- Asking before the main window is closed with jobs open: it stays as
  it is, the job is stopped and the queue is dropped.

## §H References

- `plan.md` — the decision, the scenarios, the tests to write, hazards.
- `.moai/plans/roadmap.md` — the brief of OPS-001 and the new OPS-002.
- `SPEC-CLIP-001` §D — froze `OperationRunner` for that SPEC; its
  behaviour for a paste (`Done` with an empty error on a stop) is kept.
