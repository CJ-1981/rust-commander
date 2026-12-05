# SPEC-CLASH-001 — Progress

## Plan-phase record

- **Tier:** M. **Mode:** tdd (RED -> GREEN per milestone).
- **Approval:** the owner approved the plan by asking for the run
  (2026-12-05). The three decisions (answer type and prompt interface;
  what each answer means in the engine; the Keep both name and the
  dialogs) were given as binding and were designed within, not reopened.
- **Revision:** the documents were revised after plan-audit iteration 1
  (FAIL, 0.85 — `.moai/reports/plan-audit/SPEC-CLASH-001-review-1.md`):
  the merge-move wording corrected to the pinned behaviour (D1), the
  rename name loop given its own §E.1-C (D2), the static counts
  corrected (D3), §0 extended with OPS-002 (D4), the CMakeLists
  citations re-verified (D5), the mutex clause moved to §D Constraints
  (D7), the flag-question alternative marked Rejected (D8),
  `depends_on` as a list (D9), UNDO-001 named as the roadmap's proposal
  (D10). `spec.md` is version 0.2.0.
- **Interview:** skipped. No open question needed one; the readings the
  code and the decisions left open are settled in plan.md §C with their
  reasoning, and the edges are recorded as plan.md §I residual risks.
- **Worktree / branch:** none created at plan time. The run happens in
  a git worktree on its own branch (plan.md §0, §L); the overlap with
  SPEC-OPS-001 at `src/ops/OperationRunner.h:80-84` is handled by the
  rebase rule there.
- **Line numbers:** verified by reading each cited line in the working
  tree on 2026-12-05, re-verified at HEAD `a837234` after the audit
  (first pinned at `ce3369d`; `research.md` was written against
  `8d739e5`; no `src/` or `tests/` cited line moved between the three).
  Two corrections to `research.md` were made while planning:
  `movingIntoAFolderOfTheSameName` is at `tests/fileops.cpp:310`, not
  `:330`; `GuiDialogs::askOverwrite` spans `src/app/Dialogs.cpp:64-101`,
  not `:64-99`. SPEC-VIEW-001's merge moved the `CMakeLists.txt` lines:
  `app_core` spans `:21-84`, the CTest timeout is `:142`, the test list
  `:145-146` (they were `:21-82`, `:140`, `:143-144` in the first
  draft).
- **Baseline:** nobody has run the suite for this SPEC. `research.md`
  §7 has static counts only (fileops 23, operationrunner 9, dialogs 4,
  panewidget 40, mainwindow 38; test functions per binary, re-counted
  at `a837234`); plan.md §F makes the run phase record the real
  before-counts of the four binaries before the first edit, and every
  expected total is written as "before + N new".

## §E.1 Plan-phase Audit-Ready Signal

_<appended by the orchestrator after the plan audit passes>_

- plan_complete_at: 2026-12-05T11:40:00+01:00
- plan_status: audit-ready
- Plan audit: PASS at 0.91 on iteration 3 (Tier M needs 0.80).
  Iteration 1 scored 0.85 and FAIL (D1-D4 blocking, D5-D10 minor);
  iteration 2 scored 0.90 and FAIL on one new defect, D11; iteration 3
  re-audited the D11 delta and found no blocking finding. Reports:
  `.moai/reports/plan-audit/SPEC-CLASH-001-review-{1,2,3}.md`.
- Owner approval: the owner asked for the run on 2026-12-05 ("create
  worktree and /moai run CLASH-001 --solo") after the plan was shown
  with its assumptions unanswered; the run is taken as approval of the
  plan on those assumptions (name style `report 2.pdf`, one folder
  question per folder, a re-ask on a taken name).

## §E.2 Run-phase Evidence

_<pending run-phase>_

## §E.3 Run-phase Audit-Ready Signal

_<pending run-phase>_

## §E.4 Sync-phase Audit-Ready Signal

_<pending sync-phase>_

## Plan audit

- Iteration 1 (FAIL, 0.85): AC-014 claimed a moved source folder is
  always gone; the name loop was cited to the wrong section; two static
  test counts were off by one or two; the overlap section named one
  SPEC where two touch the files. All fixed in 0.2.0.
- Iteration 2 (FAIL, 0.90): every earlier defect resolved; one new
  defect, D11: the overlap section said SPEC-OPS-001 changes no test
  program, while it adds nine slots to `tests/operationrunner.cpp`.
- Iteration 3 (PASS, 0.91): D11 fixed in plan.md §0; nothing else
  moved.
