# SPEC-OPS-001 — Compact (for the run phase)

Full text: `spec.md`, `plan.md`.

## Requirements

- **REQ-OPS-001** — When Pause is pressed in the progress window of a running job, the `OperationRunner` shall hold the job at its next progress report, with what is done kept, and the button shall read Resume.
- **REQ-OPS-002** — While a job is held, the window shall stay open and keep answering, say so ("Paused: " and the name of the file), the bar shall not move, and the window shall be shown at once, without the delay that keeps small jobs from showing one.
- **REQ-OPS-003** — When Resume is pressed, the `OperationRunner` shall let the job go on from where it was held, and the job shall end as if it had never been held.
- **REQ-OPS-004** — When Stop is pressed, `Esc` is pressed or the window is closed while a job is held, the job shall stop as it does today: what is copied so far of the current file is removed, the Done callback gets an empty error, and `finished` is emitted once; when the main window is closed while a job is held, the app shall end the job the same way and close without hanging.
- **REQ-OPS-005** — When Pause all is pressed, the `OperationRunner` shall hold the running job and start every job that follows in the queue held as well; the second button shall read Resume all.
- **REQ-OPS-006** — When Resume is pressed while Pause all is on, the `OperationRunner` shall release the running job only, and the jobs that follow shall still start held; when Resume all is pressed, it shall release the running job and start the jobs that follow unheld.
- **REQ-OPS-007** — When a job ends and the queue is empty, the `OperationRunner` shall clear Pause all and the hold, so that a job queued later runs unheld.
- **REQ-OPS-008** — When a job reports no progress (a job that moves files to the Trash), the `OperationRunner` shall not hold it: the job runs as it does today, and a Pause all that is on stays on for the jobs that follow.

## Acceptance criteria (`test_operationrunner`)

Nine new test slots. Full Given-When-Then text: `plan.md` §F.

| AC | Requirement | Test |
|---|---|---|
| AC-001 | REQ-OPS-001, REQ-OPS-003 | `pauseHoldsAJobUntilItIsResumed` |
| AC-002 | REQ-OPS-002 | `theWindowShowsAtOnceAndTheButtonsFollow` |
| AC-003 | REQ-OPS-004 | `stopWhileHeldEndsTheJobAsBefore` |
| AC-004 | REQ-OPS-005, REQ-OPS-006 | `resumeUnderPauseAllReleasesTheRunningJobOnly` |
| AC-004a | REQ-OPS-008 | `aJobWithoutProgressIsNotHeld` (edge case, skipped without `RC_TEST_TRASH=1`) |
| AC-005 | REQ-OPS-007 | `pauseAllEndsWithTheQueue` |
| AC-006 | REQ-OPS-002 | `theGuiStaysFreeWhileAJobIsHeld` |
| AC-007 | REQ-OPS-001, REQ-OPS-004 | `goingAwayWhileHeldDoesNotHang` (edge case) |
| AC-008 | REQ-OPS-001 | `aPauseAskedDuringTheOverwriteQuestionTakesEffectAfterIt` (edge case) |

Expected totals: `19 passed, 0 failed, 1 skipped` (`20 passed, 0 failed,
0 skipped` with `RC_TEST_TRASH=1`); Qt's test framework counts two
cases beyond the slots.

## Files to modify

- `[MODIFY] src/ops/OperationRunner.h`
- `[MODIFY] src/ops/OperationRunner.cpp`
- `[MODIFY] tests/operationrunner.cpp`

## Exclusions

- The operations window; a closable progress window; cancelling one
  waiting job; speed and time left (OPS-002).
- `FileOps`, `Dialogs`, `MainWindow`, `PaneWidget`, the tools, a
  shortcut, a setting, a question before the main window closes,
  making the CTest timeout take effect, `README.md`.
