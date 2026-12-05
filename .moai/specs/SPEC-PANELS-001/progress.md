# SPEC-PANELS-001 — Progress

## Plan-phase record

- **Picked from the roadmap** on 2026-12-05: stage C's PANELS-001;
  the "In progress" row was already added for this session by the
  orchestrator before the artifacts were written (it names this
  background-agent session). The SPEC ID is the proposed one; nothing
  to add to the roadmap's "Crossing out" section.
- **Tier:** M — the roadmap's own sizing (`roadmap.md:246`), re-judged
  with the table of `spec-workflow.md`: five files change (plan.md §D;
  six with the sync-phase `README.md`), about 180 product lines and
  450 test lines. Honest split: S by product lines, M by files and by
  risk — the five unprobed Qt facts and the three-way coexistence of
  §0 are the run's work, not the volume (`plan.md` §L). **M stands**;
  the ceilings are not strained: 7 requirements and 8 acceptance
  criteria against M's 16/16. No owner round-trip was available;
  nothing had to be cut to fit.
- **Route:** A (main-direct, late-branch). Nothing created at plan
  time; the run pushes to `main` after the three `depends_on` SPECs
  have merged (plan.md §0).
- **Mode:** tdd (RED -> GREEN -> REFACTOR, requirement by requirement),
  per `quality.yaml` `constitution.development_mode`.
- **Context-First Discovery: the interview was replaced, not skipped.**
  This session cannot reach the owner (a subagent cannot prompt), so
  the Rule 5 Socratic interview was replaced by the roadmap brief
  (`.moai/plans/roadmap.md:246-253`) plus recommended defaults. Each
  default is marked `[NEEDS CLARIFICATION]` in `plan.md` §B and
  carries its alternative; the owner may overrule each at the plan
  review:
  1. Swap in a single panel brings the hidden pane in (§B-1);
     alternative: the visually-neutral reorder.
  2. Second pane key `Ctrl+Shift+U` (§B-2); alternatives: `F12`, none.
  3. No key for One under the other (§B-3); alternative:
     `Ctrl+Shift+B`.
  4. Workspaces store no layout (§B-4); alternative: layout per
     workspace.
  5. The brief's header drag is out of this SPEC (§B-5); alternative:
     include it. (The task's own recommendation, taken: TABS-001 is
     building the pane's drag machinery right now.)
  The storage shape (two scalar keys beside `layout/divider`,
  `plan.md` §B-6) and the quit-time divider guard (`plan.md` §B-7) are
  engineering choices under the brief, not owner questions.
- **Design route:** not triggered — no new screen or frontend
  deliverable; both commands are menu entries on widgets the app
  already has, styled by the existing theme. No `.moai/design/system.md`
  exists; nothing visual is added.
- **Research:** one read-only pass over `MainWindow.{h,cpp}`,
  `PaneWidget.{h,cpp}`, `Settings.{h,cpp}`, `main.cpp`, `Icons.{h,cpp}`,
  `CMakeLists.txt`, `tests/mainwindow.cpp`, `tests/panewidget.cpp`,
  `tests/helpers.h` and the three in-flight branches' diffs
  (`git diff main...WT-thumb-images`, `...WT-tab-menus`,
  `...WT-cols-columns`, `-- src/app src/panels CMakeLists.txt tests`),
  written to `research.md`. Read at `main` `5316d24` (the merge of
  `WT-ops-window`; the last `src`/`tests` commit is `e900de2`).
- **Baseline** (measured 2026-12-05, offscreen, the existing
  `build/bin` binaries, built 15:29 from `src` at `e900de2` — nothing
  in `src`/`tests` has moved since):
  `test_mainwindow` `Totals: 52 passed, 0 failed, 0 skipped`
  (50 slots + 2);
  `test_panewidget` `Totals: 48 passed, 0 failed, 0 skipped`;
  suite `100% tests passed, 0 tests failed out of 18` (the 18th is
  `operationswindow`). Expected after the run: mainwindow +13 slots →
  65; panewidget unchanged; suite still 18 — re-measured at M0, where
  the three `depends_on` branches will have raised the before-counts.
- **Other SPECs in flight, and the coexistence answer**
  (`plan.md` §0, `research.md` §8):
  - **`SPEC-OPS-002` is already on `main`** (`5316d24`) — the session
    brief still called it in-flight; the merge is verified in `git
    log`, its Window menu is part of the lines this plan cites, and
    nothing is waited for there.
  - **`SPEC-THUMB-001`** (`WT-thumb-images`, committed through M4):
    `Actions::thumbnails` and a `closeEvent` loop — neighbouring
    lines, trivial merges. Not a build-on; in `depends_on` for the
    merge order and the shared `closeEvent`/`Actions` lines.
  - **`SPEC-TABS-001`** (`WT-tab-menus`, committed through M6): the
    tightest overlap — `Actions::reopenTab` right before this SPEC's
    insert point, `setTabFlags` above the constructor block this SPEC
    extends, `setTabFlags` writes before the `saveLayout` line this
    SPEC guards. Its `PaneWidget` rework is untouched by this SPEC,
    which modifies no pane line at all.
  - **`SPEC-COLS-001`** (`WT-cols-columns`, committed through M4): the
    columns restore lands immediately after the same constructor block
    this SPEC extends; its `Settings.h` pairs sit two lines above this
    SPEC's.
  - **`depends_on: [SPEC-THUMB-001, SPEC-TABS-001, SPEC-COLS-001]`**:
    none of the three delivers an API this SPEC builds on — the
    dependency is the shared lines and the shared test program, so the
    run starts last, on a `main` that carries all three.
  - **The third pane** (`SPEC-PREVIEW-001`, the consumer the brief
    names): answered without new code — the splitter stays the one
    pane container, and this SPEC rewrites the one index-based line
    (swap, `MainWindow.cpp:396-399`) into panes-by-member, so a
    preview widget at index 0, 1 or 2, in either orientation, walks in
    without redoing anything here (`research.md` §7, `plan.md` §C-6).
- **Phase 4 mode selection:** solo (serial), one implementer, M0-M4
  (`plan.md` §F). Recommended invocation: `/moai run SPEC-PANELS-001
  --solo`, from a `main` that carries THUMB-001, TABS-001 and
  COLS-001.
- **Naming:** `SPEC-PANELS-001`, the roadmap's proposed ID;
  requirements `REQ-PANELS-001..007` (the `REQ-PANELS-` prefix is
  unused elsewhere); frontmatter carries `status: planned` as
  `SPEC-PALETTE-001` does, and `phase: "v0.3.1 target"`, the same
  unreleased target the sibling SPECs carry (a release label, not a
  stage name — the schema's prohibited-values rule).
- **Artifact set:** `spec.md` (0.1.0), `plan.md`, `acceptance.md`,
  `spec-compact.md`, `research.md`, `progress.md`. No `interview.md`
  (replaced, above), no `tasks.md` (written by the run).
- **Where the brief and the code disagreed, the code won:** the brief's
  "the panes and their divider live in `MainWindow`" is exact — and it
  means this SPEC needs **no `PaneWidget` change at all** (the session
  brief expected one; research.md §4 shows the pane assumes nothing
  about its neighbours); `Settings` already stores the divider at quit,
  so the two new keys sit beside it rather than in a new mechanism; the
  two commands are made without `make` because they carry no icon (the
  `a.operations` precedent), which keeps `resources/` and
  `CMakeLists.txt` out of the file list.
- **Qt facts taken from documentation or memory, to probe at M0**
  (`research.md` §10): what `restoreState` does against a
  differently-set orientation; a hidden child's space, handle and
  `sizes()`; `setOrientation` mid-session; the vertical offscreen
  double-click on `handle(1)`; `setSizes({1,1})` vertical. None is
  load-bearing enough to write code against blind; §C-2's restore
  order is written after the probe.
- **Plan audit:** **not run.** The independent plan-auditor was not
  available to this session (this harness cannot spawn MoAI agent
  types), and no stand-in was spawned for it. No audit verdict exists
  for these documents, and none is claimed. What was done instead: one
  self-review pass against the plan-phase obligations of
  `spec-workflow.md` (below). The Phase 1 Plan Audit Gate at
  `/moai run` therefore re-executes (no cached verdict exists); its
  verdict is the first real audit of these documents.
- **Self-review pass, 2026-12-05** (checklist items and what was
  found):
  - All 7 requirements in GEARS form, testable, no "should" — checked;
    REQ-PANELS-005's two halves (the equaliser, the guarded store)
    were split out of REQ-PANELS-004 during writing.
  - Out of Scope present with `### Out of Scope — <topic>` H3
    sub-headings and `-` bullets (the audit-1 finding that hit
    `SPEC-TABS-001`) — present in `spec.md` §F from the start.
  - `[NEEDS CLARIFICATION]` markers only in `plan.md` (the skill
    forbids them in `spec.md`/`acceptance.md`) — the five defaults are
    marked in `plan.md` §B only; `spec.md` §A and the requirements
    point at them without carrying markers, and stay decisive either
    way.
  - Every acceptance criterion observable and mapped to named test
    slots in a named program; traceability complete, no unbacked
    criterion (`acceptance.md` §D.3); 8 criteria under the Tier M
    ceiling of 16, over 13 tests.
  - Citations re-checked against the read sources while writing:
    the View menu lines (`:602-621`), the swap handler (`:396-399`),
    the `a.operations` precedent (`:498-504`), the closeEvent chain
    (`:1088-1103`) and the Settings pairs (`:223-235`) were read this
    session at `5316d24`.
  - Four corrections the pass applied to its own drafts:
    (1) the `tabsHaveTheirKeys` shape was cited at a wrong line — the
    test is at `tests/mainwindow.cpp:410`, fixed in `plan.md` §B-2;
    (2) "no test pins the View menu" was too broad — the menu **bar's**
    order is pinned by `theWindowMenuItemFollowsTheJobs`
    (`:341-346`, from `SPEC-OPS-002`), which an in-View insertion does
    not disturb; `plan.md` §C-1 now says exactly that;
    (3) the suite after THUMB-001 was drafted as 19 programs — its
    branch adds **two** (`thumbnails`, `imageviewer`), fixed in
    `plan.md` §E;
    (4) a `m_singlePaneDivider` member appeared once in `plan.md` §D
    that §C never described — removed; the per-orientation pair is the
    whole state.
  - Test counts: the Totals arithmetic (50 slots + 2 framework
    functions = 52 measured; +13 slots → 65) matches the OPS-001
    correction the house records.
  - Milestones carry per-milestone test rows and the expected count
    after each (plan.md §E, §F); the before-count is a real measured
    run, not a guess.
  - One correction found by the self-review: an early draft counted
    the suite as "17 programs" from the sibling SPECs' documents; the
    measured suite is 18 (`operationswindow`, from `SPEC-OPS-002`) —
    corrected everywhere.
  - No worktree, no branch, no state-changing git command used in this
    phase; only `.moai/specs/SPEC-PANELS-001/` was written. **The
    plan-phase commit is left to the orchestrator session** (this
    background agent may not run state-changing git); per the SPEC
    take-on rule the folder belongs on `main`, committed by path,
    before any run phase starts.
- plan_complete_at: 2026-12-05T00:00:00Z
- plan_status: audit-ready

## §E.2 Run-phase Evidence

_<pending run-phase>_

## §E.3 Run-phase Audit-Ready Signal

_<pending run-phase>_

## §E.4 Sync-phase Audit-Ready Signal

_<pending sync-phase>_
