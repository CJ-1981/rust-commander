# SPEC-SETTINGS-001 — Progress

## Plan-phase record

- **Picked from the roadmap** on 2026-12-05: stage E's SETTINGS-001;
  the "In progress" row was already added for this session by the
  orchestrator before the artifacts were written (it names this
  background-agent session). The SPEC ID is the proposed one
  (`SETTINGS-001` -> `SPEC-SETTINGS-001`); nothing to add to the
  roadmap's "Crossing out" section.
- **Tier:** M — re-estimated with the table of `spec-workflow.md` and
  kept from the roadmap's M: fourteen files (inside M's 5-15), ~600
  product lines (inside M's 300-1000; ~120 of them the mechanical id
  lines in `make()`'s call sites), 10 requirements and 10 acceptance
  criteria against M's 16/16 ceilings. Said honestly: counting the
  ~420 test lines too, the total brushes the L line — the reasoning is
  written in `plan.md` §S rather than hidden. No owner round-trip was
  available; nothing had to be cut to fit.
- **Route:** A (main-direct, late-branch). Nothing created at plan
  time; the run pushes to `main` after **both** `depends_on` SPECs
  have merged: `SPEC-THUMB-001` (run complete on `WT-thumb-images`,
  unmerged) then `SPEC-PALETTE-001` (planned at `2e3bac5`) — the
  shortcut page consumes PALETTE's `gatherCommands()` and both edit
  `createActions()`/`createMenus()` and the View menu ahead of this
  plan (`plan.md` §0).
- **Mode:** tdd (RED -> GREEN -> REFACTOR, requirement by
  requirement), per `quality.yaml` `constitution.development_mode`.
  Harness: standard by auto-detection (feature, > 3 files, no security
  keywords).
- **Interview: replaced, not skipped.** This session cannot reach the
  owner, so the Rule 5 Socratic interview was replaced by the roadmap
  brief plus recommended defaults. Six of them carry the
  `[NEEDS CLARIFICATION]` marker in `plan.md`, each with its
  alternative:
  - the search rule — palette's plain AND-of-substrings + per-row
    search words; no fuzzy (§D);
  - the dialog's key — `Ctrl+,` on both platforms (§D);
  - the menu entry — File menu with `PreferencesRole` (§D);
  - shortcut storage identity — stable objectName ids set in `make()`
    (§E);
  - capture replaces the whole key list; Reset restores (§E);
  - the fixed-keys list (§G).
  Three more are recommended without the marker, being
  implementation-shaped rather than owner-facing, and are equally
  overrulable at the plan review: the non-modal dialog shown not
  exec'd (§C), the hidden-files/folder-sizes rows acting on the active
  pane like every View-menu switch (§B), and the macOS terminal list
  as a known bundle-id table checked on disk (§J).
  The tests read keys from the actions, so the shortcut decisions in
  particular cost nothing to change.
- **Design route:** not triggered — no new screen or frontend
  deliverable beyond one dialog styled from the existing theme tokens
  (`plan.md` §I, no `Theme.cpp` change needed).
- **Research:** one read-only pass over `Settings`, `MainWindow`,
  `PaneWidget`, `Shell`, `CommandLine`, `Dialogs`, `Theme`,
  `ViewerWindow`, `CMakeLists.txt`, `main.cpp`, the tests
  (`mainwindow`, `shell`, `commandline`, `helpers`), the README's
  keyboard reference, the roadmap, and the in-flight SPECs' documents
  and branch diffs (`WT-thumb-images` against `main`), written to
  `research.md`. Read at `main` `b5fdc0b` (last `src`/`tests` commit
  `e900de2`, the WT-ops-window merge; the tree clean for
  `src`/`tests`).
- **Baseline** (measured 2026-12-05, offscreen, the existing
  `build/bin` binaries, built 15:29 from `src` at `e900de2` — nothing
  in `src`/`tests` has moved since):
  `test_mainwindow` `Totals: 52 passed, 0 failed, 0 skipped` (50
  slots); `test_shell` `5 passed` (3 slots); `test_commandline` `9`;
  `test_dialogs` `10`; suite 17 programs. Expected after the run:
  mainwindow +9 slots -> 61 passed, shell +2 -> 7, others unchanged,
  re-measured at M0.
- **Inventories** (`research.md`): 13 settings key groups on `main`
  today (a 14th, `files/thumbnailEdge`, sits unmerged on
  `WT-thumb-images`); 63 window commands, of which **41 carry at
  least one shortcut** (the full action-by-action table in
  `research.md` §2), 22 have none. Half-wired finding: `Settings::setShowHidden`
  has no caller, and folder sizes has no stored key — both facts
  shape the spec's out-of-scope lines (SORT-001 leaves the repairs
  unclaimed; so does this SPEC).
- **Other SPECs in flight, and the coexistence answer**
  (`plan.md` §0, `research.md` §8-9):
  - `SPEC-THUMB-001` (`depends_on`): its `a.thumbnails`/`a.tiles`
    (Ctrl+1) and its `PaneWidget` rewrite come first; this plan's
    three `ownAction` lines and its View-menu neighbour sit on its
    lines. Merge order THUMB -> PALETTE -> SETTINGS is already fixed
    by their own `depends_on` chain.
  - `SPEC-PALETTE-001` (`depends_on`): the gather is this SPEC's list;
    the dialog's search adopts its matching rule; PALETTE's `Ctrl+Shift+P`
    joins the shortcut page with no change here. Nothing of this SPEC
    edits PALETTE's files.
  - `SPEC-CLIPHIST-001` (planned): its history switches stay in its
    own window — its spec puts a settings page out of its scope as
    SETTINGS-001 territory; the courtesy is returned in spec.md §F.
  - `SPEC-SORT-001` (planned): its two View switches stay theirs; the
    hidden-files wiring repair it leaves unclaimed is not taken up
    here either (spec.md §F).
  - `SPEC-UNDO-001` (proposed): its future Ctrl+Z/Ctrl+Shift+Z join
    the shortcut page through the menus, no change here; it needs an
    id at birth like any command (research.md §9).
- **Phase 1 mode selection:** solo (serial), one implementer, M0-M4
  (`plan.md` §L). Recommended invocation: `/moai run
  SPEC-SETTINGS-001 --solo` from a `main` that carries THUMB-001 and
  PALETTE-001.
- **Naming:** `SPEC-SETTINGS-001`, the roadmap's proposed ID;
  requirements `REQ-SETTINGS-001..010`; frontmatter carries
  `status: planned` as the sibling planned SPECs do, and
  `phase: "v0.3.1 target"`, the same unreleased target the panel and
  window SPECs carry (a release label, not a stage name — the schema's
  prohibited-values rule). `depends_on` lists the two SPECs this plan
  really builds on.
- **Artifact set:** `spec.md`, `plan.md`, `acceptance.md`,
  `spec-compact.md`, `research.md`, `progress.md`. No `interview.md`
  (replaced, above), no `tasks.md` (written by the run).
- **Where the brief and the code disagreed, the code won** (recorded
  for the owner):
  - The brief's "settings that exist today and are spread over menus"
    lists hidden files and folder sizes among them; the code says
    hidden files are a half-wired store key whose setter no one calls,
    and folder sizes is not stored at all — both are per-pane live
    switches. The dialog mirrors them the View-menu way (active pane);
    giving them stored keys is out of scope, as SORT-001 itself left
    it (`research.md` §1, spec.md §F).
  - The brief's "change any shortcut" meets the fact that some keys
    are not shortcuts: the pane-switching Tab is an event filter and
    the file list's keys are `keyPressEvent` handling — the fixed-key
    requirement draws its list from the README's own words
    (`research.md` §3, plan.md §G).
  - The brief's "a changed shortcut shows everywhere" meets three
    surfaces that would go stale (the key row's label, the tooltips,
    the pane tool bar's copies) — they are this SPEC's to fix, named
    one by one (`research.md` §3, plan.md §H).
  - The terminal on macOS is a hardcoded `open -a Terminal`
    (`Shell.cpp:76-79`); the choice is new storage plus a mapping, and
    the fallback rule follows the Windows branch's own precedent
    (plan.md §J).
- **Qt facts taken from documentation or memory, to confirm at M0**
  (`research.md` §10): menus re-rendering a changed key (the native
  macOS bar is a hand check); `WidgetWithChildrenShortcut` re-arming
  after `setShortcuts`; the `QKeySequence` portable round-trip;
  Qt's ambiguous-activation behaviour (never relied on);
  `PreferencesRole`/`QKeySequence::Preferences`; the plist-reading
  alternative for terminal detection; `QAction::changed` firing on
  `setShortcuts`. The offscreen dialog probe (plan.md §C) has its
  fallback chosen in advance.
- **Plan audit:** **not run.** The independent plan-auditor was not
  available to this session, and no `general-purpose` stand-in was
  spawned for it. What was done instead: one self-review pass against
  the plan-phase checklist of `spec-workflow.md` (below). The Phase 1
  Plan Audit Gate at `/moai run` therefore re-executes (no cached
  verdict exists); its verdict is the first real audit of these
  documents. No audit verdict is claimed anywhere in these artifacts.
- **Self-review pass, 2026-12-05** (checklist items and what was
  found):
  - All requirements in GEARS form (`When`/`While`/`Where`/`shall`),
    testable, no "should", no residual `IF/THEN` — checked; the
    conflict requirement was rewritten from a prohibition into
    `When ... the dialog shall refuse it` (the event-detected form)
    during writing.
  - Out of Scope present with `### Out of Scope — <topic>` H3
    sub-headings and `-` bullets — present in `spec.md` §F with five
    topics.
  - `[NEEDS CLARIFICATION]` markers only in `plan.md` (the skill
    forbids them in `spec.md`/`acceptance.md`) — six markers, each
    with recommendation and alternative (the list above). The
    self-review corrected this record, which had first claimed all
    nine defaults carried the marker.
  - Every acceptance criterion observable and mapped to a named test
    slot in a named program; traceability complete, no unbacked
    criterion (acceptance.md §D.3); AC-004 verified by two slots, the
    rest one-to-one (ten criteria, eleven tests).
  - Citations re-checked against the read sources while writing; one
    arithmetic slip in `research.md` §2 (a first draft miscounted the
    keyed commands as 46, conflating table rows with commands) was
    found and corrected to 41 keyed of 63, with the keyless 22 named;
    a stale self-made sentence about QtTest Totals arithmetic in
    `plan.md` §K was replaced by the measured-evidence version (5
    totals = 3 shell slots + the two implicit framework functions).
  - Test counts: the Totals arithmetic matches the house correction
    `SPEC-OPS-001` first recorded (50 slots + 2 framework = 52
    measured; +9 -> 61).
  - Ceilings: 10 requirements / 10 criteria against M's 16/16 —
    checked.
  - No worktree, no branch, no state-changing git command used in this
    phase; only `.moai/specs/SPEC-SETTINGS-001/` was written.
- plan_complete_at: 2026-12-05T00:00:00Z
- plan_status: audit-ready

## Plan audit

- plan-audit iteration 1 (2026-12-05): **FAIL**, score 0.84 against
  0.80 (`.moai/reports/plan-audit/SPEC-SETTINGS-001-review-1.md`):
  2 BLOCKING (the conflict check could not see the menuless command
  line; Reset would have restored the stored key), 1 MAJOR (three
  tool tips and a placeholder embedding a key were missed), 6 MINOR.
- Findings applied in place: `plan.md` on 2026-12-12 by the revising
  agent, then brought into the other five files on 2026-12-12 by the
  orchestrator, solo. `plan.md` §E fixes the order (born keys kept
  aside before the remembered ones are applied), §F the conflict check
  over every shortcut of the window, §G the Windows system keys.
- Citations: `plan.md` is pinned to `main` at `333f556`. The line
  numbers in `research.md` are those of `b5fdc0b` and are re-read at
  M0.
- plan-audit iteration 2: **not run**. No verdict is claimed for the
  revision.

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
