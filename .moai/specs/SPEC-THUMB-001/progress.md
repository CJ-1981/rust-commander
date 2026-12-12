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

### M3 — Image viewer (REQ-016..021; AC-017..021) — DONE

Solo, serial; on top of M2 (`4181b72`); committed as **`b1d6c9c`**.

**Built.**

- `src/viewer/ImageViewerWindow.{h,cpp}` (new, in `app_core`): `static
  open(path, siblings, parent)`, `QWidget(parent, Qt::Window)`,
  `WA_DeleteOnClose`, `resize(760, 560)`, modeless; `filePath()`,
  `zoom()`, `isFit()`, `index()`, `status()`, `shownPixmap()`.
- The bounded load (plan §F): nothing of the file is touched on the GUI
  thread — a file above 256 MiB or missing is refused without reading (and
  without a thread); otherwise the bytes are read, the header asked and a
  still picture decoded on the global pool (`QtConcurrent::run`), the whole
  result travelling back in one struct; the `QFutureWatcher` is a child of
  the window, a generation counter drops the load of a picture that was
  left before it arrived, and a window deleted mid-load is safe (the test
  deletes one mid-flight). An animated picture is not decoded off the GUI
  thread: a `QMovie` is made on the GUI thread over a `QBuffer` with the
  bytes, `CacheNone`, `frameChanged` -> the frame scaled to the zoom; the
  old movie is stopped and deleted before a new one is made.
- Zoom: fit on open and on Enter (the fit is measured with the scroll bars
  counted out — they leave as soon as the fitted picture is in), steps of
  1.25 clamped 0.02..32, `+`/`=`/`-`/`0`; `Ctrl+wheel` zooms; arrows and a
  mouse drag pan (the bars grow by the drag's extent, per AC-018); `Esc`
  closes. While in fit mode the fit is measured again once the layout of
  the moment has settled (queued) and on every resize.
- Next and previous: `N`/`PgDn`, `P`/`PgUp`, the ends staying on the
  current picture; the sibling list is filtered by
  `Thumbnails::isImagePath` and `index()` is the position among the
  pictures of it (AC-019's `b.txt` is never shown).
- The fallback: a refused or undecodable picture shows "This picture could
  not be shown." and a button "Open it with its application" (the wording
  of the `ViewerWindow` placeholder; `Shell::open`), and the window keeps
  working — `Esc`, `N` and `P` included. The status line holds path,
  pixel size and the zoom (`Fit` or a percentage). Colours from the
  palette of the app (the scroll viewport paints `palette().window()`).
- Two sizing facts the tests found: a `QScrollArea` carries a
  `minimumSizeHint` of 88 x 88 that would decide how small the window can
  be (beaten with `setMinimumSize(1, 1)`), and the status line's long path
  would do the same — it is an elided label with a 40 px minimum width,
  the pattern of `PaneWidget`'s status label.
- `MainWindow::showViewer`: an image file (by `Thumbnails::isImagePath`)
  opens `ImageViewerWindow::open(path, siblings, this)` — F4 too, for
  there is nothing in a picture to edit; the siblings are the active
  pane's rows in their order when it lists the file, else the pictures of
  the folder on disk, by name (a typed path). `closeEvent` closes every
  `ImageViewerWindow` child without a question (nothing to save).
- `tests/imageviewer.cpp` (new; `imageviewer` appended to `APP_TESTS` ->
  19 programs): five slots (`fitsZoomsAndPans`, `nextAndPreviousWalkTheFoldersImages`,
  `aTypedPathWalksTheFolderByName`, `anAnimatedGifPlays`,
  `escClosesAndTheStatusTellsThePicture`). `tests/mainwindow.cpp`: two
  slots (`f3OpensAnImageInTheViewerEnterStillTheApp` — with the typed-path
  step of AC-018a through the command line — and `theViewerClosesWithTheWindow`).

**RED evidence** (captured before any implementation existed; compile
errors are the plan's first RED for a new API):

- `tests/imageviewer.cpp:21:10: fatal error: 'viewer/ImageViewerWindow.h'
  file not found` and `tests/mainwindow.cpp:41:10: fatal error:
  'viewer/ImageViewerWindow.h' file not found` — `ninja: build stopped:
  subcommand failed`.

**Test totals.** `test_imageviewer` — (new) → **5 slots** `Totals: 7
passed, 0 failed, 0 skipped` (5 slots + the two fixture slots), 0.9 s.
`test_mainwindow` 38 -> **40** (36 + 2 new test slots + the two fixture
slots). Full suite:
`RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`
-> `100% tests passed, 0 tests failed out of 19` (exit 0).

**Per-AC** (observed lines from `QT_QPA_PLATFORM=offscreen
build/bin/test_imageviewer` / `test_mainwindow`):

- AC-017 PASS — `PASS : TestMainWindow::f3OpensAnImageInTheViewerEnterStillTheApp()`
  (F3 on `photo.png` opens one `ImageViewerWindow` and no `ViewerWindow`;
  F4 opens a second one for the same picture; F3 on `one.txt` still the
  text viewer; `view <pics>/c.jpg` typed into the command line opens the
  image viewer with the folder's own, by name — `N` lands on `d.png`,
  `index()` 2 of `a.png, c.jpg, d.png`)
- AC-018 PASS — `PASS : TestImageViewer::fitsZoomsAndPans()` (a 1000 x 500
  picture in a 400 x 300 window opens at 400 x 200, `isFit()`, `zoom()
  0.4`; `+` -> 500 x 250, `-` twice -> 320 x 160, `0` -> 1000 x 500 at
  zoom 1.0, Enter -> 400 x 200 again; at 100 % a drag by (50, 30) grows
  both scroll bars' values by 50 and 30)
  - AC-018a PASS — `PASS :
    TestImageViewer::aTypedPathWalksTheFolderByName()` (the folder on
    disk, by name, pictures only; `N` from `c.jpg` lands on `d.png`)
- AC-019 PASS — `PASS :
  TestImageViewer::nextAndPreviousWalkTheFoldersImages()` (`N` -> `d.png`,
  `PgDn` -> `e.png`, `N` at the end stays, `P` x4 walks back to `a.png`
  and stays, `b.txt` never shown)
- AC-020 PASS — `PASS : TestImageViewer::anAnimatedGifPlays()` (a
  three-frame 20 x 20 GIF at 100 ms shows at least two of its three
  colours within 700 ms — QMovie ticks offscreen, M0's answer, so no
  QSKIP; a window whose picture area is 40 x 40 fits it at zoom 2.0 and
  the frames follow at 40 x 40)
- AC-021 PASS — `PASS :
  TestImageViewer::escClosesAndTheStatusTellsThePicture()` (the window
  starts 760 x 560 before shown; `Esc` closes; the status of the 640 x 480
  picture holds the name, `640`, `480` and `Fit`; the broken, the
  too-big-to-decode (a real 20000 x 20000 one-bit PNG) and the 257 MiB
  (sparse) files all open at once with the status line, the message, the
  button whose text equals the `ViewerWindow` placeholder's, no picture —
  and `N` walks on; a window deleted mid-load is safe) and `PASS :
  TestMainWindow::theViewerClosesWithTheWindow()` (the image viewer is
  gone after the main window's close)

**Deviations and clarifications (with the plan line).**

- The GIF fixture is hand-built (GIF89a, NETSCAPE loop, per-frame GCE,
  LZW): each pixel is emitted as its own colour code, an entry added for
  each, the code width growing when `next == (1 << codeSize) + 1` — the
  decoder adds its entries one behind the encoder, which is the +1.
  Verified against Qt before the test was written (scratch probe outside
  the repository, `/tmp/moai-thumb-run/gif-probe.cpp`): `QImageReader`
  reports 3 frames and `QMovie` plays the colours in order RGBRGBR within
  700 ms. The GCE delay is in hundredths of a second: 10, not 100 (M0's
  probe comment said "100 units of 10 ms", which is 1 s per frame — the
  reason its movie ticked only once a second).
- The fit is measured for the state the fitted picture brings about (the
  scroll bars gone), and it is re-measured queued — once the layout has
  settled — after a picture lands and while the window is resized in fit
  mode. Without it, a picture arriving before the window is shown (or
  mid-resize) is fitted to a stale viewport (AC-018's 400 x 200 failed
  this way first).
- `index()` is the position among the pictures of the sibling list: the
  viewer filters the list by `Thumbnails::isImagePath` itself, because
  AC-019 hands it `b.txt` and requires that it is never shown. The plan's
  §F leaves the filtering site open ("filtered by Thumbnails::isImagePath"
  on the pane's paths; "filtered the same way" on the disk listing); the
  viewer-side filter makes both orders walk the same way.
- AC-021's dark half: `Theme::apply(Theme::Mode::Dark)` with the scheme
  "default" leaves the app palette light — `schemeIsDark("default", ...)`
  reads the `kSchemes` entry, and "default" carries `dark = false`
  (`Theme.cpp:193`), so Mode::Dark with the default scheme does not
  darken the palette at all. This is a pre-existing fact of `Theme.cpp`,
  which this SPEC must not modify (plan §J). The test applies the app's
  own dark pair — `Theme::apply(Theme::Mode::Dark, "default-dark")`,
  window `#1b1d21` — and asserts the viewer's background brush equals the
  app palette's window colour under both (light `#f2f3f5`, dark
  `#1b1d21`; probe `/tmp/moai-thumb-run/theme-probe.cpp`). The literal
  "dark under Mode::Dark" is unreachable without touching Theme and is
  recorded here as an observation for the review, not a blocker for this
  SPEC: REQ-021 asks for the colours of the scheme in use, and the window
  takes whatever the app's palette is.
- Two crashes the tests caught during GREEN, each an implementation or
  fixture bug, no requirement change: the image-viewer test's `Fixture`
  read `root.path()` in `folder`'s initializer while `root` was declared
  after it (SIGSEGV; declaration order fixed), and the `escCloses` slot
  pressed Esc on stack-constructed `WA_DeleteOnClose` windows — `close()`
  deletes the object (`delete this` on a stack object, SIGABRT); every
  Esc-closed window of that slot is heap-made under a `QPointer` now.
- `Ctrl+wheel` zoom and arrow-key pan are implemented per plan §F's key
  table but no AC of M3 asserts them (AC-016's wheel is the tile edge,
  M5); they are hand-check material for the review.

### M4 — List previews and the switch (REQ-009..011; AC-010..012) — DONE

Solo, serial; on top of M3 (`b1d6c9c`); committed as **`ec9455a`**.

**Built.**

- `FileView`: `setThumbnailProvider(ThumbnailProvider *)` — the view owns
  no pictures, the store is the only cache; `ready` is answered by
  `onThumbnailReady`, which repaints the row's rect
  (`viewport()->update(visualRect(index))`) and emits **no
  `dataChanged`** — the model is not touched (`@MX:WARN` on it, the
  reason is `FileModel.cpp:264-265`).
  `setShowsPreviews(bool)`/`showsPreviews()`: the rows are set through the
  vertical header's default section size — on, the greater of what they
  are, the text's need and the 32 px square (40 at text scale 1.0); off,
  what they were — and `doItemsLayout()` re-asks the cells.
  `requestVisibleThumbnails()` (`@MX:ANCHOR`; the pane calls it when a
  listing lands; the view on switching the previews on, on a scroll — the
  vertical scrollbar's `valueChanged` — and on a resize): asks the rows
  between `rowAt(0)` and `rowAt(viewport height)`, only entries that are
  image files (`Thumbnails::isImagePath`) and not already answered by the
  store's memory; the request is `{path, size, modified, 32,
  devicePixelRatio}`. `setCutPaths(QStringList)` — the pane forwards its
  clipboard's cut list; a cut row's picture is drawn dimmed.
  `previewFor(index)` — what the delegate paints: `provider->cached(path)`
  and nothing else (a miss is a null image and the type icon stays),
  pre-dimmed at the cut opacity 0.4 (the constant `FileModel` dims its
  icons with) when the path is cut.
- `FileDelegate`: two more `std::function`s in the style of `m_rowRect`
  (`thumbnail`, `previewsOn`); `paint` hands the picture to the style as
  the icon at `decorationSize` 32 x 32 — the model's `DecorationRole`
  never wins for a previewed row, and the name keeps its place beside the
  square; `sizeHint` asks whether the previews are on and takes a 40 px
  minimum then.
- `PaneWidget`: `m_thumbnailsProvider` (`new ThumbnailProvider(ThumbnailStore::shared(),
  this)`) made beside the view and wired into it — one provider per pane,
  the store shared by every pane of the process, nothing asked for until
  the previews are on (the store's folder is not even chosen before the
  first write); `showsThumbnails()`/`setShowsThumbnails(bool)`/
  `toggleThumbnails()` per session like the folder sizes; the cut list
  forwarded to the view beside the model's; `listingFinished` ->
  `m_view->requestVisibleThumbnails()`.
- `MainWindow`: `a.thumbnails` ("image" icon, checkable, no shortcut,
  beside `a.folderSizes`), the row entry `{a.thumbnails,
  &PaneWidget::showsThumbnails}`, `refreshActions()` setting the check
  mark from the active pane.
- `resources/icons/image.svg` (Lucide, under the existing licence) and its
  `resources/resources.qrc` entry.
- Tests: `test_fileview` two slots (`theListShowsThumbnailsInPlaceOfTypeIcons`
  with AC-010a and AC-010b inside, `aLateThumbnailLeavesCursorAndMarksAlone`),
  `test_panewidget` one slot (`everyPaneStartsWithoutThumbnails`),
  `test_mainwindow` one slot (`theThumbnailsSwitchFollowsTheActivePane`).
  Every fixture that could reach the shared store redirects it first
  (`ThumbnailStore::setSharedRoot(<temp>)`); the fileview slots build
  their own stores on temp folders.

**RED evidence** (captured before any implementation existed; 33 errors,
all of them the missing new API — the list was kept verbatim at
`/tmp/moai-thumb-run/m4-red.txt` while it was made):

- `tests/fileview.cpp:1363:10: error: no member named
  'setThumbnailProvider' in 'FileView'` (and `setShowsPreviews`,
  `setCutPaths` — 6 errors), `tests/panewidget.cpp:1351:39: error: no
  member named 'showsThumbnails' in 'PaneWidget'` (and
  `setShowsThumbnails`, `showsPreviews` — 14 errors), `tests/mainwindow.cpp:1339:34:
  error: no member named 'thumbnails' in 'MainWindow::Actions'` (and
  `showsThumbnails`, `ThumbnailStore::setSharedRoot` — 13 errors).

**Test totals.** `test_fileview` 21 -> **23** passed (19 + 2 new test
slots + the two fixture slots). `test_panewidget` 41 -> **42** (40 + 1
+ the two fixture slots). `test_mainwindow` 40 -> **41** (38 + 1 + the
two fixture slots). `test_thumbnails` unchanged (11 passed, 1 skipped —
the AC-009b skip of this machine). Full suite (run twice: at the commit
and again after a re-configure):
`RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`
-> `100% tests passed, 0 tests failed out of 19` (exit 0).

**Per-AC** (observed lines from the offscreen runs):

- AC-010 PASS — `PASS :
  TestFileView::theListShowsThumbnailsInPlaceOfTypeIcons()` (a.png's Name
  cell holds red pixels inside the 32 x 32 square at the icon's place at
  row height exactly 40; `b.txt` and `dir/` show none of the pictures'
  colours; switched off: no red pixel, the cell pixel-identical to the
  paint made before the switch, the height what it was)
  - AC-010a PASS (inside the slot) — the hidden `.secret.png` (green) and
    the symlink `link.png` -> `a.png` (red, read through the link) both
    show their picture; the hidden name keeps the muted
    `ForegroundRole`; the link's tooltip keeps its "Symbolic link to"
    line
  - AC-010b PASS (inside the slot) — `cut.png`'s picture is painted at
    the cut opacity (the yellow blends with the row behind it: blue
    channel in the blend range, not the picture's 0), the name keeps
    today's treatment, an uncut picture stays at full colour
- AC-011 PASS — `PASS :
  TestFileView::aLateThumbnailLeavesCursorAndMarksAlone()` (twenty rows,
  nothing warmed; cursor row 3, marks rows 5, 6, 9, scroll at the top;
  after the picture of rows 2, 8 and 15 arrived: the same cursor, the
  same three marks in the same order, the same scroll value, the same
  rows in the same order, `dataChanged` spy 0, and each of the three
  rows paints its picture)
- AC-012 PASS (the list previews' half; the tile steps are M5's) — `PASS :
  TestPaneWidget::everyPaneStartsWithoutThumbnails()` (both panes report
  `showsThumbnails() == false`, both buttons unchecked, no row shows a
  thumbnail pixel, the redirected folder was not even created and no
  `ready` could fire — nothing was asked; after the left switch: previews
  there and only there, its button checked, the picture made and stored —
  the redirect folder holds a thumbnail now; off again: the pane as it
  was, the cursor where it was) and `PASS :
  TestMainWindow::theThumbnailsSwitchFollowsTheActivePane()` (the
  check mark follows the pane that is active, through the real flow — the
  pane's own button click — and a window that never switches on leaves
  the redirected folder empty)

**Deviations and clarifications (with the plan line).**

- plan M4 GREEN's "`setShowsThumbnails(false)` -> `setShowsTiles(false)`"
  is deferred to M5 **together with `setShowsTiles` itself**: no pane can
  show tiles in M4 (nothing sets them before M5's `Ctrl+1`), so the call
  would be a no-op on an API that does not exist yet. The AC-012 steps
  that need tiles (`Ctrl+1` inert on and off, the return from tiles with
  cursor and marks) ride M5's `ctrl1SwapsListAndTilesAndKeepsTheCursor`,
  as the plan's own M5 RED line assigns them.
- AC-010's formula assumes a row's height today is `fontHeight + 10`
  (the delegate's `sizeHint`); in the real view the delegate's minimum
  never drove `QTableView`'s row heights — the vertical header's default
  section size (30) does. Implemented through the header: on, the
  greater of today's default, `fontMetrics().height() + 10` and the
  32 px square + margin; off, today's default back. The AC's exact-40-on
  and today's-height-off hold as written; the plan's parenthetical lives
  inside the on-height. Both tests assert against the height they
  recorded before the switch, not against `fontHeight + 10`.
- The cut dimming needs the cut paths at paint time; `FileModel` (not
  modifiable) exposes none, so `FileView::setCutPaths` was added and
  `PaneWidget::clipboardChanged` forwards its list — additive to plan
  §H's `FileView.h` list, in the same spirit as the §D fix table's
  path-based APIs.
- `resources/resources.qrc`'s file list is read at **configure** time
  (`CMakeLists.txt:96-100`): the first build after adding `image.svg`
  ran with a stale list and warned `Icons: there is no icon "image"`;
  re-running `cmake` embedded it. The committed sources were correct;
  nothing in the repository changed for this.
- The switch's place is the pane's row of buttons, as the owner decided
  (plan §B); it was deliberately not added to the View menu, which the
  plan does not assign for it.

### M5 — Tile view (REQ-012..015; AC-013, AC-014, AC-016) — DONE

Solo, serial; on top of M4 (`ec9455a`, whose uncommitted `tests/fileview.cpp`
draft this milestone finished and corrected). Committed on
`WT-thumb-images` together with the milestone's code, in one commit.

**The resumed draft.** The stopped pass had left, uncommitted and never
compiled, 350 added lines of `tests/fileview.cpp`: the two M5 slots'
bodies (`tilesAreAGridOfPicturesWithNames`,
`ctrlWheelSizesTheTiles`), the `warmStore` edge parameter, and helpers
(`countColour`, `boundsOfColour`, `countInk`, `paintTile`). It referenced
a `cellRowOf` helper it never wrote, asserted `QRect::toString()` (which
does not exist), compared tile-local bounds across a relayout, and —
the one real bug — warmed the tile pictures as solid squares, which
defeats its own aspect assertion (a square source fills the square).
What was kept: the slot structure, the geometry assertions (they match
AC-013), the wheel arithmetic (it matches AC-016 exactly). What was
finished or corrected: `cellRowOf` written; the `toString` message
reformatted; the tile fixtures warmed with a **100 x 67** picture (the
square canvas a real 48 x 32 thumbnail gets); `Settings::setThumbnailEdge`
pins beside every `setTileEdge` that precedes a look switch (entering
Tiles reads the edge back, see below); the theme-step comparison moved
from tile-local positions (which the scheme's stylesheet relayout moves)
to the picture's inside pixels; the tail of `ctrlWheelSizesTheTiles`
reordered (the last `resizeTiles` writes the edge, so the
Details-wheel check had to run before the activated check). The
`everythingWorksInTheTileView` measurement method pins its 256 px edge
the same way. `tests/fileview.cpp` grew `initTestCase` +
`Settings::storeIn(m_settings.path())` (the redirected-settings pattern
of `test_mainwindow`/`test_panewidget`) — with the look switch reading
the remembered edge, nothing may touch the real user settings.

**Built.**

- `TileDelegate` (in `FileView.cpp`'s anonymous namespace, beside
  `FileDelegate`; one delegate per look, both built in the view's
  constructor, swapped by `setLook`): the picture square-fitted into the
  top edge x edge of the cell (centred where the cell is wider), the
  name below on the lines of `tileNameLines` in the model's
  `ForegroundRole` colour (a marked tile in the highlight colour), a tile
  without a picture painting the model's `DecorationRole` icon — the
  dimmed one where the item is cut — at the tile's size, and the cursor
  soft fill and outline of the list over the tile's own rect (the fill
  keyed by the index, not the row: a tile row's other columns must not
  fill). Found by the new test and fixed: `QPainter::drawImage(QRect,
  QImage)` **scales** the image to the rect — the delegate draws the
  fitted image at the square's top-left.
- `FileView::tileNameLines(name, metrics, width)` (static): one line
  when it fits, else the break after what fits, the rest on a second
  line, `ElideRight` when that does not fit either.
- `FileView::resizeTiles(angleDelta)` (`@MX:WARN` per plan §L): the angle
  accumulates, every full 120 is a step of 16 px, a step past the 48..256
  clamp drops the rest, every step writes
  `Settings::setThumbnailEdge`; emits `activated()` so the pane becomes
  the active one (the application wheel filter consumes the event, the
  pane's own filter never sees it).
- `FileView::changeEvent`: a font change (the text scale) re-lays the
  tile heights out — the cell grows by the two lines of name, the picture
  square stays at the edge (R-11).
- `requestVisibleThumbnails` now works in **both** looks: the file range
  read off the grid in Tiles (`rowAt(0)` .. `rowAt(height)`, a row of
  tiles at a time), the pictures asked at the tile's edge; the list keeps
  the 32 px. Entrances per plan §E: listing, scroll, resize, look change.
- `setCutPaths` repaints in both looks; `tilePictureFor` gives the
  delegate the store's picture of a tile, dimmed when cut (the shared
  `dimmedPicture` helper beside `previewFor`).
- `FileView::setLook(Tiles)` reads `Settings::thumbnailEdge()` (clamped
  48..256, default 128) — how a new window's pane starts where the last
  wheel left.
- `PaneWidget`: `showsTiles`/`setShowsTiles`/`toggleTiles` (per session,
  beside the previews); `setShowsThumbnails(false)` calls
  `setShowsTiles(false)` first — the M4 deferral paid off: the pane
  returns to the detailed list with the cursor and the marks, the
  previews go off afterwards. `thumbnailsProvider()` accessor for the
  render wait.
- `MainWindow`: `a.tiles` ("layout-grid" icon, `Ctrl+1`,
  `pane()->toggleTiles()`), enabled only while the active pane's
  thumbnails switch is on (`refreshActions`), checked from
  `showsTiles()` — `Ctrl+1` inert while the switch is off. The wheel
  branch of `eventFilter` asks the widget under the pointer for a
  `FileView` ancestor first (`@MX:WARN`): Tiles -> `resizeTiles` and the
  event consumed; a detailed list keeps the text zoom exactly as
  `theTextSizeStepsAndIsRemembered` pins it.
- `Settings::thumbnailEdge()` / `setThumbnailEdge(int)` — key
  `files/thumbnailEdge`, clamped on read, default 128.
- `ThumbnailProvider::idle()` and `PaneWidget::thumbnailsProvider()` —
  the `--tiles` render waits until no ask is in flight (5 s at most).
- `src/main.cpp`: the `--tiles` flag — both panes get the switch and the
  tiles, the wait, then the grab; the store is redirected under the
  render's temp folder (a look render must not write the user's cache).
- `resources/icons/layout-grid.svg` (Lucide, the same header as
  `image.svg`, under the existing `LICENSE.lucide`) and its
  `resources/resources.qrc` entry; `cmake` re-run (the qrc is read at
  configure time).
- Tests: `test_fileview` two slots (finished as described),
  `test_panewidget` one slot (`ctrl1SwapsListAndTilesAndKeepsTheCursor`:
  twelve files, cursor `k.png`, `a.png`+`c.png` marked, the status line
  read in Details and again in Tiles and back, the switch off from tiles
  returning the list with cursor and marks, and no
  `files/thumbnailEdge` key from a pure switch), `test_mainwindow` one
  slot (`theTileEdgeIsRemembered`: the action's gate, the wheel
  arithmetic through the real filter, the details wheel zooming the text
  and moving no edge, a second window at the remembered edge, the clamp
  round-trips, the inactive pane made active by the wheel over its
  tiles).

**RED evidence** (captured before any implementation existed; the
verbatim output at `/tmp/moai-thumb-run/m5-red.txt`, `ninja` exit 1,
42 errors): `tests/fileview.cpp:1844:12: error: no member named
'resizeTiles' in '(anonymous namespace)::RecordingView'` (and at `:1830`
.. `:1841`), `:1799:44` and `:1808:23: error: no member named
'tileNameLines' in 'FileView'`, `Settings::setThumbnailEdge` /
`thumbnailEdge` (`:104`, `:1248`, `:1655`, `:1791`, `:1825`),
`tests/panewidget.cpp:1467:73: error: no member named 'toggleTiles' in
'PaneWidget'` and `showsTiles` (`:1474` .. `:1515`),
`tests/mainwindow.cpp:1397` / `:1404` / `:1497:34: error: no member
named 'tiles' in 'MainWindow::Actions'`, `showsTiles` / `setShowsTiles`
(`:1408`, `:1434`, `:1449` ...), `Settings::thumbnailEdge` /
`setThumbnailEdge` (`:1392` ... `:1471`).

**Test totals.** `test_fileview` 23 -> **25** passed (23 test slots — the
plan §J's 16 + 3 M0 + 2 M4 + 2 M5 — plus the two fixture slots).
`test_panewidget` 42 -> **43** passed (41 slots + the two fixture
slots). `test_mainwindow` 41 -> **42** passed (40 slots — the plan §J's
36 + 2 M3 + 1 M4 + 1 M5 — plus the two fixture slots). The plan §I's M5
figures ("23 / 42 / 40") count test slots; the `Totals:` lines show them
with the fixtures on top, as every earlier milestone recorded.
`test_thumbnails` unchanged (11 passed, 1 skipped — the AC-009b skip of
this machine). Full suite:
`RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`
-> `100% tests passed, 0 tests failed out of 19` (exit 0), run again
after the last `main.cpp` change.

**Per-AC** (observed lines from the offscreen runs):

- AC-013 PASS — `PASS : TestFileView::tilesAreAGridOfPicturesWithNames()`
  (3 columns at the view's 388-px viewport and edge 100; the cells
  `edge + fontMetrics().height() * 2 + 8` exactly, the last column
  taking the remainder; file 0 at (0,0), 3 at (1,0), 6 at (2,0),
  `indexAt(cell centre)` naming each file back; every picture inside the
  top 100 x 100 of its tile at **67 px high** — the aspect kept; notes.txt
  and dir/ at the tile's size with no picture pixels; an 80-character
  name on two lines, the second ending in the ellipsis; at text scale
  2.0 the cells higher by the two lines, the square still 100)
  - AC-013a PASS (inside the slot) — the 160-px pane: one column, the
    files top down in the list's order, the Unicode names and the
    200-character name laid in at most two lines, the long one ending in
    the ellipsis
  - AC-013b PASS (inside the slot) — `Theme::apply(Dark, "dracula")`
    repaints the cursor tile (accent changed, tile differs) while the
    picture's inside pixels stay identical
- AC-014 PASS — `PASS :
  TestPaneWidget::ctrl1SwapsListAndTilesAndKeepsTheCursor()` (the key
  wired as the window wires it: tiles with cursor `k.png`, marks
  `a.png`, `c.png` in that order, the status line what it read in
  Details; back to Details with all three the same; nothing stored; off
  from tiles returns the list with the cursor and the marks)
- AC-016 PASS — `PASS : TestFileView::ctrlWheelSizesTheTiles()`
  (120 -> one step of 16; 144, 160, 176; ten down land on 48 and not
  below; thirteen up from 48 land **exactly** on 256 and the fourteenth
  stays; four 30-deltas are one step; every step remembered —
  `Settings::thumbnailEdge() == 240` at that point; a stored 9999 reads
  256 and a stored 8 reads 48; in Details a delivered Ctrl+wheel moves
  no edge and stores nothing; `activated` emitted for the pane) and
  `PASS : TestMainWindow::theTileEdgeIsRemembered()` (the same
  arithmetic through the window's real filter; the text scale untouched
  while tiles resize; the details wheel zooms the text and moves no
  edge; a second window enters Tiles at the remembered 256, at 128 with
  nothing stored, 256 from a stored 9999 and 48 from a stored 8; the
  wheel over the inactive right pane resizes it and makes it the active
  pane, the text scale untouched; the switch off while tiles shown
  returns the list and disables the action)

**Measured / observed.** The M0 repaint measurement still prints inside
`everythingWorksInTheTileView`: one cursor move at 1180 x 660 with
256 px tiles, 1-2 ms (bound 16 ms) — M5 may keep repainting the whole
viewport. The look-check pictures of the plan (`--render <png> --tiles`,
a folder of eight images — six PNGs of different sizes and an SVG —
light and dark, at 48, 128 and 256 px) are at
`/tmp/moai-thumb-run/renders/tiles-{48,128,256}-{light,dark}.png`
(outside the tracked tree, like the M0 probe artifacts); the dark ones
carry the app's dark palette (window `#1b1d21`) and each edge differs,
so the remembered edge is read by the render. The on-screen look beyond
these pictures belongs to the review (acceptance.md §D.4).

**Deviations and clarifications (with the plan line).**

- **Entering Tiles reads the edge in `FileView::setLook`** (plan §G: "Read
  by `FileView` when it enters Tiles") — and every test that pins a tile
  geometry therefore stores the edge first (`Fixture::setTiles`, the
  measurement method, the tile slots): without it, a bare `FileView`
  test would inherit whatever a previous slot's wheel had stored. The
  behaviour the ACs ask for (AC-016 step 4) is asserted in
  `theTileEdgeIsRemembered`.
- **`FileDelegate` and `TileDelegate` are two delegates swapped by
  `setLook`** rather than one delegate branching on the look; both live
  in `FileView.cpp`'s anonymous namespace as `FileDelegate` does (plan
  §D says "a second delegate"; the §H sketch's `TileDelegate` forward in
  the header is not needed with the swap approach).
- **The Ctrl+wheel filter walks the widget under the pointer up to the
  first `FileView`** and breaks there (plan §G "asks the widget under the
  pointer for a FileView ancestor (qobject_cast upward)"): a pane whose
  list is Details keeps the text zoom, as `theTextSizeStepsAndIsRemembered`
  requires.
- **`--tiles` renders redirect the thumbnail store** to the render's
  temp folder: the plan promises that renders which never switch
  thumbnails on leave the user's cache alone (§E); `--tiles` does switch
  them on, so it redirects — a scripted look render must not write the
  user's cache.
- **`renderTo` applies `Theme::apply(mode, Settings::scheme())`** instead
  of `Theme::apply(mode)`: the plan's M5 look pictures are "light and
  dark", but `--theme dark` cannot darken a render — `Theme::apply(mode)`
  uses the in-memory scheme "default", whose `dark = false` (the fact M3
  recorded; `Theme` is not modifiable per plan §J). Unseeded the setting
  reads "default" and the behaviour is byte-for-byte as it was.
- **`theTileEdgeIsRemembered` drives the real `a.tiles` action with
  `trigger()` rather than a QTest key press**: at the time, a QTest
  press of Ctrl+1 did not reach the action inside the `QMainWindow`
  (offscreen, Qt 6.10.3) and was read as a platform limitation, the
  key behaviour of AC-014 and the inert half of AC-012 being left to
  `test_panewidget`'s plain `QWidget` window. **That reading was
  wrong**: the owner later found by hand in the real app that Cmd+1
  does nothing and the View menu holds no Tiles entry. The cause was
  in this window, not in the platform: `a.tiles` was made with the
  shortcut but handed to no widget, menu or tool bar (its
  `associatedObjects()` empty — probed against the same press setup,
  where the sibling `folderSizes` with `Ctrl+L` in the View menu and a
  plain `addAction`-ed action both **fire**), so its `WindowShortcut`
  never resolved; and `refreshActions()` — the only place that gates
  the action on the pane's thumbnails switch — never ran after the
  switch flipped, because `PaneWidget::setShowsThumbnails` and
  `setShowsTiles` emitted no `stateChanged`. Corrected in the
  run-phase follow-up (see §E.2.1 below): the action now stands in the
  View menu beside the folder sizes and the folder tree, the two
  setters emit `stateChanged`, and the new window slot
  `ctrl1SwapsTheActivePaneAndTheViewMenuHoldsTiles` presses the real
  key. The `trigger()`-driven assertions here stay; what remains a
  hand check is the hardware Cmd+1 through the native menu bar
  (acceptance.md §D.4, R-7).
- `ThumbnailProvider::idle()` and `PaneWidget::thumbnailsProvider()` are
  two small const accessors beyond the §E/§H sketches, the only window
  the `--tiles` wait has on "nothing in flight".

### E.2.1 Run-phase follow-up — the Ctrl+1 defect the owner found by hand — DONE

On top of M7 (`745cccf`). The owner's hand test of the real app on
macOS reported: the Thumbnails toolbar button works, but Cmd+1 does
nothing, and the dropdown menu holds no Tiles entry.

**Cause (two parts, both in the run phase's M5 wiring).**

1. `a.tiles` was created with the `Ctrl+1` shortcut but added to
   nothing — no menu, no button row, no widget (it is not in
   `createMenus`' View menu, not in the button-row list, and outside
   the cut/copy/paste `addAction` loop). A `WindowShortcut` action
   resolves its key through the widgets it is associated with; with
   `associatedObjects()` empty the key never resolves. Reproduced
   offscreen: the press of Ctrl+1 (the file's own `pressSequence`,
   which presses exactly the modifiers the sequence carries) does
   nothing while the same press fires for the sibling `folderSizes`
   (`Ctrl+L`, in the View menu) and for a plain `addAction`-ed action
   in the same window, same focus, same enabled action.
2. The enabled gate — `refreshActions()`, the only place that sets
   `a.tiles` enabled/checked from the active pane — never ran when the
   switch flipped: `PaneWidget::setShowsThumbnails` and
   `setShowsTiles` emitted no `stateChanged`, and the Thumbnails
   button's path (the pane's own button action) does not reach
   `MainWindow::refreshActions` either. So even a wired key would have
   found the action disabled after the owner turned the switch on by
   the button. (`theTileEdgeIsRemembered` only ever saw the action
   enabled because its row click moved the cursor and a cursor change
   emits `stateChanged` — by luck, not by wiring.)

**Fix.** `MainWindow::createMenus` puts `a.tiles` in the View menu
right after the folder tree (its neighbour switches);
`PaneWidget::setShowsThumbnails` and `setShowsTiles` emit
`stateChanged` at their end, so the window's actions follow the switch
and the look immediately, from every path that flips them. The gating
is untouched: the key acts on the active pane only and stays inert
while the switch is off (the action stays disabled). Ctrl+wheel
hardware behaviour is untouched.

**Test.** `test_mainwindow`
`ctrl1SwapsTheActivePaneAndTheViewMenuHoldsTiles` (RED before the
fix — the menu assertion failed first, and the probe runs showed the
press not firing on an enabled, orphaned action), GREEN after: the
View menu holds the Tiles entry beside the folder sizes and the
folder tree; the press is inert while the switch is off; after the
button turns the switch on it swaps the active pane to Tiles and back;
the other pane only swaps when it is the active one and the menu's
check mark follows it. `test_panewidget`'s `ctrl1SwapsListAndTiles`
(unmoved) still passes; the suites: `test_mainwindow` 43 passed (was
42), `test_panewidget` 44 passed, ctest `100% tests passed, 0 tests
failed out of 19`, exit 0.

### E.2.2 Second follow-up — the Thumbnails item in the View menu — DONE

The owner's second hand test, on the build of `1fc4c61`: the Tiles entry
is in the View menu and works, Cmd+L works by its key, and the menu holds
no Thumbnails entry. That matches the plan as written (plan.md §H put
`a.thumbnails` in the button row only), not a regression; the owner
expects the switch beside the Tiles entry. One line in
`MainWindow::createMenus`: `a.thumbnails` is added to the View menu right
before `a.tiles`. The test above gained the matching assertion (RED
first: "the View menu holds no Thumbnails entry", then GREEN). The
orchestrator made this change itself (two lines) and re-ran the suite:
`100% tests passed, 0 tests failed out of 19`. Whether the physical
Cmd+1 now fires on macOS was not confirmed by the owner's answer: the
question put to them about the menu was answered "tiles work fine", and
the key itself remains a hand check.

### E.2.3 Third follow-up — the rows of the list after the tiles — DONE

The owner's third hand test: after leaving the tile view, the rows of
the list kept the height of the tiles (a screenshot showed rows about
157 px high). Cause: the tiles set their cell height on the vertical
header's default section, and the way back to the list (`setLook`,
Details branch) never re-applied the list's own row height; only
`setShowsPreviews` did. So with the previews on, the list came back with
tile-height rows. Diagnosed with a temporary probe in `test_mainwindow`
(row height 40 in the list, 166 in tiles, still 166 after leaving them;
switching the previews off from the tiles gave 30, so that path was
already right). Fix: `FileView::applyDetailsRowHeight()` holds the one
rule and is called from `setShowsPreviews` and from the Details branch
of `setLook`. Test: `test_mainwindow`
`leavingTheTilesGivesTheListItsRowsBack` (40 with the previews, the tile
height in tiles, 40 after leaving them, the original height after
switching the previews off from the tiles). The orchestrator made this
change itself and re-ran the suite: `100% tests passed, 0 tests failed
out of 19`. The regression test was written after the fix; the failing
state is the probe's output above, not a run of the test itself.

### E.2.4 Fourth follow-up — a key for the Thumbnails switch — DONE

The owner confirmed by hand that Cmd+1 now fires on macOS and that the
rows of the list are right again, and asked for a key on the Thumbnails
switch too. That changes one detail of the owner's own earlier decision
(the switch was planned "a button, no key"); the switch stays per pane
and per session. Key: `Ctrl+Shift+1` (`Cmd+Shift+1` on a Mac), beside
`Ctrl+1`; it was free in the app. One line in `MainWindow::createActions`
(the action already stood in the View menu and the button row, so its
shortcut resolves). Test: `test_mainwindow`
`ctrlShift1TurnsTheThumbnailsOfTheActivePane` (RED first: the press left
the switch off; then GREEN: on, with the Tiles action enabled and the
menu's check mark set; off again; the other pane untouched). The
orchestrator made this change itself and re-ran the suite: `100% tests
passed, 0 tests failed out of 19`. The real Mac press is the owner's to
confirm.

### E.2.5 Merge of main into the branch — DONE

`main` (130 commits to `9bdc7f4`: SPEC-COLS-001's six columns and chooser,
SPEC-TABS-001's tab menus, drops and drags, and the SPECs around them)
merged into `WT-thumb-images` at `d672128`; nothing of the branch was
rewritten and nothing was pushed. Six files conflicted; every one kept
both sides.

- `CMakeLists.txt` — the union of both source lists (TabBar,
  OperationsWindow, Highlighter from main; GridProxyModel, Thumbnails,
  ImageViewerWindow from the branch) and both test lists
  (`operationswindow`; `thumbnails`, `imageviewer`).
- `src/panels/FileView.h` — both public APIs and member groups beside
  each other (the Look/tile/previews block and the columns/
  hide-extensions block), both signal sets (`cursorChanged`,
  `selectionChanged`; `columnsChanged`).
- `src/panels/FileView.cpp` — the details delegate carries the branch's
  thumbnail/previews seams and main's `hideExtensions` seam, and its
  paint both replaces the icon with the preview and trims the name by
  the shared extension rule; `setupDetailsHeader()` is main's (six
  sections, the header menu, `updateColumns()`), the drop event asks
  main's one `dropAction()` rule, and the grid, the view↔file index
  mapping and the path-carried selection stay the branch's.
- `tests/fileview.cpp`, `tests/mainwindow.cpp`, `tests/panewidget.cpp`
  — every helper and every slot of both sides kept; no test of either
  side was adapted, weakened or dropped (the fixtures never actually
  clashed, the conflicts were additive).

One semantic gap fixed beyond the markers: main's hide-extensions trim
painted only the details rows, and a tile's name would have kept the
extension. `TileDelegate` now takes the same seam and trims by
`fileExtension` exactly as the list does (a file's extension goes, a
folder's dotted name stays whole); new `test_fileview`
`tilesFollowTheExtensionsChoice` pins it on the rendered tile.

After the merge: `cmake -S . -B build && cmake --build build` clean, and
`RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout
120` — `100% tests passed, 0 tests failed out of 20`, three full runs in
a row (the three merged programs also three extra runs each). Totals:
fileview 33, panewidget 69, mainwindow 65, thumbnails 11 passed 1
skipped (the local Qt's missing WebP/TIFF plugins, as at M7), all others
as on their own sides; 442 passed, 0 failed over the twenty programs.

### M6 — CI and delivery (REQ-022; AC-022) — DONE, the CI half awaits its run

Solo, serial; on top of M5 (`f4d4c8d`). Committed on `WT-thumb-images`
with this evidence in one commit.

**1. The local bundle check** — `macdeployqt` (Qt 6.10.3,
`~/Qt/6.10.3/macos/bin/macdeployqt`) run on a **copy** of the built app
(`cp -R build/bin/rust-commander.app /tmp/moai-thumb-run/deploy/`, never
on the only copy; the deployed copy stays outside the repository and is
not committed). Exit 0. The verbatim listing of
`Contents/PlugIns/imageformats/`:

```
total 3344
drwxr-xr-x@ 6 chimin  wheel      192 Dec  5 16:07 .
drwxr-xr-x@ 8 chimin  wheel      256 Dec  5 16:07 ..
-rwxr-xr-x@ 1 chimin  wheel   189104 Dec  5 16:07 libqgif.dylib
-rwxr-xr-x@ 1 chimin  wheel   174704 Dec  5 16:07 libqico.dylib
-rwxr-xr-x@ 1 chimin  wheel  1167328 Dec  5 16:07 libqjpeg.dylib
-rwxr-xr-x@ 1 chimin  wheel   174352 Dec  5 16:07 libqsvg.dylib
```

**The finding, exactly as plan M6 provides for it:** the SVG plugin is
in the bundle (`libqsvg.dylib`), but **no WebP plugin and no TIFF
plugin** — this machine's Qt install lacks the `qtimageformats` add-on
(the fact M0 recorded from `supportedImageFormats()`: no webp, no
tiff). The local listing therefore cannot be AC-022's full evidence;
per plan M6 item 1 the finding is recorded here and **the CI listing is
the evidence instead**.

**2. The CI change** (`.github/workflows/ci.yml`, 46 added lines, no
step shortened or weakened):

- both jobs' `jurplel/install-qt-action@v4` gained
  **`modules: 'qtimageformats'`** beside the existing
  `archives: 'qtbase qtsvg'` (macOS job's Install Qt, Windows job's
  alike). **The `modules` beside `archives` form is UNVERIFIED until a
  CI run reads its install log** — M0 could not establish it locally
  (research §10 item 8); if the combination is rejected, the fallback
  the research names is dropping `archives` and trying
  `modules: 'qtsvg qtimageformats'`.
- a step after each deployer that **lists `imageformats` and fails
  unless the WebP, the TIFF and the SVG plugins are all there**:
  "The image format plugins are in the bundle" (macOS, after Package,
  before the packaged-app check) greps the listing for `libqwebp`,
  `libqtiff` and `libqsvg`; "The image format plugins are in the stage"
  (Windows, after Package, before the upload) filters
  `dist/rust-commander/imageformats` for `qwebp`, `qtiff`, `qsvg` DLLs.
  A missing plugin fails the job with `::error::` / `throw`.

**3. The Windows half is a pre-merge gate**, per plan M6 item 3: the PR
of Route B is not merged before the Windows job is green with that
listing in its log. Nothing of that gate can be exercised from this
machine.

**AC-022 verdict for this run: PARTIAL, with the reason** — the local
macdeployqt half holds for the SVG plugin and is a recorded finding
(not a pass) for WebP and TIFF; the CI install form and both listing
steps are in place but only a CI run can confirm them. Reported NOT
FULLY MET rather than passed.

### M7 — Build and verification — DONE (AC-022's CI half excepted, see M6)

Solo, serial; on top of M6 (`edd606d`); the closure commit is
**`8a0e364`**, the signal rides the commit after it.

**The per-AC table, all 22 primaries and the 14 edge cases** (observed
lines from `QT_QPA_PLATFORM=offscreen build/bin/test_<name>`; every
program run again for this table after the last code change):

| AC | Test | Verdict | Observed line / note |
|---|---|---|---|
| AC-001 | test_thumbnails `imagesAreFoundByTheReadersFormats` | PASS | `PASS : TestThumbnails::imagesAreFoundByTheReadersFormats()` |
| AC-002 | test_thumbnails `aBrokenImageGivesNoThumbnail` | PASS | `PASS : TestThumbnails::aBrokenImageGivesNoThumbnail()` |
| AC-002a | inside AC-002 (the handed-in suffix list) | PASS | inside the slot (M1/M2 evidence) |
| AC-002b | inside AC-002 (`lock.png` unreadable) | PASS here | the non-Windows branch ran on macOS; its Windows half is `QSKIP`ped there by `Q_OS_WIN` |
| AC-003 | test_thumbnails `memoryStaysWithinItsBound` | PASS | `PASS : TestThumbnails::memoryStaysWithinItsBound()` |
| AC-004 | test_thumbnails `thumbnailsAreKeptOnDisk` | PASS | `PASS : TestThumbnails::thumbnailsAreKeptOnDisk()` |
| AC-004a | corrupt cache file is a miss | PASS | through the provider's disk-hit flow (M2) |
| AC-004b | unwritable root (under a regular file) | PASS | inside the slot (M1) |
| AC-005 | test_thumbnails `aChangedFileGetsANewThumbnail` | PASS | `PASS : TestThumbnails::aChangedFileGetsANewThumbnail()` |
| AC-006 | test_thumbnails `theDiskCacheShedsItsOldestFiles` | PASS | `PASS : TestThumbnails::theDiskCacheShedsItsOldestFiles()` |
| AC-007 | test_thumbnails `onlyVisibleRowsAreMadeAndStaleOnesDropped` | PASS | `PASS : TestThumbnails::onlyVisibleRowsAreMadeAndStaleOnesDropped()` (re-run green after the AC-011a fix) |
| AC-008 | test_thumbnails `aListingDoesNotWaitForThumbnails` | PASS | `PASS : TestThumbnails::aListingDoesNotWaitForThumbnails()` |
| AC-009 | test_thumbnails `picturesAreDecodedSmallUprightAndBounded` | PASS | `PASS : TestThumbnails::picturesAreDecodedSmallUprightAndBounded()` |
| AC-009a | HEIC/RAW documented | PASS (documented) | `AC-009a (documented): heic.heic detected = false / img.nef detected = false` |
| AC-009b | WebP/TIFF | SKIP (expected here) | `SKIP : TestThumbnails::webpAndTiffAreDecodedLikeTheOtherFormats() the WebP and TIFF image format plugin is not installed on this machine` |
| AC-009c | no size | PASS | inside the slot |
| AC-009d | outside reference in an SVG | PASS | inside the slot |
| AC-010 | test_fileview `theListShowsThumbnailsInPlaceOfTypeIcons` | PASS | `PASS : TestFileView::theListShowsThumbnailsInPlaceOfTypeIcons()` |
| AC-010a | hidden and symlink | PASS | inside the slot (M4) |
| AC-010b | cut | PASS | inside the slot (M4) |
| AC-011 | test_fileview `aLateThumbnailLeavesCursorAndMarksAlone` | PASS | `PASS : TestFileView::aLateThumbnailLeavesCursorAndMarksAlone()` |
| AC-011a | modified while shown, refresh | PASS | `PASS : TestPaneWidget::aRefreshedFolderShowsTheNewPicture()` (new, see below) |
| AC-012 | test_panewidget `everyPaneStartsWithoutThumbnails` + the window switch | PASS | `PASS : TestPaneWidget::everyPaneStartsWithoutThumbnails()` and `PASS : TestMainWindow::theThumbnailsSwitchFollowsTheActivePane()` (M4); the tile steps (`Ctrl+1` inert, off from tiles) in AC-014's slot (M5) |
| AC-013 | test_fileview `tilesAreAGridOfPicturesWithNames` | PASS | `PASS : TestFileView::tilesAreAGridOfPicturesWithNames()` |
| AC-013a | narrow pane, RTL, Unicode | PASS | inside the slot |
| AC-013b | theme switch | PASS | inside the slot |
| AC-014 | test_panewidget `ctrl1SwapsListAndTilesAndKeepsTheCursor` | PASS | `PASS : TestPaneWidget::ctrl1SwapsListAndTilesAndKeepsTheCursor()` |
| AC-015 | test_fileview `everythingWorksInTheTileView` + `navigationRestoresInTheTileView` + `liveFilterWorksInTheTileView` | PASS | the three `PASS` lines (M0), re-run green over the M5 delegate |
| AC-016 | test_fileview `ctrlWheelSizesTheTiles` + test_mainwindow `theTileEdgeIsRemembered` | PASS | both `PASS` lines |
| AC-017 | test_mainwindow `f3OpensAnImageInTheViewerEnterStillTheApp` | PASS | `PASS : TestMainWindow::f3OpensAnImageInTheViewerEnterStillTheApp()` (AC-018a's typed path inside) |
| AC-018 | test_imageviewer `fitsZoomsAndPans` | PASS | `PASS : TestImageViewer::fitsZoomsAndPans()` |
| AC-018a | typed path by name | PASS | `PASS : TestImageViewer::aTypedPathWalksTheFolderByName()` |
| AC-019 | test_imageviewer `nextAndPreviousWalkTheFoldersImages` | PASS | `PASS : TestImageViewer::nextAndPreviousWalkTheFoldersImages()` |
| AC-020 | test_imageviewer `anAnimatedGifPlays` | PASS | `PASS : TestImageViewer::anAnimatedGifPlays()` (QMovie ticks offscreen — M0's answer; no QSKIP) |
| AC-021 | test_imageviewer `escClosesAndTheStatusTellsThePicture` + test_mainwindow `theViewerClosesWithTheWindow` | PASS | both `PASS` lines (the 257 MiB sparse file included) |
| AC-022 | macdeployqt + CI | **PARTIAL / NOT FULLY MET** | the local listing holds the SVG plugin only — WebP and TIFF are absent because this machine's Qt lacks `qtimageformats` (M6's recorded finding); the CI install form and both listing steps are in place but **only a CI run can confirm them**; the Windows half is a pre-merge gate |

Count: 21 of the 22 primaries PASS; AC-022 partial with the reason
above. Edge cases: 12 PASS, AC-009a documented, AC-009b SKIP (expected
on this machine; on a machine with the plugins the slot renders both
formats — R-8's honest skip).

**The AC-011a closure (commit `8a0e364`).** Writing the final table left
AC-011a without an asserting test, and the slot written for it
(`TestPaneWidget::aRefreshedFolderShowsTheNewPicture`: the store warmed
with the old red picture, the row showing it, the file rewritten blue
and `setModified` one second on, `refresh()`, the row must show the new
picture and never the old one) **failed against the committed code**: a
changed file's row kept its old picture for ever. The cause: the view
skipped asking when `cached(path)` answered — and `cached()` maps the
path to the key of its **last ask**, so after a change the stale key
kept answering and no ask for the new key ever went out. The fix keeps
REQ-007's economy where it belongs: the view now **always** asks, and
the provider's own in-memory short-circuit (a key lookup, no read, no
decode, no signal) answers unchanged files; the ask itself ties the
path to the key of the file as it is now, so the old picture can
neither stop the new ask nor be painted for it again (REQ-005). The
slot is a characterisation test for behaviour that exists from M4's
wiring plus this fix — it did not drive new API. AC-007's
second-ask-stays-silent assertion still passes (the short-circuit is
the provider's own).

**The plan's M7 list, verbatim results:**

1. `cmake --build build` — exit 0.
2. The programs off screen: `test_thumbnails` **11 passed, 1 skipped**
   (AC-009b), `test_imageviewer` **7 passed**, `test_fileview` **25
   passed** (25 slots + the two fixture slots), `test_panewidget` **44
   passed** (42 slots — 40 + the M5 slot + the AC-011a closure slot —
   plus the two fixture slots), `test_mainwindow` **42 passed** (40
   slots + the two fixture slots), `test_viewer` **11 passed**.
3. `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout
   120` — `100% tests passed, 0 tests failed out of 19` (exit 0), run
   twice after the last code change.
4. `shasum -a 256 -c /tmp/moai-thumb-run/other-specs.sha256` — all 12
   files of `.moai/specs/SPEC-PATH-001/` and `.moai/specs/SPEC-VIEW-001/`
   OK (exit 0).
5. `git diff --name-only 8dc3603 HEAD -- src tests CMakeLists.txt .github
   README.md resources` — the 25 tracked files of plan §J and nothing
   else (`README.md` untouched, the sync phase's; `FileProxyModel` never
   needed, as M0 recorded).
6. `git diff 8dc3603 HEAD -- src/panels/FileModel.cpp src/panels/FileModel.h
   src/viewer/ViewerWindow.cpp` — empty; and `CMakeLists.txt`'s only
   rewritten line is the `APP_TESTS` append the plan §H itself specifies
   (`thumbnails imageviewer`), all other lines added.
7. This section and §E.3.

**Not met / not verifiable here** (honesty over completeness):
AC-022's WebP and TIFF plugin listing locally (the finding is recorded
in M6); the CI install form (`modules:` beside `archives:`) and both
listing steps await a CI run; the Windows half is the PR's pre-merge
gate. The on-screen look beyond the `--tiles` render pictures, and the
real hardware handling of `Ctrl+1` / `Ctrl+wheel` on macOS, belong to
the review (acceptance.md §D.4, R-7).

## §E.3 Run-phase Audit-Ready Signal

```yaml
run_complete_at: 2026-12-05T15:18:04Z
run_commit_sha: 8a0e364   # the last code commit of the run (the AC-011a
                          # closure); this signal itself rides the commit
                          # after it, together with the M7 evidence above
run_status: complete_with_one_partial_ac   # M0-M5, M7 done; AC-022 partial
ac_pass_count: 21          # of the 22 primary ACs
ac_fail_count: 0           # none failed; AC-022 is PARTIAL (not passed,
                           # not failed): the local bundle holds the SVG
                           # plugin, WebP and TIFF await the CI listing
edge_case_counts: {pass: 12, documented: 1, skip: 1}   # AC-009a documented,
                           # AC-009b skipped (no WebP/TIFF plugin locally)
preserve_list_post_run_count: 27   # 26 tracked paths (the 25 of the scope
                           # check + this progress.md) + the branch's
                           # uncommitted telemetry file .moai/state/config-cache.json,
                           # which is never committed
l44_pre_commit_fetch: not_performed   # the worktree branch WT-thumb-images
                           # is local-only; nothing was fetched, nothing
                           # pulled (the SPEC documents ride the branch
                           # commits and reach main at the merge)
l44_post_push_fetch: n/a   # nothing was pushed, per the run rules
new_warnings_or_lints_introduced: none  # the only compiler warning in the
                           # range is the pre-existing -Wmultichar at
                           # tests/mainwindow.cpp:493 (present at 8dc3603);
                           # no lint toolchain exists in the repository
cross_platform_build:
  macos_local: pass        # arm64, Qt 6.10.3, Release; full suite green
  windows_local: n/a       # no Windows machine; the Windows half of AC-022
                           # is the PR's pre-merge CI gate
  linux: n/a               # not built or tested (CI has no Linux job)
total_run_phase_files: 26  # tracked: the 25 paths of the §J scope check
                           # + progress.md; render/probe artifacts live
                           # outside the repository under /tmp/moai-thumb-run/
m1_to_mN_commit_strategy: one commit per milestone on WT-thumb-images
                           # (code + its evidence together, the evidence
                           # written before its commit): M0 3896b61, M1
                           # 710c834 (+ the draft->in-progress frontmatter
                           # flip), M2 4181b72, M3 b1d6c9c, M4 ec9455a,
                           # M3+M4 evidence d8fdaf1 (written after those
                           # commits, by the earlier pass), M5 f4d4c8d,
                           # M6 edd606d, M7 closure 8a0e364, signal next
test_totals_final:
  test_thumbnails: "11 passed, 0 failed, 1 skipped"   # the AC-009b skip
  test_imageviewer: "7 passed, 0 failed, 0 skipped"
  test_fileview: "25 passed, 0 failed, 0 skipped"     # 25 slots incl. fixtures
  test_panewidget: "44 passed, 0 failed, 0 skipped"   # 42 slots incl. fixtures
  test_mainwindow: "42 passed, 0 failed, 0 skipped"   # 40 slots incl. fixtures;
                           # 43 after the E.2.1 follow-up (+1, the Ctrl+1
                           # window test; the other totals unchanged there)
  test_viewer: "11 passed, 0 failed, 0 skipped"
  ctest: "100% tests passed, 0 tests failed out of 19"  # exit 0
hand_checks_for_the_review:          # acceptance.md §D.4, R-7
  - the on-screen look beyond the --tiles render pictures
    (/tmp/moai-thumb-run/renders/tiles-{48,128,256}-{light,dark}.png)
  - real Ctrl+wheel on macOS hardware, and the hardware Cmd+1 through
    the native menu bar: the key itself is pinned offscreen since the
    E.2.1 follow-up (the earlier "the press does not reach the action"
    reading was the orphaned action defect, corrected there), but what
    a real Command press does against the native menu bar of macOS is
    still only checkable by hand
  - the WebP/TIFF listing of a CI bundle (AC-022) and the install form
    (modules: 'qtimageformats' beside archives:)
sync_phase_notes: >
  The status stays in-progress for the sync phase (manager-docs owns the
  close). README.md and .moai/project/{product,structure,tech}.md are
  untouched ("17" -> "19" and the feature lines are the sync phase's).
```

## §E.4 Sync-phase Audit-Ready Signal

```yaml
sync_complete_at: 2026-12-05
sync_commit_sha: pending (this signal rides the sync commit itself; the
                   orchestrator merges the branch afterwards)
sync_status: complete
documents_changed:
  - "README.md (worktree): the image viewer joins the F3/F4 bullet with its
    keys and its formats sentence (Qt's readable formats; WebP and TIFF only
    where the image-format plugins are installed; HEIC and RAW named as not
    supported); the Thumbnails switch and the tile view got two bullets in
    Looking at files; the keyboard reference gained Ctrl+Shift+1, Ctrl+1 and
    the image viewer's zoom and next/previous rows, and the Ctrl+wheel row
    names the tile sizing; the tests paragraph says twenty programs and
    names thumbnails and imageviewer; --render grew [--tiles]"
  - ".moai/project/product.md (worktree): a Thumbnails/tile-view bullet in
    File management (switch, 32 px previews, grid, Ctrl+wheel edge, engine
    and caches) and an image-viewer bullet under Viewer and editor; the
    off-screen rendering line carries --tiles"
  - ".moai/project/structure.md (worktree): the tree comments and the icons
    count (41, was 35); 20 test executables and the 20-name APP_TESTS list
    (was 18/17, both stale); the module map carries GridProxyModel,
    ImageViewerWindow and Thumbnails; the who-includes-whom rows of
    MainWindow, PaneWidget, FileView refreshed and rows added for
    ImageViewerWindow.cpp and Thumbnails.cpp; the FileView, PaneWidget,
    GridProxyModel, Thumbnails and ImageViewerWindow module rows written;
    the threading model is three ways now (the provider's own two-thread
    pool) and the image viewer's off-GUI-thread load joins item 2;
    files/thumbnailEdge in the State Persistence table and the per-session
    switches named in the in-memory list; the tests-layout coverage and
    QSKIP counts refreshed (26, was 18; the Trash skip moved to
    tests/fileops.cpp:485); three new rows in Where to Change What; the
    main.cpp row describes --tiles"
  - ".moai/project/tech.md (worktree): a framework bullet for the UI-free
    thumbnail engine; --tiles in the offscreen/render bullet; the Test
    section says 20 CTest entries and 404 declared test functions (was
    17 / 269, stale since before the merge) in about 17.7k lines; the CI
    section records modules: 'qtimageformats' beside archives: 'qtbase
    qtsvg' (the unverified install form, with the research fallback named)
    and the plugin-listing gate of both packaging jobs"
frontmatter_status_transitions:
  spec.md: "in-progress -> implemented; updated: 2026-12-05 (the date was
           already today and stays)"
  plan.md_acceptance.md_progress.md: "no transition written: none of the
           three carries a frontmatter block (verified across all 25 SPEC
           folders of the repository — only spec.md ever carries one), so
           the one frontmatter transition of this sync lands on spec.md,
           exactly as M1's draft -> in-progress flip did"
facts_checked_against_code:
  - "the switch: a.thumbnails with Ctrl+Shift+1 (MainWindow.cpp:424), in the
    pane button row (:595) and the View menu (:668); a.tiles with Ctrl+1
    (:430), enabled only while the active pane's switch is on (:912)"
  - "the viewer: showViewer opens ImageViewerWindow for any file
    Thumbnails::isImagePath accepts, F3 and F4 alike (MainWindow.cpp:929);
    Enter/double-click keep Shell::open"
  - "the viewer's keys read from ImageViewerWindow::keyPressEvent: Esc, N /
    PgDn, P / PgUp, + / =, -, 0, Enter refits, arrows pan; drag pans;
    Ctrl+wheel zooms (the header and eventFilter)"
  - "the engine: ThumbnailProvider::m_pool.setMaxThreadCount(2)
    (Thumbnails.cpp:358); ThumbnailStore defaults 64 MiB memory / 200 MiB
    disk (Thumbnails.h:62-64); the 256 MiB decoded guard (Thumbnails.cpp:25)
    and the viewer's 256 MiB file/decoded guards (ImageViewerWindow.cpp:76-77)"
  - "the setting: Settings::thumbnailEdge() reads files/thumbnailEdge,
    clamped 48..256, default 128 (Settings.cpp:96-103)"
  - "CI: both jobs' install-qt-action carry modules: 'qtimageformats'
    (ci.yml:57, :322); the macOS step greps libqwebp libqtiff libqsvg
    (:204-219), the Windows step filters qwebp qtiff qsvg DLLs (:436-449)"
  - "--tiles: main.cpp renderTo switches both panes on, redirects the store
    under the render temp folder, waits until both providers are idle"
  - "counts: APP_TESTS lists 20 programs (CMakeLists.txt:155-157); the test
    sources declare 409 no-argument private slots, 5 of them fixture slots
    (initTestCase / init) -> 404 declared test functions; tests/*.cpp is
    17,744 lines, tests/helpers.h 132"
test_totals:
  measured_by: "not re-run by the sync phase (nothing it does changes code);
                the orchestrator's verification after the merge stands:
                RC_TEST_TRASH=1 ctest --timeout 180 -> 100% passed, 20 of 20"
  suite: "20 programs, 442 passed, 0 failed (E.2.5's post-merge totals)"
  note: "the sync phase documents declared counts (409 slots / 404 test
         functions) from the sources; §E.2's recorded console totals were
         not re-checked by running anything"
corrections_to_earlier_sections: none  # §E.1-§E.3 stand as written; E.2.5
                   # already records the merge itself. One count in the docs
                   # (not in this file) was stale from before the merge and
                   # is corrected by this sync: tech.md's 17 programs / 269
                   # test functions missed operationswindow as well.
observations_for_the_review:
  - "M5's note says the --tiles render waits '5 s at most'; the code's loop
    is 250 polls of 10 ms (main.cpp), i.e. about 2.5 s of sleeping plus
    event-loop time. structure.md describes the loop as 250 polls. §E.2 is
    manager-develop's and was not rewritten."
  - "the E.2.5 console total for test_thumbnails ('11 passed, 1 skipped')
    sits two above the program's ten declared slots; the sync phase ran no
    tests and cannot reconcile it statically — the declared counts in
    tech.md/structure.md come from the sources"
stays_unverified:
  - "AC-022's CI half: the modules-beside-archives install form and both
    plugin-listing steps await a CI run; the Windows half is the PR's
    pre-merge gate (M6's verdict PARTIAL stands)"
  - "AC-009b (WebP/TIFF) skipped on this machine — no qtimageformats plugin
    locally; on a machine with the plugins the slot renders both (R-8)"
  - "the on-screen look beyond the --tiles render pictures under
    /tmp/moai-thumb-run/renders/ (acceptance.md §D.4)"
  - "real-hardware keys on macOS: Cmd+1 through the native menu bar is
    owner-confirmed (E.2.4); Cmd+Shift+1 and a hardware Ctrl+wheel over
    tiles remain hand-check material"
  - "Windows: never built or run for this SPEC (no Windows machine; the CI
    gate is the evidence once it runs)"
sync_phase_record: >
  manager-docs brought README.md and .moai/project/{product,structure,tech}.md
  up to date with the code on WT-thumb-images at f5278f9 (the merge of main
  at d672128 included), filled this section, and performed the one
  frontmatter transition in-progress -> implemented with a HISTORY row, all
  on one commit. The bodies of spec.md, plan.md and acceptance.md were not
  touched. The suite was not run and the real GUI was not started; every
  sentence written was checked against the sources listed above. The
  roadmap row is the orchestrator's, as is the merge and the later
  implemented -> completed close.
```

## Close (2026-12-12)

- **Sync audit: not completed.** The independent audit of the sync commit
  (`991a1d5`) was started on 2026-12-05 and stopped at the account's usage
  limit before it returned a verdict, and it was not run again. In its place
  the orchestrator spot-checked the README's statements about this SPEC
  against the code (the two keys, the 48..256 px range, the 32 px previews,
  the formats sentence, the test programs) and found them true. The other
  documents were not re-checked line by line.
- **Merge:** `WT-thumb-images` was merged into `main` at `cf3ac7b`
  (2026-12-05); `main` is pushed.
- **AC-022 is met.** CI run `47628463881` on `main` (`333f556`): both jobs
  green, the steps "The image format plugins are in the bundle" (macOS) and
  "... in the stage" (Windows) passed. The `modules: 'qtimageformats'`
  install form works. So 22 of 22 acceptance criteria are met; one stays
  partial in substance: that the WebP/TIFF slot itself runs rather than
  skips on CI was not read from the log (the program passes there).
- **Suite on `main` at `333f556`, this machine:** built in a separate
  folder, `RC_TEST_TRASH=1 ctest` → 24 of 25 programs pass, including
  `thumbnails` (11 passed, 1 skipped: the WebP/TIFF slot, as on this
  machine always) and `imageviewer` (7 passed). The one failure,
  `operationswindow` (SPEC-OPS-002, no thumbnail code in it), passed 4 of 4
  times when run alone while other sessions were building: a timing flake
  under load, not a failure of this SPEC. That same program passed in CI.
- **Status:** `implemented → completed`.
- **Still not verified, and now closed with the SPEC:** the on-screen look
  beyond the `--tiles` renders; `Cmd+Shift+1` and a hardware `Ctrl+wheel`
  over tiles on a real Mac (`Cmd+1` the owner confirmed by hand).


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
