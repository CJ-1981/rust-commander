# SPEC-THUMB-001 — Implementation Plan

Tier L. Route B (PR route, late-branch: no branch at plan time).
Development mode: `tdd` (`quality.yaml` `constitution.development_mode`),
applied as RED -> GREEN -> REFACTOR, requirement by requirement. Line
numbers are those of the working tree on 2026-11-29 (HEAD `f3900bf`, no
modified source file; `research.md` header).

## §A Context

See `spec.md` §A-§B and `research.md`. The feature is two new source
pairs without widgets (`Thumbnails`, `GridProxyModel`), one new window
(`ImageViewerWindow`), changes inside `FileView` (two look modes), a
per-pane switch in `PaneWidget`, one key in `Settings`, the `F3`/`F4`
branch and the wheel rule in `MainWindow`, two new test programs, lines
in `CMakeLists.txt` and `ci.yml`, and the README.

Sequencing with the other SPECs (Tier L note):

- `SPEC-CLIP-001` is **committed** (HEAD `f3900bf`); its code is the
  base, nothing to wait for.
- `SPEC-VIEW-001` (untracked, draft) changes `ViewerWindow.cpp` (one
  call after `:99`) and `Theme` (`syntaxColors`). This SPEC does not
  touch `ViewerWindow.cpp` or `Theme`, and it branches **before** the
  viewer is made (`MainWindow::showViewer`, `:758-765`). The two can be
  run in either order; if both are open at once, this SPEC's edit of
  `CMakeLists.txt` (four source pairs, two test names) and
  `tests/mainwindow.cpp` must be re-read right before the edit.
- `SPEC-PATH-001` (untracked, draft) touches `MainWindow`/`PaneWidget`
  by its name; same rule: re-read before each edit, additive edits.
- The run phase leaves `.moai/specs/SPEC-PATH-001/` and
  `.moai/specs/SPEC-VIEW-001/` as it finds them (checksums taken in
  M1, as `SPEC-VIEW-001/plan.md` §F does for the clipboard work).

## §B Decision 0: the switch model — decided

**Decided on 2026-11-29 by the owner**, during the plan audit
(iteration 1). The open question of the first draft — one switch
cannot both turn on list previews and replace the list with tiles —
is settled as **(a) switch + `Ctrl+1`**:

- One per-session **Thumbnails switch per pane**, after the pattern of
  *Show folder sizes* (`PaneWidget.h:88`, `:250`): a checkable button
  in the pane's row of buttons, no shortcut. Nothing of it is stored.
- **Off** — the state every pane starts in: everything exactly as
  today. Type icons, no tile view, and **`Ctrl+1` does nothing**.
- **On:** the detailed list shows mini previews, and `Ctrl+1` switches
  that pane between the detailed list and the tile view (per session).
  `Ctrl+1` acts on the active pane only.
- **Turned off again while the pane shows tiles:** the pane returns to
  the detailed list at once, and keeps its cursor and marks (by path,
  as `setLook` always does). The tile edge stays stored; it is used
  again the next time the pane shows tiles.
- The cache folder is made at the first write (§E), so a session that
  never turns the switch on never touches the user's cache.

Declined with the owner:

- **(b)** list previews always on, `Ctrl+1` only for the tile view —
  declined because every pane would decode thumbnails from the first
  start on, and make the cache folder at every start.
- **(c)** tile view only, without list previews — declined because the
  mini previews in the detailed list were asked for.

No requirement, criterion or milestone carries a "switch model"
condition any more; REQ-THUMB-009/011/013, AC-012, AC-014, milestone
M4 and the totals all state this behaviour. No open question remains
in this SPEC.

## §C Decision 1: the grid proxy, and what M0 must prove

`FileView` stays a `QTableView`. In tile mode a one-column
`QSortFilterProxyModel` subclass sits between `FileProxyModel` and the
view:

```cpp
class GridProxyModel : public QSortFilterProxyModel {
public:
    void setColumnCount(int columns);          // from the viewport width
    int  columns() const;
    int  fileRow(const QModelIndex &cell) const;  // row * columns + column
    QModelIndex fileIndex(int row) const;      // source index, column Name
protected:
    int rowCount(const QModelIndex & = {}) const override;   // ceil(n / columns)
    int columnCount(const QModelIndex & = {}) const override; // 1
    QModelIndex index(int row, int column, const QModelIndex & = {}) const override;
    QModelIndex mapFromSource(const QModelIndex &) const override;
    QModelIndex mapToSource(const QModelIndex &) const override;
    QVariant data(const QModelIndex &, int role) const override;
};
```

- Cell `(row, column)` is file `row * columns + column`. `columns`
  changes on resize; the proxy then resets itself (the view's marks are
  restored by path, §D).
- `data()` answers, from the source file index: Name, Decoration,
  ToolTip, **Foreground** (the hidden-file dimming,
  `FileModel.cpp:393-397`) and the custom roles the list uses; it
  drops `TextAlignmentRole` (no cell of a tile aligns) and
  `SortRole` (the proxy never sorts, §C), and forwards nothing else;
  `flags()` forwards. `FileModel::data` answers no `FontRole`
  (verified), so nothing to forward there.
- **It never sorts:** `setDynamicSortFilter(false)`, no sort role, no
  `lessThan`. `FileView::setFileModel` calls `setSortingEnabled(true)`
  (`FileView.cpp:207`), which would otherwise sort through the proxy;
  `setLook(Tiles)` turns sorting off and Details turns it on again.
- **Fallback if M0 fails:** a second view, a `QListView` in `IconMode`
  sharing the `FileProxyModel` and **one selection model** with the
  `FileView`, shown in its place. Lower risk to the list, higher to
  the behaviour: quick search, drop target, the cursor outline and the
  drag picture would be written twice.

**M0 is a real test in `tests/fileview.cpp`**, not a throw-away
program (`research.md` §10): it switches a pane to Tiles and runs the
16 existing behaviours of the program, one navigation-and-restore case
and one live-filter case. It is RED first (no `setLook` yet), then the
minimal grid proxy and the `Look` switch of §D turn it GREEN, before
M5 builds the look on it. What it proves, place by place, is the list
in §D; if a place cannot be made right, the fallback above replaces the
proxy and that is recorded as a deviation.

## §D Decision 2: two look modes inside FileView, marks carried by path

`enum class Look { Details, Tiles }` in `FileView.h`.

- `setLook(Look)`: Details sets the model to `m_model` (as today),
  Tiles to the grid proxy. The header is hidden in Tiles; Size, Type
  and Modified are not shown there.
- Marks and cursor: before the switch `selectedPaths()` and
  `currentPath()` are taken; after it they are restored by
  `FileProxyModel::indexForPath` (`FileProxyModel.cpp:82`) — the way
  `PaneWidget` already restores after navigation (`PaneWidget.cpp:872-950`).

**Every place that assumes the details layout, and its fix.** The
first two are the helpers the others use.

| Place | What goes wrong in Tiles | Fix |
|---|---|---|
| `FileView.cpp:211-236`, `:820-837` (`m_model->entry(index)` with a view index) | a cell index given to the `FileProxyModel` | `entryOf(viewIndex)`: maps the cell to its file index first; the identity in Details |
| `FileView.cpp:291`, `:715`, `:778`, `:803` (`m_model->index(row,…)` / `model()->index(row, 0)` with a view row) | a cell row used as a file row | one helper `fileIndexOfRow(int viewRow)` and its inverse `viewIndexOfFile(fileIndex)`; all four call sites go through them |
| `FileView.cpp:749` (`siblingAtColumn(ColumnCount - 1)`) | column 3 does not exist in a one-column proxy: Insert/Space mark nothing | the range spans the view's own columns (`model()->columnCount() - 1`) |
| `FileView.cpp:576-577`, `:614`, `:641`, `:647` (quick search) | walks cell rows and column 0: finds every Nth file at best | the search walks `m_model` (the `FileProxyModel`) by file row, as in Details, and maps the hit with `viewIndexOfFile` before `setCurrentIndex` / `scrollTo`; `m_quickStart` / `m_quickCursor` stay file rows |
| `FileView.cpp:195-196`, `PaneWidget.cpp:389-392` (connections on `selectionModel()`) | `setModel` installs a new selection model; the old connections are dead: no cursor repaint, no status update | `FileView` makes its selection model itself (`createSelectionModel` is not overridden; instead a private `bindSelectionModel()` is called after every `setModel`) and re-emits `cursorChanged()` and `selectionChanged()`; `PaneWidget` connects to those two signals of the view instead of to the selection model |
| `PaneWidget.cpp:893-950` (`restoreSelection`) and `:872` | `FileProxyModel` indexes handed to the view's selection model; a cell row read as a file row | `FileView` gets `setCurrentPath(path)`, `setMarkedPaths(paths)` and `scrollToPath(path)`, each mapping by `FileProxyModel::indexForPath` + `viewIndexOfFile` and spanning the view's own columns; `PaneWidget` calls those and `currentPath()` instead of `currentIndex().row()` |
| `FileView.cpp:207` (`setSortingEnabled(true)`) | cells could be sorted through the proxy | off in Tiles, on in Details (§C) |
| `FileView.cpp:512-528`, `:727-731` (keys, `visibleRows()`) | Up/Down and PgUp/PgDn count rows, not tile rows; End lands on the first cell of the last tile row | Up/Down by `columns()`, PgUp/PgDn by `visibleRows() * columns()`; **End** = the last occupied cell, found through `viewIndexOfFile(fileCount - 1)` (today `model()->rowCount() - 1` gives file 9 of 12 at 3 columns); Home stays file 0; `visibleRows()` stays `viewport height / row height`, which is a tile row in Tiles |
| `FileView.cpp:574-659` | quick search over `model()` | over `m_model` by file row, hit mapped with `viewIndexOfFile` |
| `FileView.cpp:195-196` | cursor repaint connected to `selectionModel()` | moved into `bindSelectionModel()` (re-made after every `setModel`) |
| `FileView.cpp:207` | `setSortingEnabled(true)` | Details only |
| `FileView.cpp:291` | drop highlight with `m_model->index(m_dropRow, 0)` | through `fileIndexOfRow` |
| `FileView.cpp:257-266`, `:303-319` (`rowRect`, `updateColumns`) | spans four columns / hides columns | in Tiles `rowRect` is the cell rect; `updateColumns` runs in Details only |
| `FileView.cpp:839-875` (drag picture) | strips as wide as the viewport, one row each | in Tiles: the united rect of the dragged cells, as in Details otherwise |
| `FileView.cpp:762-809` (`sweepTo`, `selectRubberRows`) — see below | selects by one y coordinate | rectangles of tiles |

**Sweep and rubber band in a grid.** Both select the **rectangle of
tiles** between two cells: a sweep (press on an unmarked tile, drag)
from the tile pressed to the tile under the pointer; a rubber band
(press on empty space, drag) from the tile at the band's top-left
corner to the tile at its bottom-right corner, where a corner below the
last tile row or right of the last column means the last row / column.
The tiles of that rectangle are selected with `ClearAndSelect`; the
cursor goes to the tile under the pointer. So a band over a row of
tiles marks that row, not every tile below it — as in the icon views
of Finder and Explorer. The anchors are stored as **cells**
(`QPoint(column, row)`), not as rows.

- Delegate: `FileDelegate` stays; it asks the view (through the same
  `std::function` style as `m_rowRect`) for a `QImage` for the index.
  Details: the picture is drawn square-fitted into **32 x 32 logical
  pixels** in place of the icon (the icon itself is not asked of the
  model for a row that has a picture: the delegate clears `opt.icon`
  before `drawControl`, `FileView.cpp:102`). The row height in Details
  is `max(fontHeight + 10, 40)` while the Thumbnails switch is on, and
  today's `fontHeight + 10` while it is off: `FileDelegate::sizeHint`
  (`:129-134`) asks the view whether previews are shown. After the
  switch changes, the view calls `doItemsLayout()` so the cached row
  heights are asked again. `visibleRows()` (`:727-731`, `rowHeight(0)`)
  and `rowRect()` (`:257-266`, `rowHeight(row)`) follow the new height
  by themselves; nothing there changes. Tiles: a second delegate,
  `TileDelegate`, paints picture, two-line elided name, the same
  cursor fill and outline colours as `FileDelegate`; for a tile
  without a picture it paints the model's **dimmed** DecorationRole
  icon, and the name is painted in the model's ForegroundRole colour
  (hidden files muted, cut names at the cut opacity — the same roles
  Details shows, AC-010b and AC-015's dimming step).
- **The store is the only cache.** The view holds no images of its
  own: `FileDelegate::paint` asks `m_provider->cached(path)`, which
  reads the store's memory cache (`QCache`, bounded by REQ-THUMB-003)
  and nothing else. A miss is answered with a null image and the
  delegate draws the type icon. The provider keeps only the set of
  keys in flight, which is cleared when they finish and on navigation.
  **No `dataChanged` is emitted** for a late thumbnail; the view
  repaints the row's rect (`viewport()->update(visualRect(index))`).
  This keeps `FileModel.cpp` untouched and satisfies REQ-THUMB-006 by
  construction. `m_fileIcons` / `m_dimmedIcons` are not used.

Deviation from the brief ("a new role read by the delegate, or a lookup
in the view"): the lookup is in the view, and `FileModel.{h,cpp}` is
**not modified**. If the run phase finds that a repaint of one rect is
not enough (the tile mode repaints neighbours), the model-role variant
is the fallback and must then emit Name column + the one role only.

**Repaint cost (M0 measures).** Every cursor move repaints the whole
viewport (`FileView.cpp:195-196`, `:724`). With 256 px tiles on a
2x display that is up to 40 pictures of 1 MiB each, scaled, per move.
M0 measures one `moveCursorTo` at 1180 x 660 with 256 px tiles
(`QElapsedTimer` around `viewport()->repaint()`), offscreen on the
development machine. Bound: 16 ms per move. Above it, M5 repaints only
the old and the new cell (`update(oldRect | newRect)`) and the
`TileDelegate` draws the outline of its own cell instead of a row-wide
one; the measured time is recorded either way.

## §E Decision 3: `Thumbnails` (src/ops, no widgets)

```cpp
namespace Thumbnails {
bool isImagePath(const QString &path);                 // REQ-001
QStringList readableSuffixes();                        // what the reader reports
struct Request { QString path; qint64 size; QDateTime modified; int edge; qreal ratio; };
QString keyFor(const Request &);                       // SHA-256 (REQ-005)
bool render(const Request &, QImage *out);             // worker side; false: none
}

class ThumbnailStore {                                 // GUI thread only
public:
    explicit ThumbnailStore(const QString &root, qint64 maxDiskBytes = 200 MiB, int maxMemoryCost = 64 MiB);
    static ThumbnailStore &shared();                   // root = CacheLocation + "/thumbnails", made at first write
    static void setSharedRoot(const QString &folder);  // tests, as Settings::storeIn
    QImage find(const QString &key) const;             // memory only
    QImage readDisk(const QString &key) const;         // any thread; null: no file or corrupt
    void insert(const QString &key, const QImage &);   // memory + QSaveFile; makes the folder at first write
    qint64 diskBytes() const;
};

class ThumbnailProvider : public QObject {             // one per pane
    Q_OBJECT
public:
    explicit ThumbnailProvider(ThumbnailStore &store, QObject *parent = nullptr);
    ~ThumbnailProvider() override;                     // stops the pool
    void request(const Request &);                     // only when not cached
    QImage cached(const QString &path) const;          // store memory only; null: not there
    void clear();                                      // navigation
signals:
    void ready(const QString &path, int edge, const QImage &image);
};
```

- **Threads:** its own `QThreadPool`, `setMaxThreadCount(2)`, waited
  on in the destructor. Never `FileModel::m_pool` / `m_sizePool`
  (`FileModel.cpp:44-45`).
- **Staleness:** a `quint64 m_generation` per provider, raised by
  `clear()` and by every edge change; a result whose generation is old
  is dropped **before delivery** (the worker's result is discarded and
  nothing reaches the GUI thread, so `cached()` stays null and no
  `ready` fires). Requests are coalesced by key (`QSet` of keys in
  flight).
- **Test seam:** the provider has a `setPaused(bool)` gate, consulted
  by the worker **before it reads or decodes** (a `QWaitCondition` or
  a spin on an atomic, so no result can slip past a closed gate).
  Tests close it, interpose (`request`, `clear`, a listing), then open
  it; AC-007 and AC-008 depend on this and hold on any machine speed.
  It is test-only code in the class, one flag and one wait, not a
  subclass.
- **Visible rows:** the view asks for the rows between
  `rowAt(0)` and `rowAt(viewport()->height())` on listing, scroll
  (vertical scrollbar `valueChanged`), resize and look change.
- **Nothing large is held outside the store.** `cached()` looks in the
  store's memory cache only. A miss goes to the pool, which tries the
  disk file and then decodes — **a disk hit is read and decoded on the
  pool, never on the GUI thread**; the GUI thread receives the image,
  the store inserts it, and the view repaints.
- **Memory cost:** `QImage::sizeInBytes()`, `QCache<QString, QImage>`
  with `setMaxCost(64 * 1024 * 1024)` — the one bound of REQ-THUMB-003.
- **Disk:** `<root>/<sha256>.png`, `QSaveFile`, PNG. **The folder is
  made at the first write, not when the store is made.** The shared
  store is built by the first pane (`PaneWidget.cpp:321-323`), but as
  long as nothing is written, `QStandardPaths::CacheLocation` is not
  even queried; so `--render` and every `MainWindow` test that never
  switches thumbnails on leave the user's cache alone. Tests that do
  switch them on redirect the store first —
  `ThumbnailStore::setSharedRoot(folder)`, the pattern of
  `Settings::storeIn` (`Settings.cpp:6-11`) — which every such test
  fixture does in its constructor.
- **Cap and eviction:** the store keeps the folder's byte total in
  memory. It is read once, by one scan of the folder, the first time a
  total is needed (first insert after `shared()` / `setSharedRoot`, or
  first lookup for `diskBytes()`); from then on it is `+= file size`
  on every insert. Eviction runs **only when the total is above the
  cap** after an insert, and then in one batch: the folder is scanned
  once, sorted by modification time, and files are removed oldest first
  until the total is at or below 90 % of the cap (so that a folder at
  the cap does not rescan after every insert), and the total is set
  from what remains. A failed write sets a flag: the rest of the
  session writes nothing (REQ-004, silent).
- **A corrupt cache file is a miss:** if the file under a key cannot be
  decoded (`QImageReader` on it gives a null image), the file is
  removed, the total is corrected, and the picture is decoded from the
  source.
- **Decode (`render`, worker):** `QImageReader` on a `QFile`;
  `setDecideFormatFromContent(true)`; `setAutoTransform(true)`. Guard
  first: `reader.size()`; **an invalid size (the reader cannot tell
  without decoding, or the file is not an image) is treated as
  undecodable: false** — the generic icon, no second attempt;
  `w * h * 4 > 256 MiB` -> false. Then `setScaledSize(square-fit into
  edge * ratio)` — **the pre-rotation size question is an M0 item** —
  then `read()`; a null image -> false; then square-fit onto a
  transparent `edge * ratio` canvas. SVG (by content: the reader's
  `format()` is `svg`, or the suffix): `QSvgRenderer` rendered into the
  canvas; `defaultSize()` is used for the aspect ratio and ignored for
  the size. An SVG does not get to name an outside resource: files are
  loaded from bytes (`load(QByteArray)`), so relative URLs have no
  base; **whether a `http:` or absolute-path reference inside an SVG
  is followed is an M0 item** (`research.md` §9) — if it is, the SVG
  text is scanned for `href`/`xlink:href` with a scheme or a leading
  slash and the file is treated as undecodable.
- **Detection:** `readableSuffixes()` = `QImageReader::supportedImageFormats()`
  (cached once; `svg` added), lower-case, case-insensitive compare of
  `FileEntry::suffix` (already lower-case, `FileModel.h:19`).
  `render()` decides from the bytes anyway, so a wrong suffix gives no
  picture and a right content with a wrong suffix is not detected (by
  decision: the list cannot read every file's bytes).
- **Which plugin comes from which Qt package is not a fact here.** From
  memory and unverified: the WebP plugin ships with `qtbase`, the TIFF
  plugin with `qtimageformats`, the SVG image format plugin with
  `qtsvg`. The app itself does not need the SVG *plugin* (it renders
  SVG through `QSvgRenderer`, the library), but the bundle check of M6
  lists it too. M0 item 8 and M6 establish the truth from the CI
  install log and the bundle; nothing in the code depends on it.

## §F Decision 4: `ImageViewerWindow` (src/viewer)

```cpp
class ImageViewerWindow : public QWidget {
    Q_OBJECT
public:
    static ImageViewerWindow *open(const QString &path, const QStringList &siblings, QWidget *parent);
    QString filePath() const;  qreal zoom() const;  bool isFit() const;
    int index() const;         // position among `siblings`
    QLabel *status() const;    // path, pixel size, zoom
};
```

- Modelled on `ViewerWindow`: `QWidget(parent, Qt::Window)`,
  `WA_DeleteOnClose`, `resize(760, 560)`, modeless, one window per
  call, parent `MainWindow`, `Esc` closes
  (`ViewerWindow.cpp:62-69`, `:205-212`).
- **Keys** (chosen here, see the table): `N` / `PgDn` next, `P` /
  `PgUp` previous — `N` and `P` are Total Commander's Lister keys for
  the next and the previous file (TotalcmdWiki, Lister). `+` / `=` zoom
  in, `-` zoom out, `0` 100 %, `Enter` fit, `Ctrl+wheel` zoom, arrows
  pan when zoomed, `Esc` close.

  | Key | In the image viewer | Why |
  |---|---|---|
  | `N`, `PgDn` | next image | TC Lister's `n`; PgDn as the paging key |
  | `P`, `PgUp` | previous image | TC Lister's `p` |
  | `+`, `=`, `-` | zoom in / out | the common viewer convention |
  | `0` | 100 % | as in browsers |
  | `Enter` | fit to window | "open as it opened" |
  | arrows, mouse drag | pan | only while larger than the window |
  | `Ctrl+wheel` | zoom | the app's wheel-with-Ctrl habit |
  | `Esc` | close | as every window of the app |

  `Left`/`Right` are **not** next/previous: they pan when zoomed, and
  two meanings for one key would depend on the zoom.
- **Load, with the input bounded (the file is untrusted).** Nothing of
  the file is read on the GUI thread:
  1. `QFileInfo`: a file larger than **256 MiB** is refused without
     reading (REQ-020). Else up to 256 MiB are read, on a thread of the
     global pool (`QtConcurrent::run`).
  2. On that thread, a `QImageReader` on the `QByteArray`:
     `setDecideFormatFromContent(true)`, `setAutoTransform(true)`;
     `supportsAnimation()` and `imageCount()` are read here. An
     invalid `size()`, or `w * h * 4 > 256 MiB`, refuses the picture
     (the guard of the thumbnail engine).
  3. A still picture is **decoded on that thread** (`read()` with
     `setAutoTransform`); the `QImage` is handed to the GUI thread by a
     `QFutureWatcher<struct Loaded>` that is **a child of the window**,
     so a window closed mid-load takes the watcher with it and the
     result is dropped. A generation counter drops the load of a
     picture that was left before it arrived.
  4. An animated picture (GIF, animated WebP) cannot be decoded off
     the GUI thread: a `QMovie` is made there, on a `QBuffer` over the
     bytes. It is bounded by the size check of step 2 (each frame at
     most 256 MiB decoded), and `QMovie::CacheMode` stays `CacheNone`.
     `frameChanged` -> `setPixmap(currentPixmap().scaled(...))`.
     **On a change of file the old `QMovie` is stopped and deleted**
     (`deleteLater`) before the new one is made, so no two movies tick
     at once.
  5. **Fallback:** a refused or undecodable picture shows the message
     "This picture could not be shown." (`tr`) and a button "Open it
     with its application" — the wording and the action of
     `ViewerWindow`'s non-text placeholder (`ViewerWindow.cpp:103-118`)
     — and the window goes on working: `Esc`, next and previous.
- **Zoom:** `fit` (default), steps of 1.25 between 0.02 and 32, `100 %`
  = one image pixel per logical pixel divided by the device pixel
  ratio; `SmoothTransformation`. Pan: `QScrollArea` with a `QLabel`;
  mouse drag moves the bars. Colours from `QGuiApplication::palette()`
  and `Theme::accent()`.
- **Siblings and their order.** From a pane: the pane's paths in the
  order the pane lists them, filtered by `Thumbnails::isImagePath`
  (`MainWindow::showViewer` gets them from `pane()->files()`). The
  command line (`Kind::View` / `Kind::Edit`, `MainWindow.cpp:666-671`)
  passes any typed path, not a row: then the viewer lists the file's
  folder itself — `QDir(name, no dot entries)`, sorted by name —
  filtered the same way. Either way `open(path, siblings, parent)`
  receives a list; an empty or one-element list leaves next and
  previous with nothing to do (REQ-018, the end stays).
- **Failure:** the window opens with the status line and the fallback
  of the load step above; the next/previous keys go on to the next
  file.

## §G Decision 5: the `F3`/`F4` branch and the wheel

- `MainWindow::showViewer(path, edit)` (`:758-765`):
  `Thumbnails::isImagePath(path) && info.isFile()` ->
  `ImageViewerWindow::open(path, siblings, this)`; else as today. F4
  on an image is the same window (nothing to edit). The siblings come
  from the active pane when `path` is one of its rows, else from the
  folder on disk (§F). The signature `showViewer(const QString &, bool)`
  stays (`MainWindow.h:112`); the callers at `:666-670` do not change.
- **Wheel** (`MainWindow.cpp:835-845`): before `zoomText`, the filter
  asks the widget under the pointer for a `FileView` ancestor
  (`qobject_cast` upward); if that view is in `Look::Tiles`, it calls
  `view->resizeTiles(delta)` and returns true. **This filter consumes
  the event** (`return true`), so `PaneWidget::eventFilter`
  (`PaneWidget.cpp:617-624`) never sees a Ctrl+wheel and does not make
  the pane active, as it does for a plain wheel. Therefore
  `FileView::resizeTiles` emits the existing `FileView::activated`
  signal (`FileView.h:87`), which `PaneWidget.cpp:385-388` already
  turns into `setActive(true)`. The tile zoom activates its pane by
  itself; the text zoom keeps today's behaviour (unchanged, not this
  SPEC's).
- **Wheel step:** the edge changes with the **accumulated** angle:
  `m_wheelAngle += angleDelta().y()`; while `|m_wheelAngle| >= 120`,
  one step of 16 px is taken and 120 subtracted (a trackpad sends many
  small deltas, a wheel one of 120). The edge is clamped 48..256 and
  the remainder beyond the clamp is dropped. Details mode is
  unchanged, so `tests/mainwindow.cpp:401-402` keeps passing.
- `Settings::thumbnailEdge()` / `setThumbnailEdge(int)` — key
  `files/thumbnailEdge` (clamped 48..256 on read, default 128). Read
  by `FileView` when it enters Tiles; written on each wheel step.
- **Icons.** `make()` always sets an icon (`MainWindow.cpp:171`) and
  no icon in `resources/icons/` is a picture or a grid. Two new Lucide
  icons are added, under the existing `LICENSE.lucide`:
  `resources/icons/image.svg` for `a.thumbnails` and
  `resources/icons/layout-grid.svg` for `a.tiles`, both listed in
  `resources/resources.qrc` in the same way as their neighbours.
- The switch: `a.thumbnails` (checkable, no shortcut) made beside
  `a.folderSizes` (`MainWindow.cpp:304-306`), row entry
  `{a.thumbnails, &PaneWidget::showsThumbnails}` beside `:454`,
  `setChecked` in `refreshActions()` beside `:752`. `Ctrl+1`:
  `a.tiles` via `make(…, {key("Ctrl+1")}, [pane] { pane()->toggleTiles(); })`,
  enabled only while thumbnails are on (`refreshActions`): `Ctrl+1`
  is inert while the switch is off (the owner's decision, §B).
  `setShowsThumbnails(false)` calls `setShowsTiles(false)` first.
  `PaneWidget`: `bool m_thumbnails = false`, `showsThumbnails()`,
  `setShowsThumbnails(bool)`, `showsTiles()`, `setShowsTiles(bool)`,
  `toggleTiles()` — per session like `m_folderSizes` (`PaneWidget.h:250`).
- `closeEvent` (`:898-911`): a second loop over
  `findChildren<ImageViewerWindow *>()`, each `close()` (no question:
  nothing to save).
- **`--render … --tiles`** (`src/main.cpp:43-59` parses, `:18-38`
  draws): a new flag. With it, after the window is shown and the
  listings have arrived, both panes get `setShowsThumbnails(true)` and
  `setShowsTiles(true)`, and the wait loop of `renderTo` runs until the
  providers report nothing in flight or 5 s have passed, before
  `grab()`. That is how the look-check pictures of M5 are made;
  `main.cpp` is not in `app_core` and is listed in §H.

## §H File-by-file plan (file:line before the edit)

| Site | Today | After |
|---|---|---|
| `src/ops/Thumbnails.h`, `.cpp` (new) | — | §E |
| `src/panels/GridProxyModel.h`, `.cpp` (new) | — | §C |
| `src/viewer/ImageViewerWindow.h`, `.cpp` (new) | — | §F |
| `src/panels/FileView.h:70-71` | `paintEvent`, `resizeEvent` | `enum class Look`, `setLook`, `look`, `setThumbnailProvider`, `resizeTiles(int angleDelta)`, `tileEdge()`, `showsPreviews()`, `setCurrentPath`, `setMarkedPaths`, `scrollToPath`; signals `cursorChanged()`, `selectionChanged()`; private `fileIndexOfRow`, `viewIndexOfFile`, `entryOf`, `bindSelectionModel`, `requestVisibleThumbnails`, `onThumbnailReady`, `TileDelegate` forward |
| `FileView.h:144` | `rowRect` | beside it the helpers above |
| `FileView.cpp:82-127` | `paint()` | thumbnail in place of the icon (Details, 32 px); `TileDelegate::paint` in Tiles |
| `FileView.cpp:129-134` | `sizeHint` | Details with previews on: height `max(today, 40)`; Tiles: edge + name height + padding |
| `FileView.cpp:188-209` | `setFileModel` | keeps `m_model`; `setSortingEnabled` for Details only; `bindSelectionModel()`; `setLook(Look::Details)` at the end |
| `FileView.cpp:257-266`, `:303-319` | `rowRect`, `updateColumns` | Tiles branches (§D) |
| `FileView.cpp:512-528` | arrows, PgUp/PgDn, End | through `columns()` in Tiles |
| `FileView.cpp:211-236`, `:715`, `:745-752`, `:762-809`, `:820-837`, `:839-875` | `m_model->entry(index)`, `m_model->index(row, …)`, `siblingAtColumn(ColumnCount - 1)` | through `entryOf` / `fileIndexOfRow` / the view's own column count; sweep and rubber band by rectangles of tiles |
| `src/panels/FileProxyModel.{h,cpp}` | `entry(const QModelIndex &)` maps to source | unchanged unless M0 needs a `fileRow` accessor; if so, additive |
| `src/panels/PaneWidget.h:88`, `:127`, `:250` | folder sizes pattern | `showsThumbnails`, `showsTiles`, `setShowsThumbnails`, `setShowsTiles`, `toggleTiles`, `m_thumbnails`, `m_tiles`, `m_thumbnailsProvider` |
| `PaneWidget.cpp:321-323` | view made | provider made (`ThumbnailStore::shared()`), `m_view->setThumbnailProvider(...)` |
| `PaneWidget.cpp:389-392` | status connected to `m_view->selectionModel()` | connected to `FileView::selectionChanged` / `cursorChanged` |
| `PaneWidget.cpp:872`, `:893-950` | remember / restore with proxy indexes | through `setCurrentPath`, `setMarkedPaths`, `scrollToPath`, `currentPath()` |
| `PaneWidget.cpp:208-215`, `:362-375` | listing / open | after `listingFinished`: request visible thumbnails; `openRequested` unchanged (`Shell::open`) |
| `PaneWidget.cpp:1111-1115`, `:1161-1168` | folder sizes setters | the thumbnails / tiles setters beside them |
| `src/app/MainWindow.cpp:186-187`, `:758-765` | `showViewer` | the image branch (§G) |
| `MainWindow.cpp:304-306`, `:454`, `:752` | `a.folderSizes` | `a.thumbnails` (icon `image`), `a.tiles` (icon `layout-grid`, `Ctrl+1`) |
| `MainWindow.cpp:835-845` | wheel | Tiles first (§G), `resizeTiles` emits `activated` |
| `MainWindow.cpp:898-911` | `closeEvent` | close `ImageViewerWindow` children too |
| `MainWindow.h:50`, `:112` | `folderSizes`, `showViewer` | `thumbnails`, `tiles`; `showViewer` keeps its signature |
| `src/app/Settings.h:38-39` | `textScale` pair | `thumbnailEdge` / `setThumbnailEdge` |
| `src/app/Settings.cpp` | — | key `files/thumbnailEdge` |
| `src/main.cpp:43-59`, `:18-38` | `--render` flags, `renderTo` | `--tiles` flag; the wait for in-flight thumbnails (§G) |
| `resources/resources.qrc`, `resources/icons/image.svg`, `layout-grid.svg` (new) | — | two Lucide icons, listed in the qrc |
| `CMakeLists.txt:17` | `find_package` | unchanged (Gui through Widgets, Svg linked) |
| `CMakeLists.txt:58-59` | viewer sources | the four new pairs inserted before, each in the same style |
| `CMakeLists.txt:143-144` | `APP_TESTS` | `thumbnails imageviewer` appended -> 19 |
| `.github/workflows/ci.yml:51`, `:293` | `archives: 'qtbase qtsvg'` | `modules: 'qtimageformats'` added — the form is confirmed by M0 item 8 (the CI install log) before the edit |
| `ci.yml:91`, `:380` | deployers | a step that lists `imageformats` of the bundle and fails when the WebP, the TIFF and the SVG plugins are not all there |
| `README.md:93`, `:115`, `:181`, `:190`, `:62-67`, `:256` | F3/F4, wheel, keys, panes, tests | sync phase |
| `tests/thumbnails.cpp`, `tests/imageviewer.cpp` (new); `tests/fileview.cpp`, `tests/panewidget.cpp`, `tests/mainwindow.cpp` | — | §I |

## §I Milestones (RED -> GREEN)

Rules for every milestone: write the test first, build, record the
failure (`progress.md` §E.2), then the code. A compile error is accepted
as the first RED for a new API. Each milestone ends with the full suite
green.

**Test totals before this SPEC** (slots between `private slots:` and
the next access clause, read from the source, not run): `fileview` 16,
`panewidget` 40, `mainwindow` **36** (38 slots, of which `initTestCase`
and `init` at `tests/mainwindow.cpp:159-160` are fixtures). The
figures below count test slots. Where a program has `initTestCase`,
Qt's `Totals:` line shows one more than the figure (`test_mainwindow`:
37 before this SPEC).

### M0 — The grid on the real `FileView` (no requirement of its own; it carries AC-015)

Not a throw-away program: a test in `tests/fileview.cpp`, written
RED and turned GREEN by the smallest grid proxy and `Look` switch,
before M5 builds the look on it.

1. RED: three slots. `everythingWorksInTheTileView` — the bodies of
   the 16 existing slots become private `check_<name>(Look)` functions;
   each slot keeps its name and calls its check with `Details`, and
   the new slot calls all sixteen with `Tiles` (AC-015).
   `navigationRestoresInTheTileView` — in Tiles: cursor on `k.png`,
   `a.png` and `c.png` marked; `navigateTo` elsewhere and back; then
   `refresh()`: the same cursor and marks each time.
   `liveFilterWorksInTheTileView` — in Tiles: `setFilterText("p")`
   over twelve files, three match: the grid shows exactly three tiles
   in list order, the quick search finds only among them, clearing
   the filter shows all twelve with the cursor on the same file.
2. GREEN: `GridProxyModel` (§C) and `setLook` (§D), including every
   fix of the table in §D. One by one: a place that cannot be made
   right is recorded, and the fallback of §C replaces the proxy.
3. Measured and recorded: one cursor move at 1180 x 660 with 256 px
   tiles (bound 16 ms, §D); the answers of `research.md` §10 items
   3-5 and 8 are looked up here too (small throw-away checks are
   still fine for the Qt questions, outside the repository).
4. Expected after GREEN: `test_fileview` `19 passed`.

### M1 — Engine: detection, store (REQ-001..005; AC-001..006)

1. `git status --porcelain` recorded; `shasum -a 256` of every file
   under `.moai/specs/SPEC-PATH-001/` and `.moai/specs/SPEC-VIEW-001/`
   saved outside the repository as `other-specs.sha256`.
2. RED: `tests/thumbnails.cpp` with a `Fixture` (`QTemporaryDir`,
   a `ThumbnailStore(root + "/cache")` with a small cap per test), the
   six slots; the program registered in `CMakeLists.txt`. Build fails.
3. GREEN: `Thumbnails.{h,cpp}` — `isImagePath`, `readableSuffixes`,
   `keyFor`, `render`, `ThumbnailStore` (memory, lazy disk folder,
   `readDisk` for the pool, the in-memory total and batch eviction, a
   corrupt file as a miss). Test images are written by the test with
   `QImage::save` (PNG) and a small GIF built from frames; the
   JPEG-with-orientation fixture is a few bytes of a JPEG with an APP1
   segment, written by the test (`QImage` cannot write EXIF) — if that
   proves brittle, the orientation case is marked `QSKIP` with the
   reason recorded and verified by hand.
4. Expected `Totals: 6 passed`.

### M2 — Engine: provider and decoding (REQ-006..008; AC-007..009)

RED then GREEN: `ThumbnailProvider` (own pool, generation, in-flight
set, disk hits read on the pool, `ready` on the GUI thread through a
`QFutureWatcher`); the decode of §E. AC-008 uses a `FileModel`
(`tests/helpers.h` `waitListed`) on a folder of 300 files while the
provider's own pool is busy with 50 pictures: the listing arrives
(`QTRY_VERIFY_WITH_TIMEOUT` 10 s) while at least one thumbnail is
still pending. Expected `Totals: 9 passed`.

### M3 — Image viewer (REQ-016..021; AC-017..021)

RED: `tests/imageviewer.cpp` (`Fixture` with `QTemporaryDir`, pictures
written by the test; stack construction `ImageViewerWindow w(path,
siblings, nullptr)` and heap with `QPointer` + `qWaitForWindowExposed`,
the `tests/viewer.cpp` pattern), five slots; `test_mainwindow` two
slots (`f3OpensAnImageInTheViewerEnterStillTheApp`,
`theViewerClosesWithTheWindow`). GREEN: `ImageViewerWindow.{h,cpp}`
with the bounded load and the fallback button, the
`MainWindow::showViewer` branch with siblings (pane, or the folder on
disk for a typed path), `closeEvent`. Expected: `test_imageviewer` `5
passed`, `test_mainwindow` `38 passed`.

### M4 — List previews and the switch (REQ-009..011; AC-010..012)

RED: `test_fileview` two slots (`Fixture` + a provider on a store the
test warmed beforehand, or a fake provider the test drives);
  `test_panewidget` one slot (`everyPaneStartsWithoutThumbnails`: both
  panes off, button unchecked, turning the left one on shows previews
  there and only there, `Ctrl+1` inert on the right one; turning it
  off while it shows tiles returns it to the list with cursor and
  marks); `test_mainwindow` one slot (the button's checked state
  follows the active pane; the real user cache folder is not created
  by a window that never switches on — asserted with
  `setSharedRoot` pointing at the temp folder and that folder empty).
GREEN: the `FileDelegate` change (32 px, row height 40 while on), the
provider wiring in `PaneWidget`, the switch (`a.thumbnails`, icon
`image`), `setShowsThumbnails(false)` -> `setShowsTiles(false)`.
Expected: `test_fileview` `21 passed`, `test_panewidget` `41 passed`,
`test_mainwindow` `39 passed`.

### M5 — Tile view (REQ-012..015; AC-013, AC-014, AC-016)

RED: `test_fileview` two slots (`tilesAreAGridOfPicturesWithNames`,
`ctrlWheelSizesTheTiles` including the remembered edge and the
inactive-pane case); `test_panewidget` one slot
(`ctrl1SwapsListAndTilesAndKeepsTheCursor`); `test_mainwindow` one
slot (`theTileEdgeIsRemembered`, a `Settings::storeIn` round trip as
`theTextSizeStepsAndIsRemembered` does). GREEN on top of M0:
`TileDelegate`, the pictures in tiles, the wheel rule with the
accumulated angle, `Settings`, `Ctrl+1` (`a.tiles`, icon
`layout-grid`), the `--tiles` render flag. Expected: `test_fileview`
`23 passed`, `test_panewidget` `42 passed`, `test_mainwindow` `40
passed`. `--render <png> --tiles` pictures of a folder of images,
light and dark, at 48, 128 and 256 px, are attached to the evidence (a
look, not a criterion).

### M6 — CI and delivery (REQ-022; AC-022)

1. Local, run-phase evidence: `macdeployqt` on a **copy** of
   `build/bin/rust-commander.app` (never the bundle in `build/`), then
   `ls <copy>/Contents/PlugIns/imageformats`. The listing must hold a
   WebP, a TIFF and a SVG plugin; it is pasted into `progress.md`.
   If the local Qt install lacks `qtimageformats`, that is recorded as
   the finding and the CI listing is the evidence instead.
2. `ci.yml`, after the M0 answer on the `modules` + `archives` form:
   `modules: 'qtimageformats'`; a listing step after each deployer
   that fails when one of the three plugins is missing.
3. The Windows half is a **pre-merge gate**: the PR of Route B is not
   merged before the Windows job is green with that listing in its
   log. The macOS job's listing is additional evidence.

### M7 — Build and verification

1. `cmake --build build` — exit 0.
2. `QT_QPA_PLATFORM=offscreen ./build/bin/test_thumbnails` … each new
   and changed program with its total.
3. `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure
   --timeout 120` — `0 tests failed out of 19`.
4. `shasum -a 256 -c other-specs.sha256` — passes for every file of
   the two other SPEC directories.
5. `git diff --name-only -- src tests CMakeLists.txt .github README.md
   resources` — the files of §J.
6. `git diff -- src/panels/FileModel.cpp src/panels/FileModel.h
   src/viewer/ViewerWindow.cpp | grep '^-[^-]'` — nothing (not
   touched).
7. Evidence in `progress.md` §E.2 and the §E.3 signal.

## §J Files to modify

- `[ADD] src/ops/Thumbnails.h`, `src/ops/Thumbnails.cpp`
- `[ADD] src/panels/GridProxyModel.h`, `src/panels/GridProxyModel.cpp`
- `[ADD] src/viewer/ImageViewerWindow.h`, `src/viewer/ImageViewerWindow.cpp`
- `[ADD] tests/thumbnails.cpp`, `tests/imageviewer.cpp`
- `[ADD] resources/icons/image.svg`, `resources/icons/layout-grid.svg`
- `[MODIFY] src/panels/FileView.h`, `FileView.cpp`
- `[MODIFY] src/panels/PaneWidget.h`, `PaneWidget.cpp`
- `[MODIFY] src/panels/FileProxyModel.{h,cpp}` (only if M0 asks; additive)
- `[MODIFY] src/app/MainWindow.h`, `MainWindow.cpp`, `Settings.h`, `Settings.cpp`
- `[MODIFY] src/main.cpp` (`--tiles`), `resources/resources.qrc`
- `[MODIFY] CMakeLists.txt` (additive), `.github/workflows/ci.yml`
- `[MODIFY] tests/fileview.cpp` (+7: three in M0, two in M4, two in
  M5), `tests/panewidget.cpp` (+2), `tests/mainwindow.cpp` (+4)
- Sync phase: `README.md`, `.moai/project/{product,structure,tech}.md`
  ("17" -> "19")
- Not modified: `FileModel.{h,cpp}`, `ViewerWindow.{h,cpp}`, `Theme`,
  `Icons`, `Shell`, the other test programs.

## §K Risks and their handling

- **R-1 The grid proxy breaks the list's custom logic.** `rowRect()`,
  `visibleRows()`, `updateColumns()`, the drag picture, `sweepTo`,
  `selectRubberRows`, `toggleCurrent`, the quick search, the drop
  highlight and the selection-model connections assume the details
  layout (`research.md` §1). Handled by M0 — a real `FileView` test
  that switches to Tiles and runs the sixteen existing behaviours plus
  navigation-and-restore and live filter — and by the table of fixes in
  §D. The fallback is §C's second view.
- **R-2 Thumbnails re-sort the list.** Avoided by design: no
  `dataChanged` at all (§D). AC-011 asserts the cursor and the marks.
- **R-3 A huge picture exhausts memory.** The 256 MiB guard before
  `read()`; AC-009 checks a picture above the limit (a `size()` stub
  through a crafted header, or a `QImage` of 9000 x 8000 — M0 decides
  which is affordable in 60 s).
- **R-4 The thumbnail pool starves the listing.** Own pool; AC-008.
- **R-5 The disk cache grows without bound or is unwritable.** The cap
  with batch eviction (AC-006, cap set small in the test); the
  write-failure flag (AC-004, unwritable case). On Windows a folder
  cannot be made read-only for the test, so that case uses a root
  whose parent is a **regular file** (`<tmp>/afile/thumbnails`):
  `mkpath` fails on every platform, no permission trick needed.
- **R-6 Ctrl+wheel conflicts.** One filter decides (`MainWindow.cpp:835`):
  Tiles -> tiles, else text. AC-016 sends the wheel in both modes.
- **R-7 `Ctrl+1` on macOS.** `Ctrl` is Command there (README:124);
  `Cmd+1` is free in this app. Not verifiable offscreen; a look on
  macOS belongs to the review.
- **R-8 CI plugin set differs from the local one.** WEBP/TIFF may be
  missing in the CI Qt before M6; AC-009's WEBP/TIFF cases use
  `QImageReader::supportedImageFormats()` and skip with a reason when
  the plugin is absent, so the test is honest on both.
- **R-9 60 s CTest timeout for the disk cases.** The caps in tests are
  small (a few MiB); if Windows runners are slow, the eviction test is
  shrunk, never the timeout.
- **R-12 Permissions in tests.** Removing read permission from a file
  does not make it unreadable on Windows. AC-002b is `QSKIP`ped there
  with the reason recorded; R-5's case needs no permission change.
- **R-13 The viewer's input is untrusted.** Whole-file read capped at
  256 MiB, decode guarded and off the GUI thread (§F); AC-021 checks a
  refused picture and the fallback button.
- **R-14 Dead connections after `setModel`.** `PaneWidget.cpp:389-392`
  and `FileView.cpp:195-196` would silently stop updating the status
  line and the cursor. AC-014 and `navigationRestoresInTheTileView`
  read the status text after a switch.
- **R-10 Line numbers shift** after M3 (`MainWindow.cpp`) and M4
  (`FileView.cpp`, `PaneWidget.cpp`); re-read before each edit.
- **R-11 Theme and text scale.** Policy (matching REQ-THUMB-012 and
  AC-013): the cell grows, the picture square does not. The picture
  square is always the chosen edge; the name area is
  `fontMetrics.height() * 2 + 8` at any scale, and the cell height is
  `edge + name area + padding` — at text scale 3.0 and edge 48 the
  name area is taller than the picture, and that is the accepted
  result. AC-013 measures at scale 1.0 and 2.0; AC-013a at a 160 px
  pane.

## §L MX tag plan

Depth: full (new public APIs, threads, existing code with high fan-in).

- `@MX:ANCHOR` above `FileView::setLook` — the one place the model and
  the delegate change; both looks are defined by it.
- `@MX:WARN` above `FileView::entryOf` / `fileIndex`: every index that
  comes from the view must pass here; `m_model->entry(viewIndex)` is
  wrong in Tiles.
- `@MX:WARN` above `ThumbnailProvider::request`: own pool only; never
  `FileModel`'s; a `dataChanged` for a thumbnail re-sorts the proxy
  (the reason is `FileModel.cpp:264-265`).
- `@MX:WARN` above `ThumbnailStore::insert`: `QCache` is not
  thread-safe; GUI thread only; the write-failure flag stops further
  writes for the session.
- `@MX:NOTE` above `Thumbnails::render`: the 256 MiB figure and why
  (`size()` is before decoding; formats other than JPEG decode whole).
- `@MX:NOTE` above `readableSuffixes`: the list is what the process's
  plugins report; HEIC is not promised.
- `@MX:WARN` above `MainWindow::eventFilter`'s wheel branch: Tiles
  before text; `tests/mainwindow.cpp:401` depends on the order.
- `@MX:WARN` above `FileView::bindSelectionModel`: `setModel` installs
  a new selection model; every connection to it must be made here and
  nowhere else, or the cursor repaint and the status line stop.
- `@MX:WARN` above `FileView::resizeTiles`: the application wheel
  filter consumes the event, so this function activates the pane
  itself through `activated`.
- `@MX:NOTE` above `ThumbnailStore::insert`: the folder is made at the
  first write on purpose; a window that never shows thumbnails must
  not touch the user's cache.
- `@MX:WARN` above `ImageViewerWindow`'s load: the file is untrusted;
  the 256 MiB checks come before any decode; the watcher is a child of
  the window; the old `QMovie` is stopped on a change of file.
- `@MX:TODO` at `GridProxyModel::setColumnCount`: re-layout while a
  drag hovers (M0 may show a flicker).

## §M Exclusions ("What NOT to build")

- HEIC/RAW, video, PDF previews, editing, metadata, a cache setting,
  a slideshow, full screen, a side-panel preview (`spec.md` §G).
- A second pane view class (unless M0 forces the §C fallback, which is
  then recorded as a deviation); a per-pane tile edge; a thumbnail in
  the model's icon caches.
- Anti-patterns: `dataChanged()` with an empty role list for a
  thumbnail; decoding on the GUI thread; `QPixmap` on a worker; an
  unbounded `QHash` as the memory cache; a hard-coded suffix list as
  the only detection; `QSettings` for the cache location.
