# SPEC-EDIT-001 — Progress

## Plan-phase record

- **Picked from the roadmap** on 2026-12-05: stage D's EDIT-001; the
  "In progress" row was added for this session by the orchestrator
  before the artifacts were written (it names this background-agent
  session). The SPEC ID is the proposed one; nothing to add to the
  roadmap's "Crossing out" section.
- **Interview: replaced, not skipped.** This session cannot reach the
  owner (a subagent cannot prompt), so the Rule 5 Socratic interview
  was replaced by the roadmap brief plus recommended defaults. The
  defaults, each marked in `plan.md` with its alternative:
  - Line numbers always on for text files, no setting (`plan.md` §E,
    `[NEEDS CLARIFICATION: always-on line numbers]`; alternative: a
    `Settings` key, default on).
  - Regular expressions out of the find bar (`plan.md` §F,
    `[NEEDS CLARIFICATION: regular expressions out]`; alternative: a
    third toggle in the bar).
  - The small decisions taken without a marker: wash colors
    (`hover()`/`accent()`), the bar under the text, the `Ctrl+F` key,
    the reload mapping of `Dialogs::ask` (Yes loads, No and Cancel
    keep), the 150 ms debounce, "same place" = the cursor's line
    (`plan.md` §C, §D, §G). The owner may overrule any of them at the
    plan review; the tests pin behaviour, not wording, so each costs
    little to change.
- **Tier:** M — re-estimated honestly with the table of
  `spec-workflow.md`: six files in the run (§N), about 450 product and
  420 test lines; S's bands (fewer than 5 files, under 300 LOC) are
  exceeded, M's are met; ceilings not strained (11 requirements, 12
  acceptance criteria against 16/16; `plan.md` §Q). The roadmap's M
  stands.
- **Route:** A (main-direct, late-branch). Nothing created at plan
  time; the run pushes to `main`.
- **Mode:** tdd (RED -> GREEN -> REFACTOR, requirement by requirement),
  per `quality.yaml` `constitution.development_mode`.
- **Design route:** not triggered — no new screen or frontend
  deliverable beyond a bar and a margin inside the existing window,
  coloured from the existing theme tokens (the `SPEC-PALETTE-001`
  reasoning).
- **Research:** one read-only pass over `ViewerWindow.{h,cpp}`,
  `Highlighter.{h,cpp}`, `Theme.{h,cpp}`, `Dialogs.{h,cpp}`,
  `Settings.{h,cpp}`, `CommandLine.cpp`, `PaneWidget.{h,cpp}` (the
  watcher precedent), `MainWindow.cpp` (the F3/F4 path), `tests/viewer.cpp`,
  `tests/helpers.h`, `CMakeLists.txt`, `README.md`, and the
  `SPEC-THUMB-001` branch diff, written to `research.md`. Read on
  `main` at `5316d24` (the merge of `SPEC-OPS-002`).
- **Baseline** (measured 2026-12-05, offscreen, the existing
  `build/bin` binaries, rebuilt 15:29 from `5316d24` — fresh, not
  stale): `test_viewer` `Totals: 25 passed, 0 failed, 0 skipped`
  (23 slots); `test_mainwindow` 52; `test_fileview` 18; suite **18
  programs** (`CMakeLists.txt:147-149` — the roadmap's "17" is stale
  since OPS-002 merged). Expected after the run: viewer +12 slots ->
  37 passed, the neighbours unchanged, re-measured at M0.
- **Other SPECs in flight, and the coexistence answer** (`plan.md` §0,
  `research.md` §7):
  - `SPEC-THUMB-001` (running, `WT-thumb-images`): deliberately **not**
    in `depends_on`. Its branch touches no line this SPEC touches —
    `ViewerWindow.{h,cpp}`, `Theme.{h,cpp}` and `tests/viewer.cpp` are
    absent from `git diff main...WT-thumb-images`, read directly, not
    assumed (the roadmap's "may touch `ViewerWindow`" is stale; its
    image viewer is a sibling class, `ImageViewerWindow`). The whole
    overlap is `CMakeLists.txt`'s viewer block: both insert lines in
    the same alphabetical gap (`:61-62`) — textual, resolved by
    whoever merges second. The run may start before or after the
    THUMB merge.
  - `SPEC-HEX-001` (not planned): nothing shared; the mode enum stays
    two values, the new features attach to the text widget, and no
    branch point is pre-built for it (`spec.md` §G).
  - `SPEC-UNDO-001` and the other plans live in this checkout: none
    touches `src/viewer` or `tests/viewer.cpp`.
- **Phase 4 mode selection — solo (`serial`).** One implementer:
  gutter -> bar -> replace -> watcher build on each other.
  Recommended invocation: `/moai run SPEC-EDIT-001 --solo`.
- **Naming:** `SPEC-EDIT-001`, the roadmap's proposed ID; requirements
  `REQ-EDIT-001..011` (prefix unused elsewhere); frontmatter carries
  `status: planned` as `SPEC-UNDO-001` and `SPEC-PALETTE-001` do, and
  `phase: "v0.3.1 target"`, the release label the sibling window SPECs
  carry (a stage name would violate the schema's prohibited values).
- **Artifact set:** `spec.md`, `plan.md`, `acceptance.md`,
  `spec-compact.md`, `research.md`, `progress.md`. No `interview.md`
  (replaced, above), no `tasks.md` (written by the run), no `design.md`
  (Tier M is three artifacts; design not triggered).
- **Where the brief and the code disagreed, the code won:**
  - "Check first: whether the editor has a find dialog today" — there
    is no find, no replace, no line numbers and no file watching in
    the window at all (`research.md` §2); the README's silence and the
    code agree.
  - The brief's "Depends on: SPEC-VIEW-001" is satisfied by history
    (VIEW-001 is merged; nothing of it is pending), so `depends_on`
    stays empty and the THUMB question is answered by the diff instead
    of by the roadmap's guess.
  - The suite is 18 programs, not the roadmap's 17 (OPS-002 merged on
    `5316d24` while this plan was being written).
- **Qt facts taken from documentation or memory, to probe at M0**
  (`research.md` §8, each with a fallback in `plan.md`): the line-number
  area painting offscreen (the Code Editor shape); `extraSelections`
  read-back; `QTextDocument::find` flags and null-at-end wrapping;
  `QFileSystemWatcher` on a single file offscreen, and the
  replace-by-rename watch drop; the shortcut context that keeps the
  main window's `Ctrl+F` out of the viewer; Esc delivery to the field
  (already proven by the passing `test_commandline` — the CommandLine
  shape is reused, so only the bar's order needs the test).
- **Plan audit: NOT RUN.** The independent plan-auditor was not
  available to this session, and no `general-purpose` stand-in was
  spawned for it; **no audit verdict exists for these documents and
  none is claimed.** What was done instead: one self-review pass
  against the plan-phase checklist (below). The Phase 1 Plan Audit
  Gate at `/moai run` therefore re-executes; its verdict is the first
  real audit of these documents.
- **No file outside `.moai/specs/SPEC-EDIT-001/` was touched;** no
  build, no state-changing git command (only `git status`, `git log`,
  `git diff`, `git grep`, `git branch --show-current`, and runs of the
  existing test binaries).

## Self-review pass, 2026-12-05 (checklist items and what was found)

- All 11 requirements in GEARS form, no "should"/"might", no legacy
  IF/THEN (grepped) — checked; one requirement text (REQ-EDIT-009's
  once-per-change clause) tightened during writing.
- Out of Scope present with four `### Out of Scope — <topic>`
  sub-headings and `-` bullets (`spec.md` §G) — present from the start.
- `[NEEDS CLARIFICATION]` markers only in `plan.md` (§E, §F): the two
  marker tokens a first draft had put in `spec-compact.md`'s decisions
  list were replaced by plain references to `plan.md` §E/§F (the skill
  forbids markers outside plan/research); `spec.md` and
  `acceptance.md` carry none.
- Every acceptance criterion maps to one named test slot in a named
  program; traceability complete — all 11 requirements covered, no
  unbacked criterion (`acceptance.md` §D.3).
- **Four findings fixed during the pass:**
  1. `CMakeLists.txt` insertion point: alphabetical order in the
     viewer block puts `NumberedTextEdit` between `Highlighter.h`
     (`:61`) and `ViewerWindow.cpp` (`:62`), not "before
     `Highlighter.cpp`" — corrected in `plan.md` §H, §0 and
     `research.md` §7.
  2. The §K "save untouched" check claimed "no removed line" in
     `ViewerWindow.cpp`, but the constructor swap of §B removes
     exactly one (`m_text = new QPlainTextEdit;`) — the check now
     expects that one line and greps that `save`/`decode` appear in no
     diff hunk.
  3. `acceptance.md` AC-008 cited a bare `:762-788` — now
     `tests/viewer.cpp:762-788`; the "second Redo-like step" sentence
     replaced by the one-undo-step property it meant.
  4. `spec-compact.md` markers (item 3 above).
- Citations re-checked against the sources read this session while
  writing the tables; the slot count of `tests/viewer.cpp` (23) and
  the Totals arithmetic (23 + 2 = 25 measured; +12 -> 37) verified
  against today's run, not the sources alone.
- Consistency spec.md §F <-> acceptance.md §D <-> plan.md §I: same 12
  names, same requirement mapping, same milestone grouping.
- No worktree, no branch, no state-changing git command in this phase.

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set: spec.md, plan.md, acceptance.md, research.md,
  spec-compact.md, progress.md.
- SPEC ID check: `SPEC-EDIT-001` (directory
  `.moai/specs/SPEC-EDIT-001/`, unique; not verified with the `moai`
  tool in this session).
- Requirements: 11 (REQ-EDIT-001..011); ceiling 16 for Tier M.
- Acceptance criteria: 12 (AC-001..012); ceiling 16.
- `[NEEDS CLARIFICATION]` markers: two, both in `plan.md` with
  recommendations and alternatives — always-on line numbers (§E),
  regular expressions out (§F).
- Audit: **not run** — no plan-auditor verdict exists; the self-review
  pass above is the only review these documents have had. The roadmap
  row should keep saying "self-reviewed only" until the Phase 1 gate
  or a later session audits them.
- plan_complete_at: 2026-12-05
- plan_status: audit-ready

## §E.2 Run-phase Evidence

_<pending run-phase>_

## §E.3 Run-phase Audit-Ready Signal

_<pending run-phase>_

## §E.4 Sync-phase Audit-Ready Signal

_<pending sync-phase>_
