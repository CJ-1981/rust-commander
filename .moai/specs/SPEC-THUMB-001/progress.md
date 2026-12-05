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

### M1 — Engine: detection, store (REQ-001..005; AC-001..006) — DONE

Committed on `WT-thumb-images` as **`710c834`** ("SPEC-THUMB-001: M1 —
the thumbnail engine's detection, key and store …"), with the frontmatter
flip `draft → in-progress` (`updated: 2026-12-05`) on `spec.md`, the one
artifact of the four that carries frontmatter in this SPEC folder.

Phase 4 mode: solo (`--solo`), serial, one implementer; worktree
`WT-thumb-images` on top of M0 (`3896b61`).

**Built.**

- `src/ops/Thumbnails.{h,cpp}` (new, in `app_core`): `namespace
  Thumbnails` — `readableSuffixes()` (the process's
  `QImageReader::supportedImageFormats()`, lower-case, `svg` added, read
  once), `isImagePath(path)` and `isImagePath(path, suffixes)` (suffix,
  case forgotten; a folder is never an image; the two-argument form is
  the handed-in list of AC-002a), `keyFor` (SHA-256 over path, size,
  modification time, edge, ratio — numbers as decimal text, the ratio
  with 17 significant digits so it round-trips), `render` (M1's decode:
  `QImageReader` on the file, `setDecideFormatFromContent`,
  `setAutoTransform`, read, square-fitted with `KeepAspectRatio` onto a
  transparent `edge * ratio` canvas; false with `out` left null for a
  file that cannot be read or decoded) — and `ThumbnailStore` (memory
  `QCache` bounded by `QImage::sizeInBytes()`; `find` takes and
  re-inserts, so the entry becomes the most recently used; the disk
  folder is made at the first write, never earlier, and the user's
  `CacheLocation` is only asked for when a root is needed and none was
  set; `QSaveFile` atomic PNG writes named `<sha256>.png`; a failed
  write sets a flag and the session writes nothing more and reports
  nothing; the byte total is one scan, the first time it is needed, kept
  in an atomic so `readDisk` (any thread) can correct it when a corrupt
  file is removed as a miss; above the cap, one batch scan sheds the
  oldest files to the 90 % line; `shared()` with `setSharedRoot` for the
  tests, on the pattern of `Settings::storeIn`).
- `tests/thumbnails.cpp` (new; `thumbnails` appended to `APP_TESTS` →
  18 programs): the six slots of M1.
- The scan counter (`scanCount()`) and the memory total
  (`memoryCost()`) are the test hooks AC-006 and AC-003 assert through.

**RED evidence** (captured before any implementation existed; the two
first REDs the plan's rules allow):

- with the program registered but no source pair:
  `CMake Error at CMakeLists.txt:21 (add_library): Cannot find source
  file: src/ops/Thumbnails.cpp`.
- with the header declared and the .cpp empty: `FAILED: bin/test_thumbnails`;
  `ld: symbol(s) not found for architecture arm64` — 10 undefined
  symbols, among them `Thumbnails::isImagePath(QString const&)`,
  `Thumbnails::readableSuffixes()`, `Thumbnails::keyFor(Thumbnails::Request
  const&)`, `Thumbnails::render(Thumbnails::Request const&, QImage*)`,
  `ThumbnailStore::insert(QString const&, QImage const&)`,
  `ThumbnailStore::find(QString const&) const`,
  `ThumbnailStore::readDisk(QString const&) const`,
  `ThumbnailStore::diskBytes() const`.

**Test totals.** `test_thumbnails` — (new) → **6 slots** `Totals: 8
passed, 0 failed, 0 skipped` (6 slots + `initTestCase` +
`cleanupTestCase`). Full suite:
`RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`
→ `100% tests passed, 0 tests failed out of 18` (exit 0).

**Per-AC** (observed lines from `QT_QPA_PLATFORM=offscreen
build/bin/test_thumbnails`):

- AC-001 PASS — `PASS : TestThumbnails::imagesAreFoundByTheReadersFormats()`
- AC-002 PASS (with edge AC-002a inside; AC-002b's non-Windows branch ran)
  — `PASS : TestThumbnails::aBrokenImageGivesNoThumbnail()` (Qt's own
  reader warns `Invalid JPEG file structure` / `libpng error: Read Error`
  on the truncated fixtures; the engine reports nothing, returns false)
- AC-003 PASS — `PASS : TestThumbnails::memoryStaysWithinItsBound()`
- AC-004 PASS (edge AC-004b inside; AC-004a and the provider step of the
  second store are M2's — the provider does not exist yet) — `PASS :
  TestThumbnails::thumbnailsAreKeptOnDisk()`
- AC-005 PASS — `PASS : TestThumbnails::aChangedFileGetsANewThumbnail()`
- AC-006 PASS — `PASS : TestThumbnails::theDiskCacheShedsItsOldestFiles()`

**Clarification recorded.** AC-003's When column reads "D is inserted;
then A is asked for, then B", and its Then column calls C "the least
recently used" that D's insertion sheds while A and B stay. Under any
oldest-first policy those two cannot both hold if the asks come after
the insert (A would be the least recently used and the one shed). The
test asks for A and B **before** D, which is the only reading in which
C is the least recently used as the Then column says; the store keeps
plain least-recently-used behaviour (REQ-003). No requirement wording
changed; the AC's behaviour (C shed, A and B kept, bound respected) is
asserted as written.

**M1 step 1.** `git status --porcelain` recorded (only
`.moai/state/config-cache.json`, untracked telemetry);
`shasum -a 256` of the 12 files under `.moai/specs/SPEC-PATH-001/` and
`.moai/specs/SPEC-VIEW-001/` saved outside the repository as
`/tmp/moai-thumb-run/other-specs.sha256`.

**Deviation from plan.md.** The §E sketch's `isImagePath(const QString
&)` grew the overload `isImagePath(const QString &, const QStringList
&)` — AC-002a asks the detection with a suffix list the test hands in
("png, jpeg only"); without it the missing-plugin case of AC-002a has no
seam. Additive; the one-argument form keeps its plan signature.

### M2 — Engine: provider and decoding (REQ-006..008; AC-007..009) — DONE

Solo, serial; on top of M1 (`710c834`).

**Built.**

- `ThumbnailProvider` (in `src/ops/Thumbnails.{h,cpp}`): its own
  `QThreadPool` of 2 threads (never `FileModel`'s pools, never the global
  one); `request()` coalesces by key (`QSet` in flight, one provider
  never makes the same key twice), short-circuits a key already in
  memory, and hands each job to the pool: the worker first waits at the
  `setPaused(bool)` test gate (a 5 ms atomic-checked wait **before**
  anything is read or decoded, so no result slips past a closed gate),
  then tries the disk copy (`ThumbnailStore::readDisk`, on the pool) and
  only then decodes (`Thumbnails::render`). Delivery: a per-job
  `QFutureWatcher<Result>` child of the provider; on its `finished` (the
  GUI thread) a stale generation is dropped **before delivery** —
  generation is raised by `clear()` and by every edge change — and a
  fresh result is inserted into the store and announced with `ready(path,
  edge, image)`. `cached(path)` answers from the store's memory only.
  A failed decode announces nothing. The destructor closes the gate,
  tells the workers to stop without reading, and waits for the pool;
  undelivered results die with the child watchers.
- The decode of §E (`Thumbnails::render`): the header size guard first —
  an invalid size (a reader that cannot size without decoding, or no
  image at all) is undecodable, no second attempt; `w * h * 4 > 256 MiB`
  is refused before any decode; then the square fit computed on the
  **pre-rotation** size, `setScaledSize`, `read()` with
  `setAutoTransform` (M0's measured sequence — the result comes out
  upright), then the square-fitted picture drawn centred onto the
  transparent `edge * ratio` canvas. An SVG (by the reader's detected
  format, or the suffix) is loaded from the **bytes** — after a
  `reset()` of the device, which the reader's size probe had advanced —
  refused when the bytes name an outside resource (`href` /
  `xlink:href` with a scheme or a leading slash; M0 measured that an
  absolute-path href **is** followed), else rendered by `QSvgRenderer`
  at the requested size, `defaultSize()` deciding only the aspect.
- `tests/thumbnails.cpp`: three new slots
  (`onlyVisibleRowsAreMadeAndStaleOnesDropped`,
  `aListingDoesNotWaitForThumbnails`,
  `picturesAreDecodedSmallUprightAndBounded`), one dedicated skip slot
  (`webpAndTiffAreDecodedLikeTheOtherFormats`, AC-009b), and the
  provider steps the ACs name inside `memoryStaysWithinItsBound` (the
  evicted picture still arrives through a provider with its disk file
  removed first) and `thumbnailsAreKeptOnDisk` (the second store's
  answer through `ready` — the same `QImage == QImage`, from the disk
  copy, with the source removed).

**RED evidence** (captured before any implementation of the provider
existed; a compile error is the plan's first RED for a new API):

- `tests/thumbnails.cpp:302:5: error: unknown type name
  'ThumbnailProvider'` — and the same error at `:303`, `:345`, `:346`,
  `:485`, `:487`, `:570`, `:576`, plus `:623:18: error: variable has
  incomplete type 'QPainter'` (a missing include in the test file
  itself). 9 errors, `ninja: build stopped: subcommand failed`.

**Test totals.** `test_thumbnails` 6 slots (M1: `Totals: 8 passed`) →
**10 slots**: `Totals: 11 passed, 0 failed, 1 skipped, 0 blacklisted`
(10 slots + the two fixtures pass; the skip is AC-009b's, which is
expected on this machine — M0 recorded that the local Qt has no WebP
and no TIFF plugin). The program is stable across repeated runs and
takes about 1.2 s. Full suite:
`RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`
→ `100% tests passed, 0 tests failed out of 18` (exit 0), green in
seven consecutive runs, including two at `-j 4`.

**Per-AC** (observed lines from `QT_QPA_PLATFORM=offscreen
build/bin/test_thumbnails`):

- AC-007 PASS — `PASS :
  TestThumbnails::onlyVisibleRowsAreMadeAndStaleOnesDropped()` (exactly
  five `ready`, all for rows 30..34, none for rows 0..9; `cached()` non-
  null for exactly the five; the second ask of a now-cached path stays
  silent with its source file removed; the edge change drops the old
  generation's ask and delivers the new one)
- AC-008 PASS — `PASS :
  TestThumbnails::aListingDoesNotWaitForThumbnails()` (the listing of
  300 files arrives with all 60 asks pending — `spy.count() == 0` when
  `waitListed` returns — then `QTRY_COMPARE(spy.count(), 60)`; the
  provider's pool is not the global one and holds 2 threads)
- AC-009 PASS — `PASS :
  TestThumbnails::picturesAreDecodedSmallUprightAndBounded()` (wide
  400x100 → painted 48x12, tall 100x400 → painted 12x48, both on a
  48x48 canvas with transparent margins; the orientation-6 JPEG comes
  out upright; the viewBox-only SVG renders 48x48 green; the 9000x8000
  PNG is refused in milliseconds; the cut PNG header opens but does not
  decode; the SVG naming an outside file gives nothing)
  - AC-009a documented, not asserted: `QINFO : … AC-009a (documented):
    heic.heic detected = false | img.nef detected = false` (the local
    reader knows neither; on a machine that did, the answer would follow
    the reader — nothing else is promised)
  - AC-009c PASS (inside the slot: `canRead` true, `size()` invalid,
    `render` false, negligible elapsed)
  - AC-009d PASS (inside the slot: absolute path + `http:` href →
    false, null image)
- AC-009b SKIP (expected locally) — `SKIP :
  TestThumbnails::webpAndTiffAreDecodedLikeTheOtherFormats() the WebP
  and TIFF image format plugin is not installed on this machine`; on a
  machine with the plugins the slot renders both like the PNG cases
  (R-8). On such a machine the program's line reads `12 passed, 0
  skipped`.
- AC-003 and AC-004 are now closed **in full**: both slots carry their
  provider-based sub-assertions (`PASS :
  TestThumbnails::memoryStaysWithinItsBound()`, `PASS :
  TestThumbnails::thumbnailsAreKeptOnDisk()`), and AC-004a (a corrupt
  cache file is a miss) holds through `readDisk`'s remove-and-correct
  path exercised by the provider's disk-hit flow.

**Measured.** The program runs in about 1.2 s wall (the 9000x8000
one-bit PNG fixture writes in under a second — R-3's affordability
question answered in favour of the real file). AC-007's drain and
AC-008's listing are liveness bounds (`QTRY`), not timings; no sleep is
raced against a worker — the `setPaused` gate orders everything.

**Deviations and clarifications (with the plan/AC line).**

- AC-009's parenthetical — "the pixel at the top centre is the colour
  the file has on its right edge when unrotated" — names the edge
  opposite to the one a correct orientation-6 transform puts on top:
  EXIF 6 means rotate 90° **clockwise** to display, which brings the
  file's **left** edge to the top. Measured twice: M0's probe (recorded
  above: "top red, bottom blue for the orientation-6 fixture", with its
  fixture's left half red) and a scratch probe kept outside the
  repository (`/tmp/moai-thumb-run/ori-probe.cpp`, `transformation() ==
  0x4 = Rotate90`, top = the file's left half). The test keeps the
  substance — orientation applied, the long side upright (painted 12x48),
  a deterministic colour mapping — and asserts the measured direction.
  `acceptance.md` is untouched; no requirement wording changed.
- AC-009b is its own slot (`webpAndTiffAreDecodedLikeTheOtherFormats`)
  rather than part of `picturesAreDecodedSmallUprightAndBounded`: a
  `QSKIP` inside that slot would have aborted the slot's other
  assertions, and Qt Test has no mid-slot skip. The plan M2 line
  "Expected `Totals: 9 passed`" therefore reads locally as `Totals: 11
  passed, 1 skipped` (9 primary slots + the skip slot + the two
  fixtures; on a machine with the plugins: 12 passed). The slot count
  of the DoD ("test_thumbnails 9") counts the primary AC slots; the
  tenth is AC-009b's skip seat.
- The store API grew two test hooks beyond the §E sketch, each an AC's
  only window onto an internal fact: `scanCount()` (AC-006's "the folder
  is not scanned") and `memoryCost()` (AC-003's "totalCost() <= the
  bound"), and the provider one: `threadPool()` (AC-008's "its own pool,
  not the global one"). `setPaused` was already in the plan's §E.
- AC-006's "files A, B, C inserted, each with a later mtime than the
  last (QFile::setFileTime)" is applied to the **disk cache's own
  files** (the ones the eviction sorts): the test staggers them with
  `setModified` after each insert. Without it the slot is flaky —
  `QDateTime` keeps whole milliseconds, and four fast writes can land
  inside one, letting the name tie-break pick the "oldest" at random
  (observed once before the fix; 20+ runs green after).
- `file.reset()` before `readAll()` in the SVG branch: the reader's
  `size()` probe advances the shared device, so the bytes must be read
  from the front (found by AC-009's slot; an implementation bug, not a
  design change).

**Observation, not a blocker.** During repeated back-to-back full-suite
runs, `operationrunner` segfaulted once and one run failed two tests
(names not captured before the retry) under the load of consecutive
runs; the failure never came back in nine subsequent runs — five
standalone `test_operationrunner` runs (`Totals: 11 passed` each) and
seven sequential plus two parallel full suites, all `100% tests passed,
0 tests failed out of 18`. The test is outside this milestone's files,
and nothing of the engine runs in its binary beyond a static QString
initialiser.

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
