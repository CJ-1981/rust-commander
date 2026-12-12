# SPEC-HEX-001 — Progress

## Plan-phase record

- **Picked from the roadmap** on 2026-12-05: stage D's HEX-001; the
  "In progress" row was added for this session by the orchestrator
  before the artifacts were written (it names this background-agent
  session). The SPEC ID is the proposed one (`HEX-001` ->
  `SPEC-HEX-001`); nothing to add to the roadmap's "Crossing out"
  section.
- **Interview: replaced, not skipped.** This session cannot reach the
  owner (a subagent cannot prompt), so the Rule 5 Socratic interview was
  replaced by the roadmap brief plus recommended defaults. The defaults,
  each marked in `plan.md` with its alternative:
  - The keys: `Shift+F3`, free everywhere grepped; `Ctrl+Alt+T`
    (Ferry's text-switch key) is taken here — Terminal
    (`plan.md` §D, `[NEEDS CLARIFICATION: the keys]`; alternatives:
    `Ctrl+Alt+H`, or no key).
  - `F3` on a non-text file shows hex, the open-with button still there
    (`plan.md` §E, `[NEEDS CLARIFICATION: what F3 shows for a non-text
    file]`; alternative: keep today's placeholder, hex only by
    `Shift+F3`).
  - The copy format: the row as shown — offset, pairs, characters
    (`plan.md` §F, `[NEEDS CLARIFICATION: the copy format]`;
    alternatives: pairs only, raw bytes, a per-copy choice).
  - The copy bound (added at the audit revision): a copy is limited to
    the first 4,096 marked rows — 64 KiB of the file's bytes at sixteen
    bytes a row — and a larger marking copies its first rows with the
    window saying so (`plan.md` §F, `[NEEDS CLARIFICATION: the copy
    bound]`; alternatives: a byte-based bound — the same 64 KiB — or
    copy restricted to the shown rows).
  - The switch: a Text/Hex control in the hex window, with hand-over
    (open the other face, close this one); no switch in the text window
    (`plan.md` §G, `[NEEDS CLARIFICATION: the switch and the hand-over]`;
    alternatives: both stay open; a switch in `ViewerWindow` too).
  - The small decisions taken without a marker: separate window + a
    model-backed `QTableView` (`plan.md` §B); pages of 4 KiB, cache
    capped at 128 pages, the renderer's spelling (lowercase hex, `'.'`
    placeholder, 8-digit offsets) (`plan.md` §C); 760×560, the title,
    the fallback row's shape, the button not closing the window,
    zero-byte files as an empty table, go-to-offset out (`plan.md` §G).
    The owner may overrule any of them at the plan review; the tests pin
    behaviour, not wording, so each costs little to change.
- **Tier:** M — re-estimated honestly with the table of
  `spec-workflow.md`: eleven files in the run (plan.md §N), about 400
  product and 450 test lines; S's bands (fewer than 5 files, under 300
  LOC) are exceeded, M's are met; ceilings not strained (11 requirements,
  11 acceptance criteria against 16/16; plan.md §Q). The roadmap's M
  stands.
- **Route:** A (main-direct, late-branch). Nothing created at plan time;
  the run pushes to `main` — **after `SPEC-THUMB-001` reaches
  `completed`** (the depends_on pre-flight's strict fulfillment;
  plan.md §0, §P).
- **Mode:** tdd (RED -> GREEN -> REFACTOR, requirement by requirement),
  per `quality.yaml` `constitution.development_mode`.
- **Design route:** not triggered — no new screen or frontend deliverable
  beyond one window painted from the existing theme tokens and the app's
  own `QTableView` style-sheet rules (the `SPEC-EDIT-001` reasoning; the
  window carries no novel visual design).
- **Research:** one read-only pass over `ViewerWindow.{h,cpp}`,
  `Highlighter.h`, `Theme.{h,cpp}`, `Dialogs.h`, `Settings.h`,
  `PaneWidget.{h,cpp}` (the F3/F4 signals), `FileView.cpp` (Enter),
  `MainWindow.{h,cpp}` (actions, menus, `showViewer`, `refreshActions`,
  key row, `closeEvent`, `zoomText`), `Shell.h`, `CMakeLists.txt`,
  `tests/viewer.cpp`, `tests/mainwindow.cpp`, `tests/clipboard.cpp`,
  `tests/helpers.h`, `README.md` (keyboard reference), and the
  `SPEC-THUMB-001` branch (`git diff main...WT-thumb-images`,
  `git show WT-thumb-images:<path>` for `MainWindow.cpp`,
  `ImageViewerWindow.{h,cpp}`, `tests/imageviewer.cpp`,
  `tests/mainwindow.cpp`, `CMakeLists.txt`, `Settings.h`), written to
  `research.md`. Read on `main` at `b5fdc0b` (whose `src/`, `tests/`,
  `CMakeLists.txt` are content-identical to `5316d24` — verified with
  `git diff 5316d24 HEAD`).
- **Baseline** (measured 2026-12-05, offscreen, the existing
  `build/bin` binaries, built 15:29-15:30 from sources identical to
  `HEAD` — fresh, not stale): `test_viewer` `Totals: 25 passed, 0
  failed, 0 skipped` (23 slots); `test_mainwindow` `Totals: 52 passed`;
  `test_clipboard` `Totals: 4 passed` (the offscreen clipboard, the
  copy tests' ground). Suite **18 programs** (`CMakeLists.txt:212-214`).
  Expected after the run: `test_hex` new (8 slots -> 10 passed),
  `test_mainwindow` +3 -> 55 on today's baseline, the neighbours
  unchanged — absolutes re-measured at M0 on the run's `main`, which
  will carry THUMB-001's own additions. (Re-measured at the audit
  revision, 17:20 binaries, TABS-001 and COLS-001 merged: mainwindow
  **58**, viewer **25**, clipboard **4**; the Totals rule re-pinned as
  slots + 1, so `test_hex` expects **9** — see the plan-audit record
  below and plan.md §I.)
- **Other SPECs in flight, and the coexistence answer** (plan.md §0,
  `research.md` §9):
  - **`SPEC-THUMB-001`** (`depends_on`): **merged by now** (see the re-pin of 2026-12-12 below); at draft time in `depends_on` because its
    branch rewrote `showViewer` — the exact function the hex branch
    inserts into — and adds helpers and programs to
    `tests/mainwindow.cpp` and `CMakeLists.txt`. **Runs first**: it is
    already run-complete on `WT-thumb-images`, waiting for its merge and
    sync; this run starts on its merged `main`. A hex branch inserted
    before that merge would be written against a function that then
    changes shape under it.
  - **`SPEC-EDIT-001`**: deliberately **not** in `depends_on` — the hex
    view is a separate window that has neither EDIT-001's line-number
    margin nor its find bar, and this SPEC opens, edits or watches no
    `ViewerWindow`; the only shared file is `CMakeLists.txt`'s viewer
    block, adjacent lines (hex before `Highlighter.cpp`, EDIT between
    `Highlighter.h` and `ViewerWindow.cpp`), resolved by whoever merges
    second — the same discipline EDIT-001's §0 records for its THUMB
    adjacency. Either order works; no EDIT decision is contradicted.
  - **`SPEC-PALETTE-001`**: adjacent `MainWindow.{h,cpp}` lines (its
    action and menu entry; this SPEC's File-menu line and `Actions`
    field); no semantic overlap; whoever merges second re-reads.
  - `SPEC-SORT-001`, `SPEC-PANELS-001`, `SPEC-DIRCMP-001`,
    `SPEC-CLIPHIST-001`, `SPEC-FLAT-001`, `SPEC-ARCH-001`: none touches
    `src/viewer` or the lines of plan.md §H. (`SPEC-UNDO-001` was listed
    here at draft time; the audit revision corrected that — its plan
    modifies `MainWindow.{h,cpp}`, `PaneWidget.{h,cpp}` and
    `CMakeLists.txt`, adjacent regions, and now carries its own
    adjacency sentence in plan.md §0 and `research.md` §9, as do the
    meanwhile-merged TABS-001 and COLS-001.)
- **Phase 4 mode selection — solo (`serial`).** One implementer: model
  -> window -> wiring build on each other, and the M0 probe's answers
  feed M1's first test. Recommended invocation:
  `/moai run SPEC-HEX-001 --solo` (after THUMB-001 is `completed`).
- **Naming:** `SPEC-HEX-001`, the roadmap's proposed ID; requirements
  `REQ-HEX-001..011` (prefix unused elsewhere); frontmatter carries
  `status: planned` as the sibling plans do, and `phase: "v0.3.1
  target"`, the release label the sibling window SPECs carry (a stage
  name would violate the schema's prohibited values).
- **Artifact set:** `spec.md`, `plan.md`, `acceptance.md`,
  `spec-compact.md`, `research.md`, `progress.md`. No `interview.md`
  (replaced, above), no `tasks.md` (written by the run), no `design.md`
  (Tier M is three artifacts; design not triggered).
- **Where the brief and the code disagreed, the code won:**
  - The brief's "a branch in the F3 path in `PaneWidget`" — the F3
    branch lives in `MainWindow` (`showViewer`, `MainWindow.cpp:854-862`);
    `PaneWidget`'s `viewRequested`/`editRequested` signals are connected
    but never emitted (`research.md` §3).
  - The brief's "Depends on: `SPEC-VIEW-001`" is satisfied by history
    (VIEW-001 is merged; nothing of it is pending), so `depends_on`
    carries THUMB-001 only.
  - Ferry's `Ctrl+Alt+T` / `Ctrl+Alt+H` switch keys are not usable as-is
    here: `Ctrl+Alt+T` is Terminal (`MainWindow.cpp:465`), and
    `Cmd+Option+H` is macOS's Hide Others — hence `Shift+F3` as the
    recommendation (`research.md` §6).
  - The "files of many gigabytes" demand meets `QAbstractItemModel`'s
    `int` `rowCount`: sixteen bytes a row caps the model at about 32 GiB,
    so the cap and its refusal are stated in `spec.md` §D and
    REQ-HEX-009 rather than left silent.
- **Qt facts taken from documentation or memory, to probe at M0**
  (`research.md` §10, each with a fallback in plan.md §L): the lazy
  `data()` contract and huge `rowCount()` under a real `QTableView`;
  `QFile::seek`+`read` at an offset; the view's built-in key walk
  (arrows/PageUp/PageDown/Home/End) offscreen; `selectedRows()`
  read-back; the per-window `Ctrl+C` scope; the fixed font and what
  `applyTextScale`'s loop really leaves on a fixed-font widget (the
  viewer's `m_text` probed first, mirrored — plan.md §L H-4); the
  `grab()` paint smoke; the scrollbar at near-`INT_MAX` rows (a
  throwaway fake model).
- **Plan audit: NOT RUN** (at the time of that bullet — superseded the
  same day: iteration 1 ran, FAIL 0.81, and its findings are applied;
  see the iteration-1 bullet below). The independent plan-auditor was
  not available to the drafting session, and no `general-purpose`
  stand-in was spawned for it then; one self-review pass against the
  plan-phase checklist was done instead (below).
- **No file outside `.moai/specs/SPEC-HEX-001/` was touched;** no build,
  no state-changing git command (only `git status`, `git log`,
  `git diff`, `git show`, `git grep`, `git branch --show-current`, and
  runs of the existing test binaries).

## Plan-audit record

- **Plan audit, iteration 1** (`.moai/reports/plan-audit/`\
  `SPEC-HEX-001-review-1.md`, at the audit's HEAD, before this
  revision): **FAIL**, 0.81 against the 0.80 a Tier M SPEC needs. The
  score clears the threshold; **2 BLOCKING, 1 MAJOR and 8 MINOR
  findings** carry the verdict. Findings applied in place on
  2026-12-05:
  - **B-1 — `Shift+F3` on a folder opened a hex window that said the
    folder could not be read.** Applied: the action now carries
    `showViewer`'s `exists() && isFile()` gate — a folder or a missing
    path under the cursor leaves `a.hexView` disabled and triggering it
    opens nothing (REQ-HEX-005 rewritten; plan.md §D's wiring and the
    §H `refreshActions` row); `spec.md` §G's false "the routing gate
    already excludes them" corrected (the gate lives in `showViewer`'s
    body, and the View action is enabled on folders — the precedent
    `reviewViewOnAFolderOpensNothing`, `tests/mainwindow.cpp:1282`);
    AC-005 gained the folder-under-cursor case.
  - **B-2 — the copy was unbounded.** Applied: REQ-HEX-007 and AC-007
    bound a copy at the first 4,096 marked rows (`kMaxCopyRows`; 64 KiB
    of the file's bytes), the note says the copy was cut at the bound,
    and the counters prove no path reads every page; select-all reads
    nothing (a range), a scrollbar drag only its shown pages (REQ-HEX
    unchanged on the read side, §E and plan.md §C state it). The bound
    and its unit are marked `[NEEDS CLARIFICATION: the copy bound]` in
    plan.md §F — default kept.
  - **M-1 — the coexistence map omitted TABS-001 and COLS-001.**
    Applied: plan.md §0 and research.md §9 carry both with their merge
    commits and per-file effects (TABS `efb7a99`: the `reopenTab` field
    in the `Actions` struct, +33 `MainWindow.cpp` lines, +104 test
    lines / +3 slots, +2 `CMakeLists`; COLS `7e5cc5d`: +17
    `MainWindow.cpp` lines, +123 test lines / +3 slots); H-1 extended;
    the map now says the §H citations are re-pinned on the merged
    `main` and the only remaining wait is THUMB-001. UNDO-001, whose
    plan touches `MainWindow.{h,cpp}`, gained its adjacency sentence.
  - **m-1** — the sibling-window shape re-cited to
    `ImageViewerWindow.cpp:139-142` in `spec.md` §B, plan.md §G and
    `research.md` §4; the other branch citations re-pinned to today's
    `WT-thumb-images` (`:176-186`, `:412-426`, `:26-27`,
    `MainWindow.cpp:1216-1232`, the test helpers `:146-165`, the routing
    test `:1550`), each marked read 2026-12-05 with M0 re-reading.
  - **m-2** — the Totals arithmetic pinned as **declared slots + 1**
    (`initTestCase`, no `cleanupTestCase` — the house shape,
    `tests/mainwindow.cpp:215`, `:329`): `test_hex` 8 slots -> **9**
    (not 10); M1 -> 4, M2 -> 8, M3 -> 9; `test_mainwindow` 58 + 3 ->
    **61**. Written into plan.md §H/§I/§J/§K, acceptance.md head/§D.5/
    §D.6, `spec-compact.md`, research.md §7.
  - **m-3** — the renderer's short/empty-page rule stated (plan.md §C;
    rows past a shrank file render the offset with empty byte columns,
    nothing invented) and pinned by AC-002's truncate case.
  - **m-4** — the share expectation stated (plan.md §C: viewing never
    stops a write; the Windows share question is a person's hand check
    beside H-10's) and the slow-media residual added to plan.md §M;
    acceptance.md §D.4/§D.5 name the Windows checks.
  - **m-5** — REQ-HEX-009 and plan.md §C name the too-big message:
    readable, so "too large", not "could not be read" (also `spec.md`
    §B); still guard-tested-free (§D.4 records the wording as stated,
    not asserted).
  - **m-6** — AC-009's "keys do nothing harmful" made binary: after the
    key the window is still shown, the message and button are
    unchanged, the table still has no rows; Esc closes.
  - **m-7** — AC-002 now walks past the 128-page cache so the FIFO
    eviction runs under the bound (`pagesLoaded()` caps at 128), and
    plan.md §L H-11 names the coarse fallback for `research.md` §10-1
    (revert toward the rejected hand-painted alternative — a re-plan
    decision for the owner).
  - **m-8** — plan.md §G's "one window per face at a time" reworded to
    per hand-over (stacked windows stay house-tolerated), and the
    unsaved-editor answer named: the hand-over opens a fresh viewer,
    asks nothing, touches no other window; the editor's close question
    is pre-existing `ViewerWindow` behaviour. Pinned by AC-008's
    edited-editor case.
  - **Re-pinned with the findings** (drift, not defect): the before
    counts re-measured on the 17:20 binaries (sources of `7e5cc5d`):
    `test_mainwindow` **58** (the draft's 52 was pre-TABS; TABS +3
    slots, COLS +3), `test_viewer` **25**, `test_clipboard` **4**,
    `test_panewidget` **66**, `test_fileview` **25**, suite **18**
    programs; every `file:line` citation of `MainWindow.cpp`,
    `MainWindow.h`, `PaneWidget.h`, `CommandLine.cpp`, `CMakeLists.txt`
    and `README.md` re-opened on `main` `c280091` and corrected.
  - Applied on 2026-12-05 by the revising session; **iteration 2 has
    not been run**, and no verdict is claimed for the revision.

## Self-review pass, 2026-12-05 (checklist items and what was found)

- All 11 requirements in GEARS form, no "should"/"might", no legacy
  IF/THEN (grepped the three documents for "should", "might", " IF ").
- Out of Scope present with four `### Out of Scope — <topic>`
  sub-headings and `-` bullets (`spec.md` §G) — present from the start.
- `[NEEDS CLARIFICATION]` markers only in `plan.md` (§D, §E, §F, §G —
  four): `spec.md`, `acceptance.md` and `spec-compact.md` carry none;
  `spec-compact.md`'s decisions list references the markers instead of
  repeating them (the skill forbids markers outside plan/research).
- Every acceptance criterion maps to one named test slot in a named
  program; traceability complete — all 11 requirements covered, no
  unbacked criterion (`acceptance.md` §D.3).
- Frontmatter: all 12 required fields present, canonical names, no
  snake_case aliases; `status: planned`; `phase: "v0.3.1 target"` (a
  release label, not a stage name); `tier: M`; `depends_on:
  [SPEC-HEX-001]`'s one entry spelled as a full SPEC ID.
- Consistency spec.md §F <-> acceptance.md §D <-> plan.md §I: same 11
  names, same requirement mapping, same milestone grouping; the Totals
  arithmetic (8 hex slots + 2 = 10; mainwindow 52 + 3 = 55) checked
  against today's measured runs, not the sources alone.
- The two totals claims are delta-claims: the mainwindow absolute moves
  under THUMB-001's merge, and both the plan (§I) and the acceptance
  head say so; `test_viewer` is claimed only as "unchanged".
- **Findings fixed during the pass:**
  1. `spec-compact.md`'s decisions list carried the four bracketed
     `[NEEDS CLARIFICATION: ...]` tokens; the skill forbids markers
     outside plan/research (the slip `SPEC-EDIT-001`'s own pass caught).
     Replaced by plain references to the `plan.md` sections.
  2. REQ-HEX-010 promised the placeholder characters painted in the
     quiet color, but column 2 is one cell — per-character two-tone
     coloring inside a cell would need a delegate the plan's data-role
     design does not provide. The requirement was corrected to what the
     design delivers (offsets quiet, bytes and their characters —
     placeholders included — in the text color), in `spec.md`, `plan.md`
     §H, `acceptance.md` AC-010 and `spec-compact.md`; the two-tone idea
     is recorded among plan.md §M's residuals as a review finding, not
     a gate.
  3. The §K frozen-code check grepped only for removed lines in
     `ViewerWindow.cpp`; tightened to expect the file byte-identical
     (no `-` and no `+` line).
  4. AC-010's wording could have been read as asserting the selection
     color offscreen; §D.4 names the scheme's selection colors as a hand
     check and AC-010's row says so.
  5. plan.md §H's `CMakeLists.txt` row says explicitly that the viewer
     block starts at `:62` on THUMB's merged `main` (M0 re-reads), not
     only `:60` today.
- Citations re-checked against the sources read this session while
  writing the tables; the branch citations are marked "read on the
  branch" where they are (`research.md` §4).
- No worktree, no branch, no state-changing git command in this phase.

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set: spec.md, plan.md, acceptance.md, research.md,
  spec-compact.md, progress.md.
- SPEC ID check: `SPEC-HEX-001` (directory
  `.moai/specs/SPEC-HEX-001/`, unique; not verified with the `moai`
  tool in this session).
- Requirements: 11 (REQ-HEX-001..011); ceiling 16 for Tier M.
- Acceptance criteria: 11 (AC-001..011); ceiling 16.
- `[NEEDS CLARIFICATION]` markers: five, all in `plan.md` only (grepped:
  `spec.md`, `acceptance.md`, `spec-compact.md` carry none) with
  recommendations and alternatives — the keys (§D), F3 for a non-text
  file (§E), the copy format and the copy bound (§F, two markers), the
  switch and the hand-over (§G).
- Audit: **iteration 1 FAIL, 0.81** (`.moai/reports/plan-audit/`
  `SPEC-HEX-001-review-1.md`, 2 BLOCKING, 1 MAJOR, 8 MINOR); the
  findings were applied in place on 2026-12-05 (see the plan-audit
  record above). **Iteration 2 has not been run** — no verdict exists
  for the revised documents.
- plan_complete_at: 2026-12-05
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
