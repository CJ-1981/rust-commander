# SPEC-TABS-001 — Progress

## Plan-phase record

- **Picked from the roadmap** on 2026-12-05: the first item of
  `.moai/plans/roadmap.md` with neither a SPEC folder nor an "In
  progress" row (stage A merged or in run; every stage B item taken;
  WORK-001 committed). The row was added and committed first (`cce646d`).
- **Tier:** M. The roadmap's own sizing, the owner's decision at the
  plan review, and the table of `spec-workflow.md`: M is 5 to 15 files
  and 300 to 1000 lines. `plan.md` §L lists fourteen files; about 450
  source lines and 500 test lines are planned.
- **Route:** A (main-direct, late-branch). Nothing created at plan time.
- **Mode:** tdd (RED -> GREEN -> REFACTOR, requirement by requirement).
- **Interview:** skipped. Clarity 8/10 — the brief names the behaviours
  and the files (`plan/context-discovery.md`, "Skip conditions": five or
  more technical keywords). Consequence: **every decision in `spec.md`
  and `plan.md` is the orchestrator's recommendation, put to the owner
  for the first time at the plan review.** No `interview.md`.
- **Design direction:** skipped. No `.moai/design/system.md` exists; the
  look is the style sheet in `src/app/Theme.cpp`. One new visual state
  (a tab under a drag) reuses the hover colour; two Lucide icons join the
  37 shipped.
- **Research:** one read-only `Explore` pass (61 tool calls), written to
  `research.md` by the orchestrator. Read at `main` `cce646d`.
- **Baseline** (measured 2026-12-05 at `cce646d`, `cmake --build build`
  then `ctest --test-dir build --timeout 120`, offscreen): `17/17` in
  20.5 s; `test_panewidget` `Totals: 44 passed, 0 failed`;
  `test_mainwindow` `42 passed, 0 failed`; `test_fileview`
  `18 passed, 0 failed`. Expected after the run: 61 / 45 / 19 (+17, +3,
  +1; sixteen criteria over 21 tests, AC-001 to AC-016), suite 17/17 — re-measured at
  the start of the run, because the branches below add tests first.
- **Other SPECs in flight, and why the run waits**
  (`plan.md` §0, `research.md` §8):
  - `SPEC-WORK-001` is committed on `WT-work-spaces` (`127ae9a`), not
    merged to `main`. It adds `TabState`, `tabStates()` and
    `setTabStates()` to `PaneWidget` — the API this SPEC builds beside.
  - `SPEC-SESS-001` is a draft in that worktree. It sets the stored shape
    the two ticks follow (`plan.md` §E).
  - `SPEC-THUMB-001` is running on `WT-thumb-images`, uncommitted. It
    rewrites `FileView::updateDropRow` and `startDrag`, next to the
    helper this SPEC extracts (`plan.md` §G.3).
- **Phase 1 — SKIP.** No worktree, no branch.
- **Phase 4 mode selection — solo (`serial`).** One implementer, M0 to
  M7 (`plan.md` §I). Recommended invocation: `/moai run SPEC-TABS-001
  --solo`, from a `main` that has the three SPECs above.
- **Naming:** `SPEC-TABS-001`, the roadmap's proposed ID. Requirements
  `REQ-TABS-001..007` (the `REQ-TABS-` prefix is unused: no other SPEC
  folder carries it).
- **Artifact set:** `spec.md` (0.2.0), `plan.md`, `acceptance.md`,
  `spec-compact.md`, `research.md`, `progress.md`. No `interview.md`
  (skipped), no `tasks.md` (written by the run).
- **`[NEEDS CLARIFICATION]` markers:** none in the documents. One topic
  is open by design and is settled by a probe, not by a question: the
  drag-out of a movable `QTabBar` that REQ-007 rests on (`plan.md` §J-1,
  M0).
- **Harness in this session:** the MoAI agent types (`manager-spec`,
  `plan-auditor`) are not available to this ZCode session; the
  orchestrator wrote the documents itself from one `Explore` research
  pass. The plan audit (Phase 11) runs as a `general-purpose` agent with
  the audit brief, or is reported as not run.
- **Plan review (Decision Point 1), 2026-12-05:** the owner chose
  *Proceed*, and confirmed as recommended: Tier M against the file
  count, a locked tab pinned to one folder (Back and Forward cut at the
  lock), all seven requirements with the probe (M0) before the drag
  work. The draft was committed before the review (`cfefec4`).
- **Phase 4 mode selection, re-stated:** solo. Tier L by file count was
  not chosen, so `manager-lead` is not the route; the milestones of
  `plan.md` §I are run by one implementer.
- **Corrections made by reading the tier table** (`spec-workflow.md`)
  before the audit, all the orchestrator's own: (1) the plan review's
  tier question told the owner that three milestones and ten files make
  a Tier L; the table says L is more than 15 files, and this SPEC has
  fourteen — it is Tier M by the rule, so the owner's "keep M" and the
  table agree; (2) the draft's plan named 0.75 as the pass mark; Tier M
  is **0.80**; (3) a Tier M SPEC carries **at most 16 acceptance
  criteria** — the draft had one per test, 23; they were grouped into
  sixteen over the same 21 tests, and no test was dropped.
- **Plan audit:** not run yet at the time of this line.
