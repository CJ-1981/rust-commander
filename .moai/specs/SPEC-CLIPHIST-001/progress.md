# SPEC-CLIPHIST-001 — Progress

## Plan-phase record

- **Tier:** M (the Complexity Estimator's table: a feature, 13 files,
  ~1,070 lines; plan.md §Q). **Route:** A (main-direct, late-branch).
  **Mode:** tdd (RED -> GREEN -> REFACTOR). Harness expected:
  `standard`.
- **Origin:** the roadmap's Stage F item CLIPHIST-001 ("Clipboard
  history"). The roadmap's "In progress" row for this SPEC was already
  added by the orchestrator session that started this plan. The SPEC
  ID is the proposed one (`SPEC-CLIPHIST-001`); nothing to add to the
  roadmap's "Crossing out" section.
- **Interview:** could not be run — this session cannot ask the owner
  questions. It was replaced by (a) the roadmap brief for CLIPHIST-001
  and (b) seven recommended defaults, each written into `plan.md` §S
  as `[NEEDS CLARIFICATION]` with the recommendation and the
  alternative: §S-1 the exclusion list of apps is out of this SPEC
  (Qt cannot identify the source app; recommendation: a later
  platform-native SPEC, Windows realistically only); §S-2 the macOS
  secret-mark rule rests on a registered `QUtiMimeConverter`, proven
  by the M0 probe, with Windows-only enforcement as the honest
  fallback; §S-3 the history is on by default; §S-4 switching off
  clears the list; §S-5 `Ctrl+Shift+V` scoped to the file lists;
  §S-6 caps 50 / 1 MiB / 16 MiB / 100 paths as constants; §S-7 the
  switches live in the history window, not a settings page. The owner
  may overrule any of them before the Implementation Kickoff Approval.
- **Line numbers:** verified by reading each cited line of `main` at
  `46cf3fd` on 2026-12-05. SPEC-THUMB-001 (running, unmerged) moves
  the ground under `PaneWidget.cpp` and `CMakeLists.txt`; every
  citation is re-read at M0 on the merged tree (plan.md §0, §L H-1).
- **Baselines measured**, not assumed (offscreen, 2026-12-05,
  `build/bin` built from this `main`): `test_mainwindow` 51/0/0,
  `test_clipboard` 4/0/0, `test_panewidget` 48/0/0; full suite
  `100% tests passed, 0 tests failed out of 17`. See `research.md` §6.
- **Platform research:** the Qt facts were read in the Qt 6 sources
  (`qcocoaclipboard.mm`, `qmacclipboard.mm`, `qwindowsclipboard.cpp`)
  and documentation (`QMimeData`, `QUtiMimeConverter`), the platform
  facts at nspasteboard.org, the CopyQ security page and the KeePassXC
  tracker; every one is marked Qt fact or platform fact with its
  source in `research.md` §2-§4. The **real-platform probe has not
  run** — it is milestone M0 of the run (plan.md §J), because a probe
  here could not build anything (no build allowed in the plan phase)
  and the offscreen platform never consults `QUtiMimeConverter`.
- **Design route:** not triggered — the history window is a utility
  list over existing surfaces, no new screen of the pane/viewer kind;
  the SPEC's deliverable set names no frontend component beyond that
  window.
- **Worktree / branch:** none created; the plan phase ran in the main
  checkout. The run waits for SPEC-THUMB-001 to merge
  (`depends_on: [SPEC-THUMB-001]`; the overlap is `CMakeLists.txt` and
  different regions of `PaneWidget.cpp`). `SPEC-UNDO-001` also grows
  the Edit menu; no build-order dependency, the second run re-reads
  `createMenus()` at its M0 (plan.md §0).
- **Self-review:** one pass was made against `spec-workflow.md`'s
  plan-phase discipline after the artifacts were written (the checklist
  is listed at the end of this file); its findings were applied:
  - the cut clause of REQ-CLIPHIST-001 was pinned by a real slot
    (AC-015's scenario), not left as a dangling plan note;
  - the plan's §J running totals were off by one against its own
    §I table (7/11/13 -> 8/12/14 for M2/M3); the table was then
    verified row by row — 16 unique AC rows, matching
    `acceptance.md` §D one for one (a duplicate row introduced by a
    misdiagnosis during the pass was caught by the recount and
    removed);
  - the feeding rules were made consistent: the poll and
    `dataChanged` handlers check on/paused **before** touching the
    clipboard, so the spec's "no clipboard read while off" holds;
  - the Totals arithmetic was settled by measurement
    (`test_mainwindow -functions` lists 49 test functions; measured
    `Totals: 51` — Qt counts `initTestCase` + `cleanupTestCase`
    beyond the test functions, and `init()` is not counted), so the
    expected totals (cliphist 14 slots -> 16; mainwindow 51 -> 53)
    rest on the measured rule, not on slot arithmetic alone.
- **Independent plan audit: NOT run.** This harness cannot spawn the
  `plan-auditor` agent. The plan-phase checklist pass above stands in
  for it; the audit should run (iteration 1) before the Implementation
  Kickoff Approval, per `/moai run` Phase 1. No verdict, no score, and
  no `plan_status: audit-ready` is claimed here.

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set (Tier M + house extras): spec.md, plan.md,
  acceptance.md, research.md, spec-compact.md, progress.md.
- SPEC ID check (Bash): `SPEC-CLIPHIST-001` -> `PASS` (regex-shape
  checked against the schema on 2026-12-05; directory
  `.moai/specs/SPEC-CLIPHIST-001/`, unique in `.moai/specs/`).
- Frontmatter: the 12 canonical fields in schema order, plus the
  optional `tier: M` and `depends_on: [SPEC-THUMB-001]`; `status:
  planned` (as the sibling SPEC-UNDO-001, written this same day);
  `phase` names the release target ("v0.5.0 target", the same
  unreleased target SPEC-UNDO-001 carries — `plan`/`run`/`sync` are
  prohibited values).
- Requirements: 14 (REQ-CLIPHIST-001..014); ceiling 16 for Tier M.
- Acceptance criteria: 16 (AC-001..016, Given-When-Then in
  `acceptance.md` §D); ceiling 16.
- `[NEEDS CLARIFICATION]` markers: seven, all in plan.md §S (and
  nowhere else — the marker convention keeps them out of spec.md and
  acceptance.md), each with a recommendation and an alternative, to be
  resolved via AskUserQuestion before the run gate.
- Traceability: every requirement maps to at least one criterion and
  one named test slot (`acceptance.md` §D.3); every criterion names a
  real test slot in a named program (the two programs are `cliphist`,
  new, and `mainwindow`, extended).
- Plan audit: **not run** (no `plan-auditor` in this harness). No
  iteration, no report in `.moai/reports/plan-audit/`.
- plan_complete_at: 2026-12-05 (artifacts complete; audit pending)
- plan_status: draft-complete, audit pending (not `audit-ready`)

## §E.2 Run-phase Evidence

_<pending run-phase>_

## §E.3 Run-phase Audit-Ready Signal

_<pending run-phase>_

## §E.4 Sync-phase Audit-Ready Signal

_<pending sync-phase>_

## Plan-phase self-review checklist (stood in for the auditor)

- [x] Every requirement uses GEARS keywords (When/While/Where + shall);
      no `IF/THEN` modality anywhere in the SPEC.
- [x] Every acceptance criterion is observable (a named slot in a named
      program with concrete given/when/then data).
- [x] `research.md` exists and every code citation in it was read at
      the cited line; platform claims carry their sources.
- [x] Out of Scope has `###` sub-headings with `-` bullets
      (`OutOfScopeRule` shape), at least four topics.
- [x] Frontmatter complete against the 12-field schema; no snake_case
      aliases; `phase` not a lifecycle word.
- [x] Tier recorded (`M`); requirement and criterion counts inside the
      ceilings (14/16, 16/16); the fit note is honest about the line
      count sitting at the top of the band (plan.md §Q).
- [x] `depends_on` names exactly the SPECs with real overlap
      (THUMB-001: shared `CMakeLists.txt`, `PaneWidget.cpp` regions;
      UNDO-001 named in §0 as a menu neighbour, not a dependency).
- [x] TDD milestones RED -> GREEN with per-slot expectations and
      measured baselines; the offscreen feeding story (injectable
      source) is stated in the plan and in `acceptance.md`.
- [x] Files-to-modify list with `[ADD]`/`[MODIFY]`, and an explicit
      not-modified list; frozen-code check in §K.
- [x] MX tag plan present; hazards and residual risks recorded;
      self-verification table with commands and expected outputs.
- [x] No other file outside `.moai/specs/SPEC-CLIPHIST-001/` was
      created or modified by this session.
