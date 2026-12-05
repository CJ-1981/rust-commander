# SPEC-TABS-001 — Progress

## Plan-phase record

- **Picked from the roadmap** on 2026-12-05: the first item of
  `.moai/plans/roadmap.md` with neither a SPEC folder nor an "In
  progress" row (stage A merged or in run; every stage B item taken;
  WORK-001 committed). The row was added and committed first (`cce646d`).
- **Tier:** M — the roadmap's own sizing and the owner's decision at
  the plan review. **The file count is over the Tier L line** (the table
  of `spec-workflow.md`: L is more than 15 files): `plan.md` §L lists
  eighteen files, nineteen with `README.md` (fifteen in `plan.md` §L
  proper and three test files). The line count is not
  (about 450 source lines against L's 1000). Two drafts of these
  documents said "fourteen files" and then "Tier M by the rule", and a
  third said sixteen: all three counted a `{h,cpp}` pair as one file
  (plan audit 1, D1) or left the test files out (audit 2, N-1). The
  owner keeps M as a recorded choice, and is told so.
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
  eighteen, so the owner's "keep M" is a choice against the file count,
  not in agreement with the table (the Tier bullet above says so);
  (2) the draft's plan named 0.75 as the pass mark; Tier M
  is **0.80**; (3) a Tier M SPEC carries **at most 16 acceptance
  criteria** — the draft had one per test, 23; they were grouped into
  sixteen over the same 21 tests, and no test was dropped.
- **Plan audit, iteration 1** (`.moai/reports/plan-audit/`\
  `SPEC-TABS-001-review-1.md`, at HEAD `8185475`): **FAIL**, 0.94
  against the 0.80 a Tier M SPEC needs. The score clears the threshold;
  three findings carry the verdict. Run by a `general-purpose` agent
  from the `plan-auditor` definition (that agent type is not available
  in this session), so it is independent of the author but not the
  catalog's own auditor.
  - **D1 (major) — the file count.** Applied: plan, progress, `spec.md`
    HISTORY say eighteen files and that the count is over the L line
    (audit 2, N-1 found sixteen written there first).
  - **D2 (major) — the baseline "cannot be reproduced".** **Rebutted,
    not applied.** The auditor counted test functions and found
    `test_fileview` at 16; QtTest's `Totals` also counts
    `initTestCase()` and `cleanupTestCase()`, which the binary prints as
    PASS lines (checked after the audit: 16 + 2 = 18, 42 + 2 = 44,
    40 + 2 = 42). The figures are the measured ones.
  - **D3 (major) — `spec.md` §F had no `### Out of Scope — <topic>`
    headings.** Applied: four sub-headings.
  - **Minor, applied:** the Tabs gap row has six items, not five
    (`acceptance.md` §D.6); `Theme.cpp` is `:142-149` and
    `#paneMark[active]` is `:148`; Qt 6.5 is the minimum at
    `CMakeLists.txt:17` and 6.10.3 the tested version at
    `README.md:217`; the mainwindow `Fixture` is at `:92`; the hover
    tests use an interval of a few milliseconds (plan §J-8 said 0);
    SESS-001's key is `panes/<n>/tabNames` and it has no folder on
    `main` (D9), recorded in `plan.md` §E.
  - **Held under the audit:** every citation of `research.md`, §B and
    §G; the 7 / 16 / 21 counts and the traceability; the roadmap brief
    fully covered. The audit found `FileView` ignores a drag without
    urls (`dropIsPossible` `:245-248`, `event->ignore()` `:907-911`), so
    hazard J-5 is closed as verified, and that `setTabStates` adds to
    the bar directly, so the `insertTab` rework of §G.2 is required.
  - Applied on 2026-12-05 by the orchestrator and not re-audited yet.
  - **Commit note.** The findings went in over three commits because a
    script stopped twice on a mismatched line: `64656ce` carries only
    `spec.md` (D1 in HISTORY, D3), `6bb686e` only `plan.md` and
    `research.md` (D1, D5-D8, D9), and the third
    `acceptance.md` and this file (D2's rebut, D4).
- **Plan audit, iteration 2** (`.moai/reports/plan-audit/`\
  `SPEC-TABS-001-review-2.md`, at HEAD `b0cee6e`, delta-scoped):
  **FAIL**, 0.94. **D2 withdrawn** by the auditor: the three binaries
  print `initTestCase()` and `cleanupTestCase()` as PASS lines, and the
  measured 44 / 42 / 18 are right. D4-D9 and J-5 resolved. Three left,
  applied afterwards and not re-audited at the time of this line:
  - **N-1** — the documents said sixteen files; it is eighteen,
    nineteen with `README.md`.
  - **N-2** — a bullet of this file still said, in the present tense,
    that the SPEC "has fourteen" and "is Tier M by the rule". Rewritten.
  - **N-3** — `spec.md` §F had the four sub-headings as prose; now each
    has `-` bullets, the house form.
- **Plan audit, iteration 3** (`.moai/reports/plan-audit/`\
  `SPEC-TABS-001-review-3.md`, at HEAD `f7925be`, scoped to N-1 to N-3):
  **PASS**, 1.0 against the 0.80 a Tier M SPEC needs. N-1, N-2 and N-3
  resolved; D2 withdrawn; D4-D9 and J-5 resolved. Two optional findings
  stay open with no verdict weight: **D10** — code identifiers in the
  requirement layer of `spec.md` (a house-style point, left as written,
  because the requirements name the functions the tests call);
  **D11** — taken: M0's row in `plan.md` §I now names the left-side
  button layout.
- **Plan complete.** Three audit iterations; the auditor was a
  `general-purpose` agent working from the `plan-auditor` definition,
  not the catalog's own agent type. Reports 1 to 3 are in
  `.moai/reports/plan-audit/`.
- plan_complete_at: 2026-12-05T11:18:18Z
- plan_status: audit-ready
