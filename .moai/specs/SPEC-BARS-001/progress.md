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
  10 requirements and 11 acceptance criteria against M's 16/16
  (`plan.md` §P).
- **Route:** A (main-direct, late-branch). Nothing created at plan
  time; the run pushes to `main` after both `depends_on` branches have
  merged (`plan.md` §0).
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
`research.md`. Read at `main` `b5fdc0b`; the last commit that touched
`src/`/`tests/` is `e900de2` (the `SPEC-OPS-002` merge, 15:27) —
nothing in `src/` has moved since, so the measured binaries are the
tree's.
- **Baseline** (measured 2026-12-05, offscreen, the existing
  `build/bin` binaries, built from `src` at `b5fdc0b` — nothing in
  `src`/`tests` has moved since): `test_panewidget` `Totals: 48
  passed, 0 failed, 0 skipped`; `test_mainwindow` `Totals: 52 passed,
0 failed, 0 skipped`; suite 17 programs (18 once `SPEC-THUMB-001`'s
`thumbnails` program lands). Expected after the run:
panewidget +7 slots -> 55, mainwindow +9 slots -> 61, re-measured at
M0 on the merged `main`.
- **Inventory counts this SPEC customizes** (`research.md` §2, §3):
  the tool bar has **22 buttons and 4 separators (26 entries)** per
  pane today; the context menu has **17 entries and 1 separator** (15
  window actions, one submenu-as-one entry, the pane's own Open and
  Terminal). The function-key row holds 8 buttons plus the command
  line and the version label in the same widget.
- **Other SPECs in flight, and the coexistence answer**
  (`plan.md` §0, `research.md` §5, §7):
  - `SPEC-THUMB-001` (run complete, unmerged, `depends_on`): semantic
    overlap — it appends the 27th toolbar entry inside the row literal
    this SPEC replaces with the id-carrying inventory. The run waits
    for the merge; `win.thumbnails` joins the inventory at the end.
  - `SPEC-TABS-001` (running, `depends_on`): file-level overlap, not
    semantic — no hunk of its diff intersects the tool bar, the
    file-list menu or the key row, but it reworks `PaneWidget.{h,cpp}`,
    this SPEC's main file, so the run waits for the merge too.
  - `SPEC-PALETTE-001` (planned): deliberately not in `depends_on` —
    it only *reads* `fillContextMenu`, and REQ-BARS-007 keeps that
    filler whole; its planned dialog tests and `QListWidget` reads are
    the precedent this SPEC's dialog tests follow.
  - `SPEC-SETTINGS-001`, `SPEC-UNDO-001` and the stage F plans: no
    shared file edits (menu entries they add join the menu inventory's
    defaults automatically by the never-seen rule).
- **Phase 1 mode selection:** solo (serial), one implementer, M0-M7
  (`plan.md` §I). Recommended invocation: `/moai run SPEC-BARS-001
  --solo` from a `main` that carries THUMB-001 and TABS-001.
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
  (`FileView.cpp:434-445`) — there is no second menu to customize;
  the tool bar's buttons are not all actions (the theme button is a
  `QToolButton` with a menu, `PaneWidget.cpp:463-476`), so the
  inventory carries kinds, not only actions; and the two commands
  named "Copy" rule out action texts as ids.
- **Qt facts taken from documentation or memory, to confirm at M0**
  (`research.md` §8): the `QToolBar` context-menu policy outside a
  `QMainWindow`; separators as movable actions and
  `widgetForAction` of a separator; mnemonic `&` in `QAction::text()`
  (carried from PALETTE-001's research); `QListWidget` driving
  offscreen. The dialog-offscreen patterns are not among them — the
  `singleShot` + `activeModalWidget` pattern has three passing uses
  today (`tests/mainwindow.cpp:947-951` and twice more).
- **Plan audit: not run.** The independent plan-auditor was not
  available to this session, and no stand-in agent was spawned for it.
  No audit verdict exists for these documents and none is claimed. The
  Phase 1 Plan Audit Gate at `/moai run` therefore re-executes; its
  verdict is the first real audit of these documents. What was done
  instead: one self-review pass against the plan-phase checklist
  (below).
- **Self-review pass, 2026-12-05** (checklist items and what was
  found):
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
    +7 (Totals 48 -> 55) and +9 (52 -> 61), and `Totals` already
    counts the framework's two functions, so the slot delta *is* the
    Totals delta.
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

## §E.1 Plan-phase Audit-Ready Signal

- plan_complete_at: 2026-12-05T00:00:00Z
- plan_status: audit-ready

## §E.2 Run-phase Evidence

_<pending run-phase>_

## §E.3 Run-phase Audit-Ready Signal

_<pending run-phase>_

## §E.4 Sync-phase Audit-Ready Signal

_<pending sync-phase>_
