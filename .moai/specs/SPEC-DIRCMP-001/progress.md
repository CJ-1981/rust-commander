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
  `test_panewidget` +1, `test_compare` 14 unchanged — re-measured at
  M0, deltas are the claim. **Superseded when plan audit 1 was
  applied (m-4):** OPS-002, TABS-001 and COLS-001 merged since; the
  re-measured figures are in the audit record below and in the
  documents' heads.
- **`SPEC-THUMB-001` in flight** (in its sync phase on
  `WT-thumb-images`, not merged): its diff was read for every file
  this SPEC touches. It adds the `FileView` path-selection APIs
  (`setMarkedPaths`, `setCurrentPath`, `scrollToPath`) and rewrites
  `PaneWidget::restoreSelection` onto them. **Corrected when plan
  audit 1 was applied (M-1):** it also touches `MainWindow.{h,cpp}`
  (+86/+6 lines — its Thumbnails/Tiles actions go inside the tools
  block this SPEC edits, its menu hunks add rows) and
  `Settings.{h,cpp}` (+10/+5); the first draft's "does not touch
  `MainWindow`, `Settings`" was false against the branch (read at tip
  `d672128` — the branch moved during the revision, having merged
  `main` `9bdc7f4` in), and it adds +7 `TestMainWindow` and +3
  `TestPaneWidget`
  slots plus a `tests/thumbnails.cpp` program. `src/tools/` alone is
  untouched. The overlap is real, so `depends_on: [SPEC-THUMB-001]`
  and the run waits for the merge (`plan.md` §0) — the same posture
  `SPEC-COLS-001` took toward it.
- **`SPEC-UNDO-001`** (in run on `WT-undo-history`, roadmap row;
  branch tip `7b64f6f`, moving): it modifies `src/ops/*`, the Edit-menu side
  of `MainWindow.cpp`, `PaneWidget`'s quick-ops regions and
  `MultiRenameWindow`. **Corrected when plan audit 1 was applied
  (M-3):** the first draft's "no file overlaps" was false —
  `PaneWidget.{h,cpp}` and `tests/panewidget.cpp` are a shared,
  co-edited surface with this SPEC (different regions and methods:
  this SPEC's `selectPaths` beside `selectAll()` and
  `restoreSelection` vs UNDO's `setFileClipboard`/`newFolder`/
  `renameCursor` hunks), and both touch `MainWindow.cpp` in different
  regions (this SPEC's tools block and File-menu row vs UNDO's Edit
  menu). Not a `depends_on` case — no compile dependency; the merges
  are sequenced one writer at a time by the roadmap, and M0 re-reads
  what has landed (`plan.md` §0). What a later `SYNC-001` reuses from
  this one (the roadmap makes DIRCMP-001 a dependency of SYNC-001):
  the whole `FolderCompare` engine (pairing and verdicts are a sync's
  first half), the recursion this SPEC deliberately leaves out, and
  the `selectPaths` seam to mark both panes.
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
- **The independent plan audit first said NOT run, then ran.** No
  auditor was spawned while the plan was written; a self-review
  against `spec-workflow.md`'s plan-phase checklist was done by the
  author (below). The orchestrator then ran **plan-audit iteration 1**
  as an independent agent; its record follows the self-review, and
  its findings were applied in place the same day.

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

### Plan audit, iteration 1 (applied in place on 2026-12-05)

Report `.moai/reports/plan-audit/SPEC-DIRCMP-001-review-1.md` (read at
HEAD `46d870e`, the audit's own tree): **FAIL**, **0.81** against the
0.80 a Tier M SPEC needs — Clarity 0.75, Completeness 0.75,
Testability 0.75, Traceability 1.0. The aggregate clears the
threshold; the FAIL is carried by one blocking and four major
findings. Run by an independent agent from the `plan-auditor`
definition (not the catalog's own agent type in this session).
**Findings applied in place on 2026-12-05; iteration 2 has not been
run, and no verdict is claimed for the revision.** Per finding:

- **B-1 (blocking) — the verdict rules were not total** for a file
  whose name the other side carries as a folder: the plan's mechanism
  (§B rule 2, §D's name-only pairing key) implied `BothFolders` for a
  kind-mismatched namesake, which nothing marks and F5 never copies.
  Applied: kind-mismatch rule 3 in `plan.md` §B; the §D pairing key
  restated as name **and kind**; a total rule table (every pairing,
  content compare on and off, plus symlinks, zero-length files,
  hidden entries, and the tolerance edge at 2000/2001 ms) in
  `spec.md` §B and `plan.md` §B; AC-002's fixture gains left file
  `kinds.txt` against right folder `kinds.txt`, asserted `OnlyLeft` +
  `OnlyRight`; REQ-DIRCMP-002 now reads "no namesake of its own
  kind" (a sharpening of the requirement's own "a file with a file, a
  folder with a folder", not a change of meaning).
- **M-1 (major) — THUMB-001's footprint was misdescribed** (the plan
  said it does not touch `MainWindow.{h,cpp}`/`Settings` and adds no
  mainwindow slots). Applied: `plan.md` §0 and `research.md` §8
  rewritten to the measured branch facts — the branch was read at tip
  `fb4283f` for the first pass and re-read at `d672128` (it merged
  `main` `9bdc7f4` in mid-revision, so the slot counts are measured
  against today's `main`): `MainWindow.cpp` +86, `MainWindow.h` +6,
  `Settings.cpp` +10, `Settings.h` +5; the Thumbnails/Tiles actions
  go **inside the tools block** this SPEC edits and the menu hunks
  move the File-menu region; **+7 `TestMainWindow` slots and +3
  `TestPaneWidget` slots** plus a new `tests/thumbnails.cpp` program;
  `src/tools/` alone untouched; the coexistence is "the run waits for
  the merge and M0 re-pins every `MainWindow` line".
  `depends_on: [SPEC-THUMB-001]` unchanged. `spec.md` §B's THUMB
  sentence corrected likewise.
- **M-2 (major) — the `transfer` citation was wrong in four
  documents** (`:735-751` / rule `:736` at the plan's tree; the
  function is at `:789` and the rule at `:791` there). Applied:
  re-pinned on today's `main` `9bdc7f4` — `MainWindow::transfer` at
  `:850`, the rule `PaneWidget *to = from == m_left ? m_right :
  m_left;` at `:852` — in `plan.md` §F, `spec.md` §B and §D,
  `research.md` §4.
- **M-3 (major) — the UNDO-001 non-overlap claim was false.**
  Applied: `research.md` §8 and this file state the shared surface —
  `PaneWidget.{h,cpp}` and `tests/panewidget.cpp` (UNDO's branch
  hunks: the public block, a private member, the
  `setFileClipboard`/`newFolder`/`renameCursor` regions, +114 test
  lines) with different regions and methods, plus different
  `MainWindow.cpp` regions (its Edit menu vs this SPEC's tools block
  and File-menu row); kept **out of `depends_on`** (no compile
  dependency — the audit's own reading), with the one-writer-at-a-time
  roadmap sequencing and an M0 re-read named in `plan.md` §0.
- **M-4 (major) — AC-002's link expectation was unsatisfiable** (a
  link cannot be both named `sub` and pair with the right side's
  `sub` while a real folder `sub` exists). Applied: the link is named
  `to-sub`; the assertion is what the rules actually give — reported
  once, folder-kind, `OnlyLeft`, nothing inside `sub` listed.
- **m-1 — AC-003's zone-offset clause was vacuous** (at comparison
  time both sides read back as local time, so no written fixture
  carries different zone offsets). Applied: reworded to "the same
  instant written twice"; the zone-offset fact stays where the plan
  probes it honestly (M0's written date pair, `plan.md` §B/§J).
- **m-2 — AC-005's window half had no deterministic mid-run
  observation** and §F's accessor list lacked the needed flag.
  Applied: `plan.md` §F adds `isComparing()`; AC-005's window half
  waits until `isComparing()` first reads true, then reads and
  presses Stop.
- **m-3 — citation slips beyond the self-review's two.** Applied and
  re-pinned on `9bdc7f4`: `namespace fs` is `DuplicateFinder.cpp:20`
  (not `:16`), `kChunkSize` `:27` and `kEntriesPerReport` `:28` (not
  `:20`/`:23`) in `plan.md`, `spec.md`, `research.md`;
  `MainWindow::selectGroup` re-pinned to `:741-777` (both the audit's
  `:680` reading and the plan's `:689` predate the TABS-001 merge);
  the mainwindow `Fixture` is `:95-154` with `settle()` at `:122-129`.
- **m-4 — the baselines and suite absolutes were stale.** Applied:
  re-measured on the `build/bin` binaries (built 17:20 at the
  COLS-001 merge, the code of `main` `9bdc7f4`; not built by this
  session): `test_compare` `14 passed`; `test_mainwindow` `58`;
  `test_panewidget` `66`; suite `100% passed, 0 failed out of 18` in
  46 s. Every absolute in the six files is now stated as **before +
  delta**, with THUMB-001's shifts (+7/+3 slots, one program) named
  where the base is quoted.
- **m-5 — AC-007's fixture did not pin equal sizes** for the two
  `newer.txt` (the claimed "newer" verdict needs equal sizes; else it
  is `SizeDiffers`). Applied: "the same size, contents differing at
  one byte" written into the fixture and §D.1.
- **m-6 — REQ-DIRCMP-005's "shall end soon" was unquantified.**
  Applied: the requirement now says the comparison ends **without
  reading past the chunk of file content it is in** (the folder walk
  stops between entries, a content read between chunks) — the form
  AC-005 can assert offscreen; the house's measured bound stays the
  run's option, not a new requirement.
- **m-7 — SYNC-001 is a forward reference with no SPEC folder.**
  Recorded (the audit's own disposition): the documents name it as
  future everywhere; awareness belongs to roadmap time. No document
  change.

Beyond the enumerated findings, the revision re-pinned every citation
of a file that moved on `main` between `46cf3fd` and `9bdc7f4`
(OPS-002, TABS-001, COLS-001 landed in between) and re-read it at
`9bdc7f4`: the tools block `MainWindow.cpp:348-373` (duplicates
`:355`, its `DuplicatesWindow::open` `:356`, checksums `:361`, compare
`:370`), the File menu `:607-610`, F5/F6 `:287`/`:292`,
`transfer` `:850-866`, `selectGroup` `:741-777`, the Edit-menu region
`:621-627` (UNDO's), the context-menu list `:550-555` and the pane
button row `:559-582`, `MainWindow.h:68` and `:86-89`,
`PaneWidget.h` `selectAll()` `:196` and members `:334-336`/`files()`
`:84`, `PaneWidget.cpp` `restoreSelection` `:1350-1412`,
`selectedPaths` `:469`, watcher `:230-235`, `FileProxyModel.cpp:82-87`,
`FileView.cpp:42-46`/`:159-161`/`:378-395`, `FileModel.h:15-26`/`:90`/
`:145`, `FileModel.cpp:175`, `CMakeLists.txt:89`/`:146`/`:149-150`/
`:156` (tools sources `:66-81`), `README.md:222`, `tests/mainwindow.cpp`
`Fixture` `:95-154`/`settle` `:122-129`/`click` `:134-140`/`storeIn`
`:258`/`init` `:261-265`/`f5Copies` `:332`/slots `:172-249`,
`tests/panewidget.cpp` `Fixture` `:84-144`/`select` `:127-133`/slots
`:408-`. Citations of files unchanged since `46cf3fd` (`src/tools/*`,
`tests/helpers.h`, `tests/compare.cpp`) were spot-checked on
`9bdc7f4` and stand as the audit found them.

The owner's two `[NEEDS CLARIFICATION]` markers (the shortcut key,
`plan.md` §F; hidden entries always compared, `research.md` §10-1)
remain for the owner's word at the plan review, as the audit's MP-7
note requires.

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
- Independent plan audit: **iteration 1 ran** after the self-review
  above — FAIL 0.81 (report in `.moai/reports/plan-audit/`), applied
  in place on 2026-12-05 (the record above); iteration 2 has not been
  run. The earlier note that no audit had run described the state
  before the orchestrator spawned it. The run's Phase 1 audit gate
  consults the review stream's final verdict before implementation.
- plan_complete_at: 2026-12-05T12:15:20Z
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
