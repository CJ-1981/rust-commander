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

_<pending run-phase>_

## §E.3 Run-phase Audit-Ready Signal

_<pending run-phase>_

## §E.4 Sync-phase Audit-Ready Signal

_<pending sync-phase>_

## Plan audit

- plan-audit iteration 1: FAIL, 0.81
  (`.moai/reports/plan-audit/SPEC-OPS-002-review-1.md`); the blocking
  defect D1 and the optional findings D2-D6 applied in 0.2.0 by
  manager-spec on the orchestrator's re-delegation.

## Run-phase plan audit gate (2026-12-05)

- audit_cache_hit: true
- audit_verdict: PASS
- audit_report: .moai/reports/plan-audit/SPEC-OPS-002-review-2.md
- cached_audit_at: 2026-12-05T10:58:54Z
- auditor_version: plan-auditor (stand-in)
- run_branch: WT-ops-window (worktree `rust-commander-spec-ops-002`), cut from `main` at `82429f3`, after SPEC-OPS-001 was merged (`9f479c0`)
- run_mode: solo (one writer at a time)
