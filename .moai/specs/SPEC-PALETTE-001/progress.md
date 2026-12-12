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
  (it had `depends_on: [SPEC-THUMB-001]` while THUMB-001 was unmerged;
  THUMB-001 merged on Dec 6 and the field is dropped).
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
  `src`/`tests` commit `fd8de03`), re-pinned at `1f887e8` (Dec 5) and
  at `333f556` (Dec 12).
- **Baseline** (first measured 2026-12-05, offscreen, the `build/bin`
  binaries of `src` at `fd8de03`: `test_mainwindow` 51, `test_commandline`
  9, `test_panewidget` 48, suite 17 programs; re-measured Dec 5 at
  `1f887e8`, after COLS-001, TABS-001 and OPS-001/002 merged: 58 / 9 /
  66, 18 programs). **Re-measured 2026-12-12 on `main` at `333f556`,
  offscreen, the `build/bin` binaries built Dec 6 07:22 just after the
  last merge:** `test_mainwindow` `Totals: 83 passed, 0 failed, 0
  skipped` (81 slots), `test_commandline` `9 passed`, `test_panewidget`
  `81 passed`, suite **25 programs**. Expected after the run: mainwindow
  +9 slots -> **92** passed, others unchanged, re-measured again at M0.
- **Other SPECs, and the coexistence answer** (`plan.md` §0,
  `research.md` §7):
  - `SPEC-THUMB-001` is **merged** (Dec 6). The plan's first version
    carried `depends_on: [SPEC-THUMB-001]` because its branch was
    unmerged and edited the same functions; the reason is gone and the
    field is dropped. Its `a.thumbnails` (`Ctrl+Shift+1`) / `a.tiles`
    (`Ctrl+1`) sit in the View menu before the tab block; the palette's
    entry goes after the text sizes — same menu, different block. The
    palette picks both up by the gathering rule with no change here.
  - `SPEC-UNDO-001` is merged too, and never in `depends_on`: its
    `a.undo` / `a.redo` (top of the Edit menu, `QKeySequence::Undo` /
    `Redo`) are carried by the palette, because the list is gathered
    from the menus at open.
  - FLAT-001, ARCH-001/002, SEARCH-001, PREVIEW-001, DND-001,
    COMPARE-001 and RENAME-001 merged as well (other sessions). The
    commands they added (the archive commands, Flat view, Big files,
    Quick preview, Spotlight and Recents on macOS) are menu entries and
    join the list the same way; their merges moved every count and line
    of the plan, which were re-pinned on Dec 12.
  - `SPEC-DIRCMP-001`, `SPEC-CLIPHIST-001` (in plan; FLAT-001 is merged):
    no shared files; any menu entry they add joins the palette by the
    same rule.
- **Phase 1 mode selection:** solo (serial), one implementer, M0-M3
  (`plan.md` §J). Recommended invocation: `/moai run SPEC-PALETTE-001
  --solo` from today's `main` (THUMB-001 and UNDO-001 are in it).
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
- **Plan audit, iteration 1** (`.moai/reports/plan-audit/`\
  `SPEC-PALETTE-001-review-1.md`, against the documents as first
  written, anchored at `main` `3daebc6`): **PASS**, 0.95 against the
  0.80 a Tier M SPEC needs; **0 blocking, 0 major, 2 minor**. Run by an
  independent stand-in for `plan-auditor` (that agent type is not
  available in this harness); its report carries the basis note that
  the repo charter sanctions owner-decision markers with recommended
  defaults, under which MP-7 passes. One self-review pass (below)
  preceded it.
  - **m-1 (minor) — the `Actions` count.** Applied, re-measured twice.
    Written first as 45; the audit counted 46 at the anchor; the struct
    had 48 at `1f887e8` and has **62** `QAction *` members now, counted
    at `MainWindow.h:28-93` on `main` at `333f556` (the struct is
    `:27-94`). Written into `spec.md` §B and `research.md` §1 with the
    commit and the lines named.
  - **m-2 (minor) — two ranges for one function.** Applied: `spec.md` §B
    and `plan.md` §H cite the whole of `createActions()` with one range,
    today `MainWindow.cpp:361-768` (the plan's `createMenus` row is the
    View-menu block of `:770-888`).
  - **Minor findings applied and citations re-pinned on 2026-12-05**,
    then **again on 2026-12-12**: the tree moved twice under the plan.
    Dec 5 (`1f887e8`, after COLS-001, TABS-001 and OPS-001/002 merged):
    every `file:line` citation of the six files opened and corrected —
    the `make()` factory and the tooltip lines, the key row, the three
    fills and the "(nothing yet)" fillers, `activePopupWidget()`,
    `fillContextMenu` and `showFilter`, `ownAction`, the theme group and
    its submenu, the View menu and the test fixtures. Dec 12
    (`333f556`, after THUMB-001, UNDO-001 and seven more SPECs merged):
    the same walk again, every citation of THUMB-001's and UNDO-001's
    code read on `main`.
  - **Facts that were no longer true, not only moved:** the menu bar has
    **six** menus (OPS-002's Window menu) — "five" corrected everywhere;
    **seven** commands carry a mnemonic ampersand (`&Operations`,
    `&Recents` on macOS) — the plan said five; **44** shipped icons (37
    then); the context-menu list grew by the archive commands, Flat and
    Big files; Favorites is a `FavoritesMenu` subclass now; the
    baselines moved twice — `test_mainwindow` 51 -> 58 -> **83**,
    `test_panewidget` 48 -> 66 -> **81**, suite 17 -> 18 -> **25**
    programs (expected after the +9: **92**); THUMB-001's "nothing in
    `src/app`" sentence was stale and is gone with its branch —
    `depends_on: [SPEC-THUMB-001]` **dropped**, THUMB-001 being merged.
    `Ctrl+Shift+P` and `Ctrl+P` re-checked free on `333f556` (no new
    key near `P`); the View-menu place after "Normal size"
    (`MainWindow.cpp:875`) is still free, and still the menu's last
    block before Window and Help.
  - **No second iteration was needed or run**: the verdict was already
    PASS; the revisions apply the two minors and the re-pins only, and
    are not re-audited.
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
- **Citations re-pinned a second time, 2026-12-12, on `main`
  `333f556`.** Binaries caveat: the `build/bin` programs were built
  Dec 6 07:22; the commits after that are Windows/MSVC portability
  fixes, and nothing was built for this measurement.
- plan_complete_at: 2026-12-12T00:00:00Z
- plan_status: audit-ready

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
