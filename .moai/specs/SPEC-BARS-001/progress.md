# SPEC-BARS-001 — Progress

## Plan-phase record

- **Picked from the roadmap** on 2026-12-05: stage E's BARS-001. The
  "In progress" row was already added for this session by the
  orchestrator before the artifacts were written (it names this
  background-agent session). The SPEC ID is the roadmap's proposed one
  (`BARS-001` → `SPEC-BARS-001`, folder as proposed): nothing to add
  to the roadmap's "Crossing out" section, and the roadmap itself was
  not edited by this phase.
- **Tier:** M — re-estimated from the roadmap's M with the table of
  `spec-workflow.md`: eleven files (§L of the plan), about 450 product
  and 450 test lines; M's bands (5–15 files, 300–1000 LOC) are met,
  S's are exceeded by both counts. The ceilings are not strained:
  10 requirements and 12 acceptance criteria against M's 16/16
  (`plan.md` §P; the twelfth, AC-012, is the audit-1 M-1 edge).
- **Route:** A (main-direct, late-branch). Nothing created at plan
  time; the run pushes to `main` after `SPEC-THUMB-001` has merged
  (`plan.md` §0). `SPEC-TABS-001` merged at `efb7a99` before the
  audit-1 revision and was dropped from `depends_on` — a merged SPEC
  gates nothing.
- **Mode:** tdd (RED -> GREEN -> REFACTOR, requirement by requirement),
  per `quality.yaml` `constitution.development_mode`.
- **Interview: replaced, not skipped.** This session cannot reach the
  owner, so the Rule 5 Socratic interview was replaced by the roadmap
  brief plus recommended defaults. Every default is marked in
  `plan.md` with `[NEEDS CLARIFICATION]` and carries its alternative:
  - one stored toolbar choice shared by both panes; the file list's
    empty space sharing the file list's menu (§C);
  - the customize dialog reached from a right-click on the tool bar
    and from the context menu's pinned last entry — not a View-menu
    entry, not the platform's own customize UI (§D);
  - a never-seen entry placed after its default predecessor, not
    appended at the end (§D);
  - the key row in this SPEC as hide-or-show of its eight buttons
    only, the command line staying visible (§F);
  - the storage keys written at OK and at Restore defaults, not at
    quit (§E).
  The owner may overrule each at the plan review.
- **Design route:** not triggered — no new screen or frontend
  deliverable beyond one `QDialog` styled by the app's default look;
  no `Theme.cpp` change, no new icon (`plan.md` §G).
- **Research:** one read-only pass over `PaneWidget.{h,cpp}` and
  `MainWindow.{h,cpp}` in full, `Settings.{h,cpp}`, `Icons.{h,cpp}`,
  `CommandLine.{h,cpp}`, `FileView` (the context-menu path),
  `CMakeLists.txt`, `tests/panewidget.cpp`, `tests/mainwindow.cpp`,
`tests/helpers.h` and the two in-flight branches' diffs, written to
`research.md`. Read at `main` `b5fdc0b` (its line numbers were
re-pinned to the merged `main` when the audit-1 findings were applied
— `research.md` carries today's); at the time of the pass the last
commit that touched `src/`/`tests/` was `e900de2` (the `SPEC-OPS-002`
merge, 15:27) — since then `SPEC-TABS-001` (`efb7a99`) and
`SPEC-COLS-001` (`7e5cc5d`) have merged, which is why the baselines
were re-measured.
- **Baseline** (first measured 2026-12-05 offscreen at `b5fdc0b`:
  48 and 52, suite 17 — **those binaries no longer exist**;
  **re-measured the same day on today's merged `main`**, TABS-001
  `efb7a99` and COLS-001 `7e5cc5d` in: `test_panewidget` `Totals: 66
  passed, 0 failed, 0 skipped`; `test_mainwindow` `Totals: 58 passed,
  0 failed, 0 skipped`; suite **18** programs
  (`CMakeLists.txt:149-151`), **20** once `SPEC-THUMB-001`'s
  `thumbnails` and `imageviewer` programs land). Expected after the
  run: panewidget +7 slots -> 73, mainwindow +10 slots -> 68,
  re-measured at M0 on the run's `main`.
- **Inventory counts this SPEC customizes** (`research.md` §2, §3;
  corrected by audit-1 B-1): the tool bar has **22 buttons and 5
  separators (27 entries)** per pane today — the two adjacent
  separators between the theme door and Folder tree are both really
  built (`addThemeButton` `PaneWidget.cpp:551`, `setActions` `:568`),
  and the default carries both as `sep.theme` + `sep.tools`; the
  context menu has **17 entries and 1 separator** (18 — 15 window
  actions, one submenu-as-one entry, the pane's own Open and
  Terminal). The function-key row holds 8 buttons plus the command
  line and the version label in the same widget.
- **Other SPECs in flight, and the coexistence answer**
  (`plan.md` §0, `research.md` §5, §7):
  - `SPEC-THUMB-001` (run complete, in its sync phase, unmerged,
    `depends_on`): semantic overlap — it appends the toolbar's 28th
    entry inside the row literal this SPEC replaces with the
    id-carrying inventory. The run waits for the merge;
    `win.thumbnails` joins the inventory at the end. Its merge also
    brings two new test programs.
  - `SPEC-TABS-001` (**merged at `efb7a99`**; was `depends_on`, taken
    off at the revision): its file-level overlap is resolved — the
    §G lines of the plan are already the merged tree's, and no hunk
    of its merge touched the tool bar, the file-list menu or the key
    row (`research.md` §5).
  - `SPEC-PALETTE-001` (planned): deliberately not in `depends_on` —
    it only *reads* `fillContextMenu`, and REQ-BARS-007 keeps that
    filler whole; its planned dialog tests and `QListWidget` reads are
    the precedent this SPEC's dialog tests follow.
  - `SPEC-SETTINGS-001`, `SPEC-UNDO-001` and the stage F plans: no
    shared file edits (menu entries they add join the menu inventory's
    defaults automatically by the never-seen rule).
- **Phase 1 mode selection:** solo (serial), one implementer, M0-M7
  (`plan.md` §I). Recommended invocation: `/moai run SPEC-BARS-001
  --solo` from a `main` that carries THUMB-001 (TABS-001 is already
  on it).
- **Naming:** `SPEC-BARS-001`, the roadmap's proposed ID;
  requirements `REQ-BARS-001..010` (prefix unused elsewhere — grepped
  `.moai/specs`); frontmatter carries `status: planned` as the sibling
  panel/window SPECs do, and `phase: "v0.3.1 target"`, the same
  unreleased target the sibling SPECs carry (a release label, not a
  stage name — the schema's prohibited-values rule).
- **Artifact set:** `spec.md`, `plan.md`, `acceptance.md`,
  `spec-compact.md`, `research.md`, `progress.md`. No `interview.md`
  (replaced, above), no `tasks.md` (written by the run), no
  `design.md` (Tier M carries three artifacts).
- **Where the brief and the code disagreed, the code won:** the brief's
  "the context menu" is one menu for rows and empty space alike
  (`FileView::contextMenuEvent`, `FileView.cpp:645-656` on today's
  `main`) — there is no second menu to customize;
  the tool bar's buttons are not all actions (the theme button is a
  `QToolButton` with a menu, `PaneWidget.cpp:536-552` today), so the
  inventory carries kinds, not only actions; and the two commands
  named "Copy" rule out action texts as ids.
- **Qt facts taken from documentation or memory, to confirm at M0**
  (`research.md` §8): the `QToolBar` context-menu policy outside a
  `QMainWindow`; separators as movable actions and
  `widgetForAction` of a separator; mnemonic `&` in `QAction::text()`
  (carried from PALETTE-001's research); `QListWidget` driving
  offscreen; the separator-pair painting (added at the revision). The
  dialog-offscreen patterns are not among them — the `singleShot` +
  `activeModalWidget` pattern had three passing uses at `b5fdc0b` and
  has five on today's `main` (`tests/mainwindow.cpp:1059`, `:1082`,
  `:1118`, and twice more).
- **Plan audit at drafting time: not run** — the independent
  plan-auditor was not available to the drafting session, and no
  stand-in was spawned then; what was done instead was one self-review
  pass against the plan-phase checklist (below). Iteration 1 has since
  run — the record follows the self-review.
- **Self-review pass, 2026-12-05** (checklist items and what was
  found; the line numbers in this bullet are the pass's, at
  `b5fdc0b` — today's are in `research.md`):
  - All requirements in GEARS form (`shall`, When/While/Where), no
    "should", each testable — checked; REQ-BARS-002's two exception
    rules were split out of the happy-path sentence during writing.
  - Out of Scope present with `### Out of Scope — <topic>` H3
    sub-headings and `-` bullets (the audit-1 finding that hit
    `SPEC-TABS-001`) — six sub-headings in `spec.md` §F.
  - `[NEEDS CLARIFICATION]` markers only in `plan.md` (the skill
    forbids them in `spec.md`/`acceptance.md`) — five markers, §C, §D
    (two) and §F; a draft phrase "the choice may be per pane" that had
    drifted into `spec.md` §F was rewritten as a decided exclusion
    pointing at the plan's recorded alternative.
  - Every acceptance criterion observable and mapped to named test
    slots in named programs; traceability complete, no unbacked
    criterion (`acceptance.md` §D.3).
  - Test-count arithmetic corrected during the pass: the first draft
    of `plan.md` §H/§K said "+5 slots -> Totals 57" for panewidget
    while its own test table lists 7 panewidget slots; the counts are
    +7 and +9 slots (then Totals 48 -> 55 and 52 -> 61 on the
    `b5fdc0b` baselines of that moment; the audit's re-measure
    superseded the absolutes — see the Baseline bullet above), and
    `Totals` already counts the framework's two functions, so the
    slot delta *is* the Totals delta.
  - Citations re-checked against the read sources while writing the
    tables; the toolbar inventory was counted from the row literal
    (`MainWindow.cpp:516-539`) twice — once for ids, once for the
    22/4 count — and the menu inventory from `fillContextMenu` +
    `menuActions` (`PaneWidget.cpp:574-582`,
    `MainWindow.cpp:506-510`).
  - One hazard found and closed by the pass: hiding the whole
    `m_keyRow` hides the command line with it (`MainWindow.cpp:664-667`)
    — the plan hides the buttons' container instead (§F, §J-7).
  - No worktree, no branch, no state-changing git command used in this
    phase; only `.moai/specs/SPEC-BARS-001/` was written.
- **Plan audit, iteration 1** (`.moai/reports/plan-audit/`\
  `SPEC-BARS-001-review-1.md`): **FAIL**, 0.75 against the 0.80 a
  Tier M SPEC needs — Clarity 0.75, Completeness 0.50, Testability
  0.75, Traceability 1.00; 1 BLOCKING, 1 MAJOR, 5 MINOR. Run by a
  stand-in agent working from the `plan-auditor` definition (that
  agent type is not available in this session), so it is independent
  of the author but not the catalog's own auditor. Its baseline
  re-measure (66 / 58 / 18 programs) is what this file's Baseline
  bullet now carries. **Findings applied in place on 2026-12-05**
  (this revision, all six artifacts):
  - **B-1 (BLOCKING) — the toolbar inventory said 26 entries; the bar
    builds 27** (22 buttons + 5 separators): `addThemeButton` ends
    with its own separator (`PaneWidget.cpp:551`) and `setActions`
    adds a second one (`:568`). Applied: the doubled pair carried
    explicitly as `sep.theme` + `sep.tools` — `research.md` §1-§2,
    `spec.md` §A and REQ-BARS-001 (27-entry id list), `acceptance.md`
    AC-001 (both separators pinned at positions 4-5), plan §G/§H;
    the post-THUMB arithmetic corrected to 28. Normalizing the default
    to one separator was rejected as a silent visible change; the
    owner may still order it (plan §E, §J H-11).
  - **M-1 (MAJOR) — the empty stored choice was undecided.** Applied:
    a present-but-empty choice means "hide every entry" and survives a
    restart; only a missing key is the defaults (REQ-BARS-002; the
    resolve rule's step 1, plan §B; the storage rule, plan §E; §F's
    hide-whole-bar rationale now cites it). New **AC-012** +
    `anEmptyStoredChoiceKeepsEverythingHidden` (mainwindow, M5) hides
    every entry, restarts the window, and asserts everything stays
    hidden with both doors answering.
  - **m-1 — duplicate ids in a stored list.** Applied: collapse to the
    first occurrence, the house precedent `Settings::columns()`
    (`Settings.cpp:161`, `research.md` §4); stated in REQ-BARS-002 and
    the resolve rule (plan §B step 2), covered by AC-003's
    `anUnknownStoredIdIsIgnoredWithoutAnError`.
  - **m-2 — the owner-reserved defaults were invisible from `spec.md`
    alone.** Applied: a head note at `spec.md` §C lists them and their
    `[NEEDS CLARIFICATION]` markers in plan §C/§D/§F.
  - **m-3 — REQ-BARS-005 promised channels three entries do not
    have.** Applied: rewritten per entry kind (REQ-BARS-005; `spec.md`
    §A's paragraph too) — window actions keep menu bar, key row and
    shortcut; `pane.open`/`pane.terminal` keep the context menu and the
    menu bar's same-command actions, no shortcut; the theme door is a
    menu button whose hiding removes the pane's only theme door
    (accepted; H-3, the View menu holds the choices,
    `MainWindow.cpp:659`).
  - **m-4 — the empty bar's own door.** Applied: plan §J **H-10** and
    an assertion in AC-012 that both doors answer with every button
    hidden.
  - **m-5 — the "18 entries" pin goes stale when a later SPEC grows
    the menu.** Applied: REQ-BARS-007 and AC-001/AC-008 pin "this
    version's" inventory, and `acceptance.md` §D.5 says the SPEC that
    grows an inventory re-pins the criteria it touches.
  - **Drift absorbed** (the auditor recorded it as drift, not
    defects): every `file:line` re-pinned to today's `main` (TABS-001
    merged `efb7a99`, COLS-001 `7e5cc5d`); THUMB-001's citations
    marked as read on `WT-thumb-images`; the completeness gaps closed
    in the same pass — stable-id rules written (REQ-BARS-001's last
    sentence; plan §B rejected-alternatives; AC-001/AC-006 tests for
    the two same-text traps), the never-seen rule walked through the
    reordered and two-new-entries cases (AC-003), the menu-order
    tests named with why none breaks (`research.md` §6), the whole
    default menu compared in AC-001, and the per-slot settings
    isolation stated (`research.md` §6, plan §H).
- **Plan audit, iteration 2: not run.** The revision above awaits it;
  no verdict is claimed for the revision, and the Phase 1 Plan Audit
  Gate at `/moai run` still re-executes until a PASS exists.

## §E.1 Plan-phase Audit-Ready Signal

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
