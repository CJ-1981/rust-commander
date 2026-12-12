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
  - The reload mapping of `Dialogs::ask` (Yes loads; No and Cancel
    keep) started as a small decision and was **promoted to a marked
    owner question by audit 1** (m-2): a question that can end in
    destroyed work does not carry two identical answers silently —
    `plan.md` §D step 4 now carries the marker, the default and the
    alternative.
  - The small decisions still taken without a marker: wash colors
    (`hover()`/`accent()`), the bar under the text, the `Ctrl+F` key,
    the 150 ms debounce, "same place" = the cursor's line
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
  programs** (`CMakeLists.txt:149-151` — the roadmap's "17" is stale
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
- **Plan audit at writing time: not run.** The independent plan-auditor
  was not available to that session, and no `general-purpose` stand-in
  was spawned for it; what was done instead was one self-review pass
  against the plan-phase checklist (below). Superseded the same day by
  the iteration 1 record just below.
- **Plan audit, iteration 1** (`.moai/reports/plan-audit/`\
  `SPEC-EDIT-001-review-1.md`, run on 2026-12-05 after the TABS merge
  `efb7a99` landed): **FAIL**, 0.81 against the 0.80 a Tier M SPEC
  needs — the score clears the threshold and one BLOCKING defect
  carries the verdict. Counts: 11 requirements, 12 acceptance criteria
  (ceilings 16/16); **1 BLOCKING, 2 MAJOR, 6 MINOR**, all applied in
  place on 2026-12-05:
  - **B-1 (critical) — AC-007's Then column inverted**
    (`acceptance.md` §D; against plan.md §I and REQ-EDIT-006): a
    case-sensitive search for `word` cannot match `Word`, yet the
    column said "case on: `Word` only". Applied: the Then column now
    reads case on → `word` and the `word` inside `wordy`, not `Word`;
    both on → `word` only (whole words → `Word` and `word`, not
    `wordy`, which was already right); plan.md §I's slot row spells
    the same four cases so acceptance.md and plan.md agree word for
    word.
  - **M-1 (major) — the own-save no-op comparison never holds for a
    CRLF file** (plan.md §D step 2): `decode()` does no end-of-line
    conversion, so a CRLF file decodes to text still holding `\r\n`
    while the document holds `\n` — the decoded-versus-shown equality
    failed for exactly the files where endings matter, and the
    window's own save would have reset the document and wiped its undo
    stack. Applied: step 2 rebuilt to compare in one direction only —
    the bytes the window would save for the shown text (through
    `save()`'s own encoding and line-ending rules,
    `ViewerWindow.cpp:154-169`, mirrored because `save()` is frozen)
    against the file's bytes — with the contract stated: the window's
    own save is never an outside change, asks nothing, clears no undo
    history. A `@MX:WARN` pins the mirrored rules; AC-011 gained a
    `\r\n` window and a Latin-1 window (save, wait out the watcher, no
    question, undo stack alive, bytes intact).
  - **M-2 (major) — no designed seam hid the margin for a non-text
    file** (plan.md §B/§H vs AC-003 and REQ-EDIT-001): the widget is
    built at `:73`, before `m_isText` is known at `:95-98`. Applied:
    `setNumbersVisible(bool)` designed in §B's class sketch (off =
    area hidden, width 0), called by the constructor beside
    `setReadOnly` (`:124`) with `m_isText` through the
    `NumberedTextEdit *` local; §H's rows name the seam and the call
    site; AC-003 exercises the zero width.
  - **m-1** — §H cited the bar row's site as "after `:92`", which
    would place it below the wrap/note row and contradict §C/§G.
    Applied: §H now cites the site as between `:77`
    (`layout->addWidget(m_text, 1)`) and the row block `:79-92`.
  - **m-2** — No and Cancel are one answer on a question that can end
    in destroyed work. Applied: promoted to the third
    `[NEEDS CLARIFICATION]` marker (plan.md §D step 4; default: both
    keep and both re-ask; alternative: Cancel silences re-asking until
    the window closes), pointed at from `spec.md` §D's constraints
    bullet; the vacuous "not now" wording left `acceptance.md` §D.1.
  - **m-3** — wrapped lines were never addressed for the margin.
    Applied: §B states one number per logical line, at the block's
    first visual row, right-aligned there (wrap is on by default in
    the viewer, `:83`).
  - **m-4** — a change arriving while the unsaved-changes question is
    open was implicit and untested. Applied: §D step 4 states the
    re-entrancy guard (production `QMessageBox::exec()` pumps events;
    the guard marks the decision stale and re-arms the debounce once
    the modal returns); AC-010 pins what offscreen reaches — two
    rewrites inside one debounce window are one question about the
    newest bytes; acceptance.md §D.4 records the mid-modal delivery as
    a code-read item.
  - **m-5** — §E's "the owner's choice changes one constructor line,
    not a criterion" overstated. Applied: reworded — an overrule
    rewrites REQ-EDIT-001's always-on clause and AC-001's expectations
    with the constructor line.
  - **m-6** — the CMake insertion point disagreed (`:60`/`:61-62`).
    Applied: all three places now say `:63-64` on the day's `main`
    (the gap moved with the TABS merge: `Highlighter.h` `:63`,
    `ViewerWindow.cpp` `:64`).
  - **Beyond the findings, re-pinned on the day's `main`** (the
    audit's drift note made mandatory): every `file:line` re-opened —
    `ViewerWindow.{h,cpp}`, `Theme.{h,cpp}`, `Highlighter.h`,
    `CommandLine.cpp`, `tests/viewer.cpp`, `tests/helpers.h` unchanged
    since `5316d24` (`git diff` empty), their citations standing;
    `PaneWidget.{h,cpp}`, `MainWindow.cpp`, `CMakeLists.txt`,
    `README.md`, `Settings.h` re-pinned (the TABS merge and neighbours
    moved them); THUMB's lines read on `WT-thumb-images` and cited as
    such (`showViewer`'s image branch at its `MainWindow.cpp:929-932`).
    The before-counts re-measured on the current binaries:
    `test_viewer` **25** unchanged; `test_mainwindow` **58**,
    `test_fileview` **25** (the plan's 52/18 predate TABS's new
    tests); suite 18 programs on `main` (`CMakeLists.txt:149-151`).
    `depends_on` stays empty with the reason written into plan.md §0:
    VIEW-001's dependency is satisfied by history; THUMB's F3/F4
    rework lives in `MainWindow.cpp`/`PaneWidget.cpp`, files this SPEC
    does not modify; the shared `CMakeLists.txt` gap is a merge-order
    note, not a dependency.
  - **Findings applied in place on 2026-12-05; iteration 2 has not
    been run**, and no verdict is claimed for this revision.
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
- `[NEEDS CLARIFICATION]` markers: three, all in `plan.md` with
  recommendations and alternatives — always-on line numbers (§E),
  regular expressions out (§F), the reload question's No and Cancel
  (§D step 4, added by audit 1).
- Audit: **iteration 1 FAIL (0.81), all findings applied in place on
  2026-12-05** (see the record above); **iteration 2 has not been
  run** — no verdict exists for the revised documents and none is
  claimed. The Phase 1 Plan Audit Gate at `/moai run` re-executes.
- plan_complete_at: 2026-12-05
- plan_status: audit-ready (revision pending its iteration 2)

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
