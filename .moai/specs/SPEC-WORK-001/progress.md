# SPEC-WORK-001 — Progress

## Plan-phase record

- **Tier:** S (the roadmap's own sizing; three source pairs —
  `Settings`, `MainWindow`, `PaneWidget` — plus two test files; about
  230 source lines and 280 test lines by `plan.md` §F, so it stays
  inside the brief and does not grow to Tier M). **Route:** A
  (main-direct, late-branch). **Mode:** tdd (RED -> GREEN ->
  REFACTOR, requirement by requirement).
- **Interview:** two rounds, both put to the owner, neither answered
  (`interview.md`). Every decision in `spec.md` and `plan.md` is a
  recommendation the owner has not confirmed, to be settled at the plan
  review; the documents say so once and do not present them as the
  owner's choices.
- **Design:** skipped (no new screen, no new widget, no new icon: a
  submenu in an existing menu, two icons the app already ships).
- **Worktree / branch:** none created. The plan ran in the main
  checkout per the worktree rule.
- **Phase 1 — SKIP.** No worktree, no branch.
- **Phase 4 mode selection — solo (`serial`).** One implementer: M1
  `PaneWidget` (`tabStates`/`setTabStates`), M2 `Settings` +
  `MainWindow`, M3 verification. Recommended invocation:
  `/moai run SPEC-WORK-001 --solo`.
- **Line numbers:** read in the working tree at HEAD `f34a23a` on
  2026-12-05. `research.md` read the same tree at HEAD `575939e`; only
  `.moai/` documents moved in between, and the line counts of every
  file research §10 cites were re-verified unchanged (including
  `README.md` at 278 lines, whose cited lines `:65`, `:116`, `:120`,
  `:166`, `:256` were grep-confirmed at the same content). All of them
  are to be re-read at the start of the run (`plan.md` §0, H-9).
- **Other SPECs in flight.** `SPEC-VIEW-001` is running in the worktree
  `WT-view-highlight`. `SPEC-PATH-001`'s run is finished in
  `WT-path-copies` but its code is not on `main` yet (no `copyPaths` in
  `src/panels/PaneWidget.h` at `f34a23a` — checked); its file set is
  exactly this SPEC's. `SPEC-OPS-001` and `SPEC-CLASH-001` are being
  planned in this checkout right now (untracked SPEC folders, both
  naming `MainWindow`). The run waits until no session writes `src/`
  or `tests/` in this checkout, and re-reads the lines after
  PATH-001's branch lands (`plan.md` §0, H-10).
- **Baseline** (research §6, measured at HEAD `575939e` on
  2026-12-05): `test_mainwindow` `Totals: 38 passed, 0 failed`
  (36 functions), `test_panewidget` `Totals: 41 passed, 0 failed`
  (39 functions), full suite `17/17` in about 21 s. Expected after
  this SPEC's run: **45 and 43** (+7 and +2 functions), suite still
  17/17 — or **49 and 46** if PATH-001's branch (+4/+3) has landed
  first. Re-measured when the run starts.
- **Probe:** none of its own. The pane-level `stateChanged` count of
  one apply is pinned by a `QSignalSpy` inside AC-006, with the count
  recorded at M1 (the anatomy's own: the explicit emit plus the one in
  `updateStatus`), not assumed here.
- **Naming:** `SPEC-WORK-001`, the roadmap's proposed ID
  (`.moai/plans/roadmap.md:35`). Requirements `REQ-WORK-001..005`
  (the `REQ-WORK-` prefix is unused elsewhere).
- **Artifact set:** `spec.md` + `plan.md` (Tier S; the acceptance
  criteria are inline in `spec.md` §C), plus `spec-compact.md`,
  `progress.md`; `research.md` and `interview.md` already existed and
  were not rewritten. No `acceptance.md`.
- **`[NEEDS CLARIFICATION]` markers:** one — which tab is current
  after applying a workspace (`plan.md` §D: recommended the first
  stored tab, alternative the last as a restart lands today). To be
  settled at the plan review, before the Implementation Kickoff
  Approval; AC-005 pins whichever is chosen.
- **Plan review:** put to the owner on 2026-12-05, not answered. The
  SPEC stays a draft until the owner approves it, confirms the six
  interview defaults and settles the marker above.
- **Plan audit, iteration 1** (`.moai/reports/plan-audit/`\
  `SPEC-WORK-001-review-1.md`, at HEAD `d683d00`): **FAIL**, 0.875
  against the 0.75 a Tier S SPEC needs. The score clears the threshold;
  the verdict is carried by the must-pass clarification gate (the open
  marker). Three other findings, all applied on 2026-12-05 by the
  orchestrator and not re-audited:
  - REQ-WORK-003 asked for one `stateChanged()` per apply, which the
    code cannot do (`loadTab` reaches `updateStatus`, which emits its
    own). Reworded to one `loadTab()` and no more emissions than one
    navigation produces, the count pinned by AC-006.
  - `tier: S` was missing from the frontmatter.
  - `m_selectNext` is cleared in the planned `setTabStates` sequence.
  A fourth, a line count of `README.md` in `research.md`, is corrected.
