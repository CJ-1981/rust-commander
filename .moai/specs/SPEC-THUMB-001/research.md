# SPEC-THUMB-001 — Research

Date: 2026-11-29. Line numbers were read in the working tree while
writing this document, unless a section says otherwise.

State of the tree (not clean): HEAD is `f3900bf` ("Clipboard: copy, cut
and paste for files", committed). Untracked: `.moai/specs/SPEC-PATH-001/`,
`.moai/specs/SPEC-VIEW-001/` and three `.moai/state/routing-pending-*.json`
files. No source file is modified. The run phase must leave the untracked
SPEC directories as it finds them.

Each section says how it was established: **[code]** read in this
repository; **[Qt docs]** taken from the Qt documentation from memory, not
probed and not built; **[not verified]** could not be established in the
plan phase.

## 1. FileView [code]

- `src/panels/FileView.h:35` — `class FileView : public QTableView`. It
  has one delegate and no second view; there is no `QListView`.
- `FileView.cpp:160-186` — the constructor: `SelectRows` (`:163`),
  `ExtendedSelection`, `DragDrop` (`:165`), `NoEditTriggers`, no grid,
  no word wrap, `ElideMiddle` (`:173`), vertical header hidden (`:174`),
  and the delegate made at `:177-185`.
- `FileView.cpp:70-139` — `class FileDelegate : QStyledItemDelegate`, in
  the anonymous namespace (closed at `:141`), one instance per view.
  `paint()` `:82-127`: fills the cursor row (`:97-101`), then
  `style->drawControl(QStyle::CE_ItemViewItem, …)` at `:102` — this is
  where the `DecorationRole` icon is drawn — then the cursor outline
  (`:113-126`). `sizeHint()` `:129-134`:
  `max(size.height, fontMetrics.height + 10)`.
- `FileView.cpp:188-209` — `setFileModel`: `m_model = model;
  setModel(model)` (`:190-191`); `currentChanged` repaints the whole
  viewport (`:195-196`); header `:198-202` (Name Stretch, Size 92,
  Type 196, Modified 136); sorting on (`:207`); `updateColumns()`.
- `FileView.cpp:257-266` — `rowRect()` spans columns `0 .. ColumnCount-1`
  (`:262-263`). `FileView.cpp:303-319` — `updateColumns()` hides Size,
  Modified, Type when narrow. `FileView.cpp:321-325` — `resizeEvent`
  calls it.
- `FileView.cpp:457-558` — `keyPressEvent`. Enter/`openRequested`
  `:500-507`. **Up and Left both move by -1, Down and Right by +1**
  (`:512-519`): list semantics. In a grid, Left/Right stay right but
  Up/Down must move by one row of tiles. PgUp/PgDn use `visibleRows()`
  (`:522`). End uses `model()->rowCount()` (`:528`). A printable
  character opens the quick search (`:550-555`).
- `FileView.cpp:727-731` — `visibleRows()` assumes uniform row height.
- `FileView.cpp:738-760` `toggleCurrent`, `:762-782` `sweepTo`,
  `:784-809` `selectRubberRows` all build ranges with
  **`m_model->index(row, …)`** (`:778`, `:803`; `m_model` is the
  `FileProxyModel`) from a row that came from `rowAt()` of the view,
  and `toggleCurrent` spans `siblingAtColumn(0) ..
  siblingAtColumn(ColumnCount - 1)` (`:749`). The helper at `:715`
  builds `model()->index(row, 0)`. The first plan of this document
  said `:778` and `:803` used `model()->index`; that was wrong.
- `FileView.cpp:291` — the drop highlight is drawn around
  `rowRect(m_model->index(m_dropRow, 0))`; `m_dropRow` is a row of the
  view (`indexAt`, `:823-826`).
- `FileView.cpp:576-577`, `:614`, `:641`, `:647` — the quick search
  walks `model()->index(row, 0)` only, and keeps `m_quickStart` /
  `m_quickCursor` as rows of that model.
- `FileView.cpp:207` — `setSortingEnabled(true)` after the header is
  made.
- `FileView.cpp:195-196` — the cursor-repaint connection is made on
  `selectionModel()` right after `setModel`. `setModel` installs a new
  selection model; a connection made on the old one is dead from then
  on. `PaneWidget.cpp:389-392` connects `selectionChanged` and
  `currentChanged` to `updateStatus` the same way.
- `PaneWidget.cpp:893-950` — `restoreSelection` passes indexes of the
  `FileProxyModel` (`m_proxy->indexForPath`, `:899`, `:921`, `:931`,
  `:949`) straight to the view's selection model, and spans
  `siblingAtColumn(ColumnCount - 1)` (`:930`). `:872` reads
  `m_view->currentIndex().row()` as a file row.
- `FileView.cpp:211-228` — `selectedPaths()` takes indexes from the
  selection model and asks **`m_model->entry(index)`** (the
  `FileProxyModel`). `currentPath()` `:230-236` likewise.
  `dropTarget()` `:832-837` and `updateDropRow()` `:820-830` use
  `indexAt()` then `m_model->entry(index)`.
- `FileView.cpp:839-875` — `startDrag`: the drag picture is strips of
  `visualRect(row)` over the viewport width, `kMaxDragImageRows` rows
  high (`:857-871`).
- `FileView.cpp:423-432` — double-click emits `openRequested`.
  `:434-445` — context menu.
- `FileView.h:75-89` — signals: `openRequested`, `upRequested`,
  `contextMenuRequested`, `sizeRequested`, `dropped`, `dragStarted`,
  `activated`, `escapePressed`. No `wheelEvent` override exists in
  `FileView.h` (`:70-71` only `paintEvent`, `resizeEvent`).

**Consequence for the grid proxy.** If a proxy is put between
`FileProxyModel` and `FileView`, then `model()` is the grid proxy
(cell rows, one column) while `m_model` stays the `FileProxyModel`
(file rows, four columns). Two kinds of mistake follow, and each
place above falls in one:

- A view index given to `m_model`: `m_model->entry(index)` (`:223`,
  `:232`, `:824`, `:835`; `FileProxyModel::entry` calls `mapToSource`
  on a foreign index, `FileProxyModel.cpp:58-61`) and
  `m_model->index(row, …)` with a cell row (`:291`, `:778`, `:803`).
  Wrong at best.
- A cell row used as a file row, or a one-column index used where four
  columns are meant: `model()->index` (`:528`, `:614`, `:641`, `:647`,
  `:715`), the quick search's rows, `siblingAtColumn(ColumnCount - 1)`
  (`:749`; in a one-column proxy that column does not exist, so
  Insert/Space would not mark), and the `FileProxyModel` indexes of
  `restoreSelection` handed to the view's selection model.
- Connections on `selectionModel()` (`:195-196`, `PaneWidget.cpp:389-392`)
  die when the model is swapped.
- `setSortingEnabled(true)` (`:207`) would let a `QSortFilterProxyModel`
  subclass sort cells; the grid proxy must not sort.

The fixes are in `plan.md` §D; M0 is the test that proves them
(`plan.md` §I).

## 2. FileModel and FileProxyModel [code]

- `src/panels/FileModel.h:15-25` — `FileEntry { name, path, type,
  suffix, size, modified, isDir, isSymLink, isHidden }`. `:42-48` —
  `enum Column { NameColumn=0, SizeColumn, TypeColumn, ModifiedColumn,
  ColumnCount }`. `:49-55` — `enum Role { PathRole, IsDirRole,
  IsSymLinkRole, FolderSizeRole, SortRole }`.
- `FileModel.cpp:344-422` — `data()`. `DecorationRole` only on the Name
  column (`:386-390`), through `iconFor` / `dimmedIconFor` (`:274-316`)
  with the per-suffix caches `m_fileIcons` / `m_dimmedIcons`
  (`FileModel.h:140-141`), which are never cleared on navigation. They
  are keyed by suffix: not a place for per-file thumbnails.
- `FileModel.cpp:256-272` — `setCutPaths`: `dataChanged` for the Name
  column and `{Qt::DecorationRole}` only. The `@MX:WARN` at `:264-265`:
  a change of every role, or of a column the proxy sorts or filters by,
  makes the proxy re-sort or re-run the filter, which moves the rows
  under the cursor. `setFolderSize` (`:233-248`) is the safe pattern.
- `FileModel.cpp:44-45` — `m_pool.setMaxThreadCount(2)`,
  `m_sizePool.setMaxThreadCount(1)`; members at `FileModel.h:120-123`.
  `m_cancel` `FileModel.h:126`, set only in the destructor
  (`FileModel.cpp:51`). `m_generation` `FileModel.h:128`, used at
  `FileModel.cpp:89` and `:98`. The listing arrives by
  `QFutureWatcher<Listing>::finished` and `beginResetModel/endResetModel`
  (`:94-116`).
- `FileModel.cpp:156` — `mimeTypeForFile(info).comment()` for the Type
  column.
- `FileProxyModel.cpp:58-61` `entry()` (maps to source), `:64` `folder()`,
  `:82` `indexForPath(path)`, `:89` `filterAcceptsRow`, `:107` `lessThan`.
  No `dataChanged` override.

## 3. PaneWidget [code]

- `PaneWidget.h:88` `showsFolderSizes()`, `:89` `showsFolderTree()`,
  `:91` `toggleFolderTree()`, `:94` `setShowsFolderTree()`,
  `:127` `toggleFolderSizes()`, `:158-159` signals `viewRequested` /
  `editRequested`, `:194` `updateActions()`, `:223` `m_view`,
  `:250` `bool m_folderSizes = false`.
- `PaneWidget.cpp:1111-1115` `toggleFolderSizes()`, `:1161-1168`
  `setShowsFolderSizes(bool)` — per session, not stored.
  `:1121-1132` `setShowsFolderTree()` — the persisted sibling
  (`Settings::setFolderTree`).
- `PaneWidget.cpp:362-375` — `openRequested` handled: a package or a
  file goes to `Shell::open`, a folder to `navigateTo`.
- `PaneWidget.cpp:321-323` — `m_view = new FileView;
  m_view->setFileModel(m_proxy)`.
- `PaneWidget.cpp:531-541` — `updateActions()` sets each checkable
  button from its pane predicate. `:752` (in `MainWindow`) sets
  `a.folderSizes` checked from the active pane.
- `PaneWidget.cpp:872-950` — the path-based remember/restore of cursor
  and selection (`m_remembered`, `m_selectNext`).
- `PaneWidget.cpp:617-624` — `eventFilter`: a wheel event over an
  inactive pane makes it active. A **plain** wheel reaches it; a
  Ctrl+wheel does not, because `MainWindow::eventFilter`
  (`MainWindow.cpp:835-844`) handles that first and returns true
  (§4). `PaneWidget.cpp:385-388` makes the pane active on
  `FileView::activated` — the way open to the tile zoom.

## 4. MainWindow: opening files, actions, wheel [code]

- `MainWindow.cpp:73-76` — `key(const char *)`. `:168-181` — the `make`
  lambda. `:186-187` — `a.view` `F3`, `a.edit` `F4`, both through
  `showViewer(pane()->cursorPath(), bool)`.
- `MainWindow.cpp:758-765` — `showViewer(path, edit)`: an existing file
  always gets `ViewerWindow::open`. No text/image branch.
- `MainWindow.cpp:156-159` — `viewRequested` / `editRequested` are
  connected to `showViewer`; a grep of `src/` finds no `emit` of them.
- `MainWindow.cpp:304-306` — `a.folderSizes`, `key("Ctrl+L")`,
  checkable. `:454` — `{a.folderSizes, &PaneWidget::showsFolderSizes}`
  in the button row. `:424-428` — `menuActions`. `:465-466` — File
  menu. `:666-670` — command line `Kind::View` / `Kind::Edit`.
- `MainWindow.cpp:831-845` — **the Ctrl+wheel handler**, in
  `eventFilter`: a `QEvent::Wheel` on a widget of this window with
  `ControlModifier | MetaModifier` and no button pressed calls
  `zoomText(…)` and returns true. `zoomText` `:595-601`. Actions
  `Ctrl+Alt+=`, `Ctrl+Alt+-` `:352-357`.
- `MainWindow.cpp:898-911` — `closeEvent` closes every
  `ViewerWindow` child, ignoring the event if one stays open.
- `MainWindow.cpp:745-754` — `refreshActions`: `a.folderSizes`
  checked from `pane->showsFolderSizes()` (`:752`).
- No `Ctrl+1` / `Ctrl+Shift+1` anywhere in `src/` (grep for `Ctrl+1`
  finds nothing). Bound: `Ctrl+N X C V F A R G K M D U W T L H I`,
  `Ctrl+F3`, `Ctrl+Shift+D C H T`, `Ctrl+Alt+T = -`, `Ctrl+Backspace`.

## 5. ViewerWindow [code]

- `src/viewer/ViewerWindow.h:11-59`: `enum class Mode { View, Edit }`
  (`:15-18`), `static open(path, Mode, Dialogs&, QWidget *parent)`
  (`:21`), constructor `:23`, `filePath()` `:25`, `isText()` `:28`.
- `ViewerWindow.cpp:55-60` — `open()` makes the window and shows it.
  `:62-69` — constructor: `QWidget(parent, Qt::Window)`,
  `WA_DeleteOnClose` (`:68`), `resize(760, 560)` (`:69`). `:25`
  `kSniffBytes = 8192`; `:33-36` `looksBinary`. `:205-212` — Esc closes.
- A `.png` opened in it today is "not text": the placeholder and the
  "open with its application" button.

## 6. Theme, Icons, Settings [code]

- `src/app/Theme.cpp:353-365` — `accent()`, `muted()`, `hover()`;
  `Theme.h:38-42`. Palette colours come from `QGuiApplication::palette()`
  (as `FileModel.cpp:395` does for hidden files).
- `src/app/Icons.cpp:22` — `kSize = 16`; function-local caches. Not
  usable for thumbnails. `Icons.cpp:15` includes and `:59` makes a
  `QSvgRenderer`: the icons are SVG, rendered through Qt Svg.
- `src/app/MainWindow.cpp:662-672` — the command line: `Kind::View`
  and `Kind::Edit` call `showViewer(command.path, …)` with any path the
  user typed, not one from a pane's list.
- `Settings.h:29-60` — the accessors; `storeIn` `:27`, implemented
  `Settings.cpp:6-11` (INI under the folder). `Settings.cpp:95-97`
  `panes/%1/tabs`, `:131-134` `layout/*`. Nothing about the view.
  `textScale()` / `setTextScale()` `Settings.h:38-39`.
- `src/main.cpp:63-65` — organization name `CJ-1981`, application name
  `Rust Commander` (what `QStandardPaths` names its folders by);
  `:70` `Settings::storeIn(...)` for `--render`.

## 7. Build, CI, docs [code]

- `CMakeLists.txt:10` — `project(rust-commander VERSION 0.3.1 …)`.
  `:17` — `find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Concurrent
  Svg Network)`. `:58-59` — the viewer sources in `app_core`.
  `:83` — link line with `Qt6::Svg`. `:140` — `CTEST_TEST_TIMEOUT 60`.
  `:143-144` — `APP_TESTS`, 17 names. `:145-150` — the loop, offscreen.
- `.github/workflows/ci.yml:23` — `RC_QT_VERSION: '6.10.3'`. `:51`
  and `:293` — `archives: 'qtbase qtsvg'` (macOS and Windows jobs; the
  comment `:47-50` explains that qtsvg is an archive for this version).
  `:91` — `macdeployqt "$app"`. `:380` — `windeployqt.exe --release
  --no-translations --dir $stage …`. `:418-422` — a `release` job on
  ubuntu.
- `README.md:62-67` — `### Two panes`. `:93` — the `F3`/`F4` bullet
  ("A file that is not text is not shown; a button opens it with its
  application instead"). `:115` and `:190` — Ctrl+wheel zooms the text.
  `:181` — `F3, F4` row. `:122-204` — keyboard reference.
  `:250-256` — `## Tests`, "seventeen test programs".
- `.moai/project/structure.md:44` — "17 executables".
  `product.md:39-40` — "Viewer and editor".

## 8. Tests [code]

- `tests/helpers.h:22` `writeFile`, `:28` `makeFolder`, `:33`
  `setModified`, `:42` `setHiddenAttribute`, `:53-60`
  `waitListed(FileModel&)` (15 s deadline), `:64` `names`, `:74`
  `rowOfName`, `:80` `readFile`, `:90` `ScriptedDialogs`.
- `tests/fileview.cpp:23` `RecordingView : FileView` (overrides
  `performDrag`), `:44` `Fixture`, 16 slots (`:167-182`).
- `tests/panewidget.cpp:72` `Fixture`, 40 slots. `tests/mainwindow.cpp:92`
  `Fixture` (two folders, a `MainWindow`), `:140-147` `viewersFor(path)`,
  `:635` `f3AndF4OpenTheViewer`, `:375-410`
  `theTextSizeStepsAndIsRemembered` (a `QWheelEvent` sent over the list
  at `:401-402` must keep zooming the text in details mode).
  Slots between `private slots:` (`:158`) and `private:` (`:204`): 38,
  of which `initTestCase` (`:159`) and `init` (`:160`) are the
  fixtures — **36 tests**. `aWheelMakesThePaneActive…` (`:186`) sends
  a wheel without modifiers.
- `resources/icons/` — the Lucide icons the app ships (`eye`,
  `eye-off`, `folder-tree`, `list-filter`, `list-checks`, …, with
  `LICENSE.lucide`). None is a picture or a grid; `make()`
  (`MainWindow.cpp:168-171`) always sets an icon, so two new ones are
  needed.
- `src/main.cpp:18-38` — `renderTo`: shows the window, then up to 40
  rounds of `processEvents(20 ms)` + `msleep(10)`, then `grab()`.
  `main.cpp` is not in `app_core`.
- `tests/filemodel.cpp:56` `reviewListingIsNotHeldUpByFolderSizes`; 11
  slots. `tests/viewer.cpp:14` `Fixture`, 9 slots (`:41-53`).
- No test program is run in the plan phase; the counts are read from
  the source.

## 9. Qt facts [Qt docs] — the basis of the design, not probed

- `QImageReader::supportedImageFormats()` returns the suffixes the
  plugins **of this process** can read (`QList<QByteArray>`). The list
  depends on the plugins installed: with `qtbase` alone it holds png,
  jpeg, gif, bmp, wbmp, pbm, pgm, ppm, xpm, webp (6.?) — **[not
  verified]** which of webp/tiff/icns need `qtimageformats` in 6.10.
- `QImageReader::setDecideFormatFromContent(true)` picks the format
  from the file's bytes, not from its suffix. `setAutoTransform(true)`
  applies the EXIF orientation. `setScaledSize(QSize)` makes the plugin
  return a smaller image (JPEG scales natively; other formats are
  decoded whole and then scaled — so the memory is that of the whole
  picture). `size()` gives the pixel size without decoding.
  `imageCount()`, `supportsAnimation()`, `loopCount()` describe an
  animation. `read()` returns a null `QImage` on failure, with
  `error()` and `errorString()`.
- Whether `setScaledSize` must be given the pre-rotation or the
  post-rotation size when `autoTransform` is on: **[not verified]**,
  M0.
- Allocation limit: `QImageReader::setAllocationLimit(mb)` exists since
  Qt 6.0 (env `QT_IMAGEIO_MAXALLOC`); **[not verified]** whether it is
  deprecated in 6.10. The plan therefore uses its own guard (bytes of
  the full picture, from `size()`) and does not rely on it.
- `QSvgRenderer` (Qt Svg, linked): `load(QIODevice*)`/`load(QByteArray)`,
  `defaultSize()`, `isValid()`, `render(QPainter*, QRectF)`. Whether a
  renderer may be used from a worker thread: **[not verified]**, M0.
- `QMovie` (Qt GUI): decodes an animated image frame by frame,
  `frameChanged(int)`, `currentPixmap()`, `setScaledSize(QSize)`,
  `CacheMode`, `start()`. It emits signals, so it lives on the GUI
  thread. It reads GIF and, where the plugin is present, animated WebP.
- `QCache<Key, T>`: `maxCost` in `int` units chosen by the inserter,
  `insert(key, object, cost)`, evicts the least recently used;
  `totalCost()`, `clear()`. Not thread-safe: all access on one thread.
- `QSaveFile`: writes to a temporary file and commits by rename; no
  half-written file is ever seen under the final name.
- `QStandardPaths::CacheLocation` (with `AppDataLocation` under it):
  macOS `~/Library/Caches/<APP NAME>/`, Linux `~/.cache/<APP NAME>/`,
  Windows `C:/Users/<USER>/AppData/Local/<APP NAME>/cache`. It needs
  the application and organization names (`main.cpp:63-65`).
- `QCryptographicHash::Sha256` for the cache key.
- `QThreadPool` + `QtConcurrent::run(&pool, …)` + `QFutureWatcher`, the
  pattern of `FileModel::load`. `QImage` and `QPainter` on a `QImage`
  may be used off the GUI thread; `QPixmap` and widgets may not.
- `QSortFilterProxyModel` forwards a source `dataChanged` and re-sorts
  / re-filters only when the roles could affect it — the code's own
  `@MX:WARN` (`FileModel.cpp:264-265`) is the project's evidence and is
  followed.
- Deployment: `macdeployqt` copies the `imageformats` plugins it knows
  the app may load; `windeployqt` copies them unless
  `--no-image-formats` is given. **[not verified]** on this project's
  Qt 6.10.3. Which plugin file comes from which Qt package is also
  **not established** here (from memory, unverified: WebP's plugin is
  in `qtbase`, TIFF's in `qtimageformats`); the plan treats it as
  something M0 and M6 confirm, not as a fact. The `svg` image format
  plugin belongs to `qtsvg`.
- `jurplel/install-qt-action@v4`: add-on modules are installed with
  `modules: 'qtimageformats'`. **[not verified]** how `modules` and
  `archives` behave together for 6.10.3 (the comment at ci.yml:47-50
  says qtsvg is an archive in that version).
- `QSvgRenderer` does not fetch external resources named in an SVG
  (a picture or a font by URL) — **[not verified]**; M0 checks it with
  an SVG that names an outside file.

## 10. What has to be confirmed first (M0)

Recorded as answers in `progress.md` before the criteria that depend
on them are written. M0 is a real test in `tests/fileview.cpp`
(`plan.md` §I), not a throw-away program.

1. The grid proxy, on the real `FileView`: the test switches a pane to
   Tiles and runs the 16 existing behaviours, one navigation-and-
   restore case and one live-filter case. On the way: columns follow
   the viewport width; `indexAt`, `rowAt`, `visualRect`, `scrollTo`
   behave; `SelectRows` marks a whole cell; sorting stays that of the
   `FileProxyModel`. A different shape (a second view on a shared
   selection model) is the fallback (`plan.md` §C).
2. The cost of one cursor move with 256 px tiles: the whole viewport is
   repainted (`FileView.cpp:195-196`, `:724`). Measured in M0; the
   bound is in `plan.md` §I.
3. Whether a targeted `dataChanged` (Name column, one custom role)
   passes `FileProxyModel` without re-sorting — only if the run phase
   chooses the model-role variant; the plan itself repaints from the
   view and emits nothing.
4. `QImageReader` off the GUI thread, offscreen: a PNG, a JPEG with EXIF
   orientation 6, a truncated JPEG (null image), a 0-byte file, a GIF,
   a WEBP and a TIFF (do they decode in the test process? which plugins
   does the CI Qt install bring?), an SVG without `width`/`height`,
   and an SVG that names an outside file.
5. `QSvgRenderer` from a worker thread.
6. `QMovie` offscreen: does `frameChanged` fire in the offscreen
   platform, so a test can see a second frame?
7. `QStandardPaths::CacheLocation` on the CI runners; whether it is
   writable; the store is redirected to an explicit root in tests.
8. On the Qt of the CI (`6.10.3`): does `modules: 'qtimageformats'`
   next to `archives: 'qtbase qtsvg'` install the add-on, and which
   package brings the WebP and the TIFF plugin? Read off the install
   log of a CI run; if the combination is rejected, `archives` is
   dropped and `modules: 'qtsvg qtimageformats'` is tried. (M6 acts
   on the answer.)
9. `macdeployqt` on the local build: which files land in
   `PlugIns/imageformats` (M6, on this machine).

## 11. Contradictions and differences with the brief

Where the brief and the code disagreed, the code won.

- **HEAD and the clipboard work.** The brief describes the tree as
  "HEAD `ab70298` with uncommitted `SPEC-CLIP-001` changes" in the
  words of the `SPEC-VIEW-001` template; the tree now has HEAD `f3900bf`
  with the clipboard work **committed**, and no modified source file.
- **`CMakeLists.txt` lines.** `find_package` is at `:17` (brief `:18`),
  the link line at `:83` (brief `:79`), the viewer sources at `:58-59`
  (brief `:56-57`), the test loop at `:145-150` (brief `:140-150`; the
  timeout is at `:140`, the list at `:143-144`).
- **`ci.yml` lines.** `archives: 'qtbase qtsvg'` is at `:51` (brief
  `:47`, which is the comment above it). Qt in CI is 6.10.3, not 6.5.
- **Line ends.** `updateColumns()` ends at `:319` (brief `:320`),
  `visibleRows()` is `:727-731` (brief `:732-736`), Enter is
  `:500-507` (brief `:496-504`), `setCutPaths` is `:256-272` (the
  comment at `:264-265` is right).
- **README.** The `F3`/`F4` paragraph is `README.md:93`; the section
  `### Looking at files` starts at `:91`. "seventeen test programs" is
  at `:256` (brief `:250-265` for the section).
- **Arrows.** The brief does not mention that Left/Right move the
  cursor by one row today (`FileView.cpp:512-519`).
- **HEIC.** The brief rules HEIC out of scope and wants detection
  driven by `QImageReader`. On macOS `QImageReader` reads HEIC if the
  platform plugin is present, so such a file would be detected. Taken
  as: not worked for, not tested, not promised (`spec.md` §G).
- **Ctrl+wheel.** There is no wheel handler in `FileView`; the text
  zoom is an application-level filter in `MainWindow::eventFilter`
  (`:835-845`), and a test depends on it (`tests/mainwindow.cpp:401`).

## 12. Confidence and gaps

Confirmed by reading the code: §1-§8 and §11.

Taken from the Qt documentation, not probed: §9.

Not confirmed (no build, no run, no CI in the plan phase):

- Everything in §10.
- The memory cost of decoding a very large JPEG/PNG with `setScaledSize`
  (the 256 MiB guard is chosen before measurement; `plan.md` H-4).
- How fast a folder of 500 photos gets its thumbnails offscreen and on
  a real disk; no timing criterion is fixed in the plan phase beyond
  liveness bounds.
- Whether `Ctrl+wheel` reaches the app on macOS as `ControlModifier`
  (Command) and is not swallowed by the system zoom — the existing
  feature relies on it, this SPEC adds nothing new there.
- Whether the tile view can be rendered legibly at 48 px with a two-line
  name at text scale 3.0; a look check on macOS belongs to the review.
- The `release` job on ubuntu (`ci.yml:418`) — not read; assumed to
  package what the other jobs built.
- `tests/panewidget.cpp` fixture (`:72-209`) — only its first lines
  were read.
- Whether the 60 s CTest timeout (`CMakeLists.txt:140`) holds for the
  new `test_thumbnails` with its disk-cache cases on Windows runners.
