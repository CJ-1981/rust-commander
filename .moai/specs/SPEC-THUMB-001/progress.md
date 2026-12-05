# SPEC-THUMB-001 — Progress

## Plan-phase record

- **Tier:** L (about 24 files; §J adds 10 new files — three source
  pairs, two test programs, two icons — milestones M0-M7; ceilings 25
  REQ / 25 AC, and the SPEC counts **22 primary** acceptance criteria,
  its 14 edge cases being sub-cases of the primaries, not separate
  entries against the ceiling). **Route:** B (PR route; late-branch, nothing created at plan
  time). **Mode:** tdd (RED -> GREEN -> REFACTOR, requirement by
  requirement).
- **Interview:** skipped. The owner's decisions were given as binding
  (thumbnails in both places; an image viewer on `F3`/`F4` with
  `Enter` unchanged; formats from `QImageReader`; memory + disk cache;
  per-session switch following the folder-sizes pattern; tile edge
  48..256 stored, default 128; `Ctrl+1`; CI and deployers ship the
  image format plugins). One question — the switch model, and with it
  whether `Ctrl+1` is gated behind the switch — was carried as an
  open-question marker in the first draft and **was answered by the
  owner during audit iteration 1** (2026-11-29): option (a), a
  per-pane, per-session Thumbnails switch with `Ctrl+1` working only
  while it is on (`plan.md` §B, "Decided").
- **Design:** skipped (no design.md; the look of tiles and thumbnails
  is specified by measurements in `acceptance.md` and checked in
  review). The Tier L artifact set in `spec-workflow.md` names
  design.md; the repository's house style (`SPEC-VIEW-001`,
  `SPEC-CLIP-001`) carries none. **The orchestrator accepted this
  deviation for this SPEC** (stated by the orchestrator with the audit
  findings of iteration 1).
- **Worktree / branch:** none created. Plan runs in the main checkout
  per the worktree rule (plan phase must execute in the main checkout).
- **Phase 1 — SKIP.** No worktree, no branch.
- **Working tree (not clean):** HEAD `f3900bf` (clipboard work
  committed). Untracked: `.moai/specs/SPEC-PATH-001/`,
  `.moai/specs/SPEC-VIEW-001/`, three `.moai/state/routing-pending-*.json`.
  The run phase starts from this tree and must leave the two SPEC
  directories as it finds them (checksums in M1, `plan.md` §I).
- **Phase 4 mode selection — solo (`serial`) recommended**, in
  milestone order M0 -> M7. The milestones depend on each other
  (engine -> provider -> list; grid -> tiles) and touch the same
  files (`FileView`, `MainWindow`); two write-capable agents at once
  would conflict. Recommended invocation: `/moai run SPEC-THUMB-001
  --solo`. Tier L is normally `manager-lead` territory; with 8
  sequential milestones on shared files the lead would serialise them
  anyway.
- **Line numbers:** verified by reading each cited line in the working
  tree of 2026-11-29, and again for every line the audit cited. Where
  the brief and the code disagreed, the code won: `research.md` §11
  (HEAD is `f3900bf`, the clipboard work is committed;
  `CMakeLists.txt` lines 17 / 83 / 58-59 / 143-144; `ci.yml:51` and
  `:293`; Qt 6.10.3 in CI; Left/Right move by one row). Where the
  first draft and the code disagreed, the audit was right and the
  code: `tests/mainwindow.cpp` has 36 tests (not 34);
  `FileView.cpp:778` and `:803` use `m_model->index` (not
  `model()->index`); `Icons.cpp` uses `QSvgRenderer`.
- **Probe:** none in the plan phase (no build). The Qt facts are taken
  from the Qt documentation; what has to be confirmed first in the run
  phase is listed in `research.md` §10 (M0 in `plan.md` §I).

## Plan-phase checklist

- [x] Template read in full (`SPEC-VIEW-001`: six files; frontmatter
  of `SPEC-CLIP-001`).
- [x] Code read: `FileView.{h,cpp}`, `FileModel.{h,cpp}`,
  `FileProxyModel.{h,cpp}`, `PaneWidget.{h,cpp}`, `MainWindow.{h,cpp}`,
  `ViewerWindow.{h,cpp}`, `Settings.{h,cpp}`, `Theme.cpp`, `Icons.cpp`,
  `main.cpp`, `CMakeLists.txt`, `.github/workflows/ci.yml`, `README.md`,
  `tests/helpers.h`, the slot lists of the test programs,
  `resources/icons/`.
- [x] SPEC ID check run as a command: `SPEC-THUMB-001` -> `PASS`.
- [x] Frontmatter: 12 canonical fields present, no snake_case alias,
  `phase` is a release label (`"v0.3.1 target"`, the project version,
  `CMakeLists.txt:10`), `tier: L`, `version: "0.3.0"`.
- [x] `research.md` written, with file:line, Qt facts marked as such,
  M0 list, contradictions, confidence/gaps.
- [x] `spec.md`: 12 frontmatter fields, HISTORY, §A-§H, GEARS notation,
  `### Out of Scope —` sub-headings with bullets.
- [x] `plan.md`: decisions (the settled switch first), architecture,
  the table of details-layout assumptions and their fixes,
  file-by-file list, milestones, test plan, risks, MX targets, Tier L
  sequencing.
- [x] `acceptance.md`: AC matrix, edge cases, severity, traceability,
  indirect verification, gate, DoD.
- [x] Phase 15 self-check: 22 REQ, 22 AC, each REQ covered by >= 1 AC,
  each AC mapped to REQs (`acceptance.md` §D.3); ceilings 25 / 25.
- [x] `spec-compact.md`.
- [x] `progress.md` (this file).
- [x] No file outside `.moai/specs/SPEC-THUMB-001/` touched; no build,
  no test run, no state-changing git command.
- [x] Independent plan review (plan-auditor), iteration 1: **FAIL**,
  score 0.69 (Tier L needs 0.85). Every finding — B-1..B-24 — was
  applied in place (`plan.md` §B carries the owner's decision that
  resolved B-1).
- [x] Independent plan review, iteration 2: **NEEDS REVISION**, score
  0.88 (above the 0.85 Tier L bar; all must-pass checks pass; B-1..
  B-24 confirmed fixed except B-23 partly, closed by the End/Home and
  rectangle wording of iteration 2). Every finding — C-1..C-13 — was
  applied in place. The deltas were re-checked by the orchestrator
  only before iteration 3 ran.
- [x] Independent plan review, iteration 3 (delta-scoped): **PASS**,
  score 0.94. C-1..C-13 confirmed fixed (C-13 partly: one count was
  still wrong). Its five minor slips of the revision and two minor
  pre-existing count errors are applied in place; that last pass was
  checked by the orchestrator only.

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set: spec.md, plan.md, acceptance.md, research.md,
  spec-compact.md, progress.md.
- SPEC ID check: `SPEC-THUMB-001` (directory `.moai/specs/SPEC-THUMB-001/`,
  unique in `.moai/specs/`; not verified with the `moai` tool in this
  task).
- Requirements: 22 (REQ-THUMB-001..022); ceiling 25 for Tier L. None
  added, none retired in iteration 1.
- Acceptance criteria: 22 (+14 edge cases: AC-002a/b, 004a/b, 009a/b/c/d,
  010a/b, 011a, 013a/b, 018a); ceiling 25. None added, none retired.
- Open-question markers: **0**. The one marker of the first draft
  (switch model) was resolved by the owner during audit iteration 1.
- Audit: iteration 1 FAIL 0.69, iteration 2 NEEDS REVISION 0.88, all
  findings of both applied in place; the iteration-2 deltas re-checked
  by the orchestrator only. Iteration 3 (delta-scoped, by an auditor):
  **PASS 0.94**; its five minor slips and two minor pre-existing count
  errors are applied in place and checked by the orchestrator only.
- Requirement / AC ceiling: the SPEC carries 22 requirements and 22
  primary acceptance criteria (ceilings 25 / 25). Its 14 edge cases
  (AC-002a/b, 004a/b, 009a/b/c/d, 010a/b, 011a, 013a/b, 018a) are
  sub-cases inside their primary ACs, not counted against the ceiling;
  a stricter count that included them (36) would breach it. This
  counting is the one `acceptance.md` §D and this signal use.
- plan_complete_at: 2026-11-29T20:01:23Z (read from the system clock after
  the orchestrator's spot check)
- plan_status: audit-ready

## §E.2 Run-phase Evidence

### M0 — The grid on the real `FileView` (carries AC-015) — DONE, GO

Phase 4 mode: **solo (`--solo`), serial, one implementer**, as recommended in
the plan-phase record. Worktree `WT-thumb-images` (cut from `main` at
`8dc3603`).

**Built.**

- `src/panels/GridProxyModel.{h,cpp}` (new, in `app_core`): the grid proxy
  between `FileProxyModel` and the view. Cell (row, column) is file
  `row * columns + column`; the short last row's empty cells answer no index
  (the view treats them as empty space); it forwards only Display,
  Decoration, ToolTip, Foreground, Path, IsDir, IsSymLink and FolderSize —
  no TextAlignment, no SortRole; `flags` forwards; it never sorts; the view
  drives its structural relayouts and it forwards source `dataChanged`.
- `FileView`: `enum class Look` (namespace level, in `FileView.h`),
  `setLook`/`look`, `setTileEdge`/`tileEdge` (provisional setter for M0's
  measurement; M5's wheel and Settings build on it), `setMarkedPaths`,
  `setCurrentPath`, `scrollToPath`, signals `cursorChanged`,
  `selectionChanged`; private `fileIndexOf`, `viewIndexOfFile`,
  `viewIndexOfPath`, `entryOf`, `bindSelectionModel`, `changeGrid`,
  `updateGridGeometry`, `columnsForWidth`, `tileHeight`,
  `setupDetailsHeader`, `rowSelectFlags`, `extendSelectionTo`, `sweepTiles`,
  `rubberTiles`. Every site of the §D fix table is done: drop highlight
  (the hovered cell), `toggleCurrent` (one tile in Tiles, the row's columns
  in Details), quick search (walks `m_model` by file row, maps hits with
  `viewIndexOfFile`), the selection-model connections (re-made in
  `bindSelectionModel` after every `setModel`; `PaneWidget` connects to the
  view's two signals), `restoreSelection`/`refresh` through the path API,
  `setSortingEnabled` (Details only), `rowRect` (the tile's own rect),
  keys (Up/Down by `columns()`, Left/Right by 1, PgUp/PgDn by
  `visibleRows() * columns()`, End = `moveCursorTo(m_model->rowCount() -
  1)`, Home = 0, Shift+arrows extend one file at a time over the grid),
  drag picture (the united rect of the dragged cells), sweep and rubber
  band (rectangles of tiles, anchors as cells).
- `PaneWidget`: status line connected to `FileView::selectionChanged` /
  `cursorChanged` (the selection model is swapped with the look);
  `restoreSelection` through `setCurrentPath` / `setMarkedPaths` /
  `scrollToPath`; `refresh` remembers the cursor path and, for the file
  itself gone, its row (the row keeps the behaviour pinned by
  `deletingAsksFirst`; panes cannot show tiles before M5, so the row is a
  Details row until M5 reworks the switch).
- Tests: the 16 slot bodies became private `check_<name>(Look)` functions;
  every slot calls its check with Details; `everythingWorksInTheTileView`
  calls all sixteen with Tiles and adds the grid facts of AC-015 at three
  columns (Down/Right/Up/Left, End/Home, sweep and band rectangles, Insert,
  quick search over any column, drop highlight on the tile, delete under
  the cursor, cut and hidden roles, the re-emitted signals) and the
  repaint measurement. New slots `navigationRestoresInTheTileView` (cursor
  and marks brought home by path over `navigate` and `refresh`) and
  `liveFilterWorksInTheTileView` (twelve files, three match "p", the
  cursor lands on the first match, the quick search finds only among them,
  clearing shows all twelve with the cursor where it was).

**RED evidence** (compile errors on the new API, accepted as first RED per
plan §I; captured before any implementation existed):

- `tests/fileview.cpp:17:10: fatal error: 'panels/GridProxyModel.h' file
  not found` (ninja: build stopped: subcommand failed).
- after `GridProxyModel` existed: `tests/fileview.cpp:78:18: error: no
  member named 'look' in '(anonymous namespace)::RecordingView'`;
  `:94:14: error: no member named 'setTileEdge' …`; `:95:14: error: no
  member named 'setLook' …`; `:95:22: error: use of undeclared identifier
  'Look'`; `:235:52: error: unknown type name 'Look'`.

**Test totals.** `test_fileview` 18 → **21** passed (`Totals:` line; 19
slots + the two fixtures; the SPEC's stated M0 expectation "19 passed"
counts slots). `test_panewidget` 41 → **41**. `test_mainwindow` 38 →
**38**. Full suite:
`RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`
→ `100% tests passed, 0 tests failed out of 17`.

**Measurement** (inside `everythingWorksInTheTileView`, printed by the
test): `M0 measurement: one cursor move at 1180 x 660 with 256 px tiles, 4
ms (bound 16 ms)`; repeat runs showed 1–4 ms. **Within the 16 ms bound**
→ M5 may keep repainting the whole viewport; nothing to do.

**Qt checks** (probe program `build/m0-probe/probe.cpp`, run offscreen
against this machine's Qt 6.10.3; the probe stays under `build/`, outside
the repository):

1. `QImageReader::supportedImageFormats()`: `bmp cur gif ico jfif jpeg
   jpg pbm pgm png ppm svg svgz xbm xpm` — **no webp, no tiff** (the
   `qtimageformats` add-on is not installed locally; HEIC absent, as
   expected). AC-009b will skip locally; the CI form (`modules:
   'qtimageformats'` beside `archives:` for jurplel/install-qt-action@v4
   with 6.10.3) **cannot be verified locally** — `ci.yml` left untouched;
   M6 establishes it from a CI install log as planned.
2. `QStandardPaths::writableLocation(CacheLocation)`:
   `/Users/chimin/Library/Caches/<app>` (the probe ran under the name
   "probe"); `mkpath` into it succeeded — writable. Tests redirect the
   store anyway; nothing in the app queries it before the first write.
3. EXIF orientation and scaled size (the plan §E M0 item): with a
   correctly built APP1 (`Exif` + two NULs — a `QByteArray("Exif\0\0")`
   C-string truncates at the first NUL and the tag is silently ignored;
   `transformation()` then reads 0x4 = Rotate90):
   `size()` reports the **pre-rotation** size (400x100 for an
   orientation-6 400x100 file), with and without `autoTransform`;
   `setScaledSize` is applied to the **pre-rotation** image and the
   transformation after it: a square `setScaledSize(48, 48)` gives a
   48x48 result whose content is **upright** (top red, bottom blue for
   the orientation-6 fixture), which is what the engine's square fit
   asks for — **plan §E's decode sequence (size guard → square
   scaledSize → read) produces upright thumbnails; no blocker**. A
   non-square scaledSize returns the rotated scaled size (the requested
   aspect is not honoured through the rotation) — the engine never asks
   one. Also: `QImageReader::allocationLimit()` reads 256 (MB) by
   default alongside the SPEC's own byte guard.
4. `QSvgRenderer` on a worker thread: rendered into a `QImage` on a
   `QtConcurrent` pool thread, pixels verified — usable, as planned.
5. External references in an SVG: an **absolute-path `xlink:href` IS
   followed** (the outside file's pixels appear in the render) — plan
   §E's scan for `href` with a scheme or a leading slash is **required
   and sufficient as designed**; `file://` and `http://` URLs are **not**
   fetched (`qt.svg: Could not create image from …`, 0 ms).
6. `QMovie` under `QT_QPA_PLATFORM=offscreen`: with a valid 3-frame GIF,
   `frameChanged` fired 3 times within 3.5 s, `frameCount() == 3`,
   `jumpToNextFrame()` changes the shown colour — **QMovie ticks
   offscreen**; AC-020 can assert real ticking (no QSKIP needed). The
   hand-built GIF bytes (GIF89a, NETSCAPE loop, per-frame GCE with block
   terminator, LZW min code size 2) are reusable for M1's fixtures.
7. `QImageReader` off the GUI thread: a PNG decoded on a `QtConcurrent`
   pool thread with correct pixels, offscreen.
8. Research §10 item 3 (a targeted `dataChanged` through
   `FileProxyModel`) — **not probed**: the plan repaints from the view
   and emits no `dataChanged`, so the question does not arise.

**Deviations from plan.md** (behaviour-neutral; the ACs define the
behaviour and all pass):

- The §C sketch's `columnCount // 1` contradicts the AC-013/AC-015 cell
  arithmetic (file 3 at cell (1,0), a sweep marking the rectangle of
  tiles). Implemented as the classic grid: `columnCount == columns()`
  (the grid columns), `rowCount == ceil(n / columns)`; the §D "one-column
  proxy" phrases are met by `rowSelectFlags()` (a selection names single
  tiles) and `toggleCurrent` marking one tile. The §C fallback (a second
  view) was not needed.
- The plan's `fileIndexOfRow(int viewRow)` presumes rows correspond 1:1,
  which a grid cannot; implemented as `fileIndexOf(const QModelIndex
  &viewIndex)` (view cell → file row) plus `viewIndexOfFile(int fileRow)`
  — the same contract (every index that crosses between the view and the
  file proxy passes through them), tagged `@MX:WARN` per §L.
- `setTileEdge(int)` added beyond the §H list: M0's measurement needs
  256 px tiles and the checks pin deterministic column counts; M5's
  wheel/Settings work folds it in.
- A `changeGrid` wrapper (take cursor/marks by path, change, restore)
  around every grid reset — the §D note "columns changes on resize; the
  proxy then resets itself (the marks are restored by path)" generalised
  to source changes, which the live filter step of AC-015 needs.

**Nothing left for M0; the milestone is green and committed.** M1+ own
the engine, viewer, previews, switch, wheel and CI.

## §E.3 Run-phase Audit-Ready Signal

_<pending run-phase>_

## §E.4 Sync-phase Audit-Ready Signal

_<pending sync-phase>_

## Plan audit

- plan-audit iteration 1: FAIL (0.69) — every finding applied in place;
  B-1 resolved by the owner's decision (switch + `Ctrl+1`), not by a
  marker.
- plan-audit iteration 2: NEEDS REVISION (0.88, above the 0.85 bar;
  all must-pass checks pass) — every finding C-1..C-13 applied in
  place; the deltas re-checked by the orchestrator only before
  iteration 3.
- plan-audit iteration 3 (delta-scoped): **PASS** (0.94) — C-1..C-13
  confirmed fixed; seven minor wording and count slips applied in
  place and checked by the orchestrator only.
- Phase 12 (GitHub issue): skipped, no `--issue` flag
- Phase 13 (git): late-branch, no branch created, nothing pushed
- Phase 14 (MX tags): full-depth plan in plan.md §L
