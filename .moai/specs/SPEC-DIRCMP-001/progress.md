# SPEC-DIRCMP-001 — Progress

## Plan-phase record

- **Picked from the roadmap** on 2026-12-05: the Stage F item
  `DIRCMP-001` ("Compare folders"). The roadmap's "In progress" row
  for `SPEC-DIRCMP-001` was added and committed by the orchestrator
  session before this background agent started (`46cf3fd`); the SPEC
  ID is the proposed one, so nothing goes to the roadmap's "Crossing
  out" section.
- **Tier:** M — the roadmap's own sizing. Honest fit: twelve files
  (inside M's 5–15), eight requirements and eight criteria (well
  under 16/16), but roughly 1000–1200 total lines against the table's
  300–1000 guidance (`plan.md` §Q says so the way TABS-001's plan
  said its own count). Nothing in the brief could be cut without
  losing a goal; if the auditor reads the size table against the
  tests too, a tier-up to L is the honest answer, not a scope cut.
- **Route:** A (main-direct, late-branch). Nothing created at plan
  time.
- **Mode:** tdd (RED -> GREEN -> REFACTOR, test by test).
- **Interview: skipped — replaced.** This plan was written by a
  background agent that cannot ask the owner anything. Context-First
  Discovery's interview (Rule 5) could not run; in its place the
  roadmap brief answered the WHAT and this session recorded every
  open decision as a recommended default, each marked
  `[NEEDS CLARIFICATION]` in `plan.md` with its alternative, for the
  owner to overrule at the plan review:
  - **No shortcut key** for the new action (`plan.md` §F);
    alternative: a key beside Compare files' `Ctrl+Shift+C`.
  - **Hidden entries are always compared** — no include/exclude
    choice (`research.md` §10-1, `spec.md` §D); alternative: a
    checkbox.
  - **The date tolerance is fixed at 2 s, inclusive** (`plan.md` §B);
    alternative: a user setting (kept out of scope, `spec.md` §G).
  - **Equal bytes beat differing dates** when content compare is on
    (`plan.md` §B); alternative: dates decide and content only
    breaks ties.
  - **The checkbox starts off and is not remembered** (`spec.md` §G);
    alternative: remember it in `Settings` — that would put
    `Settings.{h,cpp}` into the file set.
  - **Marks change no focus and no active pane** (`plan.md` §G);
    alternative: activate the left pane after marking.
  - **The window is menu-only** — no tool-bar button, no context-menu
    entry (`spec.md` §G); alternative: a button in the panes' row.
- **Decisions of this plan** (owner may overrule; `plan.md` §B–§G):
  eight verdicts (`OnlyLeft`, `OnlyRight`, `Identical`, `NewerLeft`,
  `NewerRight`, `SizeDiffers`, `ContentDiffers`, `BothFolders`);
  pairing by a name hash keyed by the platform case rule; the byte
  loop in 1 MiB chunks with the stop check between chunks; the
  `DuplicatesWindow` worker pattern verbatim (shared atomic,
  `QtConcurrent::run`, queued reports, destructor waits); the engine
  split `FolderCompare` (no UI) + `FolderCompareWindow` (the window),
  after `DuplicateFinder`/`DuplicatesWindow`; the pane seam
  `PaneWidget::selectPaths` written on THUMB-001's path APIs; the
  window emits `applyRequested(left, right)` and `MainWindow` applies.
- **Research:** one read-only pass over `main` at `46cf3fd` written to
  `research.md`; every `file:line` in it and in `spec.md` §B and
  `plan.md` §H was read in this session. No code, test, CMake or
  README file was modified; no build was run. The only executions
  were the existing test binaries of `build/bin` (offscreen), for the
  baselines.
- **Baseline** (measured 2026-12-05, binaries built that day at 12:37
  matching this tree; not built by this session): `test_compare`
  `Totals: 14 passed, 0 failed`; `test_mainwindow` `Totals: 51
  passed, 0 failed`; `test_panewidget` `Totals: 48 passed, 0 failed`;
  `ctest --test-dir build --timeout 120` offscreen → `100% tests
  passed, 0 tests failed out of 17` in 23.4 s. Expected after the
  run: `test_foldercompare` new 11, `test_mainwindow` +4, 
  `test_panewidget` +1, `test_compare` 14 unchanged, suite 18/18 —
  re-measured at M0, deltas are the claim.
- **`SPEC-THUMB-001` in flight** (running on `WT-thumb-images`, not
  merged): its diff was read for every file this SPEC touches. It
  adds the `FileView` path-selection APIs (`setMarkedPaths`,
  `setCurrentPath`, `scrollToPath`) and rewrites
  `PaneWidget::restoreSelection` onto them; it does **not** touch
  `MainWindow`, `Settings` or `src/tools`. The overlap is real, so
  `depends_on: [SPEC-THUMB-001]` and the run waits for the merge
  (`plan.md` §0) — the same posture `SPEC-COLS-001` took toward it.
- **`SPEC-UNDO-001` read to stay apart**: it plans `src/ops/*`, the
  Edit menu of `MainWindow.cpp`, `PaneWidget`'s quick ops and
  `MultiRenameWindow` — no file and no region of `MainWindow.cpp`
  overlaps this SPEC's tools block and File-menu row. What a later
  `SYNC-001` reuses from this one (the roadmap makes DIRCMP-001 a
  dependency of SYNC-001): the whole `FolderCompare` engine (pairing
  and verdicts are a sync's first half), the recursion this SPEC
  deliberately leaves out, and the `selectPaths` seam to mark both
  panes.
- **Design route: not triggered.** A tool window in the existing
  Tools style (`CompareWindow`, `DuplicatesWindow` shapes), no new
  screen or layout surface; the same reading every tools SPEC here
  took.
- **Phase 4 mode selection — solo (`serial`).** One implementer, M0
  to M4 (`plan.md` §J). Recommended invocation:
  `/moai run SPEC-DIRCMP-001 --solo`, from a `main` that carries
  `SPEC-THUMB-001`.
- **Naming:** `SPEC-DIRCMP-001`, the roadmap's proposed ID.
  Requirements `REQ-DIRCMP-001..008` (the `REQ-DIRCMP-` prefix is
  unused elsewhere), criteria AC-001..008.
- **Artifact set:** `spec.md` (0.1.0), `plan.md`, `acceptance.md`,
  `spec-compact.md`, `research.md`, `progress.md`. No `interview.md`
  (skipped, replaced as above), no `design.md` (Tier M), no
  `tasks.md` (written by the run).
- **`[NEEDS CLARIFICATION]` markers:** two, in the two places the
  convention allows — `plan.md` §F (the shortcut key) and
  `research.md` §10-1 (hidden entries compared, no choice); the
  requirements layer carries none (an earlier draft had one in
  `spec.md`; removed in the self-review). The other defaults are
  recorded as decisions with alternatives in the list above and in
  `research.md` §10 / `plan.md` §B. None blocks writing the code;
  all are settled by the owner's word at the plan review, not by a
  probe.
- **Harness in this session:** the MoAI agent types (`manager-spec`,
  `plan-auditor`) are not available to this session; a background
  agent of the orchestrator session wrote the documents itself from
  one read-only research pass, standing in for `manager-spec` per the
  session's ground rules.
- **The independent plan audit was NOT run.** No
  `plan-auditor` agent (and no `general-purpose` stand-in) was
  spawned for this SPEC in this phase; the run's Phase 1 Plan Audit
  Gate executes the audit before any implementation, and the
  orchestrator may also run the audit brief as its own pass before
  the plan review. **A self-review against `spec-workflow.md`'s
  plan-phase checklist was done by the author instead** (below) —
  author-run, so it does not count as an independent audit.

### Self-review pass (author-run, 2026-12-05)

Checklist from `spec-workflow.md` (plan phase + the skill's
verification list), and what it found and fixed:

1. *Frontmatter: 12 canonical fields, `tier`, `depends_on`, no
   snake_case, `phase` a release target* — written so (`planned` as
   `SPEC-UNDO-001` carries; `phase: "v0.5.0 target"` as the newest
   planned sibling carries, so both unreleased SPECs aim at one
   target; the project's current version is 0.3.1 at
   `CMakeLists.txt:10`, whose "v0.3.1 target" label the merged
   siblings took).
2. *Every requirement in GEARS form, no IF/THEN, no "should"* —
   verified as written: eight requirements, each clause under
   `When` / `While` / `Where` or plain Ubiquitous `shall` (grep found
   no IF/THEN and no "should" in any artifact).
3. *Out of Scope has `###` sub-headings with `-` bullets* — four of
   them (`spec.md` §G).
4. *Acceptance criteria observable, traceable both ways* — the
   §D.3 matrix is complete; one fix applied: AC-007's mark sets
   originally ignored the Fixture's one-side entries and were
   rewritten to the exact expected marks, with the Replace answer
   made explicit.
5. *Test counts consistent everywhere* — one fix applied: the slot
   table sums to **fourteen** tests; "twelve" in `spec.md` §C and
   `plan.md` §I was rewritten to fourteen (the first draft counted
   the foldercompare program as eight slots).
6. *Every code citation re-read* — done during research, and re-pinned
   in the self-review: two slips found and fixed (F5/F6 are made at
   `MainWindow.cpp:240-246`, not the range first cited; the README's
   Qt 6.10.3 line is `:218`, not `:217`). The run re-reads all of
   them again at M0 (THUMB-001 lands first, H-1).
7. *Qt facts marked as such* — `msecsTo` across zones is marked a Qt
   fact in `research.md` §10-2 and gated behind M0 in `plan.md` §B
   and §L H-2; nothing builds on it before the probe.
8. *Ceilings respected* — 8 REQ / 8 AC against M's 16/16.
9. *Depends_on pre-flight would currently BLOCK* — `depends_on:
   [SPEC-THUMB-001]` is `in-progress`, not `completed`; per the
   Phase 1 contract the run either waits, or the owner overrides
   with `--ignore-deps` and a logged rationale. The plan's §0
   already says the run waits; this line exists so nobody is
   surprised by the gate.

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set (Tier M): spec.md, plan.md, acceptance.md,
  spec-compact.md, research.md, progress.md.
- SPEC ID check: `SPEC-DIRCMP-001` matches `^SPEC-[A-Z][A-Z0-9]+-[0-9]{3}$`;
  directory `.moai/specs/SPEC-DIRCMP-001/`, unique in `.moai/specs/`.
- Frontmatter: the 12 canonical fields in schema order, `tier: M`,
  `depends_on: [SPEC-THUMB-001]`, `phase: "v0.5.0 target"` (a release
  target, not a stage), `status: planned` (as the current unplanned
  sibling SPEC-UNDO-001 carries).
- Requirements: 8 (REQ-DIRCMP-001..008); ceiling 16 for Tier M.
- Acceptance criteria: 8 (AC-001..008) over 14 tests; ceiling 16.
- `[NEEDS CLARIFICATION]` markers: 2, in the allowed places only —
  `plan.md` §F (the shortcut key) and `research.md` §10-1 (hidden
  entries); none in `spec.md`; recommendations recorded, plus six
  further defaults listed above for the owner to overrule.
- Independent plan audit: **not run** (no auditor agent available in
  this session); the self-review above is the author's own pass and
  does not replace the gate. The run's Phase 1 audit executes before
  implementation.
- plan_complete_at: 2026-12-05T12:15:20Z
- plan_status: audit-ready

## §E.2 Run-phase Evidence

_<pending run-phase>_

## §E.3 Run-phase Audit-Ready Signal

_<pending run-phase>_

## §E.4 Sync-phase Audit-Ready Signal

_<pending sync-phase>_
