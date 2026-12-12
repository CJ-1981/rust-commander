---
id: SPEC-THUMB-001
title: "Thumbnails and image preview"
version: "0.3.0"
status: completed
created: 2026-11-29
updated: 2026-12-12
author: MoAI (manager-spec)
priority: P2
phase: "v0.3.1 target"
module: "src/ops/Thumbnails, src/panels, src/viewer/ImageViewerWindow"
lifecycle: spec-anchored
tags: "thumbnails, tile-view, image-viewer, cache, fileview, panewidget, mainwindow, ci"
tier: L
---

# SPEC-THUMB-001 — Thumbnails and image preview

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-11-29 | MoAI (manager-spec) | Initial draft (plan-phase) |
| 2026-11-29 | MoAI (manager-spec) | Plan-audit iteration 2 (NEEDS REVISION 0.88) applied in place: the store NFR scoped per provider (§E), §C requirement list and §D constraints corrected (anchors, CMake range, the icon files added); no requirement or criterion added or retired |
| 2026-11-29 | MoAI (manager-spec) | Plan-audit iteration 1 (FAIL 0.69) applied in place and the switch model settled by the owner as switch + `Ctrl+1` (§A, REQ-011, REQ-013); REQ-009 fixes the preview edge (32 px) and the row height; REQ-014 says how a band selects in a grid; REQ-018 covers a path that did not come from a pane; REQ-020 bounds the input and decodes off the GUI thread, with the fallback button; §B corrected (Icons uses QSvgRenderer) |
| 2026-12-05 | MoAI (manager-docs) | Sync phase: in-progress → implemented; README and the project documents in the worktree brought up to date with the thumbnails switch, the tile view and the image viewer, sync evidence in `progress.md` §E.4; AC-022's CI half and the other hand checks of §E.4 stay unverified; the roadmap row is the orchestrator's |
| 2026-12-12 | CJ-1981 (ZCode orchestrator) | Closed: merged into `main` at `cf3ac7b` on 2026-12-05 and pushed; 21 of 22 acceptance criteria pass off screen and the 22nd (AC-022) is met by the CI run on `main` (`333f556`), where the WebP, TIFF and SVG plugins are in the bundles of both platforms and the `thumbnails` and `imageviewer` programs pass on macOS and Windows; status completed |

## §A Overview

The file list shows a picture file as the same small type icon as any
other file. To see what a photo shows, the user has to leave the app:
`Enter` starts the system's image application, and `F3` says only that
the file is not text.

This SPEC adds three things.

1. **Thumbnails.** A small picture of an image file, made once and
   kept — in memory for the session and on disk for good — so that a
   folder of photos is fast the second time.
2. **Thumbnails in two places.** In the detailed list, the thumbnail
   takes the place of the type icon in the Name column. And a second
   look of a pane, the **tile view**: the files as a grid of pictures
   with their names below.
3. **An image viewer.** `F3` on an image opens it in a window of the
   app: fitted to the window, zoomable, with the next and the previous
   image of the folder at a key. `Enter` and a double-click still open
   the system's application.

The formats are those Qt can read on the platform in use: PNG, JPEG,
GIF, BMP, WEBP, TIFF, ICO and SVG are the ones the app relies on. What
is found is read off the image reader itself, so a format that is not
installed falls back to the type icon and nothing breaks.

**The switch.** Thumbnails are switched on per pane with one
*Thumbnails* switch that holds for the session only (a button in the
pane's row of buttons, no shortcut; decided by the owner on
2026-11-29, `plan.md` §B). Off — the state every pane starts in —
everything is as today and `Ctrl+1` does nothing. On: the detailed
list shows mini previews and `Ctrl+1` switches that pane between the
detailed list and the tile view. Turned off again while tiles are
shown, the pane returns to the detailed list. The cache folder is made
at the first write, so a session that never turns the switch on never
touches the user's cache.

### Problem statement

As the user, I want to see what my image files show — at a glance in
the file list, as a grid of pictures, and at full size in a window of
the app — without leaving the app or waiting for a thumbnail twice.

### Goals

- Thumbnails that are correct (a changed file gets a new picture),
  bounded in memory and on disk, and never in the way of a listing.
- The tile view with everything the detailed list does.
- An image viewer that behaves like the text viewer: one window per
  picture, closed with `Esc`, closed with the main window.
- Nothing changes for a pane that has the feature switched off, and
  nothing on disk is written while it is off.

## §B Background

- `FileView` is one `QTableView` (`src/panels/FileView.h:35`) with one
  delegate in the .cpp (`FileView.cpp:70-139`); the type icon is drawn
  by `drawControl(CE_ItemViewItem)` at `:102`.
- `FileModel` draws `DecorationRole` on the Name column only
  (`FileModel.cpp:386-390`) and warns that a broad `dataChanged` moves
  rows under the cursor (`:264-265`).
- `MainWindow::showViewer` (`MainWindow.cpp:758-765`) opens the text
  viewer for every file.
- Ctrl+wheel is the text zoom, an application-level filter
  (`MainWindow.cpp:835-845`).
- Qt: `QImageReader`, `QMovie`, `QCache`, `QSaveFile`,
  `QStandardPaths::CacheLocation` are used nowhere in `src/` today.
  `QSvgRenderer` is used, by `Icons::reload` for the icons
  (`src/app/Icons.cpp:15`, `:59`), not for pictures.
- Evidence with file:line: `research.md`.

## §C Requirements (GEARS)

Delta markers: `[ADD]` `src/ops/Thumbnails.{h,cpp}`,
`src/viewer/ImageViewerWindow.{h,cpp}`, `src/panels/GridProxyModel.{h,cpp}`,
`tests/thumbnails.cpp`, `tests/imageviewer.cpp`,
`resources/icons/image.svg`, `resources/icons/layout-grid.svg`; `[MODIFY]` `FileView`,
`FileProxyModel` (index mapping), `PaneWidget`, `MainWindow`, `Settings`,
`CMakeLists.txt`, `.github/workflows/ci.yml`, `README.md`, and the test
programs `fileview`, `panewidget`, `mainwindow`.

### Image detection and thumbnails

- **REQ-THUMB-001** — The thumbnail engine shall decide whether a file is an image by its suffix, matched without regard to case against the formats the image reader of this process reports as readable; a fixed suffix list may come first as a quick filter, but shall never be the only source; a folder shall never be an image.
- **REQ-THUMB-002** — When an image file cannot be turned into a picture — truncated or corrupt bytes, a file of zero bytes, bytes that are not an image although the suffix says so, a format whose plugin is missing, a file that cannot be read — the thumbnail engine shall give no thumbnail and report no error to the user; the file shall then show its type icon as before and shall open with the system's application as before.
- **REQ-THUMB-003** — The thumbnail store shall keep the thumbnails of the session in memory in a least-recently-used cache whose total cost shall not exceed 64 MiB; when the cost of a new thumbnail would exceed it, the oldest entries shall be dropped first.
- **REQ-THUMB-004** — The thumbnail store shall keep thumbnails on disk under the per-user cache location of the app, in a sub-folder of its own, written so that a file is never seen half-written; the total size of that folder shall stay at or below 200 MiB, the oldest files being removed first; when the folder cannot be written, the store shall work from memory alone and shall report nothing.
- **REQ-THUMB-005** — The key of a thumbnail, in memory and on disk, shall be built from the file's path, its size, its modification time, the requested picture edge and the device pixel ratio; when a file's size or modification time has changed since its thumbnail was stored, the stored thumbnail shall not be used.
- **REQ-THUMB-006** — The thumbnail provider shall do its work on worker threads of its own, never on the threads that read a folder listing or measure a folder; a listing shall not wait for thumbnail work, and the arrival of a thumbnail shall not re-sort the list, re-run its filter, or move the cursor or the marks.
- **REQ-THUMB-007** — The thumbnail provider shall make thumbnails only for files whose rows are visible, shall drop results of a request that is no longer current, and shall deliver each finished thumbnail on the GUI thread; a file asked for again while its thumbnail is in memory shall not be read from disk or decoded again.
- **REQ-THUMB-008** — The thumbnail engine shall decode an image at the requested size instead of decoding it whole where the format allows, shall apply the stored camera orientation, shall render an SVG without an intrinsic size at the requested size, and shall refuse a picture whose decoded size would exceed 256 MiB, giving no thumbnail for it.

### Thumbnails in the detailed list

- **REQ-THUMB-009** — While thumbnails are switched on for a pane, the detailed list shall show, for every image file that has a thumbnail, that thumbnail in place of the type icon in the Name column, fitted into a square of 32 logical pixels; the rows shall then be as high as the greater of the height they have today and 40 pixels, and they shall have today's height again once the thumbnails are switched off; every other item shall keep its icon.
- **REQ-THUMB-010** — When a file's row is shown before its thumbnail is ready, the detailed list shall show the type icon until the thumbnail arrives, and shall then show that row again; the cursor, the marks and the scroll position shall not change.
- **REQ-THUMB-011** — The thumbnails switch shall be one per pane, shall hold for the session only, and every pane shall start with it switched off; while it is off, the pane shall look and behave exactly as it does today, `Ctrl+1` shall do nothing, and no thumbnail shall be made or stored; when it is turned off while the pane shows the tile view, the pane shall return to the detailed list and keep its cursor and marks.

### Tile view

- **REQ-THUMB-012** — While the tile view is shown, the pane shall lay its items out as a grid of tiles whose columns follow the width of the pane, each tile showing the picture fitted into a square of the chosen edge with its name below, cut with an ellipsis after two lines; a folder shall show its folder icon and a file without a thumbnail its type icon, at the size of the tile.
- **REQ-THUMB-013** — While thumbnails are switched on for a pane, `Ctrl+1` shall switch that pane between the detailed list and the tile view, and the cursor and the marks shall be carried over from one to the other as far as those files are still listed; `Ctrl+1` shall act on the active pane only, and while the switch is off it shall be inert.
- **REQ-THUMB-014** — While the tile view is shown, everything the detailed list does shall work there too: the arrow keys shall follow the grid, and marking, the rubber band, quick search, the live filter, drag and drop to and from other applications, the context menu, the dimming of cut items and of hidden items shall behave as in the detailed list; a drag from an unmarked tile and a rubber band shall both mark the rectangle of tiles from the tile where the drag began to the tile under the pointer; after a change of folder or a reload of the same folder, the cursor and the marks shall be brought back by path as in the detailed list.
- **REQ-THUMB-015** — While the tile view is shown, `Ctrl+mouse wheel` over the pane shall grow or shrink the edge of the tiles, clamped between 48 and 256 pixels, and shall not change the size of the text; the edge shall be stored across sessions under one key with 128 as its default; while the detailed list is shown, `Ctrl+mouse wheel` shall change the size of the text as it does today.

### Image viewer

- **REQ-THUMB-016** — When `F3` or `F4` is pressed on an image file, or a view or edit command names one, the app shall open it in the image viewer; `Enter` and a double-click on an image shall still open it with the system's application; a file that is not an image shall open the text viewer as it does today.
- **REQ-THUMB-017** — The image viewer shall show the picture fitted to its window when it opens; it shall offer zoom in, zoom out and 100%, and while the picture is larger than the window it shall pan by dragging with the mouse.
- **REQ-THUMB-018** — The image viewer shall go to the next and to the previous image file of the same folder, each shown as the viewer shows a picture; the order shall be that of the pane the picture was opened from, and the order by name when the picture was opened by a command (the command line) and not from a pane; at either end it shall stay on the current picture.
- **REQ-THUMB-019** — The image viewer shall play an animated image, such as an animated GIF, frame by frame, at every zoom.
- **REQ-THUMB-020** — The image viewer shall be a window of its own that closes with `Esc`, shall be closed together with the main window, and shall show the path, the pixel size and the zoom of the picture; it shall read the file and decode a still picture off the GUI thread, reading at most 256 MiB of the file and refusing a picture whose decoded size would exceed 256 MiB, as the thumbnail engine does; when the picture cannot be read or is refused, the window shall say so and offer to open the file with its application, and shall still close and still go to the next and the previous image.
- **REQ-THUMB-021** — The image viewer shall take its colours from the scheme in use, and its window shall start at the size the text viewer starts at.

### Build and delivery

- **REQ-THUMB-022** — The continuous integration shall install Qt's image formats add-on, and the macOS and Windows bundles it builds shall contain the image format plugins, so that WebP and TIFF pictures are read in the shipped builds.

## §D Constraints

- Qt 6.5 minimum: no API newer than that. Qt in CI is 6.10.3
  (`.github/workflows/ci.yml:23`).
- No new third-party dependency. Everything used is Qt: Gui, Svg
  (linked, `CMakeLists.txt:83`), Concurrent.
- The cache location is not a setting. The tile edge is the only thing
  this SPEC stores across sessions.
- HEIC/HEIF and RAW are not worked for (`spec.md` §G).
- `CMakeLists.txt` lists every source by hand (`:21-82`); a new file
  is a new line there. CTest times out at 60 s per test (`:140`).
- `FileView` stays the single view class of a pane. A second pane view
  class is not added.
- Ordering: `SPEC-VIEW-001` (highlighting in `ViewerWindow`) and
  `SPEC-CLIP-001` touch the same files; see `plan.md` §A.

## §E Non-Functional Requirements

- Thumbnails are made off the GUI thread; the GUI thread only inserts
  into the cache and repaints.
- Two worker threads per provider at most; decoding one picture is
  bounded by REQ-THUMB-008.
- The disk cache is written by one small PNG per thumbnail; a
  provider never makes or writes the same key twice (the in-flight
  set is per provider). Two panes on the same folder are two
  providers; both may write the same key once each — the writes are
  atomic and idempotent (same bytes), so this is accepted rather than
  routed through a shared lock.
- Memory: 64 MiB of thumbnails per process (REQ-THUMB-003); the tile
  view at 256 px edge on a 2x display is 512 px square, 1 MiB each.
- A folder of 500 small pictures: the listing is there as today; the
  thumbnails appear as they are made, the visible ones first. No time
  is fixed; the liveness bound of `acceptance.md` is 10 s.

## §F Acceptance Criteria (summary)

Detailed Given-When-Then scenarios: `acceptance.md`.

| AC | Requirement | Test | Status |
|---|---|---|---|
| AC-001 | REQ-THUMB-001 | `test_thumbnails` `imagesAreFoundByTheReadersFormats` | pending |
| AC-002 | REQ-THUMB-002 | `test_thumbnails` `aBrokenImageGivesNoThumbnail` | pending |
| AC-003 | REQ-THUMB-003 | `test_thumbnails` `memoryStaysWithinItsBound` | pending |
| AC-004 | REQ-THUMB-004 | `test_thumbnails` `thumbnailsAreKeptOnDisk` | pending |
| AC-005 | REQ-THUMB-005 | `test_thumbnails` `aChangedFileGetsANewThumbnail` | pending |
| AC-006 | REQ-THUMB-004 | `test_thumbnails` `theDiskCacheShedsItsOldestFiles` | pending |
| AC-007 | REQ-THUMB-007 | `test_thumbnails` `onlyVisibleRowsAreMadeAndStaleOnesDropped` | pending |
| AC-008 | REQ-THUMB-006 | `test_thumbnails` `aListingDoesNotWaitForThumbnails` | pending |
| AC-009 | REQ-THUMB-008 | `test_thumbnails` `picturesAreDecodedSmallUprightAndBounded` | pending |
| AC-010 | REQ-THUMB-009 | `test_fileview` `theListShowsThumbnailsInPlaceOfTypeIcons` | pending |
| AC-011 | REQ-THUMB-010 | `test_fileview` `aLateThumbnailLeavesCursorAndMarksAlone` | pending |
| AC-012 | REQ-THUMB-011 | `test_panewidget` `everyPaneStartsWithoutThumbnails` | pending |
| AC-013 | REQ-THUMB-012 | `test_fileview` `tilesAreAGridOfPicturesWithNames` | pending |
| AC-014 | REQ-THUMB-013 | `test_panewidget` `ctrl1SwapsListAndTilesAndKeepsTheCursor` | pending |
| AC-015 | REQ-THUMB-014 | `test_fileview` `everythingWorksInTheTileView`, `navigationRestoresInTheTileView`, `liveFilterWorksInTheTileView` (M0, on the real `FileView`) | pending |
| AC-016 | REQ-THUMB-015 | `test_fileview` `ctrlWheelSizesTheTiles`, `test_mainwindow` `theTileEdgeIsRemembered` | pending |
| AC-017 | REQ-THUMB-016 | `test_mainwindow` `f3OpensAnImageInTheViewerEnterStillTheApp` | pending |
| AC-018 | REQ-THUMB-017 | `test_imageviewer` `fitsZoomsAndPans` | pending |
| AC-019 | REQ-THUMB-018 | `test_imageviewer` `nextAndPreviousWalkTheFoldersImages` | pending |
| AC-020 | REQ-THUMB-019 | `test_imageviewer` `anAnimatedGifPlays` | pending |
| AC-021 | REQ-THUMB-020, REQ-THUMB-021 | `test_imageviewer` `escClosesAndTheStatusTellsThePicture`, `test_mainwindow` `theViewerClosesWithTheWindow` | pending |
| AC-022 | REQ-THUMB-022 | `macdeployqt` on the local build: `PlugIns/imageformats` listed; Windows half on CI before the merge | pending |

Every REQ is covered by at least one AC and every AC traces to REQs
(`acceptance.md` §D.3). A retired ID, should the run phase need one,
keeps its number and is marked retired; nothing is renumbered.

## §G Out of Scope

### Out of Scope — other formats
- HEIC/HEIF and RAW (camera) pictures: not worked for, not tested, not
  promised, even where the platform's Qt happens to read one.
- Video, audio, PDF and text previews in a tile or in the viewer.

### Out of Scope — editing and metadata
- Rotating, cropping, converting or otherwise changing a picture.
- Changing or stripping EXIF data; showing metadata.

### Out of Scope — settings
- A setting for the cache location, its size, or clearing it from
  inside the app.
- A setting for the thumbnails switch (it is per session, by decision)
  or for the tile edge beyond the stored key of REQ-THUMB-015.
- Per-folder or per-pane tile edges; a tile edge per view mode.

### Out of Scope — the viewer
- A slideshow, full screen, a print command, "set as wallpaper",
  delete or rename from the viewer, zoom by selecting a rectangle.
- Zoom interpolation other than Qt's smooth scaling; colour management.

### Out of Scope — the detailed list
- Other column layouts, a customizable tile (what it shows), a
  preview of a marked file in a side panel.

## §H References

- `research.md` — evidence with file:line, Qt facts, M0 list, the gaps.
- `plan.md` — decisions, architecture, milestones, risks, MX targets.
- `acceptance.md` — scenarios and closure gates.
- `SPEC-VIEW-001` — syntax highlighting in `ViewerWindow`; same files.
- `SPEC-CLIP-001` — clipboard; `FileModel`, `FileView`, `PaneWidget`
  carry its committed changes (HEAD `f3900bf`).
