# SPEC-FLAT-001 — Implementation Plan

Tier **L** by this plan's estimate (the roadmap's M is superseded;
§Q). Route **B** (PR route; late-branch, nothing created at plan
time). Development mode `tdd` (`quality.yaml`
`constitution.development_mode`), RED -> GREEN -> REFACTOR, test by
test. Line numbers are those of `main` at `46cf3fd` read on
2026-12-05, **before SPEC-THUMB-001 merges** — see §0; every cited
line was re-read in the source in this session (the exceptions are
marked). The research this plan rests on is `research.md`; the test
totals of §I were **measured by running** the existing binaries
offscreen, not counted from source alone.

## §0 Precondition: which `main`, and the order of the siblings

The tree this plan read carries no implementation of SPEC-COLS-001 or
SPEC-TABS-001 although the roadmap says they merged
(`research.md` §0); what certainly exists is SPEC-THUMB-001's run on
`WT-thumb-images` (unmerged). This SPEC's run starts only after
THUMB-001 has merged (its `depends_on` says so and the run gate holds
on it), and re-reads every citation of §H on the `main` it finds —
including, where they exist, the THUMB/COLS versions of the sites:

- `FileView`'s four compile-time column-count sites (`:262-263`,
  `:749`, `:778`, `:803`): THUMB's plan already converts them to the
  view's own column count, and COLS-001 plans the header's visually
  last section for `rowRect`. Where they are converted, §F's
  conversions are already done; where not, this SPEC does them.
- `updateColumns` (`:303-319`) and `setFileModel` (`:198-208`): COLS-001
  reworks both (chosen columns, hide-extensions). The Location column
  composes: appended after whatever columns exist, give-way first in
  whatever chain stands, default-hidden in a folder's list.
- `FileModel.h`'s `Column` enum (`:42-48`): COLS appends Created and
  Extension before `ColumnCount`; this SPEC appends `LocationColumn`
  last, the same way — a one-line textual conflict, both appends
  keep every earlier index stable.

If COLS-001 has NOT merged when this run starts, nothing in this plan
depends on it: the enum grows by one, the chain grows by one branch.
`depends_on` names it because the files overlap, not because the code
waits on it.

## §A Context

See `spec.md` §A-§B and `research.md`. The feature is one new model
pair-less class (`FlatModel`, a `FileModel` subclass), the walk it
reuses (`FileSearch`) gaining a bundle skip, a per-pane flat state in
`PaneWidget`, two actions in `MainWindow`, one stored value in
`Settings`, a fifth column's worth of view conversions, two Lucide
icons, one new test program, and additions to four existing ones.
`src/ops` and `src/viewer` are not touched.

## §B Decision 1 (the one that matters): how a pane shows a list that is not a folder

**The results list is a different source model under the pane's
EXISTING `FileProxyModel`; the pane swaps the source
(`m_proxy->setSourceModel`) and nothing above the proxy changes — not
the view, not the proxy's filter and sort, not one line of the pane's
operation code.** The flat model is a `FileModel` subclass, so the
proxy's one seam stays shut:

- `FileProxyModel` reaches its source only through
  `qobject_cast<FileModel *>(sourceModel())`
  (`FileProxyModel.cpp:19-22`); a `FileModel` subclass keeps
  `entry()`, `folder()`, `isLoading()`, `error()`, `indexForPath()`,
  the filter (`:89-105`) and the sort (`:107-148`) working, unchanged.
- Every pane operation reads **paths** from the view through the
  proxy (`selectedPaths`/`cursorPath`, `PaneWidget.cpp:414-422` →
  `FileView.cpp:211-236`) and hands them to path-taking workers
  (`deleteSelected` `:1140-1165`, `copyTo`/`moveTo` `:1253-1269`,
  `paste` `:1385-1458`, `transfer` `MainWindow.cpp:789-805`). With the
  flat model reporting the folder shown as its `listedPath()`, the one
  gate — `showsTheFoldersRows()`, `listedPath() == directory()`
  (`PaneWidget.cpp:409-412`) — stays true, and **select, mark, copy,
  move, trash, drag, the context menu, quick search and the live
  filter work on results with zero operation edits** (REQ-FLAT-007,
  REQ-FLAT-008).
- The view's model pointer never changes: `setFileModel` is not called
  again, the selection model is never swapped, and the
  dead-connection hazard THUMB-001 built `bindSelectionModel()` for
  (`FileView.cpp:195-196`, `PaneWidget.cpp:391-394`, its plan §D) is
  not even approached. THUMB's grid proxy and path-based restore hang
  off `m_proxy` and are source-agnostic — the tile look over a flat
  list works by construction, and THUMB's decisions are not broken.

**The alternative that came closest** — a second model+proxy pair per
pane, the view re-pointed with `setFileModel(flatProxy)` (a mode of
the pane at the view level): it re-runs `setFileModel`'s header,
widths and sorting (`FileView.cpp:198-208`), swaps the selection
model (the exact hazard above, now per mode switch instead of per
look switch), doubles the model state per pane, and forces a mode
branch into every pane method that says "the folder". It loses
because its only advantage — the folder pair stays untouched — the
chosen design has too: the folder's `FileModel` keeps its rows and is
swapped back intact (a return to the folder costs nothing).

**Rejected outright** — injecting result rows into the folder's
`FileModel`/`FileProxyModel`: it makes results lie about being folder
content, and breaks the model's own invariants (`listedPath`
`FileModel.h:61-64`, `rowOf`, `restoreSelection`'s folder key
`PaneWidget.cpp:950-960`, `pasteTarget`'s folder reading
`:1366-1376`, the watcher contract).

**What M0 must prove before the rest is trusted** (`research.md` §10):

1. A source swap under the real pane's proxy leaves the pane working
   (status, gate, filter, and the folder pair swapped back intact) —
   a `tests/panewidget.cpp` slot; written RED against the flat
   contract, expected possibly green as a pinning test (the finding
   is recorded either way).
2. Rows inserted into a **sorted** proxy with
   `setDynamicSortFilter(false)` land at their sorted positions —
   Qt fact, unverified (`research.md` §9). This decides §E's
   biggest-first mechanism; the fallback is designed and costs one
   pane call.
3. The five-column source under the real view marks and outlines
   whole rows — a `tests/fileview.cpp` slot with a local stub model,
   RED (the compile-time count is real today, `FileView.cpp:262-263`,
   `:749`, `:778`, `:803`), GREEN by §F's conversion.

**What the four dependent SPECs reuse** (named, not designed):
BASKET-001, SEARCH-001, ARCH-002, SFTP-001 implement what the pane now
speaks: *a pane source is a `FileModel`-shaped table over `FileEntry`
records — same columns and roles (`FileModel.h:42-55`), same services
(`entry`, `rowOf`, `path`/`listedPath`, `isLoading`, `error`, the
`listingStarted`/`Finished`/`Failed` signals), the query entered by
overriding `load()`* — FlatModel is the first non-folder proof; *plus
the pane seam*: the enter/exit funnel of §D and the path-driven
operation surface. The contract's open end — a row that is not a disk
path (an archive entry, a remote file) needs a "resolve this row"
story the operations can call — is deliberately not answered here;
when ARCH-002 or SFTP-001 needs it, the honest shape is lifting the
five services into a small protocol the proxy queries instead of the
`qobject_cast` (the interface variant of this decision, same seam,
same consumers). Nothing else in this plan changes for them.

## §C Decision 2: `FlatModel` — the walk, in batches, capped, stoppable

```cpp
// The files of a folder and of everything under it, as one list.
// A FileModel whose listing is a walk, not one folder: the records are
// the same, the columns and roles are the same, and an extra column
// says where each file is.
class FlatModel : public FileModel {
    Q_OBJECT
public:
    explicit FlatModel(QObject *parent = nullptr);
    ~FlatModel() override;                 // stops a walk that runs
    // The smallest size a Find-big-files listing keeps; -1: no floor
    // (the flat view). Survives a reload().
    void setMinSize(qint64 bytes);
    qint64 minSize() const;
    bool isCapped() const;                 // ended at the cap
    void stop();                           // the walk ends at its next look
    QVariant data(const QModelIndex &, int role) const override;
    QVariant headerData(int, Qt::Orientation, int) const override;
protected:
    void load(const QString &path) override;   // the walk itself
private:
    void takePending();                    // the batch pulse, GUI thread
    QThreadPool m_walkPool;                // one thread: one walk per pane
    QTimer m_take;                         // kBatchEvery, as SearchWindow
    struct Shared { QMutex mutex; QList<FileEntry> pending;
                    FileSearch::Progress progress; };
    std::shared_ptr<Shared> m_shared;
    std::shared_ptr<std::atomic<bool>> m_walkCancel;
    std::optional<FileSearch::Summary> m_summary;
    qint64 m_minSize = -1;
    bool m_capped = false;
};
```

- **The walk is `FileSearch::search`**, called on the pool: `folders =
  {root}`, `what = Files`, `includeHidden = true` (the show-hidden
  switch stays the live filter — `FileProxyModel.cpp:96-98` — so one
  visibility rule serves both modes), `recursive = true`,
  `maxResults = 20000`, `skipBundles = true` (§G),
  `minSize = m_minSize`. The `Callback` fills `Shared::pending` under
  the mutex; the `Match` → `FileEntry` conversion is field by field
  (`path`, `name`, `folder` → `location` relative to the root, `size`,
  `modified`, `hidden`), with `type` from `QMimeDatabase` as the
  folder listing does (`FileModel.cpp:153-161`). The channel, the
  batching pulse and the stop flag are the `SearchWindow` pattern
  (`SearchWindow.cpp:39`, `:212-217`, `:529-545`, `:578-595`); the
  destructor stops and waits, as `SearchWindow::~SearchWindow` does
  (`:228-236`).
- **Arrival.** `load` keeps the previous rows on screen; the first
  batch after a (re)start replaces them in one reset (the base's
  "no blank moment" rule, `FileModel.cpp:91-92`, kept for re-walks);
  further batches append with `beginInsertRows`/`endInsertRows`
  (the `ResultsModel::append` shape, `SearchWindow.cpp:166-174`).
  `m_listedPath` is set to the root **at once**, so the pane's gate
  (`PaneWidget.cpp:409-412`) is true from entry and the operations
  behave on whatever rows exist.
- **End.** When the watcher finishes and the last pulse has drained:
  `m_loading = false`, `m_summary` kept, `m_capped` from
  `Summary::capped`, and `listingFinished(m_path)` — or
  `listingFailed(m_path, error)` from `Summary::error` — exactly the
  signals the pane already wires (`PaneWidget.cpp:209-217`).
- **Stop.** `stop()` sets `m_walkCancel`; the walk leaves at its next
  look (every folder, every 256 entries, `FileSearch.cpp:27`,
  `:351-357`), `Summary::stopped` says so, and what arrived stays.
  A fresh walk takes a fresh flag.
- **Reload.** `reload()` is inherited (`FileModel.cpp:74-82`) and
  dispatches the overridden `load` — `Ctrl+R` and the
  `OperationRunner::finished` hook (`MainWindow.cpp:155-158`) re-walk
  through the pane's own `refresh()` branch (§D).
- **Cut dimming is inherited**: `setCutPaths` dims by path
  (`FileModel.cpp:256-272`); the pane feeds the flat model beside the
  folder model (`clipboardChanged`, `PaneWidget.cpp:1293-1298`).
- **`data()`/`headerData()`** override for `LocationColumn` only
  (§F); everything else is the base's switch, whose unknown-column
  and unknown-role branches already answer empty (`FileModel.cpp:367-368`,
  `:438-439`).

## §D Decision 3: the flat state of the pane

```cpp
enum class FlatKind { None, AllFiles, BigFiles };   // PaneWidget.h
FlatKind m_flat = FlatKind::None;
FlatModel *m_flat;                                  // one per pane
QString m_flatCursor;  QStringList m_flatMarks;     // the flat snapshot for a re-walk
public: bool showsFlat() const;  bool showsBigFiles() const;
        void setShowsFlat(bool on);  void findBigFiles();  void setShowsBigFiles(bool on);
private: void enterFlat(FlatKind kind);  void endFlat();
```

- **Enter** (`enterFlat`): snapshot nothing (the folder keeps its own
  rows), `m_flat->setMinSize(-1 or the chosen)`,
  `m_proxy->setSourceModel(m_flat)`, `m_flat->setPath(directory())`,
  show the location column (`setColumnHidden(LocationColumn, false)`),
  and for BigFiles set the view's sort — see §E. `rememberSelection`
  is **not** called on entry: the folder's remembered cursor and marks
  stay under the folder's key untouched, so coming back restores the
  pre-flat state (`:950-960`, `:962-1024`). The Go-menu actions turn
  checkable-checked through `refreshActions` (§E).
- **Exit** (`endFlat`): `m_flat->stop()`, hide the location column,
  restore the view's sort to Name ascending (§E), swap the source
  back — `m_proxy->setSourceModel(m_model)` — and let the pane's
  existing `listingFinished` path restore the folder's cursor and
  marks (`:209-216` → `restoreSelection`); the folder model still
  holds its listing, so no re-listing happens. Then
  `updateActions()`/`updateStatus()`.
- **The funnel.** `loadTab()` (`:858-881`) is where every navigation,
  tab change and workspace apply ends (`:693`, `:735`, `:783`, `:854`,
  `:895`, `:911`): its first line calls `endFlat()` when `m_flat !=
  FlatKind::None`, before the folder's `setPath` runs. Esc gets its
  own short road: the pane's `escapePressed` handler
  (`:380-384`) ends the flat list first, then does today's work.
- **Refresh.** `refresh()` (`:934-948`) branches: while flat it
  snapshots the view's `selectedPaths()`/`currentPath()` into
  `m_flatMarks`/`m_flatCursor`, and calls `m_flat->reload()` instead
  of `m_model->reload()`. The flat model's `listingFinished` connect
  (new, beside `:209-216`) applies the snapshot by path —
  `m_proxy->indexForPath` + the selection model, or THUMB's
  `setMarkedPaths`/`setCurrentPath` where they exist — and clears it.
  `rememberSelection` is guarded off while flat (a flat row must not
  land under the folder's key).
- **Status.** `updateStatus()` (`:1507-1569`) gains the flat branch of
  REQ-FLAT-014: walking ("Flat: N files so far — walking", N =
  proxy rows), capped, stopped, or the steady "Flat: N files under
  <root>", and "Big files: N files over <size>"; the selected and
  free-space parts stand. The "N of M shown" clause reads `m_flat`
  for M while flat (`:1530-1532` would otherwise quote the folder).
- **Clipboard.** `clipboardChanged()` (`:1293-1298`) also calls
  `m_flat->setCutPaths(...)` — the dimmed-cut icons work in a flat
  list (REQ-FLAT-008, "as they do").
- **What is deliberately NOT touched**: `showsTheFoldersRows()`,
  `selectedPaths()`, `cursorPath()`, `paste()`/`pasteTarget()`
  (a paste lands in the folder shown — `directory()` — while flat,
  which is REQ-FLAT-015), `dropped()` (a flat list has no folder rows,
  so every drop targets the model's folder — `FileView.cpp:832-837`
  answers `m_proxy->folder()` = the root), `openCursor()` and the
  `openRequested` handler (`:364-377` — flat rows are files, so they
  open; `sizeRequested` never fires, there are no folder rows).

[NEEDS CLARIFICATION: refresh while flat] — whether an external
change in the folder's own direct children (the watcher is
non-recursive, `PaneWidget.cpp:867-873`) should re-run the walk while
a flat list stands. **Recommendation: yes, keep today's shape** — the
watcher fires, the change timer debounces (150 ms, `:124`, `:186-190`),
`refresh()` re-walks; re-walks stay rare (subfolders are not watched)
and the list stays truthful. **Alternative:** a static snapshot —
only `Ctrl+R` and a finished operation re-walk — which saves a walk
on busy roots but lets the list go stale silently.

## §E Decision 4: Find big files — the ask, the memory, the order

- **The ask.** `findBigFiles()` asks through `Dialogs::askText`
  (`:1077` shape): title "Find big files", label with the meaning,
  offering `humanSize(Settings::bigFilesMinBytes())`. The answer is
  parsed by a local `sizeInBytes` helper with the `SearchWindow`
  rules (`SearchWindow.cpp:65-89`: plain bytes, `k`/`M`/`G` with or
  without `b`, case-blind); a reading that cannot be understood (or a
  negative) tells via `m_dialogs.tell` and enters nothing; an empty
  answer or a cancel enters nothing. An accepted size is stored at
  once (`Settings::setBigFilesMinBytes`, §I) and entered as
  `enterFlat(BigFiles)` with `m_flat->setMinSize(bytes)`.
- **The order.** Biggest first is the proxy's sort, not a special
  mode: `m_view->sortByColumn(FileModel::SizeColumn,
  Qt::DescendingOrder)` on entering BigFiles (the same call a header
  click makes, `FileView.cpp:206-207`), so the header indicator
  agrees and header clicks re-order freely afterwards (REQ-FLAT-013).
  This leans on M0 item 2 (inserts land sorted while a sort stands);
  **the designed fallback**, should inserts arrive unsorted until a
  re-sort: the flat model inserts each batch in sorted order itself
  (the `QCollator`-less numeric compare on size, ties by name) and
  the pane disables the proxy's sort for BigFiles
  (`sortByColumn(-1, Qt::AscendingOrder)`); recorded as a deviation
  if taken.
- **Exit** restores `sortByColumn(FileModel::NameColumn,
  Qt::AscendingOrder)` — the state the proxy's constructor sets
  (`FileProxyModel.cpp:16`) and the header shows today
  (`FileView.cpp:206`), so a folder list after BigFiles is as before.
- **The remembered value**: `Settings::bigFilesMinBytes()` /
  `setBigFilesMinBytes(qint64)`, key `files/bigFilesMinBytes`, written
  through at once (the house pattern), read clamped at ≥ 0.

[NEEDS CLARIFICATION: the default size] — the size Find big files
offers the first time. **Recommendation: 100 MiB** — "big" for a
developer machine, round in the ask's own words ("100 MB"),
one keystroke to change. **Alternative:** 10 MiB, which fills the
list sooner on media-heavy folders.

## §F Decision 5: the In-folder column

- **`FileEntry` gains `QString location;`** — the file's folder as a
  path relative to the list's root, "/" separators, **empty for a
  file directly in the root** (the common row stays clean), the
  absolute path in the tooltip. Folder listings leave it empty; it is
  the same kind of field `suffix` is (`FileModel.h:19`): derived,
  plain data.
- **The enum grows by appending**: `LocationColumn` after
  `ModifiedColumn`, before `ColumnCount` (`FileModel.h:42-48`) —
  today's indexes stay stable; with COLS-001 landed, after Extension
  (§0). The base's display and header switches need nothing: their
  `default:` answers empty (`FileModel.cpp:367-368`, `:438-439`), so
  a folder's list shows an empty cell it never sorts by — and
  `setFileModel` hides the column by default anyway.
- **`FlatModel` fills it**: `data()` returns `entry->location` for
  `DisplayRole@LocationColumn` (and for `SortRole`, same text), the
  absolute folder in `ToolTipRole`'s first line as the base builds it
  (`FileModel.cpp:370-385` — the tooltip override appends to, not
  replaces, the base's tip), `headerData` the title **"In folder"** —
  the wording `SearchWindow` already uses (`SearchWindow.cpp:156`).

[NEEDS CLARIFICATION: relative or absolute] — what the column shows
for a file two levels down. **Recommendation: relative to the folder
shown** (`b/c`), absolute in the tooltip — the short form is scannable
in a 160 px column and the tooltip carries the whole truth.
**Alternative:** the absolute path in the cell, as `SearchWindow`
shows it (`SearchWindow.cpp:123`), which needs a wider column and
repeats the root on every row.

- **The view conversions** (the only `FileView` edits; none of them
  changes today's look):
  - the four compile-time sites become the view's own column count:
    `rowRect`'s right edge (`:262-263`), `toggleCurrent`'s range
    (`:749`), `sweepTo` (`:778`), `selectRubberRows` (`:803`) —
    where THUMB/COLS already landed their conversions of the same
    sites, this item is already done (§0);
  - `updateColumns` (`:303-319`): the Location column joins the
    give-way **first** (before Type, Modified, Size), so a narrow
    pane sheds it before the folder columns;
  - `setFileModel` (`:198-208`): `resizeSection(LocationColumn, 160)`
    beside the Modified width (`:202`) and
    `setColumnHidden(LocationColumn, true)` — the folder default;
    entering flat shows it, leaving hides it (§D).
- **Sorting by it**: `FileProxyModel::lessThan` gains one branch
  (`FileProxyModel.cpp:124-143`), compared case-insensitively as the
  Type column is (`:131-133`); empty locations sort first (they never
  occur in a list that shows the column).

## §G Decision 6: `FileSearch` skips bundles

`Query` gains one field:

```cpp
// Whether the folders inside application bundles and packages — what
// QFileInfo::isBundle() reports — are left unlooked. The bundle row
// itself is still a match if the query wants it.
bool skipBundles = false;
```

Enforcing it is one condition where the walk enqueues a subfolder
(`FileSearch.cpp:423-425`): not when `skipBundles` is set and
`QFileInfo(path).isBundle()`. Default false: the search window's
behaviour is unchanged unless asked. On Windows `isBundle()` reports
false for ordinary directories, so there nothing is skipped — the
honest platform difference, asserted as such in the tests (L H-9).
This is the brief's "skip the inside of app bundles and packages",
with the app's own package rule as the definition
(`PaneWidget.cpp:161-165`).

## §H File-by-file plan (file:line before the edit; re-read at M0, §0)

| File | Site | Change |
|---|---|---|
| `src/panels/FileModel.h` [MODIFY] | `FileEntry` `:15-25` | `QString location;` — the file's folder relative to a flat list's root; empty in a folder's listing |
| | `enum Column` `:42-48` | append `LocationColumn` before `ColumnCount` |
| | `:113` `load`, `:120-128` state | `load` becomes `protected virtual`; `m_path`, `m_listedPath`, `m_error`, `m_loading`, `m_entries`, `m_generation`, `m_cancel` become protected (the subclass overrides `load` and reads/writes these) |
| `src/panels/FlatModel.h`, `.cpp` [ADD] | new | §C: the walk on its own pool, the batch pulse, the stop flag, `LocationColumn`'s data and header, `setMinSize`/`isCapped`/`stop`, `~FlatModel` stops and waits |
| `src/panels/FileProxyModel.cpp` [MODIFY] | `lessThan` `:124-143` | the `LocationColumn` branch, case-insensitive on `entry->location` (§F) |
| `src/panels/FileView.cpp` [MODIFY] | `rowRect` `:262-263`, `toggleCurrent` `:749`, `sweepTo` `:778`, `selectRubberRows` `:803` | the view's own column count instead of `FileModel::ColumnCount` (§F; skipped where THUMB/COLS landed it) |
| | `updateColumns` `:303-319` | Location joins the give-way first |
| | `setFileModel` `:198-208` | Location width 160, default-hidden |
| `src/panels/PaneWidget.h` [MODIFY] | beside `:126` `refresh`, `:138` `toggleFolderSizes` | the flat API of §D; `FlatKind`, `m_flat`, the snapshot members |
| `src/panels/PaneWidget.cpp` [MODIFY] | ctor `:174-175`, `:209-217` | `m_flat` made and wired (`listingFinished`/`Failed` → the flat restore + status) |
| | `loadTab` `:858-881` | `endFlat()` first (§D) |
| | `refresh` `:934-948` | the flat branch: snapshot, `m_flat->reload()`, remember guarded |
| | `escapePressed` connect `:380-384` | end the flat list first |
| | `clipboardChanged` `:1293-1298` | `m_flat->setCutPaths(...)` beside the folder model's |
| | `updateStatus` `:1507-1569` | the flat branch and the M clause (§D) |
| | new | `enterFlat`/`endFlat`/`findBigFiles`/`setShowsBigFiles`, the local `sizeInBytes` helper (the `SearchWindow.cpp:65-89` rules) |
| `src/app/MainWindow.h` [MODIFY] | `Actions` `:25-74` | `QAction *flat`, `*bigFiles` |
| `src/app/MainWindow.cpp` [MODIFY] | actions, beside `:370-375` | `a.flat` ("Flat view", `Ctrl+B`, checkable, icon `list-tree`, `toggleFlat`), `a.bigFiles` ("Find big files", no key, checkable, icon `arrow-down-wide-narrow`, on: `findBigFiles`, off: `setShowsBigFiles(false)`) |
| | Go menu `:571-586` | after `typePath`: separator, the two actions |
| | `menuActions` `:493-498` | the two appended (the pane context menu, empty lists included) |
| | `refreshActions` `:830-832` | the two `setChecked` from the pane |
| `src/app/Settings.h` [MODIFY] | beside `:45-61` | `bigFilesMinBytes()` / `setBigFilesMinBytes(qint64)` |
| `src/app/Settings.cpp` [MODIFY] | beside `:124-129` | key `files/bigFilesMinBytes`, default 100 MiB, clamp ≥ 0, written through |
| `src/tools/FileSearch.h` [MODIFY] | `Query` `:21-78` | `bool skipBundles = false;` (§G) |
| `src/tools/FileSearch.cpp` [MODIFY] | enqueue `:423-425` | the skip condition |
| `resources/icons/list-tree.svg`, `arrow-down-wide-narrow.svg` [ADD], `resources/resources.qrc` [MODIFY] | the Lucide set (`LICENSE.lucide`) | the two icons, listed as their neighbours are |
| `CMakeLists.txt` [MODIFY] | `APP_TESTS` `:145` | `flatmodel` appended → 18 |
| `tests/filesearch.cpp` [MODIFY] | slots `:74-84` | +1 slot (§I) |
| `tests/fileview.cpp` [MODIFY] | slots `:166-182` | +1 slot (§I) |
| `tests/panewidget.cpp` [MODIFY] | slots `:231-296` | +10 slots (§I) |
| `tests/mainwindow.cpp` [MODIFY] | slots `:170-236` | +2 slots (§I) |

Expected NOT modified (re-checked at M0): `src/panels/FileModel.cpp`
(the base's unknown-column branches already answer empty,
`:367-368`, `:438-439`), `FileProxyModel.h`, `FileView.h`,
`PathBar.{h,cpp}`, everything in `src/ops/`, `src/viewer/`, `src/app/
Theme*`, `Icons`, `main.cpp`, `README.md` (sync phase).

## §I The tests (RED -> GREEN) and the expected totals

Fixtures as the house has them: `tests/flatmodel.cpp` builds folders
with `makeFolder`/`writeFile` (`tests/helpers.h:22-31`) and drives the
model directly, waiting with a `waitListed`-shaped helper on
`!isLoading()` (15 s deadline, `tests/helpers.h:53-60`); the pane
slots use the `tests/panewidget.cpp` fixture (`:57-104`, its
`OperationRunner` spy at `:70`) and `ScriptedDialogs`
(`tests/helpers.h:90-132`); the mainwindow slots use its fixture and
`init()`'s clean settings (`tests/mainwindow.cpp:171-172`,
`:239-244`). Menus are never `exec`ed: the Go-menu slot asserts the
actions and triggers them; the ask is scripted. No slot waits on a
wall-clock figure; arrival is `QTRY_*` liveness.

| Milestone | AC | Slot (program) |
|---|---|---|
| M0 | AC-006 | `aFiveColumnSourceMarksAndOutlinesWholeRows` (fileview) |
| M0 | — | `thePaneSurvivesASourceSwap` (panewidget; the spike — see §J) |
| M1 | AC-002 | `theFlatListHoldsEveryFileUnderTheFolder` (flatmodel) |
| M1 | AC-004 | `resultsArriveWhileTheWalkGoes` (flatmodel) |
| M1 | AC-003 | `theWalkSkipsWhatBundlesHold` (filesearch), `bundlesAreNotLookedInto` (flatmodel) |
| M1 | AC-006 | `theInFolderColumnSaysWhereEachFileIs` (flatmodel) |
| M1 | AC-005 | `theWalkCanBeStoppedAndRestarted`, `aRewalkReplacesTheList` (flatmodel) |
| M2 | AC-005 | `escAndNavigationEndTheFlatList`, `aRefreshRewalksTheFlatList` (panewidget) |
| M2 | AC-012 | `aFreshPaneShowsAFolderAndThePanesDecideSeparately` (panewidget) |
| M2 | AC-013 | `theFlatListSortsByNameWhileItFills` (panewidget) |
| M2 | AC-014 | `theStatusLineTellsWhatTheFlatListIs` (panewidget) |
| M2 | AC-015 | `theFolderFurnitureStaysWhileFlat` (panewidget) |
| M2 | AC-007 | `theFlatListSelectsMarksFiltersAndQuickSearches` (panewidget) |
| M3 | AC-008 | `theFlatResultsOpenCopyDragAndTakeTheMenu` (panewidget) |
| M3 | AC-009 | `trashingAFlatRowUpdatesTheListAndKeepsTheMarks` (panewidget) |
| M4 | AC-010, AC-013 | `bigFilesListsTheBiggestFirst` (panewidget) |
| M4 | AC-001 | `theGoMenuAndTheContextMenuOfferFlatAndBigFiles` (mainwindow) |
| M4 | AC-011 | `bigFilesAsksForTheSizeAndRemembersIt` (mainwindow) |

**Baselines, measured by running the binaries offscreen on
2026-12-05** (`research.md` §6; `0 failed, 0 skipped` each; the
fixture-counting note of the house applies — Qt counts `initTestCase`
and `cleanupTestCase` beyond the slots):

| Program | Slots now | Totals before | Slots after | Totals after |
|---|---|---|---|---|
| `test_filemodel` | 11 | **13** | 11 | 13 |
| `test_fileview` | 16 | **18** | 17 | 19 |
| `test_panewidget` | 47 | **48** | 58 | 59 |
| `test_mainwindow` | 49 | **51** | 51 | 53 |
| `test_filesearch` | 10 | **12** | 11 | 13 |
| `test_flatmodel` (new) | — | — | 6 | 8 |

Suite: `ctest` **17** programs today, all green → **18** after. The
deltas are the claim; the absolutes are re-measured at M0 on the
run's tree (L H-6). RED per slot: written against the new API the
build fails on the missing members; where the API exists first (the
M0 spike), the first run fails on the assertion the slot names — the
one exception is recorded as the finding it is (§J M0).

## §J Milestones (RED -> GREEN)

Rules for every milestone: the test first, the failure recorded
(`progress.md` §E.2), then the code; a compile error counts as the
first RED for a new API; each milestone ends with the full suite
green.

- **M0 — the seams, proven on the real view and pane.** Re-read every
  §H citation on the run's `main` (§0); re-measure the §I baselines.
  RED: `aFiveColumnSourceMarksAndOutlinesWholeRows` (a local
  five-column `QAbstractTableModel` stub in `tests/fileview.cpp`; a
  five-column source under the view: Space marks the whole row
  including column 4, the cursor outline spans it, the drag picture
  and the sweep do not lose the last column) — GREEN by §F's
  conversions. `thePaneSurvivesASourceSwap` (panewidget): a stub
  source swapped in under `m_proxy` — the pane's status follows its
  rows, the filter field narrows it, the operations gate reads the
  stub's `listedPath`, and swapping back leaves the folder's list,
  cursor and marks as they were. **Expected possibly green as
  written**: then it stands as the pinning test and the M0 finding
  "the seam already holds" is recorded; either way the insertion-order
  probe (throw-away, outside the repository, `research.md` §10 item
  2) decides §E's mechanism, and the answer goes into `progress.md`
  before M4's sort work is trusted.
- **M1 — the engine.** `tests/flatmodel.cpp` registered in
  `CMakeLists.txt`; `FlatModel` (§C), `FileModel.h`'s widening and
  `LocationColumn`, `FileSearch`'s `skipBundles` (§G),
  `FileProxyModel`'s branch (§F). Six flatmodel slots + one
  filesearch slot green. `test_flatmodel` `Totals: 8`, `test_filesearch`
  `13`.
- **M2 — the pane mode.** `enterFlat`/`endFlat`, the `loadTab`
  funnel, the Esc branch, the refresh branch with the snapshot
  restore, the status branch, the clipboard dimming, `updateStatus`'s
  M clause. Seven panewidget slots green (`test_panewidget`
  `Totals: 56`: 47 + the M0 spike + these seven).
- **M3 — results as files.** The slots that work the results: open,
  copy/move to the other pane, drag out (the `RecordingView` shape,
  `tests/fileview.cpp:23-36`), context menu, trash with the re-walk
  and the by-path restore. Two panewidget slots green
  (`test_panewidget` `58`).
- **M4 — Find big files and the window.** The ask + `Settings` +
  biggest-first (the §E mechanism M0 chose), the two actions, the Go
  menu, the context-menu entries, `refreshActions`, the icons.
  `test_mainwindow` `Totals: 53`; `bigFilesListsTheBiggestFirst`
  (RED written here, GREEN with §E's mechanism) takes `test_panewidget`
  to `Totals: 59`.
- **M5 — build and verification.** The §K checks, the evidence in
  `progress.md` §E.2/§E.3.

## §K Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| flatmodel | `QT_QPA_PLATFORM=offscreen ./build/bin/test_flatmodel 2>&1 \| grep Totals` | `8 passed, 0 failed, 0 skipped` |
| filesearch | same for `test_filesearch` | `13 passed, 0 failed, 0 skipped` |
| fileview | same for `test_fileview` | `19 passed, 0 failed, 0 skipped` |
| panewidget | same for `test_panewidget` | `59 passed, 0 failed, 0 skipped` |
| mainwindow | same for `test_mainwindow` | `53 passed, 0 failed, 0 skipped` |
| Neighbours | `test_filemodel` | `13 passed, 0 failed, 0 skipped` |
| Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | `0 tests failed out of 18` |
| Scope | `git diff --name-only -- src tests CMakeLists.txt resources` | exactly §N |
| Frozen code | `git diff --stat -- src/ops src/viewer src/tools/Checksums.cpp src/tools/DuplicateFinder.cpp resources/README*` | empty |
| A pane untouched by the modes | `git diff src/panels/FileView.cpp \| grep '^[+-]'` | only the §F sites |

## §L Hazards and their handling

- **H-1 The tree moves under the plan.** THUMB-001 is running; COLS-001
  may land before or after; UNDO-001 is being planned beside (it
  touches `src/ops`, which this SPEC does not). §0 is the rule: cite
  `main` as found, re-read every line at the start of the run, compose
  the enum and the give-way chain with whatever stands. The deltas of
  §I are the claim; absolutes re-measured.
- **H-2 Insertion order under a sort** (`research.md` §9 item 2): M0
  probes it before M4 sorts; the fallback mechanism is designed (§E),
  costs one pane call, and is recorded as a deviation if taken.
- **H-3 Re-walk storms.** The watcher is non-recursive (it watches the
  folder's direct entries only, `PaneWidget.cpp:867-873`), so ambient
  changes trigger re-walks rarely; each is debounced (150 ms,
  `:124`) and stoppable. If a burst-y root still makes flat unusable,
  the [NEEDS CLARIFICATION] alternative (static snapshot) is the
  fallback, and it is the owner's call.
- **H-4 Menus and dialogs block tests.** Nothing `exec`s: the Go-menu
  slot triggers the actions; the big-files ask goes through
  `ScriptedDialogs` (`tests/helpers.h:90-132`); the copy-or-move drop
  question is already scripted in the pane fixture's precedent slots.
- **H-5 Stale rows.** A file can vanish between walk and act (moved by
  another program): the operation works on absolute paths and reports
  like any file operation; the `OperationRunner::finished` hook
  (`MainWindow.cpp:155-158`) re-walks the flat list, which then tells
  the truth. What `FileOps` does with a missing trash path is not
  traced here (`research.md` §13) — the re-walk bounds the damage
  either way; AC-009 exercises the vanishing row explicitly.
- **H-6 Baselines drift.** Other SPECs add slots to `panewidget` and
  `mainwindow` in the same window (the roadmap's Stage F rows);
  M0 re-measures, the deltas are what is claimed.
- **H-7 The enum and the sites are contested.** COLS-001 appends to
  the same enum line and reworks the same `updateColumns`/`setFileModel`;
  THUMB-001 reworks the same four view sites. §0 composes; the
  textual conflicts are one-line appends.
- **H-8 `init()` of `test_mainwindow` clears settings before every
  slot** (`tests/mainwindow.cpp:239-244`); the remembered-size slot
  writes and cleans after itself, as `tabsAndDividerAreSavedOnClosing`
  does.
- **H-9 Windows knows no bundles.** `QFileInfo::isBundle()` is a
  macOS report; the skip slots assert the macOS skip and, on Windows
  (`Q_OS_WIN` branch), that the same walk descends — the honest
  difference, not a skip-with-a-lie.
- **H-10 Drag tests offscreen.** Drags are recorded, not run: the
  flat drag slot rides the fixture's `RecordingView` pattern
  (`tests/fileview.cpp:23-36`) or the pane's existing drop slots'
  `QMimeData` construction, whichever the run finds cheaper.

## §M Residual risks (not fixed here)

- Dragging a flat row onto the flat list itself is refused (the
  source format names the root as the drag's origin and the target is
  the root — `FileView.cpp:249-254`): consistent with a folder's
  list, but it forgoes "move this deep file into the root" by drag.
  F5/F6 and the clipboard do it. Accepted; noted for the review.
- The flat list is a snapshot between re-walks (subject to the
  [NEEDS CLARIFICATION] of §D); a subfolder's contents changing does
  not wake it (the watcher does not recurse).
- The status line's "N files so far" counts the proxy's rows, which
  the show-hidden switch may be narrowing; the phrasing says "shown"
  where it matters.
- 20,000 `FileEntry` rows repaint as any 20,000-row table would; no
  virtual-scaling work is done here.

## §N Files to modify

- `[ADD] src/panels/FlatModel.h`, `src/panels/FlatModel.cpp`
- `[ADD] tests/flatmodel.cpp`
- `[ADD] resources/icons/list-tree.svg`, `resources/icons/arrow-down-wide-narrow.svg`
- `[MODIFY] src/panels/FileModel.h` (location field, enum append, protected members, virtual `load`)
- `[MODIFY] src/panels/FileProxyModel.cpp` (the `lessThan` branch only)
- `[MODIFY] src/panels/FileView.cpp` (the §F sites only)
- `[MODIFY] src/panels/PaneWidget.h`, `src/panels/PaneWidget.cpp`
- `[MODIFY] src/app/MainWindow.h`, `src/app/MainWindow.cpp`
- `[MODIFY] src/app/Settings.h`, `src/app/Settings.cpp`
- `[MODIFY] src/tools/FileSearch.h`, `src/tools/FileSearch.cpp`
- `[MODIFY] resources/resources.qrc`, `CMakeLists.txt`
- `[MODIFY] tests/filesearch.cpp`, `tests/fileview.cpp`, `tests/panewidget.cpp`, `tests/mainwindow.cpp`
- Sync phase: `README.md`, `.moai/project/{product,structure,tech}.md`
- Not modified: `FileProxyModel.h`, `FileView.h`, `FileModel.cpp`
  (expected — re-checked at M0), `PathBar.{h,cpp}`, `src/ops/*`,
  `src/viewer/*`, `Theme`, `Icons`, `main.cpp`, the other test
  programs.

## §O MX tag plan

Depth: full (a new threaded public class; existing code with high
fan-in).

- `@MX:ANCHOR` above `FlatModel` in `FlatModel.h`: the one definition
  of "a pane source that is not a folder"; BASKET/SEARCH/ARCH/SFTP
  start here.
- `@MX:WARN` above `FlatModel::load`: sets `m_listedPath` at once so
  `PaneWidget::showsTheFoldersRows` stays true; a walk that leaves the
  gate false disables every operation (`PaneWidget.cpp:409-412`) —
  `@MX:REASON:` the operations are path-driven and enabled by that
  gate.
- `@MX:WARN` above `FlatModel::takePending`: GUI-thread only;
  `beginInsertRows`/`endInsertRows` per batch, never a bare
  `m_entries.append` — `@MX:REASON:` views and the proxy read the
  model between pulses.
- `@MX:NOTE` above the `maxResults = 20000` line: the cap figure and
  why (`Summary::capped` → the status line; REQ-FLAT-002).
- `@MX:NOTE` above `FileSearch::Query::skipBundles`: macOS-effective
  only (`QFileInfo::isBundle`); the search window keeps its default.
- `@MX:WARN` above `PaneWidget::endFlat`: the only place the source
  swaps back; every mode exit (navigation, Esc, tab, workspace) goes
  through `loadTab` or it — a second swap site would leave the pane
  on a dead source.
- `@MX:WARN` above the pane's `refresh()` flat branch: it must not
  call `rememberSelection` while flat — the flat rows would overwrite
  the folder's remembered cursor and marks (`PaneWidget.cpp:950-960`).

## §P Git environment

`git-strategy.yaml` has `branch_creation.auto_enabled: false`
(`.moai/config/sections/git-strategy.yaml:23`): late-branch, nothing
is created at plan time. Tier L → Route B: the plan-phase artifacts
are committed on `main` (this session's boundary leaves the commit to
the orchestrator — the roadmap row for FLAT-001 already stands), the
run opens `feat/SPEC-FLAT-001` and a PR per phase; the run starts
only after SPEC-THUMB-001 merges (§0 and the run gate's
`depends_on` pre-flight).

## §Q Tier fit

The roadmap proposed M; the honest estimate is **L**: §N names 4 new
files and 16 modified ones (20 touched — over M's 15-file band), with
roughly 420-470 product lines and 520-600 test lines (~1,000 total,
at M's top edge), a new threaded model class, and the architectural
weight of the seam four later SPECs wait on. Nothing in the brief can
be dropped without dropping an owner-facing requirement (the location
column, the cap, the bundle skip, the remembered size, the menu
entries). Tier L ceilings (25 REQ / 25 AC) hold the SPEC's 15 / 15
with room; the artifact set keeps the house's six files — **no
`design.md`, as the house style carries none** (the deviation THUMB-001's
orchestrator accepted; the look here is fully specified by
measurements in `acceptance.md` and §C-§G here).

## §R Exclusions ("What NOT to build")

Listed in `spec.md` §G. Not here even if easy: a search-window
integration; folder rows or sizes in the flat list; content or
pattern filtering in the flat mode; navigating into a result row
(there are no folder rows); a progress dialog; a location column in a
folder's list (it stays empty and hidden); shortcuts for Find big
files; remembering the modes; undo (UNDO-001). Anti-patterns: a
second view class or a second proxy pair per pane; rows injected into
the folder's model; a walk on the GUI thread; a flat model that is
not a `FileModel` (before the dependent SPECs' protocol lift);
`dataChanged` with an empty role list where an insert is meant; a
menu `exec`ed in a test.
