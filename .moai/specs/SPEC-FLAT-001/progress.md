# SPEC-FLAT-001 — Progress

## Plan-phase record

- **Tier:** L, this plan's honest estimate against the roadmap's M
  (20 files touched, ~1,000 lines, a new threaded model class, and the
  seam four later SPECs wait on — `plan.md` §Q); ceilings 25 REQ /
  25 AC, the SPEC carries 15 / 15. **Route:** B (PR route;
  late-branch, nothing created at plan time). **Mode:** tdd
  (RED -> GREEN -> REFACTOR, test by test; `quality.yaml`
  `constitution.development_mode`).
- **Origin:** the roadmap's Stage F item FLAT-001 ("Flat view and find
  big files"). The row in the roadmap's "In progress" table was added
  by the orchestrator session before this agent ran; **this session
  did not modify the roadmap** (the task boundary). The real SPEC ID
  is the proposed one (`SPEC-FLAT-001`), so nothing goes into the
  roadmap's "Crossing out" section.
- **Interview: not possible in this harness.** The plan-phase
  discovery was replaced by the roadmap brief plus recommended
  defaults, each written into `plan.md` with the alternative beside
  it and listed here:
  - *Refresh while flat* (`plan.md` §D `[NEEDS CLARIFICATION]`):
    recommend that external changes to the folder's direct children
    re-run the walk (today's shape, debounced, stoppable);
    alternative: a static snapshot refreshed only by `Ctrl+R` and
    finished operations.
  - *The default big-file size* (`plan.md` §E
    `[NEEDS CLARIFICATION]`): recommend 100 MiB; alternative 10 MiB.
  - *The In-folder column's text* (`plan.md` §F
    `[NEEDS CLARIFICATION]` at the first draft): recommend the path
    relative to the folder shown, absolute in the tooltip;
    alternative: the absolute path in the cell, as SearchWindow shows
    it. **Resolved at the revision** (audit finding B-2): the
    requirement had already taken the recommended answer, so the
    marker is gone and the decision stands in REQ-FLAT-006 — the
    owner no longer decides this one.
  - *Defaults taken without a marker* (each a small, reversible
    reading of the brief): the key `Ctrl+B` (Total Commander's
    branch-view key; free in this app's bound set) for Flat view and
    no shortcut for Find big files; the cap figure 20,000 (the
    brief's own Ferry figure); the column title "In folder" (the
    SearchWindow wording); the modes not stored (REQ-FLAT-012, the
    house's per-session-switch pattern); hidden files always walked,
    visibility left to the standing show-hidden filter; the bundle
    rule = `QFileInfo::isBundle()` (the pane's own package rule).
- **Design route: not triggered** (no new screen; the deliverable is
  the pane's existing surface). **design.md: none, per the house
  style** — the Tier L artifact set names it, the repository's SPECs
  carry none; the deviation THUMB-001's orchestrator accepted is
  repeated here and stated in `plan.md` §Q.
- **Worktree / branch:** none created. Plan runs in the main
  checkout. The run waits for SPEC-THUMB-001 to merge (`depends_on`
  pre-flight: THUMB-001's status is `draft`, not `completed`, so the
  gate's wait/override/abort applies — the recommendation is *wait*,
  as COLS-001's plan already does); SPEC-COLS-001 is named in
  `depends_on` for the file overlap, not as a code dependency.
- **Working tree at plan time:** HEAD `46cf3fd`; modified: two
  `.moai/state/` telemetry files; untracked: `.moai/specs/SPEC-UNDO-001/`
  (another session's, left untouched), plan-audit reports. **Finding
  recorded:** the roadmap's Crossing out rows say COLS-001/TABS-001/
  OPS-002 were merged into `main` on 2026-12-05, but `main`'s history
  carries no implementation commits for them (`research.md` §0); the
  plan cites `main` as found and composes with THUMB/COLS at run time
  (`plan.md` §0, §L H-1).
- **Phase 4 mode selection — solo (`serial`) recommended**, milestones
  M0 -> M5 in order: they share `PaneWidget`, `FileView` and the new
  model, and M0's findings gate M4's mechanism. Recommended
  invocation: `/moai run SPEC-FLAT-001 --solo`.
- **Line numbers:** every citation in `research.md`/`plan.md` was read
  in the source of `main` at `46cf3fd` in this session; the branch
  diff of SPEC-THUMB-001 (`git diff main...WT-thumb-images`) was read
  for §7 of the research. Where the brief and the code disagreed, the
  code won: the pane's list is the custom `FileModel`, not
  `QFileSystemModel` (the roadmap premise); `FileSearch` has no
  bundle skip; `updateStatus`'s "N of M shown" quotes the folder's
  count; `FileModel::load` is private and non-virtual.
- **Probe:** the plan phase ran **no build and no new code**. What it
  did run (allowed by the task boundary) against the existing
  binaries of `build/bin` (built 2026-12-05 12:37, presumed current
  with `main`; not rebuilt): `QT_QPA_PLATFORM=offscreen` —
  `test_filemodel` 13, `test_fileview` 18, `test_panewidget` 48,
  `test_mainwindow` 51, `test_filesearch` 12, all `0 failed,
  0 skipped`; the full suite `RC_TEST_TRASH=1 ctest …` — `100% tests
  passed, 0 tests failed out of 17`. **Superseded at the revision**
  by the re-measurement on the rebuilt `9bdc7f4` binaries (see the
  Plan-audit record: filemodel 13, fileview 25, panewidget 66,
  mainwindow 58, filesearch 12; suite 18 programs) — those are the
  §I "before" figures; M0 re-measures on the run's tree.
- **The commit of these artifacts on `main`** (the plan-phase close of
  the SPEC-docs-on-main rule) is left to the orchestrator: this
  session runs under a no-state-changing-git boundary.

## Plan-phase checklist

- [x] House style read in full: `SPEC-COLS-001` (4 files) and
  `SPEC-THUMB-001` (6 files), plus the workflow SSOTs
  (`spec-workflow.md`, the frontmatter schema, `quality.yaml`,
  `harness.yaml`, `lsp.yaml`, `interview.yaml`).
- [x] Code read (not skimmed): `FileModel.{h,cpp}`,
  `FileProxyModel.{h,cpp}`, `FileView.{h,cpp}`, `PaneWidget.{h,cpp}`,
  `PathBar.h`, `src/tools/FileSearch.{h,cpp}`, `SearchWindow.{h,cpp}`,
  `src/tools/DuplicateFinder.cpp` and `Checksums.cpp` (heads),
  `src/ops/FileOps.h`, `src/ops/OperationRunner.h`,
  `src/app/MainWindow.{h,cpp}`, `src/app/Settings.{h,cpp}`,
  `CMakeLists.txt`, `resources/icons/`, and the SPEC-THUMB-001 branch
  diff.
- [x] Tests read: `tests/helpers.h`, the fixtures and slot lists of
  `tests/filemodel.cpp`, `tests/fileview.cpp`, `tests/panewidget.cpp`,
  `tests/mainwindow.cpp`, `tests/filesearch.cpp`; the baselines
  **measured** offscreen (see above).
- [x] SPEC ID check: `SPEC-FLAT-001` matches
  `^SPEC-[A-Z][A-Z0-9]+-[0-9]{3}$`; the folder
  `.moai/specs/SPEC-FLAT-001/` is unique in `.moai/specs/`.
- [x] Frontmatter: the 12 canonical fields in schema order, no
  snake_case aliases, `phase` a release label ("v0.3.1 target", the
  version the sibling SPECs carry, `CMakeLists.txt:10`),
  `tier: L`, `depends_on: [SPEC-THUMB-001, SPEC-COLS-001]`.
  **Deviation noted:** `status: planned` was mandated by this SPEC's
  task brief; the schema calls `planned` legacy-optional with no
  active-flow owner — recorded here instead of silently ignored.
- [x] `research.md` written: file:line evidence marked by how it was
  established, Qt facts marked and listed for M0, the tree's state and
  the roadmap contradiction recorded, what the four dependent SPECs
  would reuse, confidence and gaps.
- [x] `spec.md`: HISTORY, §A-§H, GEARS requirements,
  `### Out of Scope —` sub-headings with bullets.
- [x] `plan.md`: the central decision argued against the code with the
  closest alternative and the M0 spike, six decisions, the
  file-by-file table, milestones with test slots and expected totals,
  self-verification, hazards, MX plan, git environment, tier fit,
  exclusions; `[NEEDS CLARIFICATION]` markers with
  recommendations and alternatives (three at the first draft; two
  after the revision resolved the In-folder text — B-2).
- [x] `acceptance.md`: AC matrix, edge cases, severity, traceability
  (15 REQ, 15 AC, every REQ covered, every AC traced), indirect
  verification, quality gate, DoD.
- [x] `spec-compact.md`.
- [x] Phase 15 self-check: 15 requirements, 15 acceptance criteria,
  ceilings 25 / 25; no requirement without a criterion, no criterion
  without a requirement.
- [x] Nothing outside `.moai/specs/SPEC-FLAT-001/` was created or
  modified; no build, no new code, no state-changing git command; the
  only executions were the offscreen test binaries and `ctest`
  recorded above.
- [x] **Self-review pass against `spec-workflow.md`'s plan-phase
  checklist done** (2026-12-05); the findings found and fixed are
  listed below.
- [x] **Independent plan audit, iteration 1: RUN** (a stand-in for
  `plan-auditor`; **FAIL, 0.94**, 2 BLOCKING / 1 MAJOR / 5 MINOR —
  the record and the applied findings are in "Plan-audit record"
  above). Iteration 2 not run.

## Self-review findings (applied in place, 2026-12-05)

1. AC-010 and AC-013 first mapped "biggest first" to
   `test_flatmodel`; the ordering is the proxy's sort (plan §E), so
   the slot belongs to `test_panewidget` — `spec.md` §F,
   `spec-compact.md` and the milestone table of `plan.md` §I were
   aligned (the totals were already panewidget's).
2. `spec.md` §F's AC table carried AC-006's two tests on one row's
   Test cell only partially — aligned with `acceptance.md`.
3. The `test_flatmodel` expected total was restated as 8 (6 slots +
   fixtures, the filemodel shape) everywhere the figure appears.
4. `progress.md`'s status deviation note (this item) and the roadmap
   contradiction were moved from the plan body to where they belong
   (progress/research), keeping `plan.md` about the build.

## Plan-audit record

- **Plan audit, iteration 1** (`.moai/reports/plan-audit/`\
  `SPEC-FLAT-001-review-1.md`, against the draft's tree `main` at
  `46cf3fd`): **FAIL**, 0.94 against the 0.85 a Tier L SPEC needs.
  The score clears the threshold; the verdict is held by the blocking
  findings (the retry-loop contract: blocking findings are fixed
  before the verdict is revisited). Counts: **2 BLOCKING, 1 MAJOR,
  5 MINOR** (B-1, B-2, M-1, m-1..m-5). Run by an independent agent
  standing in for `plan-auditor` (that agent type is not available in
  this harness), so independent of the author but not the catalog's
  own auditor. The auditor confirmed the central decision (a second
  source model swapped in under the pane's existing proxy) — kept
  unchanged.
- **Findings applied in place on 2026-12-05:**
  - **B-1 (blocking)** — the In-folder column's give-way integration
    is now mode-aware: `plan.md` §0 names the chosen-columns
    integration point (`fileColumnIds()`, `m_chosenColumns`, the
    chooser menu's loop — Location joins none of them), §F makes
    `updateColumns` consider the column only while the pane is flat
    (a view flag, default false; the chain's tail, after Extension;
    `updateColumns` stays the hidden state's only writer, so a resize
    can never un-hide the empty column in a folder's list), §H adds
    the `buildHeaderMenu` skip row and a new `tests/fileview.cpp`
    slot `aFolderListNeverShowsTheLocationColumn` (AC-006's view
    half), and §I/§J/§K/`acceptance.md`/`spec-compact.md` carry the
    slot and its totals.
  - **B-2 (blocking)** — the relative-vs-absolute decision was
    already taken by REQ-FLAT-006; the `[NEEDS CLARIFICATION]` marker
    is deleted from `plan.md` §F and the section records the decision
    as the requirement's own (the cell shows the path relative to the
    folder shown, the tooltip the absolute folder; changing it means
    changing REQ-FLAT-006 and AC-006). Markers: 3 → 2.
  - **M-1 (major)** — the operations gate's mechanism corrected
    everywhere it was mis-attributed: `plan.md` §B and §C (the gate
    stays true because the swap never touches `m_model`, the pane's
    folder model; the flat model's `listedPath` feeds
    `FileProxyModel::folder()`, i.e. the drop target), §J M0's
    expectation (the gate still reads the folder model's
    `listedPath`), §O's `@MX:ANCHOR`/`@MX:WARN` texts, the note the
    four dependent SPECs inherit (`plan.md` §B, `research.md` §12)
    and `spec-compact.md`'s decision paragraph.
  - **m-1** — `plan.md` §D's exit: `endFlat` calls the folder's
    restore directly (`restoreSelection` + `syncTree` +
    `updateStatus`, the handler's own calls) because no
    `listingFinished` fires on exit.
  - **m-2** — the flat `listingFinished` connect is guarded with
    `showsFlat()` and `endFlat` clears the snapshot, so a walk's end
    arriving after the exit cannot mark the folder's list; AC-005a
    pins it.
  - **m-3** — `plan.md` §H's panewidget row says +11 slots (the M0
    spike included); the §I/§J arithmetic re-derived on the new
    baselines (below).
  - **m-4** — §F's false parenthetical ("empty locations … never
    occur in a list that shows the column") replaced: empty is the
    root-level file's cell and it sorts first (shallowest first in an
    ascending location sort).
  - **m-5** — accepted by the auditor (D7-5 SHOULD: BASKET-001,
    SEARCH-001, ARCH-002, SFTP-001 are roadmap briefs, referenced
    only as the seam's waiters); no edit.
- **Drift re-pinned at the revision** (recorded by the auditor as
  drift, not defects): SPEC-COLS-001 merged (`7e5cc5d`) and
  SPEC-TABS-001 (`efb7a99`) with it — every citation of
  `FileModel.{h,cpp}`, `FileProxyModel.cpp`, `FileView.{h,cpp}`,
  `PaneWidget.{h,cpp}`, `MainWindow.{h,cpp}`, `Settings.{h,cpp}`,
  `CMakeLists.txt` and the touched test programs re-read on `main` at
  `9bdc7f4` and corrected (plan §0 states what the SPEC builds on
  that is on `main`); THUMB-001's citations are marked as read on
  `WT-thumb-images` (15 commits ahead, in its sync phase; the run
  still waits for its merge); TABS-001's file overlap with this SPEC
  is named (`FileView.cpp`, `PaneWidget.{h,cpp}`, `MainWindow.{h,cpp}`,
  `Settings.{h,cpp}`, `tests/{fileview,panewidget,mainwindow}.cpp`,
  `CMakeLists.txt`); UNDO-001's branch is recorded as touching
  `PaneWidget`/`MainWindow`/`tests/panewidget.cpp` too (§L H-1).
- **Baselines re-measured** on the `9bdc7f4` binaries offscreen
  (`QT_QPA_PLATFORM=offscreen`, `0 failed, 0 skipped`): `test_filemodel`
  **13**, `test_filesearch` **12**, `test_fileview` **25**,
  `test_panewidget` **66**, `test_mainwindow` **58** (Qt `Totals`:
  slots + `initTestCase`/`cleanupTestCase` — slots 11 / 10 / 23 / 64 /
  56); the suite is **18 programs** before `flatmodel`. The plan's
  "before" absolutes were updated everywhere they appear
  (§I, `acceptance.md` §D.5, `spec-compact.md`); the deltas remain
  the claim and M0 still re-measures on the run's tree.
- **Iteration 2 has not been run**; no verdict is claimed for this
  revision. The confirming re-audit, when the orchestrator runs it,
  is scoped to this defect delta per the retry contract.

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set (Tier L, house variant without design.md): spec.md,
  plan.md, acceptance.md, research.md, spec-compact.md, progress.md.
- Requirements: 15 (REQ-FLAT-001..015); ceiling 25 for Tier L.
- Acceptance criteria: 15 (AC-001..015) plus 10 edge cases folded
  into their primaries (AC-002a, 003a, 005a, 006a, 008a, 009a, 010a,
  012a, 013a and AC-002's cap half); ceiling 25.
- `[NEEDS CLARIFICATION]` markers: **2** (refresh while flat, the
  default big-file size) — each with a
  recommendation and an alternative, listed above; the orchestrator
  resolves them with the owner before the Implementation Kickoff
  Approval. The third first-draft marker (the In-folder text) was
  resolved at the revision: REQ-FLAT-006's own answer stands.
- Independent plan audit: **iteration 1 run — FAIL, 0.94** (2
  BLOCKING / 1 MAJOR / 5 MINOR); revised in place on 2026-12-05,
  iteration 2 not run (see "Plan-audit record"). The plan-phase gates
  that ran beside it — the ID check, the
  frontmatter lint by hand, the traceability check, the ceiling
  check, the self-review — are recorded in this file.
- plan_complete_at: 2026-12-05T00:00:00Z
- plan_status: audit-ready (self-audited; no independent auditor ran
  in this harness)

## §E.2 Run-phase Evidence

_<pending run-phase>_

## §E.3 Run-phase Audit-Ready Signal

_<pending run-phase>_

## §E.4 Sync-phase Audit-Ready Signal

_<pending sync-phase>_
