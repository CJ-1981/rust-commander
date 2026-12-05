# SPEC-PATH-001 — Progress

## Plan-phase record

- **Tier:** M (six files; by file count, as the code is well under 300
  lines). **Route:** A (main-direct). **Mode:** tdd (RED -> GREEN ->
  REFACTOR, requirement by requirement).
- **Interview:** one round. The owner's scope was given in the answer to
  one question: "Copy path and name", "Copy name" and "Copy path", as
  Total Commander has them. The one topic of Decision Point 1 (the shape in the
  context menu, `plan.md` §B) was decided by the owner on 2026-12-05:
  the recommended submenu.
- **Design:** skipped (no new screen, no new icon, no new widget).
- **Worktree / branch:** none created. Plan runs in the main checkout per
  the worktree rule (plan phase must execute in the main checkout).
- **Phase 1 — SKIP.** No worktree, no branch.
- **Prerequisite:** SPEC-CLIP-001 is in the working tree, uncommitted
  (its files are modified and new in the working tree at HEAD `ab70298`; the counts were still changing while this was written). This SPEC is
  planned against that tree and touches the same files.
- **Phase 4 mode selection — solo (`serial`).** One implementer: three
  pane functions, then the window actions that call them (M1 -> M2).
  Recommended invocation: `/moai run SPEC-PATH-001 --solo`.
- **Line numbers:** verified by reading each cited line in the working
  tree at 20:05 on 2026-11-29. They had shifted by up to six lines
  since the first reading at 19:58, because another session wrote to
  the same files (see the next point).
- **Another writer in this checkout.** At 20:03 on 2026-11-29 a second
  session working on SPEC-CLIP-001 rewrote `src/app/MainWindow.cpp`,
  `src/panels/PaneWidget.cpp`, `tests/mainwindow.cpp` and
  `tests/panewidget.cpp` (one test added to each; `NoRole` on the four
  clipboard actions), and `.moai/specs/SPEC-VIEW-001/` appeared. The
  audit was run against that newer tree. The run phase waits until that
  session is done (`plan.md` §0, hazard H-10).
- **Baseline (run in the plan phase at 20:06, offscreen, from the
  `build/` that session made at 20:03):** `test_mainwindow` 38 passed,
  `test_panewidget` 41 passed, 0 failed each. Expected after: 42 and
  44. Read again when the run starts.
- **Probe:** none of its own. The offscreen clipboard probe of SPEC-CLIP-001
  (`research.md` §6 there) is relied on for the `dataChanged` timing,
  and AC-007 does not depend on it (`QTRY_*`).
- **Naming:** `SPEC-PATH-001`, not `SPEC-CLIP-002`: SPEC-CLIP-001 numbers
  its requirements `REQ-CLIP-001..015`, so `REQ-CLIP-002` is taken by its
  second requirement.

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set: spec.md, plan.md, acceptance.md, research.md,
  spec-compact.md, progress.md.
- SPEC ID check: `SPEC-PATH-001` -> `.moai/specs/SPEC-PATH-001/`, unique
  (the others are SPEC-CLIP-001, SPEC-TEST-001, SPEC-UI-001).
- Requirements: 6 (REQ-PATH-001..006); ceiling 16 for Tier M.
- Acceptance criteria: 7 (+3 edge cases: AC-001a, AC-005a, AC-007a);
  ceiling 16.
- `[NEEDS CLARIFICATION]` markers: none (the context menu shape was
  decided on 2026-12-05).
- Audit: two iterations; verdict of iteration 2 **audit-ready** (the
  record is under "Plan audit" below).

## §E.2 Run-phase Evidence

_<pending run-phase>_

## §E.3 Run-phase Audit-Ready Signal

_<pending run-phase>_

## §E.4 Sync-phase Audit-Ready Signal

_<pending sync-phase>_

## Plan audit

- plan-audit iteration 1 (2026-11-29 20:00-20:03, read-only
  `general-purpose` agent standing in for `plan-auditor`, which this
  harness cannot spawn): verdict "needs revision"; Completeness 4,
  Correctness 2, Testability 3, Consistency 2.
  - BLOCKER — stale baseline: the tree had changed under the plan (38 and
    41 passed, not 37 and 40; line numbers shifted). Resolved: every
    citation re-read at 20:05, both programs run at 20:06.
  - MAJOR — the Edit menu was flat in `plan.md` §B and a submenu in §E,
    AC-006 and the compact file. Resolved: flat in the Edit menu, a
    submenu only in the context menu, everywhere.
  - MAJOR — AC-007 pasted into the active (left) pane, so the cut was not
    moved to `b`. Resolved: the right pane is made active first.
  - MINOR — AC-004 and AC-005 did not say how the right pane becomes
    active. Resolved: a click on the empty part of its list.
  - MINOR — `m_biggerText` was cited as an icon-free action and has an
    icon. Resolved: the precedent is dropped.
  - MINOR — seven citation mismatches. Resolved.
  - MINOR — AC-006 asserted a tool tip and the key row that no
    requirement named. Resolved: the tool tip is in REQ-PATH-006; the
    key row was already in it.
  - MINOR — the stale-listing half of REQ-PATH-004 has no test.
    Resolved: named as indirect in `spec.md` §F and `acceptance.md` §D.4.
  - MINOR — `fileName()` against the `dirName()` the pane uses.
    Resolved: `dirName()`.
- plan-audit iteration 2 (20:09-20:10, the same agent): verdict
  **audit-ready**; Completeness 4, Correctness 4, Testability 4,
  Consistency 4. The nine findings of iteration 1 are resolved; the
  baseline (38 and 41 passed) and the +4 / +3 arithmetic were confirmed
  by running both programs. Six minor findings remained and were applied
  right after: two slot counts, two citations in `spec.md`, the file
  counts in this record, `NoRole` added to REQ-PATH-006 (AC-006 asserts
  it), the flat alternative noted in `plan.md` §E and the compact file,
  and this record no longer stating a verdict before it was given.
- Harness note: `plan-auditor` is not spawnable in this harness; a
  read-only `general-purpose` agent did the audit with its brief.
- Phase 12 (GitHub issue): skipped, no `--issue` flag
- Phase 13 (git): late-branch, no branch created, nothing pushed
- Phase 14 (MX tags): minimal plan in plan.md §K
- plan_complete_at: 2026-11-29T20:10:00+01:00
- plan_status: audit-ready
