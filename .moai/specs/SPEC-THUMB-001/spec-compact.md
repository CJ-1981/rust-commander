# SPEC-THUMB-001 (compact)

Full text: `spec.md`, `plan.md`, `acceptance.md`, `research.md`.

Switch model: decided by the owner on 2026-11-29 (`plan.md` §B) — a
per-pane, per-session Thumbnails switch; `Ctrl+1` only while it is on.

## Requirements

- REQ-THUMB-001 — An image file is found by its suffix, case-insensitive, against what the image reader reports as readable; a fixed list may pre-filter but is never the only source; a folder is never an image.
- REQ-THUMB-002 — When an image cannot be decoded (truncated, 0 bytes, not an image, plugin missing, unreadable), there is no thumbnail, no error shown; type icon and `Shell::open` as before.
- REQ-THUMB-003 — Memory: least-recently-used cache, total cost <= 64 MiB; the store is the only cache.
- REQ-THUMB-004 — Disk: under the app's cache location, made at the first write, never half-written, <= 200 MiB with oldest-first removal; unwritable -> memory only, silent.
- REQ-THUMB-005 — Key = path + size + modification time + edge + pixel ratio; a changed file never uses its stored thumbnail.
- REQ-THUMB-006 — Own worker threads; a listing never waits; a late thumbnail never re-sorts, re-filters or moves cursor/marks.
- REQ-THUMB-007 — Only visible rows are made; stale results dropped; delivered on the GUI thread; a cached thumbnail is not re-read.
- REQ-THUMB-008 — Scaled decode where the format allows; camera orientation applied; SVG without intrinsic size rendered at the requested size; pictures over 256 MiB decoded, or without a size, are refused.
- REQ-THUMB-009 — While thumbnails are on, the detailed list shows the thumbnail in place of the type icon in the Name column, in a square of 32 px; rows then `max(today, 40)` high; other items keep their icon.
- REQ-THUMB-010 — Type icon until the thumbnail arrives; then the row is repainted; cursor, marks, scroll unchanged.
- REQ-THUMB-011 — One switch per pane, per session, off at start; off = exactly as today, `Ctrl+1` does nothing, nothing is made or stored; turned off while tiles show, the pane returns to the list and keeps cursor and marks.
- REQ-THUMB-012 — Tile view: grid by pane width, square-fitted picture of the chosen edge, name below elided after two lines; folder / type icon at tile size otherwise.
- REQ-THUMB-013 — While on, `Ctrl+1` switches list <-> tiles for the active pane, carrying cursor and marks by path; inert while the switch is off.
- REQ-THUMB-014 — In tiles everything works: grid arrows, marking, sweep and rubber band as rectangles of tiles, quick search, live filter, drag and drop, context menu, cut and hidden dimming, cursor and marks restored by path.
- REQ-THUMB-015 — In tiles `Ctrl+wheel` sizes the edge (accumulated angle, steps of 16), clamped 48..256, text untouched; edge stored under one key, default 128; in details `Ctrl+wheel` zooms text as today.
- REQ-THUMB-016 — `F3`/`F4` on an image open the image viewer; `Enter`/double-click still `Shell::open`; a non-image still the text viewer.
- REQ-THUMB-017 — Fitted on open; zoom in / out / 100 %; drag to pan when larger.
- REQ-THUMB-018 — Next / previous image of the folder: in the pane's order, by name when opened by a command; stays at either end.
- REQ-THUMB-019 — An animated GIF plays at every zoom.
- REQ-THUMB-020 — Own window; `Esc` closes; closed with the main window; status with path, pixel size, zoom; read and decoded off the GUI thread, file <= 256 MiB, decoded <= 256 MiB; otherwise a message and a button to open it with its application; still closes, still next/previous.
- REQ-THUMB-021 — Colours of the scheme; starts at 760 x 560.
- REQ-THUMB-022 — CI installs `qtimageformats`; macOS and Windows bundles ship the image format plugins (WebP, TIFF, SVG).

## Acceptance criteria

Scope check: `git diff --name-only -- src tests CMakeLists.txt .github README.md resources`.
Programs: `test_thumbnails` (new), `test_imageviewer` (new),
`test_fileview`, `test_panewidget`, `test_mainwindow`, offscreen.
Baselines (test slots): 16, 40, 36; after this SPEC: 23, 42, 40.

- AC-001 (REQ-001) `imagesAreFoundByTheReadersFormats`.
- AC-002 (REQ-002) `aBrokenImageGivesNoThumbnail`; edges: AC-002a (plugin absent, simulated), AC-002b (unreadable; skipped on Windows).
- AC-003 (REQ-003) `memoryStaysWithinItsBound`.
- AC-004 (REQ-004) `thumbnailsAreKeptOnDisk` (lazy folder, disk hit via the pool, unwritable root); edge AC-004a (corrupt cache file is a miss), AC-004b (unwritable root).
- AC-005 (REQ-005) `aChangedFileGetsANewThumbnail`.
- AC-006 (REQ-004) `theDiskCacheShedsItsOldestFiles` (batch eviction).
- AC-007 (REQ-007) `onlyVisibleRowsAreMadeAndStaleOnesDropped`.
- AC-008 (REQ-006) `aListingDoesNotWaitForThumbnails` (asserted on the provider's own pool).
- AC-009 (REQ-008) `picturesAreDecodedSmallUprightAndBounded`; edges AC-009a (HEIC/RAW: nothing asserted), AC-009b (WebP/TIFF or documented skip), AC-009c (no size), AC-009d (outside reference in an SVG).
- AC-010 (REQ-009) `theListShowsThumbnailsInPlaceOfTypeIcons` (32 px, row height 40 while on); edges AC-010a (hidden, symlink), AC-010b (cut).
- AC-011 (REQ-010) `aLateThumbnailLeavesCursorAndMarksAlone`; edge AC-011a (file modified, refresh).
- AC-012 (REQ-011) `everyPaneStartsWithoutThumbnails` (both panes off, `Ctrl+1` inert, no cache folder made; on: left only; off again from Tiles -> list).
- AC-013 (REQ-012) `tilesAreAGridOfPicturesWithNames` (exact cell sizes); edges AC-013a (narrow, RTL, Unicode), AC-013b (theme switch).
- AC-014 (REQ-013) `ctrl1SwapsListAndTilesAndKeepsTheCursor` (status line after the switch).
- AC-015 (REQ-014) `everythingWorksInTheTileView` + `navigationRestoresInTheTileView` + `liveFilterWorksInTheTileView` (M0, on the real `FileView`).
- AC-016 (REQ-015) `ctrlWheelSizesTheTiles` (accumulated angle, clamp, details mode unchanged, remembered edge, inactive pane) + `theTileEdgeIsRemembered`.
- AC-017 (REQ-016) `f3OpensAnImageInTheViewerEnterStillTheApp`.
- AC-018 (REQ-017) `fitsZoomsAndPans`; edge AC-018a (typed path: order by name).
- AC-019 (REQ-018) `nextAndPreviousWalkTheFoldersImages`.
- AC-020 (REQ-019) `anAnimatedGifPlays`.
- AC-021 (REQ-020, 021) `escClosesAndTheStatusTellsThePicture` (fallback message and button, off-thread load) + `theViewerClosesWithTheWindow`.
- AC-022 (REQ-022) `macdeployqt` locally: `PlugIns/imageformats` lists WebP, TIFF, SVG; Windows half a pre-merge gate on CI.

## Files to modify

- [ADD] `src/ops/Thumbnails.{h,cpp}`, `src/panels/GridProxyModel.{h,cpp}`,
  `src/viewer/ImageViewerWindow.{h,cpp}`, `tests/thumbnails.cpp`,
  `tests/imageviewer.cpp`, `resources/icons/image.svg`,
  `resources/icons/layout-grid.svg`.
- [MODIFY] `src/panels/FileView.{h,cpp}`, `PaneWidget.{h,cpp}`,
  `FileProxyModel.{h,cpp}` (only if M0 asks), `src/app/MainWindow.{h,cpp}`,
  `Settings.{h,cpp}`, `src/main.cpp` (`--tiles`), `resources/resources.qrc`,
  `CMakeLists.txt`, `.github/workflows/ci.yml`,
  `tests/{fileview,panewidget,mainwindow}.cpp`.
- Sync: `README.md`, `.moai/project/{product,structure,tech}.md`.

## Exclusions (What NOT to Build)

- HEIC/HEIF, RAW; video, PDF, text previews; editing, rotation, EXIF.
- A setting for the cache (place, size, clearing) or for the switch; a
  per-pane or per-folder tile edge.
- Slideshow, full screen, print, wallpaper, delete/rename from the viewer.
- A second pane view class; a thumbnail in the model's icon caches.
