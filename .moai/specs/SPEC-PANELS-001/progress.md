# SPEC-PANELS-001 — Progress

## Plan-phase record

- **Picked from the roadmap** on 2026-12-05: stage C's PANELS-001;
  the "In progress" row was already added for this session by the
  orchestrator before the artifacts were written (it names this
  background-agent session). The SPEC ID is the proposed one; nothing
  to add to the roadmap's "Crossing out" section.
- **Tier:** M — the roadmap's own sizing (`roadmap.md:275`), re-judged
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
  (`.moai/plans/roadmap.md:275-282`) plus recommended defaults. Each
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
- **Baseline** (first measured 2026-12-05 at `e900de2` — `Totals: 52`
  mainwindow, `Totals: 48` panewidget, suite 18; **re-measured the
  same day after TABS-001 and COLS-001 merged**, offscreen, the
  binaries of `build/bin` built from `src` at HEAD `6717231`):
  `test_mainwindow` `Totals: 58 passed, 0 failed, 0 skipped`
  (56 test functions + `initTestCase` + the framework's
  `cleanupTestCase`; the file declares 58 slots — `initTestCase`,
  `init`, 56 tests — and `init()` is never counted, while
  `cleanupTestCase()` is counted though no class here declares it:
  QtTest runs and prints it regardless, `git log -S cleanupTestCase`
  over the file is empty);
  `test_panewidget` `Totals: 66 passed, 0 failed, 0 skipped`
  (declares 65: `initTestCase` + 64 tests, no `init()`);
  suite `100% tests passed, 0 tests failed out of 18` (the 18th is
  `operationswindow`). Expected after the run: mainwindow +15 test
  functions → 73; panewidget unchanged; suite still 18 — re-measured
  at M0, where THUMB-001 will have raised the before-count again.
- **Other SPECs in flight, and the coexistence answer**
  (`plan.md` §0, `research.md` §8; states as of the audit-1 revision
  the same day — TABS-001 and COLS-001 merged while the draft sat
  unaudited):
  - **`SPEC-OPS-002` is on `main`** (`5316d24` and since) — the session
    brief called it in-flight; the merge was verified in `git log`,
    its Window menu is part of the lines this plan cites, and nothing
    is waited for there.
  - **`SPEC-THUMB-001`** (`WT-thumb-images`, the one branch still
    outstanding, 17 commits ahead, in its sync phase; its lines are
    read on the branch): **two** `Actions` members (`thumbnails`,
    `tiles` — the first draft's research named one; corrected) and
    **two View-menu entries** above the tab group, plus a `closeEvent`
    loop — neighbouring lines, trivial merges. Not a build-on; in
    `depends_on` as the merge gate and for the shared
    `closeEvent`/`Actions` lines.
  - **`SPEC-TABS-001`, merged** (`efb7a99`): `Actions::reopenTab`
    right before this SPEC's insert point (`MainWindow.h:60-61`),
    `setTabFlags` above the constructor block this SPEC extends
    (`MainWindow.cpp:200`, `:209`), `setTabFlags` writes before the
    `saveLayout` line this SPEC guards (`:1145-1146`). Its `PaneWidget`
    rework is untouched by this SPEC, which modifies no pane line at
    all.
  - **`SPEC-COLS-001`, merged**: the columns restore and its saving
    connects land **after** the divider-restore block this SPEC
    extends (`MainWindow.cpp:218-221`, `:226-232`) — the fact that
    turned plan.md §H-2's total restore order into pairwise
    constraints (audit finding m-3); its `Settings.h` pairs sit above
    this SPEC's (`:81`, `:84-85`).
  - **`depends_on: [SPEC-THUMB-001, SPEC-TABS-001, SPEC-COLS-001]`
    stays as it is** (the audit's recommendation 5): TABS-001 and
    COLS-001 remain listed as the discharged merge-order record —
    their waits are over, and their merged lines are exactly what
    `plan.md` §0 says to re-read — while THUMB-001 is the one gate
    still ahead. None of the three delivers an API this SPEC builds
    on; the run starts last, on a `main` that carries all three.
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
- **Plan audit:** **not run at draft time.** The independent
  plan-auditor was not available to the drafting session (that harness
  cannot spawn MoAI agent types), and no stand-in was spawned for it.
  No verdict existed for the draft, and none was claimed for it; the
  self-review pass below was all it had. *Superseded the same day:*
  the audit ran as iteration 1 after the draft was committed — see the
  audit record below.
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
    correction the house records. (Revised by the audit-1 revision,
    below: 52 was the count at the draft's own base; on today's
    `main` the before-count is 58, the delta is +15, and the
    counting rule is stated precisely.)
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
- **Plan audit, iteration 1** (`.moai/reports/plan-audit/`\
  `SPEC-PANELS-001-review-1.md`, written against the merged `main` of
  HEAD `46d870e` with the draft's own base `5316d24`/`e900de2` for the
  draft's citations): **FAIL**, 0.88 against the 0.80 a Tier M SPEC
  needs. The score clears the threshold; one BLOCKING finding carries
  the verdict. Counts: 1 BLOCKING (B-1), 1 MAJOR (M-1), 5 MINOR
  (m-1..m-5); the five `[NEEDS CLARIFICATION]` markers of `plan.md`
  §B are recorded as the MP-7 clarification gate (owner decisions
  before the plan→run approval), not scored defects. Run by a stand-in
  agent from the `plan-auditor` definition, independent of the author.
  **Findings applied in place on 2026-12-05:**
  - **B-1 (blocking) — the keyboard could land on a hidden pane**
    (Tab with one panel; the single-panel swap; the start). Applied:
    one rule, **the active pane is always a shown pane**, written in
    `plan.md` §H-3 with every path that can hide or switch a pane on
    today's `main` — the constructor's start (`:234-235`), Tab and
    Shift+Tab (`switchPane` `:844-848` through the filter's
    forwarding `:1088-1094`), the pane's own `activated` signal
    (cannot land on a hidden pane — no events reach it), the
    single-panel swap (`:439-442` + the flip), the Second pane
    command's hide half, and everything else (orientation flip,
    workspace apply, transfer, refresh: no path) — the rule applied
    to each. §C-2 makes **both** constructor lines choose the shown
    pane; §C-6 makes the incoming pane the active one with the
    keyboard; §C-7 settles Tab with one panel as a no-op with the
    reason; `spec.md` REQ-PANELS-006 carries the requirement wording.
    Tests: `tabWithOnePanelShownStaysWhereItIs` (new AC-009);
    AC-007's second test and AC-004's first test now assert the
    active pane and the focus widget.
  - **M-1 (major) — the divider bookkeeping through combined
    sequences.** Applied: `plan.md` §C-3/§C-4 pinned — each
    orientation keeps its own position; a capture (both
    `splitterMoved` and the per-flip capture) happens **only while
    both panes are shown** (a flip with a pane hidden keeps it hidden
    and captures nothing); the show-half restores **the current
    orientation's member**, not the blob remembered from the hide;
    `spec.md` REQ-PANELS-002 and REQ-PANELS-005 carry the requirement
    wording. Test: `hideFlipShowFlipBackKeepsBothDividers` (the third
    test of AC-005).
  - **m-1 (minor) — the Totals decomposition.** Re-measured, rule
    stated; **partly rebutted**: the draft's "(50 test slots + 2)"
    story was right — the binaries print and count a
    `cleanupTestCase()` that no class declares (checked:
    `git log -S cleanupTestCase` over both files is empty; both
    `PASS` lines visible in the runs) — while the audit's own
    replacement, "51 + 1, no cleanupTestCase", was wrong. The rule is
    now stated once and the counts re-measured on today's `main`:
    mainwindow `Totals: 58` (56 test functions + `initTestCase` + the
    framework's `cleanupTestCase`; 58 declared slots include the
    never-counted `init()`), panewidget `Totals: 66` (64 + 2; 65
    declared), suite 18 (`plan.md` §E, `research.md` §6,
    `acceptance.md` head).
  - **m-2 (minor) — the wrong `theThemeChoiceIsRemembered` citation.**
    Applied: re-pinned on today's `main` at
    `tests/mainwindow.cpp:628-654` (`research.md` §6, `plan.md` §E);
    the audit's own `:614-640` was the old base's position and has
    moved too.
  - **m-3 (minor) — the total restore order.** Applied: `plan.md`
    §H-2 restated as four pairwise constraints (the probe-decided
    orientation/divider adjacency; hide and shown-pane choice before
    the focus/active lines serve; nobody else's lines moved; the last
    merger owns only their lines); the merged code's
    columns-after-divider-restore order is recorded in
    `research.md` §8 and `progress.md` above.
  - **m-4 (minor) — small states unstated.** Applied: the
    drag-and-drop rule (a hidden pane has no area; drops land on the
    shown pane — `plan.md` §H-10, `acceptance.md` §D.1); the stacked
    minimum height and the small-window meeting a stored divider
    (`plan.md` §H-11; the sixth M0 probe, `research.md` §10.6); the
    `F6` move twin and the same-folder notice pinned as assertions in
    AC-003's test (the `told` list of the scripted dialogs).
  - **m-5 (minor) — `SPEC-PREVIEW-001` referenced with no folder.**
    Awareness only, as the audit judged: the roadmap-proposed consumer
    is marked as such (`spec.md` §A via `research.md`'s brief
    paragraph); nothing else changed, no reference removed.
  - **Applied from the report's drift section** (drift, not defect):
    every citation re-pinned to `main` `6717231`; THUMB-001's lines
    marked as read on `WT-thumb-images` and corrected to **two**
    `Actions` members and **two View-menu entries**; §0's merge states
    rewritten (TABS-001 `efb7a99` and COLS-001 merged; THUMB-001 the
    one gate); `depends_on` kept as the audit recommended, with
    TABS-001 and COLS-001 as the discharged record.
  - Counts after the revision: **7 requirements, 9 acceptance
    criteria, 15 tests** (M1 3 + M2 7 + M3 5), all inside Tier M's
    16/16 ceilings; expected `Totals: 73` = 58 + 15, re-measured at
    M0. Five `[NEEDS CLARIFICATION]` markers stand unchanged
    (`plan.md` §B-1..§B-5) for the owner.
  - **Iteration 2 has not been run.** No verdict is claimed for this
    revision; the confirming re-audit is the orchestrator's step.
- plan_complete_at: 2026-12-05T00:00:00Z
- plan_status: audit-ready

## Citations (2026-12-12)

The `file:line` citations of these six files were last read on
2026-12-05, against the `main` of that day. `main` moved afterwards:
`SPEC-THUMB-001` and `SPEC-UNDO-001` were merged on 2026-12-05 in the
evening, and FLAT-001, ARCH-001, ARCH-002, SEARCH-001, PREVIEW-001,
DND-001, COMPARE-001 and RENAME-001 on 2026-12-06. A mechanical check on
2026-12-12 confirmed that citations in the files those SPECs touched
have moved, and that the "before" test totals named here are outdated
(`test_mainwindow` passes 83 on 2026-12-12, `test_shell` 5). They were
not re-pinned: most are short `:NNN` forms whose file a tool cannot
attribute for certain, and a half re-pin reads as verified. **M0 of
`plan.md` re-reads every citation and re-measures every total on the
run's `main` before the first edit**; nothing in these documents is to
be taken as current line numbers until then.

## Plan audit, iteration 2 (2026-12-12)

- Verdict: **PASS, delta-scoped** — by the orchestrator, solo, not by an
  independent auditor. No score is assigned.
- What was checked: every finding of iteration 1, by id, against the
  revised documents — each is applied where the finding asked, and the
  requirement and acceptance counts agree between `spec.md`,
  `acceptance.md` and `spec-compact.md`.
- What was not checked again: the plan as a whole against the code, the
  `file:line` citations and the test totals (re-read at M0), and the
  owner's decisions behind the `[NEEDS CLARIFICATION]` markers, which
  stay open until the owner answers them.

## §E.2 Run-phase Evidence

_<pending run-phase>_

## §E.3 Run-phase Audit-Ready Signal

_<pending run-phase>_

## §E.4 Sync-phase Audit-Ready Signal

_<pending sync-phase>_
