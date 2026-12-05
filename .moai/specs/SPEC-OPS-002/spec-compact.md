# SPEC-OPS-002 — Compact (for the run phase)

Full text: `spec.md`, `plan.md`, `acceptance.md`.

## Requirements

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

## Acceptance criteria

Twelve criteria; full Given-When-Then in `acceptance.md` §D.

| AC | Requirement | Test |
|---|---|---|
| AC-001 | REQ-OPS2-001 | `test_operationswindow` `theWindowOpensItselfForALongJob` |
| AC-002 | REQ-OPS2-001, REQ-OPS2-004 | `test_operationswindow` `theWindowDoesNotShowForSmallWorkAndNothingIsLeftOpen` |
| AC-003 | REQ-OPS2-002 | `test_mainwindow` `theWindowMenuItemFollowsTheJobs` |
| AC-004 | REQ-OPS2-003 | `test_operationswindow` `closingTheWindowKeepsTheWorkGoing` |
| AC-005 | REQ-OPS2-004 | `test_operationswindow` `theWindowClosesWhenTheLastJobEnds` |
| AC-006 | REQ-OPS2-005, REQ-OPS2-011 | `test_operationswindow` `thePauseControlsOfOps001LiveInTheWindow` |
| AC-007 | REQ-OPS2-006 | `test_operationswindow` `cancellingAQueuedJobEndsWithoutRunning` |
| AC-008 | REQ-OPS2-007 | `test_operationswindow` `aTrashJobIsListedWithoutABar` (edge, skipped without `RC_TEST_TRASH=1`) |
| AC-009 | REQ-OPS2-008 | `test_fileops` `tickCarriesTheBytesAlongsideTheUnits` |
| AC-010 | REQ-OPS2-009 | `test_operationswindow` `theEstimateLineRefreshesAtMostTwiceASecond` |
| AC-011 | REQ-OPS2-010 | `test_operationswindow` `theEstimateStaysOutWhenItCannotBeMade` |
| AC-012 | REQ-OPS2-003, REQ-OPS2-004, REQ-OPS2-005 | `test_operationrunner` `goingAwayWithTheWindowOpenDoesNotHang` (edge) |

## Expected totals (re-derived at run start; the derivation assumes OPS-001 landed its nine slots)

- `test_operationswindow` (new): `10 passed, 0 failed, 1 skipped`;
  with `RC_TEST_TRASH=1`: `11 passed, 0 failed, 0 skipped`.
- `test_operationrunner`: `20 passed, 0 failed, 1 skipped`
  (9 existing + 9 of OPS-001 + 1 new slots, plus the two cases Qt
  counts on its own; OPS-001's `aJobWithoutProgressIsNotHeld` skips
  without `RC_TEST_TRASH=1`); with it `21 passed, 0 failed, 0 skipped`.
- `test_fileops`: `25 passed, 0 failed, 1 skipped` (24 recorded + 1).
- `test_mainwindow`: recorded baseline (38) + 1 = 39, re-read.
- `test_panewidget`: its recorded baseline (41), unchanged; re-read.
- Suite: `0 tests failed out of 18`.

## Files to modify

- `[MODIFY] src/ops/FileOps.h` — the `Progress` interface only
- `[MODIFY] src/ops/FileOps.cpp` — the byte accounting only
- `[MODIFY] src/ops/OperationRunner.h`
- `[MODIFY] src/ops/OperationRunner.cpp`
- `[ADD] src/ops/OperationsWindow.h`, `src/ops/OperationsWindow.cpp`
- `[MODIFY] src/app/MainWindow.h`, `src/app/MainWindow.cpp` — the
  Window menu only
- `[MODIFY] tests/operationrunner.cpp`, `tests/fileops.cpp`,
  `tests/mainwindow.cpp`
- `[ADD] tests/operationswindow.cpp`
- `[MODIFY] CMakeLists.txt` — the `app_core` list, the test list

Not modified: `Dialogs.*`, `PaneWidget.*`, `FileView.*`, `src/tools`,
`src/viewer`, `resources`, `README.md`.

## Gate condition

The run starts only after SPEC-OPS-001 is committed to `main`; it
re-reads every cited line first (plan.md H-1), adapts OPS-001's window
slot (H-2) and re-derives the totals (H-2, §G).

## Exclusions

- A speed graph; an estimate for byteless jobs or across a resume;
  a remembered geometry; queue reordering, priorities, a second running
  job; per-waiting-job Pause; the pane button; a global shortcut;
  progress for the move to the Trash; the tools' progress;
  `Dialogs`, `PaneWidget`, `FileView`, the context menu; undo;
  `README.md`.
