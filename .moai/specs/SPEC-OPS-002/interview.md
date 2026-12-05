# Interview: Operations window — the queue, speed and time left

## Interview Round 1: Scope

The four questions below were put to the owner on 2026-12-05 and
were not answered. The answers recorded here are the orchestrator's
recommended options, taken as defaults so the plan could go on. They
are not the owner's decisions: each one is to be confirmed or changed
at the plan review gate, and in the run phase.

Question: What shape should the operations window take?
Answer (default): One non-modal operations window that replaces the
per-job progress dialog. The running job on top, the waiting jobs
below, Stop / Pause / Resume per row, speed and time left for the
running job. It opens by itself for a long job (the 400 ms rule stays)
and from a Window menu item; closing it keeps the work going.

Question: How should speed be shown?
Answer (default): Text only — one line in the running job's row,
bytes per second and about how long is left, updated at most twice a
second. No graph.

Question: Should a job to the Trash report progress?
Answer (default): Out of scope. A trash job is listed without a bar.
`FileOps::trash` is not given a `Progress` here.

Question: Estimated complexity tier?
Answer (default): Tier M.

## Known before the interview (read from the tree on 2026-12-05)

- The OPS-001 run (`WT-ops-pause`) has no code committed yet, so this
  SPEC is planned against the OPS-001 SPEC text, not its code.
- `Job` has no id (`src/ops/OperationRunner.h:50-56`).
- `FileOps::Progress::tick(done, total, current)` mixes bytes with one
  unit per entry (`src/ops/FileOps.h:31-38`) and carries no time.
- Tests wait on `finished` and `isBusy()`
  (`tests/operationrunner.cpp:174-319`, `tests/panewidget.cpp:79`).

## Clarity Score

Initial: 6/10
Final: 8/10 (with the defaults; the open items are the owner's to
confirm)
Rounds completed: 1
