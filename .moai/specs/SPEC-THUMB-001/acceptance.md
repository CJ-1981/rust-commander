# SPEC-THUMB-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Draft of 2026-11-29; no criterion has been run yet.

All commands run from the repository root. The scope check for this SPEC:

`git diff --name-only -- src tests CMakeLists.txt .github README.md resources`

Tests run on the offscreen platform. Pictures are made by the tests
(`QImage::save` as PNG; a GIF from frames). "Store" means a
`ThumbnailStore` built on a folder of the test's `QTemporaryDir`, with
a cap the test chooses; the app's own store under
`QStandardPaths::CacheLocation` is never touched by a test: every
fixture that builds a pane or a `MainWindow` calls
`ThumbnailStore::setSharedRoot(<temp>)` first, and the folder is made
lazily at the first write, so a test that never switches thumbnails on
finds that folder empty. Times are
liveness bounds (`QTRY_*`), not performance criteria.

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `imagesAreFoundByTheReadersFormats`: paths `a.PNG`, `b.jpeg`, `c.webp`, `d.SVG`, `e.tiff`, `folder.png/` (a folder), `g.txt`, `h` (no suffix); the list `QImageReader::supportedImageFormats()` read in the test | `Thumbnails::isImagePath` is called for each; then `readableSuffixes()` is read | every readable suffix, lower-case, is in `readableSuffixes()` (`png`, `jpeg`, `gif`, `bmp` are asserted; `svg` is present); `a.PNG`, `b.jpeg`, `c.webp`, `d.SVG`, `e.tiff` are images **iff** their suffix is in the reader's list; the folder, `g.txt` and `h` are not; a suffix in the list that no file has (for instance `xbm`) is still in `readableSuffixes()` — the list is not a fixed one | REQ-THUMB-001 |
| AC-002 | `aBrokenImageGivesNoThumbnail`: `trunc.jpg` (the first 200 bytes of a saved JPEG), `empty.png` (0 bytes), `text.png` (`writeFile` of "not an image"), `trunc.png` of 30 bytes; `lock.png` with its read permission removed | `Thumbnails::render` is called for each on the test thread | each returns false and leaves the output image null; no message box, no exit; a `QImage` saved as `ok.png` in the same batch returns true; the `lock.png` step is `QSKIP`ped on Windows (`Q_OS_WIN`), where a removed read permission does not make a file unreadable, with that reason | REQ-THUMB-002 |
| AC-003 | `memoryStaysWithinItsBound`: a store with `maxMemoryCost` = 3 x the bytes of a 64 x 64 image; images A, B, C inserted | D is inserted; then A is asked for, then B | after D, `totalCost()` <= the bound and C (the least recently used) is gone from memory (a request answers via the disk copy, which the test tells apart by removing the disk file first and reading `find` -> null while a provider `request` -> `ready` still succeeds); A and B are still in memory; the cost of each entry is `QImage::sizeInBytes()` | REQ-THUMB-003 |
| AC-004 | `thumbnailsAreKeptOnDisk`: `<tmp>/cache` does not exist; a store on it gets a picture inserted under a key; then a second store on the same folder with a provider, and the **source picture file removed** before the request; last, a store on `<tmp>/afile/thumbnails` where `afile` is a regular file | the folder is listed; the provider is asked for the same key and `ready` awaited (`QSignalSpy`, `QTRY`); the third store gets an insert; the folder `<tmp>/afile` is listed | the folder was not created before the insert; exactly one `.png` named by the key's hash is there and it is a whole PNG (`QImage::fromData` of the file succeeds); `diskBytes()` equals the file's size; the second store answers the **same image** (`QImage == QImage`) through `ready`, which can only have come from the disk file; the third insert returns, the store keeps the image in memory (`find` answers it), nothing is written under `afile`, and no further write is attempted (a second insert does not try again: `QFileInfo::lastModified` of nothing changed) | REQ-THUMB-004 |
| AC-005 | `aChangedFileGetsANewThumbnail`: `pic.png` (red, 64 x 64) rendered and stored with its size and mtime; then overwritten (blue, 64 x 64) and `setModified` one second later | the request is built again from the new size and mtime; the key is compared; `render` runs | the two keys differ; the store answers no image for the new key until it is rendered; after rendering, the blue image is answered; the red one is still under the old key (nothing is deleted on change) | REQ-THUMB-005 |
| AC-006 | `theDiskCacheShedsItsOldestFiles`: a store with `maxDiskBytes` = 3.5 x the size of one file (the 90 % line is 0.9 x 3.5 = **3.15 file-sizes**); files A, B, C inserted, each with a later mtime than the last (`QFile::setFileTime`), the total at 3 files, above the line | D (newest) is inserted (total 4 > 3.5, evict); the folder is listed; a fifth file E is inserted | after D the folder is scanned **once**: files are removed oldest first until the total is at or below the line (4 -> 3.15): **A** is gone, B, C, D remain at 3 files, `diskBytes()` = 3 file-sizes <= 3.15; then E is inserted (total 4 > 3.15 again): one more file is removed oldest first: **B** is gone and C, D, E remain at 3 files <= 3.15; no temporary file (`QSaveFile`'s) is left in the folder; with A..D far below the line in a second run (cap 100 files, line 90) no file is removed and the folder is not scanned (a scan counter read through a test hook, or asserted by the unchanged mtimes of the folder's parent) | REQ-THUMB-004 |
| AC-007 | `onlyVisibleRowsAreMadeAndStaleOnesDropped`: a folder with 60 pictures; a provider on a store with an empty memory and disk; **the provider's test gate holds every worker** (`setPaused(true)`, `plan.md` §E) | `request` for the paths of rows 0..9 (ten requests in the in-flight set, none started); `clear()` (generation raised) and `request` for rows 30..34; the spy is attached; the gate is opened (`setPaused(false)`) and the queue drains (`QTRY`: spy count stops growing for 2 s) | exactly five `ready` signals, all for rows 30..34; none for rows 0..9; `cached()` is null for the other 55 paths and non-null for the five kept ones (generation semantics: the ten stale results are dropped before delivery, whatever the machine speed); a second `request` of a now-cached path emits no signal and does not read the file (the file is removed before it: still cached) | REQ-THUMB-007 |
| AC-008 | `aListingDoesNotWaitForThumbnails`: a folder `pics` with 60 pictures and a folder `many` with 300 text files; a provider whose own pool is asked for all 60 pictures at once, **the gate closed first** (`setPaused(true)`) so all 60 sit in the in-flight set without consuming a thread | a `FileModel` (its own two pools, `FileModel.cpp:44-45`) is told to list `many` while the gate is closed; `waitListed` (bound 10 s); the spy count is read; the gate is opened and the drain awaited | the listing arrives within the bound while all 60 thumbnail jobs are still pending (the spy count is 0 when `waitListed` returns and 60 after the drain — the growth is read after, not raced against); `FileModel::isLoading()` was false without waiting for the provider; the provider's pool has 2 threads (`maxThreadCount() == 2`), is not `QThreadPool::globalInstance()`, and its jobs never ran on the listing's threads | REQ-THUMB-006 |
| AC-009 | `picturesAreDecodedSmallUprightAndBounded`: `wide.png` 400 x 100, `tall.png` 100 x 400, `ori.jpg` with EXIF orientation 6 (written as bytes by the test), `tiny.svg` with no `width`/`height` but a `viewBox` 1 x 1, `huge.png` 9000 x 8000 | `render` is called with edge 48, ratio 1 | `wide` and `tall` give a 48 x 48 image whose painted part is 48 x 12 and 12 x 48 (square-fit, transparent elsewhere); `ori` gives 48 x 48 with the long side upright (the pixel at the top centre is the colour the file has on its right edge when unrotated); `tiny.svg` gives a 48 x 48 picture that is not blank; `huge` returns false (9000 x 8000 x 4 = 288 MiB > 256 MiB) and does not decode (elapsed < 1 s) | REQ-THUMB-008 |
| AC-010 | `theListShowsThumbnailsInPlaceOfTypeIcons`: a `test_fileview` `Fixture` folder with `a.png`, `b.txt`, `dir/`, the store warmed with a red image for `a.png` | the pane's thumbnails are switched on; the delegate paints the Name cells of the three rows into a `QImage`; the row height is read; the thumbnails are switched off and the three are painted again, the height read again | on: the Name cell of `a.png` has red pixels inside a 32 x 32 square at the icon's place and `b.txt`, `dir/` do not; the row height is exactly 40 at text scale 1.0 (and `max(fontHeight + 10, 40)` in general); off: `a.png` has no red pixel and its Name cell is pixel-identical to a paint made before the switch; the height is `fontHeight + 10` again | REQ-THUMB-009 |
| AC-011 | `aLateThumbnailLeavesCursorAndMarksAlone`: 20 rows, cursor on row 3, rows 5, 6, 9 marked, the list scrolled to the top | the provider emits `ready` for rows 2, 8 and 15 in turn | the cursor is still row 3, the marked paths are the same three in the same order, the vertical scroll value is unchanged, the row of each name is unchanged (`rowOfName` before and after), and each of the three rows now shows the picture | REQ-THUMB-010 |
| AC-012 | `everyPaneStartsWithoutThumbnails`: a `MainWindow` with two panes over folders of pictures, the shared store redirected to the test's temp folder (`setSharedRoot`) | the window is built; the left pane's switch is turned on; `Ctrl+1` is sent to the right pane while it is active, and to the left pane; the left switch is turned off while that pane shows tiles | at start both panes report `showsThumbnails() == false` and `showsTiles() == false`, both switch buttons are unchecked, no row shows a thumbnail pixel, the redirect folder is still empty (no folder was made) and no `ready` was emitted (no thumbnail was made); `Ctrl+1` on either pane leaves the look `Details`; after the switch the left pane shows thumbnails, its button is checked, the right pane shows none and its button is not; `Ctrl+1` on the left pane gives `Tiles`, `Ctrl+1` on the active right pane leaves it `Details`; turning the left switch off returns that pane to `Details` with its cursor and marks unchanged, its button unchecked; `Settings` holds no key for the switch (a fresh `storeIn` folder has no such key) | REQ-THUMB-011 |
| AC-013 | `tilesAreAGridOfPicturesWithNames`: 7 files (5 pictures, `notes.txt`, `dir/`), a view 400 px wide, edge 100 | the look is set to Tiles and the view is shown at 400 x 600 | `columns = max(1, viewportWidth / edge)`; here the viewport is 388 (400 - 2 x frame - scrollbar, the figures of `updateColumns`, `FileView.cpp:305`), so 388 / 100 = 3 columns (asserted); the cell width is `viewport()->width() / columns()` exactly (`columnWidth(0) * columns()` is the viewport width or off by the remainder `< columns()`, the last column taking it); the cell height is `edge + fontMetrics.height() * 2 + 8` exactly (`rowHeight(0)`); file 0 is at cell (0,0), file 3 at (1,0), file 6 at (2,0) (`indexAt(cell centre)` maps back to the file by name); each picture is square-fitted into the top `edge x edge` of its cell; `notes.txt` and `dir/` show an icon at the tile size and no picture; a name of 80 characters is elided on its second line (two text lines, the second ending in the ellipsis character); at text scale 2.0 the cells are higher by `fontMetrics.height() * 2` and the picture square is still 100 px | REQ-THUMB-012 |
| AC-014 | `ctrl1SwapsListAndTilesAndKeepsTheCursor`: a pane with thumbnails on, 12 files, cursor on `k.png`, `a.png` and `c.png` marked, in the details list; the status line read | `Ctrl+1` is sent to the pane's view; look, cursor, marks and status line are read; `Ctrl+1` again | Tiles: cursor `k.png`, marks `a.png`, `c.png` in that order, and the status line reads `3 of 12` (or the text it reads in Details for the same selection); Details again: the same cursor and marks, the same status text; the switch turned off before the first `Ctrl+1`: the look stays `Details` (AC-012) | REQ-THUMB-013 |
| AC-015 | `everythingWorksInTheTileView`: the 16 behaviours of `tests/fileview.cpp` (click, Shift, Ctrl toggle, sweep, drag from selected, rubber band, double-click and Enter open, Insert/Space, quick search, arrows, right-click menu, drop on a folder under the pointer, copy-or-move on drop, impossible drops rejected, drag-over highlight) | each is run once more with the look set to Tiles (the slot bodies call `check_<name>(Look)` for both looks) | each assertion that holds in Details holds in Tiles; additionally, with 3 columns: Down from cell (0,0) goes to file 3, Right to file 1, Up from (1,0) to file 0, Left from (0,0) stays; **End** goes to file 11, the last occupied cell (`viewIndexOfFile`), **Home** to file 0; a sweep from cell (0,0) to cell (1,2) marks files 0..5 and nothing else; a rubber band from the top-left corner of cell (0,0) to the bottom-right corner of cell (1,1) marks files 0, 1, 3 and 4 and nothing else (a rectangle of tiles — file 2 sits in cell (0,2), outside the band); Insert on the cursor tile marks it (`toggleCurrent` works with one column); the quick search for the name of file 7 finds file 7 (not only column 0); a drop on the folder tile highlights that tile; a file deleted under the cursor re-flows the grid without a stale index; **live filter**: `setFilterText` narrows the grid to the matching files in list order and the cursor lands on the first of them, clearing it shows all again; **navigation**: `navigateTo(elsewhere)` and back, and `refresh()`, bring back cursor and marks by path; the status line follows a change of marks after a switch (the connection made in `bindSelectionModel` is alive); **cut and hidden dimming**: with `cut.png` among the cut items and `.secret.png` hidden, both tiles paint their name in the model's `ForegroundRole` colour and `cut.png`'s decoration at the cut opacity, as in Details | REQ-THUMB-014 |
| AC-016 | `ctrlWheelSizesTheTiles`: `Settings::storeIn(<tmp>)`, a view in Tiles with edge 128; then in Details; then a second `MainWindow` | (1) wheel events with `ControlModifier` and `angleDelta().y() = 120` are sent three times, then `-120` ten times, then **thirteen** more `120`, then one more; (2) one event with `y() = 30` four times; (3) the same `120` events in Details; (4) a second `MainWindow` is made and its pane switched to Tiles; (5) the right pane is in Tiles, the left is active, the pointer over the right pane, `120` sent there | (1) Tiles: 144, 160, 176, then down to 48 and not below; from 48 **thirteen up-steps end at exactly 256** (48 + 13 x 16 = 256) and the fourteenth leaves it at 256 (the clamp); (2) four 30-delta events are one step: +16 (120 accumulated, the rest carried); (3) Details: the edge is unchanged and `Settings::textScale()` changes as `theTextSizeStepsAndIsRemembered` asserts; (4) the second window's pane starts Tiles at the edge the first left (say 160 after a matching sequence) — with no key stored, 128; a stored 9999 reads as 256, a stored 8 as 48; (5) the right pane became active, its tiles resized, the left pane's text scale is untouched | REQ-THUMB-015 |
| AC-017 | `f3OpensAnImageInTheViewerEnterStillTheApp`: a pane with `photo.png` under the cursor and `notes.txt` beside it | `F3`, then `F4`, then on `notes.txt` `F3` | after `F3` one `ImageViewerWindow` whose `filePath()` is `photo.png` exists and no `ViewerWindow`; `F4` opens a second image viewer for the same picture; `F3` on `notes.txt` opens a `ViewerWindow` and no image viewer; `openRequested` on the image row still reaches `Shell::open` (the existing path: `PaneWidget.cpp:362-375` is not changed — asserted by `git diff` having no removed line there, and by the existing `doubleClickAndEnterOpen` passing) | REQ-THUMB-016 |
| AC-018 | `fitsZoomsAndPans`: a window 400 x 300 on a picture 1000 x 500 | the window is shown and the picture loaded (`QTRY`); the shown pixmap's size is read; `+` is pressed; `-` twice; `0`; `Enter`; at 100 % a mouse press, move by (50, 30) and release | on open the shown pixmap is 400 x 200 (fit, `isFit()` true, zoom 0.4); after `+` it is larger and `isFit()` false; after `-` twice it is smaller than after `+`; after `0` the pixmap is 1000 x 500 logical pixels and `zoom()` is 1.0; after `Enter` 400 x 200 again; after the drag both scroll bars' values **grew by 50 and 30** (`verticalScrollBar()->value()` +50, `horizontalScrollBar()->value()` +30: the content moved up and left under the cursor, i.e. the view moved right and down) | REQ-THUMB-017 |
| AC-019 | `nextAndPreviousWalkTheFoldersImages`: siblings `a.png`, `b.txt`, `c.jpg`, `d.png`, `e.png`; the window opened on `c.jpg` | `N`; `PgDn`; `N` again (at the end); `P` four times | after `N` `d.png`, after `PgDn` `e.png`; `N` at the end stays `e.png`; `P` x4: `d.png`, `c.jpg`, `a.png`, then stays `a.png`; `b.txt` is never shown | REQ-THUMB-018 |
| AC-020 | `anAnimatedGifPlays`: a GIF of three frames, 100 ms each, 20 x 20, each frame one solid colour | the window opens on it; `frameChanged`/the shown pixmap is read over 700 ms | the shown pixmap takes at least two of the three colours within the time (offscreen timers run; if M0 says `QMovie` does not tick offscreen, the criterion reads `QMovie::frameCount() == 3` and `jumpToNextFrame()` changes the shown colour); at zoom 2.0 the shown pixmap is 40 x 40 | REQ-THUMB-019 |
| AC-021 | `escClosesAndTheStatusTellsThePicture`: a window on a 640 x 480 picture; a second on `broken.png` (200 bytes of a JPEG); a third on `huge.png` (a PNG header naming 20000 x 20000, or a real file of that size if M0 finds the header enough); a fourth on `big.jpg` (a file of 257 MiB of any bytes, written sparse where the platform allows — else `QSKIP` with the reason); a `MainWindow` with an image viewer open | `Esc` is sent to the first; the status text of each window is read; the button of the second is read; the main window is closed; the theme is applied light and dark | the first is gone (`QPointer` null); its status held the file name, `640 x 480` and the zoom (e.g. `Fit` or a percentage); each of the second, third and fourth opens at once with the status line, the message that it could not be shown, a button "Open it with its application" (its text compared to the `ViewerWindow` placeholder's button) and no picture; each closes on `Esc` and `N` on the second goes on to the next sibling; the load never ran on the GUI thread (the `QFutureWatcher` is a child of the window; after the window is deleted mid-load no `QPointer` is dereferenced and the test passes); after the main window's close the image viewer is gone; the window's background brush is `palette().window()` of the app (light under `Mode::Light`, dark under `Mode::Dark`); the initial size is 760 x 560 (`width()`, `height()` before `show`) | REQ-THUMB-020, REQ-THUMB-021 |
| AC-022 | A macOS development machine with the project's Qt, and the CI workflow after the change | `macdeployqt` is run on a copy of `build/bin/rust-commander.app`; the copy's `PlugIns/imageformats` is listed; the macOS and the Windows CI jobs run | the local listing holds a WebP plugin (`libqwebp*.dylib`), a TIFF plugin (`libqtiff*.dylib`) and the SVG plugin (`libqsvg*.dylib`), and it is pasted into `progress.md` (if the local Qt lacks `qtimageformats`, that is recorded as the finding and the CI listing stands in); both CI jobs install Qt with `qtimageformats` (the install step's log lists it); the step after `macdeployqt` and the one after `windeployqt` list `imageformats` and fail unless those three plugins are there; the Windows job is green with that listing **before the PR is merged** (a pre-merge gate) | REQ-THUMB-022 |

## §D.1 Edge Cases

- **AC-002a** (REQ-THUMB-002, missing plugin): given the detection
  asked with a suffix list the test hands in (`png`, `jpeg` only),
  when `a.webp` is asked about, then `isImagePath` is false and
  `render` returns false; no error. (The real missing-plugin case is
  the shipped bundle, AC-022.)
- **AC-002b** (REQ-THUMB-002, unreadable file): inside AC-002: given
  `lock.png` with no read permission, when rendered, then false, no
  error, no crash; skipped on Windows with the reason.
- **AC-004a** (REQ-THUMB-004, corrupt cache file): given a store
  whose disk file under a key is overwritten with junk, when that key
  is requested through a provider, then the file is removed, the
  picture is decoded from the source again and `ready` carries it; the
  total no longer counts the junk file.
- **AC-004b** (REQ-THUMB-004, unwritable root): inside AC-004: the
  root under a regular file; nothing written, nothing reported, memory
  still works.
- **AC-009a** (REQ-THUMB-008): given `heic.heic` or `img.nef`, when
  `isImagePath` is asked, then the answer is whatever the reader says
  and nothing else is asserted (out of scope; the test only documents).
- **AC-009b** (REQ-THUMB-008): given `wide.webp` and `tall.tiff`, when
  rendered, then the same as the PNG cases — or `QSKIP` with the
  reason "plugin not installed" when the suffix is not in
  `supportedImageFormats()` (honest on every Qt install).
- **AC-009c** (REQ-THUMB-008, no size): given a file whose reader
  `size()` is invalid (a GIF truncated after its header, or a file
  that `QImageReader` opens but cannot size), when rendered, then
  false, and the source is not read beyond the header (elapsed
  negligible; `read()` is not called — asserted by a hook counter or
  by the null result).
- **AC-009d** (REQ-THUMB-008, outside reference): given an SVG whose
  `<image href="…">` names an outside file by absolute path and one by
  `http:`, when rendered, then the result does not contain a pixel of
  that outside picture (M0 decides whether `QSvgRenderer` follows
  such references at all; if it does, the scan of `plan.md` §E is what
  makes this pass).
- **AC-010a** (REQ-THUMB-009, hidden and symlink): given `.secret.png`
  (hidden) and `link.png` -> `real.png` (symlink), when thumbnails are
  on, then both show the picture of their file; the hidden row's name
  stays in the muted hidden colour; the symlink's tooltip keeps its
  "Symbolic link to" line.
- **AC-010b** (REQ-THUMB-009, cut): given `cut.png` among the cut items,
  when its thumbnail is shown, then it is painted at the cut opacity
  (dimmed, as the icon is today) and the name is dimmed as today.
- **AC-011a** (REQ-THUMB-010, modified while shown): given a row whose
  file is rewritten and `setModified` after its thumbnail arrived, when
  the folder is refreshed (`PaneWidget::refresh`), then the row shows
  the new picture, never the old one.
- **AC-013a** (REQ-THUMB-012, narrow pane, RTL and Unicode): given a
  view 160 px wide at edge 128, and names `사진-1.png`, `صورة ٢.png`,
  `a` + 200 x `b` + `.png`, when shown in Tiles, then the column count
  is 1, every name is elided on line two, and the cells are laid out
  left-to-right in the order of the list.
- **AC-013b** (REQ-THUMB-012, theme switch): given Tiles shown, when
  `Theme::apply(Mode::Dark, "dracula")` runs, then the tiles are
  repainted with the dark cursor fill and outline colours (the accent
  colour of the scheme), and the picture pixels are unchanged.
- **AC-018a** (REQ-THUMB-018, typed path): given the command line
  `view <folder>/c.jpg` over `a.png`, `b.txt`, `c.jpg`, `d.png`, when
  `N` is pressed, then `d.png` is shown — the order is by name here,
  the folder was not a pane's list.

## §D.2 Severity

- AC-007, AC-008, AC-011, AC-015, AC-021 (closing): Critical (a
  listing held up, a cursor that jumps, a broken tile view or a window
  that keeps the app open is lost work or a trap).
- AC-002, AC-003, AC-004, AC-005, AC-006, AC-009, AC-016, AC-017,
  AC-022 (the shipped builds must read what the list says): High.
- AC-001, AC-010, AC-012, AC-013, AC-014, AC-018, AC-019, AC-020:
  Medium.

## §D.3 Traceability

- REQ-THUMB-001: AC-001 (edge AC-009a).
- REQ-THUMB-002: AC-002 (edge AC-002a, AC-002b).
- REQ-THUMB-003: AC-003.
- REQ-THUMB-004: AC-004 (edge AC-004a, AC-004b), AC-006.
- REQ-THUMB-005: AC-005 (edge AC-011a).
- REQ-THUMB-006: AC-008, AC-011.
- REQ-THUMB-007: AC-007.
- REQ-THUMB-008: AC-009 (edge AC-009a, AC-009b, AC-009c, AC-009d).
- REQ-THUMB-009: AC-010 (edge AC-010a, AC-010b).
- REQ-THUMB-010: AC-011 (edge AC-011a).
- REQ-THUMB-011: AC-012, AC-014 (the "off" half, the return to the
  list).
- REQ-THUMB-012: AC-013 (edge AC-013a, AC-013b).
- REQ-THUMB-013: AC-014.
- REQ-THUMB-014: AC-015.
- REQ-THUMB-015: AC-016 (its steps 4 and 5 are the remembered edge
  and the inactive pane).
- REQ-THUMB-016: AC-017.
- REQ-THUMB-017: AC-018.
- REQ-THUMB-018: AC-019 (edge AC-018a).
- REQ-THUMB-019: AC-020.
- REQ-THUMB-020: AC-021.
- REQ-THUMB-021: AC-021 (edge AC-013b for the colours of the tiles).
- REQ-THUMB-022: AC-022.

Every REQ has at least one AC; every AC traces to a REQ.

## §D.4 Indirect Verification

- How the tiles and the thumbnails look to the eye is not visible
  offscreen. AC-010, AC-013 read pixels of a paint into a `QImage`;
  the look at 48 px and 256 px, light and dark, on macOS belongs to the
  review (`--render <png>` pictures are attached in M5).
- `Ctrl+1` and `Ctrl+wheel` on macOS (Command+1, Command+wheel): the
  offscreen tests send the key events; whether the system lets them
  through is checked by hand in the review.
- The shipped bundles (AC-022) are checked on CI only; no bundle is
  built locally in the run phase.
- The missing-plugin case (AC-002a) is simulated with a handed-in
  suffix list; the real case is AC-022's listing.
- The Windows half of AC-022 is a pre-merge gate on CI; the run phase
  itself evidences the macOS bundle locally.
- That the load of the viewer runs off the GUI thread is read from the
  design (the watcher is a child of the window) and from AC-021's
  delete-mid-load step, not from a thread name.
- Timing: no number is a criterion. AC-008's 10 s and AC-007's drain
  are liveness bounds; measured times are recorded in `progress.md`.

## §D.5 Quality Gate

- Build: exit 0. No lint/format toolchain exists in this repository.
- Test: `test_thumbnails`, `test_imageviewer` new; `test_fileview`,
  `test_panewidget`, `test_mainwindow` with their new totals; the full
  CTest suite green after `cmake --build build` (19 programs).
- Scope: the `git diff --name-only` above lists the files of
  `plan.md` §J and nothing else.
- `FileModel.{h,cpp}`, `ViewerWindow.{h,cpp}` and `Shell.cpp` are not
  among the changed files.
- `CMakeLists.txt`: no removed line.
- Security: image bytes are untrusted input. Decoding happens in Qt's
  plugins with the 256 MiB guard before `read()`; no file is executed;
  the disk cache is written under the user's own cache folder with
  hashed names only (no file name from the folder becomes a path).
  Flagged for the plan review as input-validation scope.

## §D.6 Definition of Done

- [ ] AC-001..AC-022 pass with recorded evidence in `progress.md` §E.2.
- [ ] Expected totals on macOS (test slots; `test_mainwindow`'s
  `Totals:` line shows one more for `initTestCase`): `test_thumbnails`
  9, `test_imageviewer` 5, `test_fileview` 23, `test_panewidget` 42,
  `test_mainwindow` 40, 0 failed, 0 skipped other than the documented
  `QSKIP`s of AC-002b (Windows), AC-009b, AC-020 (if `QMovie` does not
  tick offscreen) and AC-021's 257 MiB file (where a sparse file is
  not available). Figures before
  this SPEC, read from the source and not run: 16, 40, 36.
- [ ] `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`
  reports `100% tests passed, 0 tests failed out of 19`.
- [ ] The switch model is the owner's decision of 2026-11-29 (`plan.md`
  §B): switch per pane per session, `Ctrl+1` inert while off, the list
  again when turned off.
- [ ] Post-implementation review delivered (potential issues, suggested
  tests, limitations), including the M0 answers (grid, repaint time,
  Qt questions), the measured times of AC-007/AC-008 and the
  look-check pictures of `--render --tiles`.
- [ ] The sync phase updates `README.md` (`:93`, `:115`, `:181`,
  `:190`, `:62-67`, `:256`), `.moai/project/{product,structure,tech}.md`
  ("17" -> "19").
