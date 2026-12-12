# SPEC-CLIPHIST-001 — Progress

## Plan-phase record

- **Tier:** L after audit iteration 1 (the draft said M; plan.md §Q
  counts ~1,070 lines and the table's L band is "> 1000 LOC" — the
  draft had placed an out-of-band number inside the 300-1,000 band).
  Tier L ceilings: 25 requirements (14 written), 25 acceptance
  criteria (16 written); plan-auditor pass threshold 0.85.
  **Route:** A (main-direct, late-branch).
  **Mode:** tdd (RED -> GREEN -> REFACTOR). Harness expected:
  `standard`.
- **Design:** skipped (no design.md; the look of the history window
  is specified by measurements in `acceptance.md` and checked in
  review). The Tier L artifact set in `spec-workflow.md` names
  design.md; the repository's house style (`SPEC-VIEW-001`,
  `SPEC-CLIP-001`, and `SPEC-THUMB-001`'s progress.md, which records
  the same deviation and that the orchestrator accepted it) carries
  none. **Recorded as a deviation for the orchestrator to accept at
  the run gate** — this revision cannot accept it on the owner's
  behalf.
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
  `build/bin` built from `main` at `9bdc7f4`, after OPS-002, TABS-001
  and COLS-001 had merged): `test_mainwindow` 58/0/0,
  `test_clipboard` 4/0/0, `test_panewidget` 66/0/0; full suite
  `100% tests passed, 0 tests failed out of 18` (58.2 s). These
  supersede the draft's 51 / 4 / 48 / out-of-17, which were measured
  at `46cf3fd` before those merges. Every total in plan.md §I, §K and
  the Definition of Done is the M0 re-measured baseline plus this
  SPEC's slots — never today's printed number. See `research.md` §6.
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
  (`depends_on: [SPEC-THUMB-001]`). The overlap, corrected after the
  audit's B-2 from the branch diff: `CMakeLists.txt`,
  `resources/resources.qrc`, and — besides the draft's `PaneWidget`
  (different regions), which the draft already knew — also
  `MainWindow.{h,cpp}`, `Settings.{h,cpp}` and
  `tests/mainwindow.cpp`, all touched by THUMB in regions this SPEC
  does not reach (plan.md §0 has the file-by-file statement).
  `SPEC-UNDO-001` also grows the Edit menu; no build-order
  dependency, the second run re-reads `createMenus()` at its M0
  (plan.md §0).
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
- **Plan audit, iteration 1** (`.moai/reports/plan-audit/`\
  `SPEC-CLIPHIST-001-review-1.md`, against the pinned `46cf3fd`):
  **FAIL**, 0.85 against the 0.80 the draft's Tier M carried — two
  BLOCKING, three MAJOR, five MINOR findings; the score cleared the
  mark, the blocking findings carried the verdict. The auditor
  confirmed the platform facts the SPEC rests on (polling needed on
  macOS, signals on Windows; secret marks reachable on both platforms,
  the macOS mapping still gated to the M0 probe; the source
  application not identifiable in Qt) and found no privacy path by
  which kept-out content reaches the store. Findings applied in place
  on 2026-12-05:
  - **B-1 — spec.md §F recorded all 16 criteria as "pass" while
    nothing had run.** Applied: every cell reads `planned`, and §F
    says the column records what is planned, not what has run.
  - **B-2 — plan.md §0 denied THUMB-001 touches `MainWindow`,
    `Settings` or `tests/mainwindow.cpp`; the branch does.** Applied:
    §0 rewritten from the branch diff, file by file, with the
    coexistence regions; THUMB-001 stays in `depends_on`; H-1
    extended; the overlap note of this file corrected.
  - **M-1 — the DoD baked the pinned totals (51/48/out-of-17).**
    Applied: re-measured on the merged tree — `test_mainwindow` 58,
    `test_panewidget` 66, `test_clipboard` 4, suite 18 programs —
    and every total in plan.md §I/§K and acceptance.md §D.5/§D.6
    worded as the **M0 re-measured baseline plus this SPEC's slots**.
  - **M-2 — the tier.** Applied: Tier L by the quoted table (~1,070
    lines); ceilings 25/25 respected (14/16 written); the missing
    design.md recorded above as a deviation for the orchestrator.
  - **M-3 — the "privacy contract" promised an oversize copy is
    dropped with only its format list read, which the caps cannot
    honour.** Applied: plan.md §B/§O and spec-compact.md state the
    two true forms — a **marked** copy is dropped from its format
    list alone; an **oversize** copy is dropped after a transient
    read up to the cap, and that read never reaches the store — and
    the ACs assert only the true form.
  - **m-1 `status:`** left as `planned`: today's draft plans
    (HEX-001, BARS-001, SORT-001, EDIT-001, PANELS-001, DIRCMP-001,
    FLAT-001, PALETTE-001, ARCH-001) all carry `planned`, so the
    house's current practice is kept against the auditor's `draft`
    suggestion.
  - **m-2 — research.md's two literal `[NEEDS CLARIFICATION]`
    back-references.** Applied: reworded as "the §S-1 decision";
    a grep of plan.md and research.md now finds only the seven §S
    markers.
  - **m-3 — in only-this-app mode the poll read foreign copies into
    the transient fingerprint.** Applied as the stricter posture the
    auditor suggested: the poll stops and no clipboard read happens
    while the switch is on (spec.md §E, plan.md §B), pinned by
    AC-010's extended scenario — a foreign copy waiting on the
    system clipboard is recorded only at the first tick after the
    switch is off.
  - **m-4 — AC-015's Then mixed in a diff-scope check.** Applied: the
    clause moved to §D.5's scope gate, which already names `FileOps`.
  - **m-5 — the listener-lifetime narrowing.** Applied: the note
    stands in spec.md §D and at the end of plan.md §S, beside the
    owner decisions.
  - Re-pinned alongside the findings: every `file:line` citation
    re-read on the merged `main` at `9bdc7f4` — OPS-002, TABS-001
    and COLS-001 had moved `MainWindow`, `Settings`, `PaneWidget`,
    `CMakeLists.txt` and `tests/mainwindow.cpp` since the pin — and
    the test counts re-measured (58 / 66 / 4, suite out of 18).
    THUMB-001's code is cited only as "read on the branch
    `WT-thumb-images`".
  - **Iteration 2 has not been run**; no verdict is claimed for this
    revision.

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set (Tier L, minus design.md — the deviation is recorded
  in the plan-phase notes above): spec.md, plan.md, acceptance.md,
  research.md, plus the house extras spec-compact.md, progress.md.
- SPEC ID check (Bash): `SPEC-CLIPHIST-001` -> `PASS` (regex-shape
  checked against the schema on 2026-12-05; directory
  `.moai/specs/SPEC-CLIPHIST-001/`, unique in `.moai/specs/`).
- Frontmatter: the 12 canonical fields in schema order, plus the
  optional `tier: L` (audit iteration 1, M-2) and
  `depends_on: [SPEC-THUMB-001]`; `status: planned` (kept after
  audit m-1: today's draft plans — HEX-001, BARS-001, SORT-001,
  EDIT-001, PANELS-001 and the rest — all carry `planned`);
  `phase` names the release target ("v0.5.0 target", the same
  unreleased target SPEC-UNDO-001 carries — `plan`/`run`/`sync` are
  prohibited values).
- Requirements: 14 (REQ-CLIPHIST-001..014); ceiling 25 for Tier L.
- Acceptance criteria: 16 (AC-001..016, Given-When-Then in
  `acceptance.md` §D); ceiling 25 for Tier L.
- `[NEEDS CLARIFICATION]` markers: seven, all in plan.md §S and
  (after audit m-2's reword) nowhere else — research.md's two
  back-references now read "the §S-1 decision" — each with a
  recommendation and an alternative, to be resolved via
  AskUserQuestion before the run gate.
- Traceability: every requirement maps to at least one criterion and
  one named test slot (`acceptance.md` §D.3); every criterion names a
  real test slot in a named program (the two programs are `cliphist`,
  new, and `mainwindow`, extended).
- Plan audit: **iteration 1 FAIL (0.85)**, findings applied in place
  on 2026-12-05 — the full record is in the plan-phase notes above.
  **Iteration 2 has not been run**; no verdict is claimed for the
  revision.
- plan_complete_at: 2026-12-05 (artifacts revised after audit
  iteration 1)
- plan_status: in-revision after audit iteration 1 (not
  `audit-ready`; iteration 2 decides)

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
- [x] Tier recorded (`M` at the draft; **L** after audit iteration 1,
      M-2 — the table's L band is "> 1000 LOC" and the estimate is
      ~1,070 lines); requirement and criterion counts inside the
      ceilings (14 REQs, 16 ACs; the Tier L ceilings are 25/25); the
      fit note states the tier and the carried-without-design.md
      decision honestly (plan.md §Q).
- [x] `depends_on` names exactly the SPECs with real overlap
      (THUMB-001: shared `CMakeLists.txt` and `PaneWidget.cpp`
      regions — widened by the audit's B-2 to `MainWindow`,
      `Settings`, `resources.qrc` and `tests/mainwindow.cpp`, all in
      regions this SPEC does not reach; UNDO-001 named in §0 as a
      menu neighbour, not a dependency).
- [x] TDD milestones RED -> GREEN with per-slot expectations and
      measured baselines; the offscreen feeding story (injectable
      source) is stated in the plan and in `acceptance.md`.
- [x] Files-to-modify list with `[ADD]`/`[MODIFY]`, and an explicit
      not-modified list; frozen-code check in §K.
- [x] MX tag plan present; hazards and residual risks recorded;
      self-verification table with commands and expected outputs.
- [x] No other file outside `.moai/specs/SPEC-CLIPHIST-001/` was
      created or modified by this session.
