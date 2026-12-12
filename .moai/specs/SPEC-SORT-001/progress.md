# SPEC-SORT-001 — Progress

## Plan-phase record

- **Picked from the roadmap** on 2026-12-05: stage C's SORT-001; the
  "In progress" row exists (added before this session started; it
  names this background-agent session). The SPEC ID is the proposed
  one; nothing to add to the roadmap's "Crossing out" section.
- **Tier:** M — re-estimated from the roadmap's S with the table of
  `spec-workflow.md`: twelve files change (`plan.md` §M), about
  130-170 product and 220-260 test lines; S's bands (fewer than 5
  files, under 300 LOC) are exceeded by the file count alone (nine
  product sources plus three test programs), M's are met. The ceilings
  are not strained: 6 requirements and 6 acceptance criteria against
  M's 16/16 (`plan.md` §P). No owner round-trip was available; nothing
  had to be cut to fit — the same re-judgement `SPEC-PALETTE-001`
  made, the opposite of `SPEC-COLS-001`, where the owner cut the brief
  to fit S.
- **Route:** A (main-direct, late-branch). Nothing created at plan
  time; the run pushes to `main` after `SPEC-THUMB-001` **and**
  `SPEC-COLS-001` merge (`depends_on` — the first rewrites
  `FileView`'s paint and resize regions and adds View-menu actions,
  the second edits `lessThan`, `Settings`, `MainWindow` and both test
  programs this SPEC edits). The run gate's `depends_on` pre-flight
  will show both unfulfilled until then; the plan says the run waits
  (plan.md §O).
- **Mode:** tdd (RED -> GREEN -> REFACTOR, requirement by requirement),
  per `quality.yaml` `constitution.development_mode`.
- **Interview: replaced, not skipped.** This session cannot reach the
  owner, so the Rule 5 Socratic interview was replaced by the roadmap
  brief plus recommended defaults. Every default is marked in
  `plan.md` with `[NEEDS CLARIFICATION]` and carries its alternative:
  the scope of the choice — app-stored pair, per pane in session
  (§B); the menu shape — two iconless checkable View-menu entries
  (§D); the message wording and its silent states — "This folder is
  empty", silent while loading and on error (§E). The owner may
  overrule each at the plan review; the tests read keys and states by
  name, so the first two in particular cost little to change. (The
  audit revision added a fourth marker, §C's alphabetical order —
  locale collation by default, byte order the alternative; see the
  audit record below.)
- **Design route:** not triggered — no new screen or frontend
  deliverable beyond one painted line in an existing pane surface
  styled from the palette (plan.md §E).
- **Research:** one read-only pass over `FileProxyModel`, `FileModel`,
  `FileView`, `PaneWidget`, `Settings`, `MainWindow` (header and the
  actions/menus/refresh regions), `tests/filemodel.cpp`,
  `tests/fileview.cpp`, `tests/mainwindow.cpp`, `tests/panewidget.cpp`,
  `tests/helpers.h`, `CMakeLists.txt`, the resources icon list, and
  the two in-flight branches' diffs (`git diff main...WT-thumb-images`,
  `git diff main...WT-cols-columns`, and the worktree files where the
  work is uncommitted), written to `research.md`.
- **The tree moved while this phase ran.** `SPEC-OPS-002` was merged
  into `main` mid-session (`5316d24`; HEAD moved `dfaa6fe` ->
  `c38516d`). Everything under `src/panels` is identical across the
  move (diff-checked); the `MainWindow` and `tests/mainwindow.cpp`
  citations were (re-)read on the merged tree; the baselines were
  measured on binaries built from the merged tree. Recorded here
  because it is H-1 happening in miniature — and the reason the
  `test_mainwindow` baseline in this SPEC's documents is 52 where the
  sibling plans say 51.
- **Baseline** (measured 2026-12-05, offscreen, the existing
  `build/bin` binaries, built 15:29 from `main` at `c38516d`):
  `test_filemodel` `Totals: 13 passed` (11 slots); `test_mainwindow`
  `Totals: 52 passed` (50 slots, `-functions` confirms); `test_fileview`
  `Totals: 18 passed` (16 slots); `test_panewidget` `Totals: 48 passed`
  (46 slots). Suite: 18 programs (OPS-002's `operationswindow` is the
  18th; THUMB-001 will add a 19th). Expected after the run: +2 slots
  in each of the three touched programs -> 15 / 54 / 20, re-measured
  at M0. **Superseded by the revision's re-measurement below** (the
  COLS-001/TABS-001 merges moved the absolutes; the plan documents
  carry the re-measured figures).
- **Other SPECs in flight, and the coexistence answer**
  (`plan.md` §0, `research.md` §5) — written at the draft; the
  revision re-checked every claim against the merged tree (see the
  audit record below: COLS-001 and TABS-001 are merged, THUMB-001's
  branch has grown a `files/thumbnailEdge` Settings pair, and THUMB-001
  itself is about to merge):
  - `SPEC-THUMB-001` (running, `WT-thumb-images`, in `depends_on`):
    its branch touches `FileView` heavily, `PaneWidget`,
    `MainWindow` (two View-menu actions beside `a.folderSizes`),
    `CMakeLists.txt` — **not** `FileProxyModel`, **not** `Settings`
    (diff-checked). Its `GridProxyModel` "never sorts and never
    filters — the file proxy below decides both"; this SPEC adds no
    automatic re-sort, so THUMB's invariant (a late thumbnail never
    re-sorts) holds by construction; the message branch lands in
    THUMB's rewritten `paintEvent` after the merge.
  - `SPEC-COLS-001` (running, `WT-cols-columns`, in `depends_on`):
    its `lessThan` diff (+11: Created mirrors Modified, Extension
    case-insensitive, read this session) sits inside the column
    switch — the folder rule this SPEC gates stands above it and the
    collator tie-break below it; both of this SPEC's settings apply to
    the new columns unchanged. Its review-fix commit `c32ef92` did not
    touch `lessThan`. Whoever merges second re-reads the function.
  - `SPEC-TABS-001` (running, `WT-tab-menus`): `PaneWidget` tab code
    this SPEC does not edit; its tests share `tests/mainwindow.cpp`
    — slot-count drift only.
  - `SPEC-OPS-002`: merged mid-session; its slot is in the measured
    baselines. The committed draft plans (PALETTE, UNDO, DIRCMP,
    CLIPHIST, FLAT): no file overlap.
- **Phase 1 mode selection:** solo (serial), one implementer, M0-M3
  (`plan.md` §I). Recommended invocation: `/moai run SPEC-SORT-001
  --solo` from a `main` that carries THUMB-001 and COLS-001.
- **Naming:** `SPEC-SORT-001`, the roadmap's proposed ID; requirements
  `REQ-SORT-001..006` (the prefix is unused elsewhere); frontmatter
  carries `status: planned` as `SPEC-PALETTE-001`/`SPEC-UNDO-001` do,
  and `phase: "v0.3.1 target"`, the same unreleased target the sibling
  panel/window SPECs carry (a release label, not a stage name — the
  schema's prohibited-values rule).
- **Artifact set:** `spec.md`, `plan.md`, `acceptance.md`,
  `spec-compact.md`, `research.md`, `progress.md`. No `interview.md`
  (replaced, above), no `tasks.md` (written by the run), no `design.md`
  (Tier M carries three artifacts).
- **Where the brief and the code disagreed, the code won:** the brief's
  "empty-folder message" is not a message the app lacks entirely — the
  status line already says "Nothing here" (`PaneWidget.cpp:1520-1521`);
  the gap is a word **in the list**, so the SPEC scopes the message to
  the list area and leaves the status line untouched. The brief's
  "natural sort or alphabetical" is a switch on a behaviour that
  already exists as the only one — natural is today's order
  (`FileProxyModel.cpp:8-9`), so the SPEC words REQ-SORT-001 around
  flipping the collator's numeric mode, and the default is today.
  "Folders first or mixed in" meets the descending-sort flip the
  current rule already implements (`:119-121`) — mixed must turn with
  the direction alike, which REQ-SORT-002 says. And the comparable
  settings are not all remembered (hidden files' writer is missing,
  folder sizes are not stored at all — `research.md` §2): the SPEC
  says so and follows the folder tree, the one fully-wired precedent,
  instead of claiming a uniform state that does not exist.
- **Qt facts taken from documentation or memory, to confirm at M0**
  (`research.md` §6): that a `QCollator` mode flip at runtime is
  honored by the next `compare` (fallback: rebuild the collator per
  mode, chosen in advance); that a source reset re-applies the proxy's
  standing sort with `dynamicSortFilter(false)` (fallback: the pane's
  restore also re-issues `sort()` after the first listing,
  `plan.md` §K H-3). The explicit-`sort()` half is not one of these —
  it is proven by the passing `sortsBySizeAndDate`
  (`tests/filemodel.cpp:201-245`).
- **Plan audit: run once, as a stand-in.** The first draft of this file
  said "not run" — true when written (no auditor was available then;
  the self-review pass below stood in). The stand-in audit ran later
  the same day; the record is below.
- **Self-review pass, 2026-12-05** (checklist items and what was
  found):
  - All requirements in GEARS form, testable, no "should", no
    residual IF/THEN — checked; REQ-SORT-002's descending clause was
    tightened once during writing so "mixed" and "folders first" name
    the direction behaviour separately.
  - Out of Scope present with `### Out of Scope — <topic>` H3
    sub-headings and `-` bullets (spec.md §F, four topics) — present
    from the start, pattern taken from the COLS-001/PALETTE drafts.
  - `[NEEDS CLARIFICATION]` markers only in `plan.md` (the skill
    forbids them in `spec.md`/`acceptance.md`) — three markers, §B,
    §D, §E, each with recommendation and alternative; none inside
    requirement texts, which stay decisive.
  - Every acceptance criterion observable and mapped to a named test
    slot in a named program; traceability complete, no unbacked
    criterion (acceptance.md §D.3); severity table present.
  - Citations re-checked against the read sources while writing; four
    corrections made during the pass: the `PaneWidget.cpp` restore
    site was first written as the member-init group (`:174-180`) and
    corrected to the constructor body after `buildUi()` (the setters
    need the proxy fully built and re-sort harmlessly either way, but
    the folder-tree init at `:179` is the member, not the body), the
    `setFoldersFirst` sketch in plan.md §C was cleaned, REQ-SORT-003's
    opening was put into the state-driven form ("While the window is
    open…") instead of a vague "when the user works with the window",
    and a stray "should" in spec.md §B prose plus a stale
    `tests/mainwindow.cpp` slot-range citation (`:172-233` — pre-merge
    numbering) were fixed to `:171-235`.
  - Test counts: the Totals arithmetic (11 slots + 2 framework
    functions = 13 measured; +2 slots -> 15; 50 slots + 2 = 52
    measured; +2 -> 54; 16 + 2 = 18 measured; +2 -> 20) matches the
    OPS-001 correction the house records (QtTest's Totals counts the
    slots plus `initTestCase` and `cleanupTestCase`); the
    `test_mainwindow` 52-vs-51 discrepancy against the sibling plans
    is explained in acceptance.md's head and in the plan-phase record
    above (OPS-002's merged slot).
  - `depends_on: [SPEC-THUMB-001, SPEC-COLS-001]` — both really
    overlap (files checked on their diffs, not assumed); TABS-001 and
    OPS-002 deliberately not listed (no overlapping file edits; OPS-002
    is merged anyway).
  - No worktree, no branch, no state-changing git command used in this
    phase; only `.moai/specs/SPEC-SORT-001/` was written (six files).
- **Plan audit, iteration 1** (`.moai/reports/plan-audit/`\
  `SPEC-SORT-001-review-1.md`, run 2026-12-05 against the plan as
  written on `main` at `c38516d`, the code verified at that tree via
  `git show`): **FAIL**, 0.94 against the 0.80 a Tier M SPEC needs —
  the score clears the threshold, but one BLOCKING finding carries the
  verdict. Counts: 1 BLOCKING (B-1), 1 MAJOR (M-1), 5 MINOR
  (m-1 … m-5), plus drift recorded without defect weight (COLS-001 and
  TABS-001 merged since the plan's read; THUMB-001's branch grew a
  `files/thumbnailEdge` Settings pair; the baselines moved). Run by a
  stand-in agent from the `plan-auditor` definition (the catalog's own
  agent type is not available in this session), so it is independent of
  the author but not the catalog's own auditor. **Findings applied in
  place on 2026-12-05:**
  - **B-1 (blocking) — AC-004 silently encoded the §B marker's
    rejected alternative.** Applied: AC-004 (acceptance.md §D), its
    plan.md §H row and its §D.1 edge now test the recommended design —
    after a choice is stored, **both panes** of a fresh window start
    with it (the stored pair is the app's); the key-absence half stays
    as the both-defaults start state in both panes. REQ-SORT-004
    already said "every pane"; no requirement changed meaning.
  - **M-1 (major) — the `sortsBySizeAndDate` citations were wrong
    (`:201-245` in five places).** Applied: every citation re-pinned
    to `tests/filemodel.cpp:45` (declaration) and `:358-402`
    (definition) with the descending flip at `:380-381`, in spec.md
    §B, plan.md §C and §H, research.md §1 and §4, acceptance.md §D.4.
    (The auditor's own suggested numbers `:358-397`/`:371-374` were
    approximate; the body ends at `:402` and the flip sits at
    `:380-381` on the tree the revision read — both opened and
    confirmed.) The M-1 lesson is generalized: every file:line citation
    in all six documents was re-pinned on the merged tree during this
    revision, not only this test's.
  - **m-1 (minor) — "alphabetical" was undefined and the words and the
    mechanism disagreed on accented names.** Applied: plan.md §C now
    defines alphabetical as the same collator with numeric mode off —
    the locale's dictionary order, what the rest of the app and the
    platform draw — and carries the new marker
    `[NEEDS CLARIFICATION: alphabetical order]` with byte order (plain
    code points) as the alternative; REQ-SORT-001's wording rewritten
    to the locale order (`Éclair` with the `E` names, not last);
    AC-001 and the M0 probe #3's printed set gain the accented name.
  - **m-2 (minor) — the lead said "eleven files (§N…)".** Applied:
    "twelve files change (§M — nine product sources plus three test
    programs…)", agreeing with §M, §P and this file.
  - **m-3 (minor) — REQ-SORT-002's "the direction turning them alike"
    is false where a date is missing.** Applied: the requirement now
    carries the exception ("an entry whose date for the sorted column
    is missing … standing first in either direction, as it does
    today"); plan.md §C documents the inherited branch
    (`FileProxyModel.cpp:135-137`, and Created's `:142-144`);
    AC-002 gains the dateless arrangement (a broken symlink through
    the real listing; `QSKIP` where the platform insists on a date)
    and its §D.1 edge says so.
  - **m-4 (minor) — tie determinism was undocumented.** Applied:
    plan.md §C states what breaks no tie — collator-equal rows
    (`ABC`/`abc`; `01`/`1` under numeric mode) keep the listing's
    order, the worker pre-sort's, itself deterministic, kept stable by
    the proxy's stable sort — and AC-001 pins it with the `ABC`/`abc`
    pair across re-sorts.
  - **m-5 (minor) — `emptyMessageFor` had no "no folder ever listed"
    input.** Applied: plan.md §E names the state (before the first
    `setPath` the triple is the message's), and why it cannot paint
    (the pane's list is never shown before a folder is handed over,
    and `load()` sets `m_loading` synchronously, `FileModel.cpp:112-113`).
  - Drift folded in: every citation re-pinned to the `main` carrying
    the merged COLS-001 and TABS-001; §0 rewritten (COLS-001 merged —
    kept in `depends_on` as what the plan builds on `main`; TABS-001
    merged; THUMB-001's Settings claim corrected); baselines
    re-measured offscreen: `test_filemodel` 13 (11 slots),
    `test_mainwindow` 58 (56 slots), `test_fileview` 25 (23 slots),
    `test_panewidget` 66 (64 slots), 18 programs; expected after the
    run 15 / 60 / 27.
- **Plan audit, iteration 2: not run.** No verdict is claimed for this
  revision; the confirming re-audit (delta-scoped to the findings
  above, per the auditor's retry contract) is the next step.
- plan_complete_at: 2026-12-05T00:00:00Z
- plan_status: audit-ready

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set (Tier M): spec.md, plan.md, acceptance.md, plus
  spec-compact.md, research.md, progress.md.
- SPEC ID check (Bash): `SPEC-SORT-001` -> `PASS` (regex
  `^SPEC-[A-Z][A-Z0-9]+-[0-9]{3}$` run verbatim on 2026-12-05;
  directory `.moai/specs/SPEC-SORT-001/`, unique in `.moai/specs/`).
- Frontmatter: 12 canonical fields in schema order, plus `tier: M` and
  `depends_on: [SPEC-THUMB-001, SPEC-COLS-001]`; `phase` names the
  release target ("v0.3.1 target", the sibling panel SPECs' label);
  `status: planned` as the two other not-yet-run SPECs carry.
- Requirements: 6 (REQ-SORT-001..006); ceiling 16 for Tier M.
- Acceptance criteria: 6 (AC-001..006, Given-When-Then in
  acceptance.md §D); ceiling 16.
- `[NEEDS CLARIFICATION]` markers: 4, all in `plan.md` (§B scope of
  the choice, §C alphabetical order — added by the audit revision,
  §D menu shape, §E message wording and silent states),
  each with a recommendation and an alternative; the interview they
  stand in for was replaced by the roadmap brief (recorded above).
- Plan audit: **iteration 1 FAIL, 0.94** (stand-in auditor; see the
  record above). Findings applied in place on 2026-12-05; iteration 2
  has not been run and no verdict is claimed for the revision.
- plan_status: audit-ready (audit iteration 1 findings applied;
  awaiting the confirming iteration 2).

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
