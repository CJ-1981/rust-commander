# SPEC-PALETTE-001 — Progress

## Plan-phase record

- **Picked from the roadmap** on 2026-12-05: stage E's PALETTE-001; the
  "In progress" row was already added for this session by the
  orchestrator before the artifacts were written (it names this
  background-agent session). The SPEC ID is the proposed one; nothing
  to add to the roadmap's "Crossing out" section.
- **Tier:** M — re-estimated from the roadmap's S–M with the table of
  `spec-workflow.md`: nine files (§N of the plan), about 300 product
  and 280 test lines; S's bands (fewer than 5 files, under 300 LOC) are
  exceeded, M's are met. The ceilings are not strained: 8 requirements
  and 8 acceptance criteria against M's 16/16 (`plan.md` §Q). No owner
  round-trip was available; nothing had to be cut to fit.
- **Route:** A (main-direct, late-branch). Nothing created at plan
  time; the run pushes to `main` after `SPEC-THUMB-001` merges
  (`depends_on` — it reworks the pane code and adds View-menu actions
  in the same functions this SPEC edits).
- **Mode:** tdd (RED -> GREEN -> REFACTOR, requirement by requirement),
  per `quality.yaml` `constitution.development_mode`.
- **Interview: replaced, not skipped.** This session cannot reach the
  owner, so the Rule 5 Socratic interview was replaced by the roadmap
  brief plus recommended defaults. Every default is marked in
  `plan.md` with `[NEEDS CLARIFICATION]` and carries its alternative:
  the matching rule (§D), showing disabled commands (§E), the in-memory
  recently-run order (§F), the `Ctrl+Shift+P` shortcut and the View
  menu entry (§G). The owner may overrule each at the plan review; the
  tests read the shortcut from the action, so that one in particular
  costs nothing to change.
- **Design route:** not triggered — no new screen or frontend
  deliverable beyond one overlay widget styled from the existing theme
  tokens (`plan.md` §H, `Theme.cpp` block).
- **Research:** one read-only pass over `MainWindow`, `PaneWidget`,
  `FileView`, `CommandLine`, `Settings`, `Theme`, `Dialogs`,
  `Clipboard`, `CMakeLists.txt`, the tests and the two in-flight SPECs'
  documents, written to `research.md`. Read at `main` `3daebc6` (last
  `src`/`tests` commit `fd8de03`).
- **Baseline** (measured 2026-12-05, offscreen, the existing
  `build/bin` binaries, built from `src` at `fd8de03` — nothing in
  `src`/`tests` has moved since):
  `test_mainwindow` `Totals: 51 passed, 0 failed, 0 skipped`;
  `test_commandline` `9 passed`; `test_panewidget` `48 passed`; suite
  17 programs. Expected after the run: mainwindow +9 slots -> 60
  passed, others unchanged, re-measured at M0.
- **Other SPECs in flight, and the coexistence answer**
  (`plan.md` §0, `research.md` §7):
  - `SPEC-THUMB-001` (running, `WT-thumb-images`): the branch today
    touches `src/panels`, `src/ops` and `CMakeLists.txt` — nothing in
    `src/app` yet — while its plan adds `a.thumbnails` / `a.tiles` to
    the View menu. `depends_on: [SPEC-THUMB-001]`: the run waits for
    the merge; the palette picks its actions up by the gathering rule
    with no change here.
  - `SPEC-UNDO-001` (planned in this checkout): deliberately **not** in
    `depends_on` — nothing is shared. Its `a.undo` / `a.redo` (top of
    the Edit menu, `QKeySequence::Undo`/`Redo`) are carried by the
    palette whenever they land, because the list is gathered from the
    menus at open.
  - `SPEC-DIRCMP-001`, `SPEC-CLIPHIST-001`, `SPEC-FLAT-001` (in plan):
    no shared files; any menu entry they add joins the palette by the
    same rule.
- **Phase 1 mode selection:** solo (serial), one implementer, M0-M3
  (`plan.md` §J). Recommended invocation: `/moai run SPEC-PALETTE-001
  --solo` from a `main` that carries THUMB-001.
- **Naming:** `SPEC-PALETTE-001`, the roadmap's proposed ID;
  requirements `REQ-PALETTE-001..008` (prefix unused elsewhere);
  frontmatter carries `status: planned` as `SPEC-UNDO-001` does, and
  `phase: "v0.3.1 target"`, the same unreleased target the sibling
  panel/window SPECs carry (a release label, not a stage name — the
  schema's prohibited-values rule).
- **Artifact set:** `spec.md`, `plan.md`, `acceptance.md`,
  `spec-compact.md`, `research.md`, `progress.md`. No `interview.md`
  (replaced, above), no `tasks.md` (written by the run).
- **Where the brief and the code disagreed, the code won:** the brief's
  "the list of actions that createMenus() already collects" is not a
  list one can read — `createMenus` adds actions one by one and eight
  more live outside `Actions`, so the gathering walks the built menus
  (`plan.md` §B, rejected alternatives named); the context menu's
  commands are not a separate set (they are the window's actions plus
  the pane's two own — hence the (text, shortcuts) dedupe); the
  "(nothing yet)" fillers of Favorites/Workspaces are actions like any
  other, hence the enabled-only rule for the fill-on-show submenus.
- **Qt facts taken from documentation or memory, to confirm at M0**
  (`research.md` §8): the offscreen behaviour of a non-`QMenu`
  `Qt::Popup` frame (the fallback is chosen in advance); that
  `QKeySequence::toString()` stays PortableText here; that triggering a
  disabled action is a no-op (the run does not rely on it); that the
  gather sees actions the native menu bar relocates (`m_quit`). The
  fill-by-signal pattern is not one of these — it is proven by two
  passing tests (`tests/mainwindow.cpp:603`, `:1427`).
- **Plan audit:** **not run.** The independent plan-auditor was not
  available to this session, and no `general-purpose` stand-in was
  spawned for it. What was done instead: one self-review pass against
  the plan-phase checklist of `spec-workflow.md` (below). The Phase 1
  Plan Audit Gate at `/moai run` therefore re-executes (no cached
  verdict exists); its verdict is the first real audit of these
  documents.
- **Self-review pass, 2026-12-05** (checklist items and what was
  found):
  - All requirements in GEARS form, testable, no "should" — checked;
    two requirement texts tightened during writing.
  - Out of Scope present with `### Out of Scope — <topic>` H3
    sub-headings and `-` bullets (the audit 1 finding that hit
    `SPEC-TABS-001`) — present in `spec.md` §F from the start.
  - `[NEEDS CLARIFICATION]` markers only in `plan.md` (the skill
    forbids them in `spec.md`/`acceptance.md`) — three markers that a
    first draft had put inside `spec.md` requirements were moved to
    `plan.md` §D/§E/§G, with the requirement texts kept decisive and
    pointed at the plan decisions.
  - Every acceptance criterion observable and mapped to a named test
    slot in a named program; traceability complete, no unbacked
    criterion (acceptance.md §D.3).
  - Citations re-checked against the read sources while writing the
    tables; the `research.md` §1 submenu bullet corrected once (the
    "Copy to clipboard" submenu is context-menu only — the three text
    copies sit in the Edit menu directly), and the action count outside
    the `Actions` struct corrected from a vague "eight more" to the
    named six plus the theme group's ten (`spec.md` §B,
    `research.md` §1).
  - One behaviour gap found and closed by the self-review: five actions
    carry mnemonic ampersands and `QAction::text()` returns them raw,
    so row display and matching strip the `&` (`plan.md` §B);
    AC-002 pins it.
  - Test counts: the Totals arithmetic (49 slots + 2 framework
    functions = 51 measured; +9 slots -> 60) matches the OPS-001
    correction the house records.
  - No worktree, no branch, no state-changing git command used in this
    phase; only `.moai/specs/SPEC-PALETTE-001/` was written.
- plan_complete_at: 2026-12-05T00:00:00Z
- plan_status: audit-ready

## §E.2 Run-phase Evidence

_<pending run-phase>_

## §E.3 Run-phase Audit-Ready Signal

_<pending run-phase>_

## §E.4 Sync-phase Audit-Ready Signal

_<pending sync-phase>_
