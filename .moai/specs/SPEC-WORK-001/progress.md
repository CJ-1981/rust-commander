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
- **`[NEEDS CLARIFICATION]` markers:** none. The one that was open —
  which tab is current after applying a workspace — was settled by the
  owner on 2026-12-05: the first stored tab. AC-005 and AC-006 pin it.
- **Plan review:** first put to the owner on 2026-12-05, not answered.
  Settled the same day, when the owner ordered the run in a worktree:
  that order confirms the six interview defaults as recommended, the
  first stored tab is the owner's explicit answer, and the run branches
  from `main` rather than from PATH-001's branch.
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
- **Plan audit, iteration 2** (`.moai/reports/plan-audit/`\
  `SPEC-WORK-001-review-2.md`, at HEAD `ba16293`): **PASS**, 1.0
  against the 0.75 a Tier S SPEC needs. A defect-delta re-check: D1 to
  D5 of iteration 1 are resolved. One new minor finding, a stale
  backticked mention of the marker in `plan.md` H-6, is reworded after
  the audit. The baselines were re-measured there: 38 and 41.
- plan_complete_at: 2026-12-05T10:30:00+01:00
- plan_status: audit-ready
- audit_verdict: PASS
- audit_report: .moai/reports/plan-audit/SPEC-WORK-001-review-2.md
- audit_at: 2026-12-05T10:30:00+01:00
- auditor_version: plan-auditor (ZCode session, general-purpose agent
  with the role definition)

## Run-phase record

- **Run taken on** 2026-12-05 by the owner's order: "create worktree
  and /moai run WORK-001 --solo". That order is the Implementation
  Kickoff Approval: run-phase entry, solo, in a worktree, cut from
  `main` (the owner's explicit choice over PATH-001's branch).
- **Worktree:** the sibling folder `rust-commander-spec-work-001`,
  branch `WT-work-spaces`, cut from `main` at `ecef8c5`.
- **Plan Audit Gate:** the verdict of iteration 2 stands for this run
  (Tier S: one pass; PASS is final).
- **Phase 2:** memory_guard not consulted; the two test programs at
  issue take seconds offscreen.
- **Phase 3:** C++ (`CMakeLists.txt`, Qt 6.10.3).
- **Phase 4 Mode Selection — solo (`--solo`, the owner's flag).** Tier
  S; six source files, one domain (app shell); no concurrency benefit,
  one writer throughout: `manager-develop`, tdd, M1 -> M2 -> M3 as in
  `plan.md` §H.
- **Phase 6:** `tasks.md` written from plan §H (T-001..T-006); statuses
  updated to `done` as the milestones closed.
- **M1 RED (recorded 2026-12-05).** Step 1, compile error as plan §H M1
  predicted: `tests/panewidget.cpp: error: no member named 'tabStates'
  in 'PaneWidget'` — build exit 1. Step 2 (empty bodies), assertions:
  `FAIL! : TestPaneWidget::tabStatesReadPathsAndTitles() Actual
  (states.size()): 0, Expected (2)`; `FAIL! :
  TestPaneWidget::setTabStatesReplacesTheWholeTabSet() Actual
  (f.pane.tabStates().size()): 0, Expected (3)`;
  `Totals: 41 passed, 2 failed`.
- **M1 GREEN.** `Totals: 43 passed, 0 failed` (41 + 2, the plan §G
  figure for a tree without PATH-001). The `stateChanged` count of one
  apply, observed with the `QSignalSpy` and pinned in AC-006's test:
  **3** (the cursor given up in `loadTab`, the `updateStatus` of
  `loadTab` itself, and the explicit emit), not the 2 sketched in plan
  §G — the first apply lands on a pane whose listing had arrived, so
  `selectionModel()->clear()` in `loadTab` emits its own. Hazard H-5
  resolved by the direct route: `QTest::mouseDClick` on the pane's
  `QTabBar` reaches `renameTab` offscreen (note: Qt 6 spells it
  `mouseDClick`, not `mouseDoubleClick`).
- **M2 RED (recorded 2026-12-05).** Step 1, compile errors: `no member
  named 'saveWorkspace' in 'MainWindow::Actions'`, `no member named
  'Workspace' in 'Settings'`, `no member named 'workspaces' in
  'Settings'` — build exit 1. Step 2 (empty declarations: the `Settings`
  pair returning nothing, `fillWorkspaces` and the handlers empty, the
  action made with a no-op handler): all seven tests fail on
  assertions — `Totals: 38 passed, 7 failed` (AC-001 "Compared values
  are not the same", AC-005 "'entry' returned FALSE").
- **M2 GREEN.** `Totals: 45 passed, 0 failed` (38 + 7, the plan §G
  figure).
- **M3 gate (2026-12-05).** `cmake --build build`: exit 0, no new
  warnings (the one `-Wmultichar` in `tests/mainwindow.cpp` exists
  before this SPEC; it was present in the pre-M1 build at line 493 and
  only shifted). `test_mainwindow` `Totals: 45 passed, 0 failed`;
  `test_panewidget` `Totals: 43 passed, 0 failed`; `RC_TEST_TRASH=1
  ctest --test-dir build --output-on-failure --timeout 120`:
  `100% tests passed, 0 tests failed out of 17` (26.16 s). Stability:
  `test_mainwindow` five times, exit 0 each, `45 passed, 0 failed`
  each. `shasum -c` over `src/ops/*`, `tests/clipboard.cpp`,
  `CMakeLists.txt`, `resources/resources.qrc`: all `OK`. `git status`
  shows exactly the §L files; `git diff -- README.md` empty.
- **Divergences from the plan (all three are completions, none is a
  design change):** (1) the `stateChanged` count pinned by AC-006 is 3,
  not the sketched 2 — recorded above, as plan §G item 2 instructs
  ("the count observed at M1"); (2) `tests/mainwindow.cpp` needed
  `QTabBar` and the suite's Qt 6 name `QTest::mouseDClick` (there is no
  `mouseDoubleClick` in Qt 6's QTest); (3) two file-local conversion
  helpers (`workspaceTabsOf` / `tabStatesOf`) in `MainWindow.cpp`
  translate between `PaneWidget::TabState` and `Settings::WorkspaceTab`
  — plan §C and §D name both structs but not the translation between
  them; (4) AC-002's "list unchanged" is asserted field-by-field (the
  plan's structs got no `operator==`, and `Settings::Bookmark` has none
  either — the test compares names and list contents directly).
- **Commit:** `feat(SPEC-WORK-001): workspaces — save, apply and remove
  the tabs of both panes` on `WT-work-spaces` (code + tests only; the
  `.moai/` documents go to `main` by the orchestrator).
- **Quality review** (`.moai/reports/quality/SPEC-WORK-001-run-review-1.md`,
  over `29e0572`): **PASS, 94/100** (Functionality 95, Security 98,
  Craft 85, Consistency 95). No critical finding; two warnings and five
  suggestions. The reviewer ran the tests itself and measured the same
  45, 43 and 17/17.
- **Review fixes**, `127ae9a` on `WT-work-spaces`:
  - A folder's marked files no longer come back when a workspace
    returns to that folder: `setTabStates` drops the marks of the
    folders the pane leaves, as leaving a folder does elsewhere. New
    test `anApplyLeavesNoMarksBehind` (RED: `Actual size: 1, Expected:
    0`).
  - The Workspaces menu no longer leaves one hidden "Remove workspace"
    submenu behind per opening (`MainWindow.cpp:846-853`). The existing
    menu test counts the child menus (RED: `Actual: 2, Expected: 1`).
    The Favorites menu has the same leak from before this SPEC; it is
    not touched here and is left for its own small fix.
  - The empty-list refusal of AC-006 is now asserted on a two-tab pane,
    as the criterion says.
- **Totals after the fixes, re-run by the orchestrator in the worktree
  (2026-12-05):** `test_mainwindow` `Totals: 45 passed, 0 failed`,
  `test_panewidget` `Totals: 44 passed, 0 failed` (43 plus the new
  test), `ctest` `100% tests passed, 0 tests failed out of 17`.
- **Not taken from the review (suggestions):** AC-009 proves the
  settings escaping in memory, without a `sync()` to disk; the
  "store holds it while open" check of AC-001 is at the `QSettings`
  level; a corrupt store with an oversized count would give empty-path
  tabs; a `reserve()` on a count read from the settings.
- **Not done in the run:** the README and `.moai/project/structure.md`
  rows (the sync phase); a look at the Go menu in the real GUI.
- **Branch:** `WT-work-spaces`, two commits (`29e0572`, `127ae9a`),
  eight files, 746 lines added, not pushed, not on `main`. It was cut
  from `main` without SPEC-PATH-001's changes to the same files, by
  the owner's choice, so whichever lands second needs a careful merge.

## Sync-phase record

- **2026-12-05, on the owner's word ("sync and merge").** `main` was
  merged into `WT-work-spaces` first (`fd8de03`): PATH-001, VIEW-001,
  OPS-001 and CLASH-001 had landed there. The two test programs
  conflicted where both sides append their tests; both sides are kept.
  After the merge: `test_mainwindow` `Totals: 51 passed, 0 failed`,
  `test_panewidget` `Totals: 48 passed, 0 failed`, `ctest` `100% tests
  passed, 0 tests failed out of 17`.
- **Docs:** README.md (a Workspaces bullet beside Favorites; the
  "remembered between starts" sentence names tab names and workspaces)
  and `.moai/project/structure.md` (the `tabNames` and
  `workspaces/items` rows of the persistence table). No doc-claim
  audit was run for these rows; they were written from the code.
- **Status:** completed.
