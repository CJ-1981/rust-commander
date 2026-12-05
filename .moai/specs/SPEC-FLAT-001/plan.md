# SPEC-FLAT-001 — Implementation Plan

Tier **L** by this plan's estimate (the roadmap's M is superseded;
§Q). Route **B** (PR route; late-branch, nothing created at plan
time). Development mode `tdd` (`quality.yaml`
`constitution.development_mode`), RED -> GREEN -> REFACTOR, test by
test. Line numbers are those of `main` at `9bdc7f4`, read on
2026-12-05 and **re-pinned at the revision after plan-audit iteration
1** — SPEC-COLS-001 and SPEC-TABS-001 had merged into `main` by then
and their code is what the citations name; SPEC-THUMB-001 is still
only on `WT-thumb-images`, and every citation of its code says so and
is read there (§0). The run still re-reads every §H citation on the
`main` it finds (§L H-1), because THUMB-001 merges first. The
research this plan rests on is `research.md`; the test totals of §I
were **measured by running** the existing binaries offscreen, not
counted from source alone.

## §0 Precondition: which `main`, and the order of the siblings

The tree this plan reads is `main` at `9bdc7f4` (2026-12-05):
**SPEC-COLS-001 and SPEC-TABS-001 are merged** (`7e5cc5d`, `efb7a99`)
and their code is what the citations below name; **SPEC-THUMB-001 is
not merged** — it stands on `WT-thumb-images`, 15 commits ahead of
`main`, in its sync phase and about to merge (its branch diff was read
for §7 of `research.md`). This SPEC's run starts only after THUMB-001
has merged (the run gate holds on `depends_on`), and re-reads every
§H citation on the `main` it finds (§L H-1). What this SPEC builds on
that is already on `main`:

- The **chosen-columns machinery** (COLS-001): the `Column` enum
  carries Created and Extension before `ColumnCount`
  (`FileModel.h:59-66`); the columns are known by stable ids
  (`fileColumnIds()`, `FileModel.cpp:52-59`) stored per pane
  (`Settings.cpp:151-174`); the view holds the chosen set
  (`m_chosenColumns`, `FileView.h:193`); the header's chooser menu
  builds from the enum (`buildHeaderMenu`, `FileView.cpp:293-327`);
  `updateColumns` (`:508-530`) walks a fixed give-way chain — Size,
  Modified, Type, Created, Extension, the newest giving way first —
  and `resizeEvent` calls it on every resize (`:532-536`); `rowRect`
  ends at the header's visually last section (`:444-463`).
- **The pane surface** (TABS-001): the funnel's call sites moved
  (`loadTab` `PaneWidget.cpp:1246-1271`, reached from showFolder
  `:1242`, goBack `:1283`, goForward `:1299` and the tab roads `:398`,
  `:775`, `:937`, `:983`, `:1087`); the status connections still live
  on the selection model (`:446-450`); the one drop rule gained its
  `@MX:ANCHOR` (`FileView.cpp:424-443`).

This SPEC **waits for THUMB-001** for the tile look and its grid
proxy (they hang off `m_proxy` and are source-agnostic), the
path-based restore trio (`setMarkedPaths`/`setCurrentPath`/
`scrollToPath`), `bindSelectionModel()` and the view-level
`cursorChanged`/`selectionChanged` — all read on `WT-thumb-images`,
none on `main` yet; where THUMB's merge moves a cited line, the H-1
re-read composes.

**The Location column against the chosen-columns machinery** (the
integration point the run must respect): `LocationColumn` is appended
to the enum after `ExtensionColumn` (`FileModel.h:66`), but it stays
**outside** the machinery — no `location` id joins `fileColumnIds()`
(so it is never stored, never chosen, never reordered through
`setColumnsShown`, `FileView.cpp:243-276`), the chooser menu's column
loop skips it (`FileView.cpp:303-309`), and `updateColumns` considers
it only while the pane is flat (§F). A column the user cannot choose
must not appear in a folder's list because a resize said so.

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
  (`FileProxyModel.cpp:19-21`); a `FileModel` subclass keeps
  `entry()`, `folder()`, `isLoading()`, `error()`, `indexForPath()`,
  the filter (`:89-105`) and the sort (`:107-159`) working, unchanged.
- Every pane operation reads **paths** from the view through the
  proxy (`selectedPaths`/`cursorPath`, `PaneWidget.cpp:469-477` →
  `FileView.cpp:378-405`) and hands them to path-taking workers
  (`deleteSelected` `:1528-1553`, `copyTo`/`moveTo` `:1641-1657`,
  `paste` `:1773-1846`, `transfer` `MainWindow.cpp:850-866`). The one
  gate — `showsTheFoldersRows()`, `m_model->listedPath() == directory()`
  (`PaneWidget.cpp:464-467`) — **stays true while flat because the
  swap never touches `m_model`**: `m_model` is the pane's folder
  `FileModel` (ctor `:218`), it keeps its listing of the folder shown
  the whole time, and the gate never reads the proxy's source. The
  flat model's own `listedPath`/`path` matter to
  `FileProxyModel::folder()` (`FileProxyModel.cpp:64-68`, which reads
  the source's `path()`), i.e. to the drop target
  (`FileView.cpp:1043-1048`), not to this gate. So **select, mark,
  copy, move, trash, drag, the context menu, quick search and the
  live filter work on results with zero operation edits**
  (REQ-FLAT-007, REQ-FLAT-008).
- The view's model pointer never changes: `setFileModel` is not called
  again, the selection model is never swapped, and the
  dead-connection hazard THUMB-001 built `bindSelectionModel()` for
  (`FileView.cpp:216-217` and `PaneWidget.cpp:446-450` on `main`;
  reworked on `WT-thumb-images`, its plan §D) is not even approached.
  THUMB's grid proxy and path-based restore hang off `m_proxy` and
  are source-agnostic — the tile look over a flat list works by
  construction, and THUMB's decisions are not broken.

**The alternative that came closest** — a second model+proxy pair per
pane, the view re-pointed with `setFileModel(flatProxy)` (a mode of
the pane at the view level): it re-runs `setFileModel`'s header,
widths and sorting (`FileView.cpp:209-241`), swaps the selection
model (the exact hazard above, now per mode switch instead of per
look switch), doubles the model state per pane, and forces a mode
branch into every pane method that says "the folder". It loses
because its only advantage — the folder pair stays untouched — the
chosen design has too: the folder's `FileModel` keeps its rows and is
swapped back intact (a return to the folder costs nothing).

**Rejected outright** — injecting result rows into the folder's
`FileModel`/`FileProxyModel`: it makes results lie about being folder
content, and breaks the model's own invariants (`listedPath`
`FileModel.h:80-83`, `rowOf`, `restoreSelection`'s folder key
`PaneWidget.cpp:1338-1348`, `pasteTarget`'s folder reading
`:1754-1765`, the watcher contract).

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
   RED (the compile-time count is real today, `FileView.cpp:453`,
   `:960`, `:989`, `:1014`), GREEN by §F's conversion.

**What the four dependent SPECs reuse** (named, not designed):
BASKET-001, SEARCH-001, ARCH-002, SFTP-001 implement what the pane now
speaks: *a pane source is a `FileModel`-shaped table over `FileEntry`
records — same columns and roles (`FileModel.h:59-73`), same services
(`entry`, `rowOf`, `path`/`listedPath`, `isLoading`, `error`, the
`listingStarted`/`Finished`/`Failed` signals), the query entered by
overriding `load()`* — FlatModel is the first non-folder proof; *plus
the pane seam*: the enter/exit funnel of §D and the path-driven
operation surface — with the gate's real mechanism named, so the
dependents inherit the true story: **`showsTheFoldersRows()` reads the
pane's folder model (`m_model`, ctor `:218`), which a source swap
never touches; that is why operations stay enabled while a source is
swapped in, and why a future source must leave the folder model
alone** (a source that wants operations disabled states that at the
pane seam, not through its own `listedPath`). The contract's open end
— a row that is not a disk path (an archive entry, a remote file)
needs a "resolve this row" story the operations can call — is
deliberately not answered here; when ARCH-002 or SFTP-001 needs it,
the honest shape is lifting the five services into a small protocol
the proxy queries instead of the `qobject_cast` (the interface variant
of this decision, same seam, same consumers). Nothing else in this
plan changes for them.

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
  folder listing does (`FileModel.cpp:165-185`). The channel, the
  batching pulse and the stop flag are the `SearchWindow` pattern
  (`SearchWindow.cpp:39`, `:212-217`, `:529-545`, `:578-595`); the
  destructor stops and waits, as `SearchWindow::~SearchWindow` does
  (`:228-236`).
- **Arrival.** `load` keeps the previous rows on screen; the first
  batch after a (re)start replaces them in one reset (the base's
  "no blank moment" rule, `FileModel.cpp:113-115`, kept for re-walks);
  further batches append with `beginInsertRows`/`endInsertRows`
  (the `ResultsModel::append` shape, `SearchWindow.cpp:166-174`).
  `m_listedPath` is set to the root **at once** — it feeds
  `FileProxyModel::folder()` (`FileProxyModel.cpp:64-68`), i.e. the
  drop target, from the first moment; the pane's operations gate
  (`PaneWidget.cpp:464-467`) is true from entry for a different
  reason: the swap never touches the folder model (§B).
- **End.** When the watcher finishes and the last pulse has drained:
  `m_loading = false`, `m_summary` kept, `m_capped` from
  `Summary::capped`, and `listingFinished(m_path)` — or
  `listingFailed(m_path, error)` from `Summary::error` — exactly the
  signals the pane already wires (`PaneWidget.cpp:254-262`).
- **Stop.** `stop()` sets `m_walkCancel`; the walk leaves at its next
  look (every folder, every 256 entries, `FileSearch.cpp:27`,
  `:351-357`), `Summary::stopped` says so, and what arrived stays.
  A fresh walk takes a fresh flag.
- **Reload.** `reload()` is inherited (`FileModel.cpp:99-107`) and
  dispatches the overridden `load` — `Ctrl+R` and the
  `OperationRunner::finished` hook (`MainWindow.cpp:177-180`) re-walk
  through the pane's own `refresh()` branch (§D).
- **Cut dimming is inherited**: `setCutPaths` dims by path
  (`FileModel.cpp:285-301`); the pane feeds the flat model beside the
  folder model (`clipboardChanged`, `PaneWidget.cpp:1681-1686`).
- **`data()`/`headerData()`** override for `LocationColumn` only
  (§F); everything else is the base's switch, whose unknown-column
  and unknown-role branches already answer empty (`FileModel.cpp:403-404`,
  `:459-460`, `:482-483`).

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
  show the location column (`m_view->setShowsLocationColumn(true)`
  followed by `updateColumns()` — the view owns the column's hidden
  state, §F), and for BigFiles set the view's sort — see §E.
  `rememberSelection` is **not** called on entry: the folder's
  remembered cursor and marks stay under the folder's key untouched,
  so coming back restores the pre-flat state (`:1338-1348`,
  `:1350-1413`). The Go-menu actions turn checkable-checked through
  `refreshActions` (§E).
- **Exit** (`endFlat`): `m_flat->stop()`, hide the location column
  (the flag off + `updateColumns()`), restore the view's sort to Name
  ascending (§E), swap the source back —
  `m_proxy->setSourceModel(m_model)` — and then **call the folder's
  restore directly**: `restoreSelection(directory())` with `syncTree`
  and `updateStatus()`, the same three calls the `listingFinished`
  handler runs (`:254-261`). No `listingFinished` fires on exit: the
  folder model still holds its listing and is not re-listed, so
  nothing emits — the pane must do the restore itself. This is the
  load-bearing half of "a return to the folder costs nothing", and it
  is why `endFlat` names the handler's calls instead of waiting for a
  signal.
- **The funnel.** `loadTab()` (`:1246-1271`) is where every
  navigation, tab change and workspace apply ends (showFolder `:1242`,
  goBack `:1283`, goForward `:1299`, and the tab roads `:398`, `:775`,
  `:937`, `:983`, `:1087`): its first line calls `endFlat()` when
  `m_flat != FlatKind::None`, before the folder's `setPath` runs. Esc
  gets its own short road: the pane's `escapePressed` handler
  (`:435-441`) ends the flat list first, then does today's work.
- **Refresh.** `refresh()` (`:1322-1336`) branches: while flat it
  snapshots the view's `selectedPaths()`/`currentPath()` into
  `m_flatMarks`/`m_flatCursor`, and calls `m_flat->reload()` instead
  of `m_model->reload()`. The flat model's `listingFinished` connect
  (new, beside `:254-262`) applies the snapshot by path —
  `m_proxy->indexForPath` + the selection model, or THUMB's
  `setMarkedPaths`/`setCurrentPath` where they exist — and clears it.
  The connect is **guarded with `showsFlat()`**, and `endFlat` clears
  the snapshot as well: a walk's end signal that arrives **after**
  `endFlat` (the user navigated away mid-walk and the walk drained at
  its next look) must not apply the snapshot to the folder's list —
  `indexForPath` drops paths that are not direct children, but a file
  directly in the root would be re-marked over the folder's own
  restore. `rememberSelection` is guarded off while flat (a flat row
  must not land under the folder's key).
- **Status.** `updateStatus()` (`:1926-1988`) gains the flat branch of
  REQ-FLAT-014: walking ("Flat: N files so far — walking", N =
  proxy rows), capped, stopped, or the steady "Flat: N files under
  <root>", and "Big files: N files over <size>"; the selected and
  free-space parts stand. The "N of M shown" clause reads `m_flat`
  for M while flat (`:1950` would otherwise quote the folder).
- **Clipboard.** `clipboardChanged()` (`:1681-1686`) also calls
  `m_flat->setCutPaths(...)` — the dimmed-cut icons work in a flat
  list (REQ-FLAT-008, "as they do").
- **What is deliberately NOT touched**: `showsTheFoldersRows()`
  (`:464-467`, which keeps reading the untouched folder model, §B),
  `selectedPaths()`, `cursorPath()`, `paste()`/`pasteTarget()`
  (a paste lands in the folder shown — `directory()` — while flat,
  which is REQ-FLAT-015), `dropped()` (a flat list has no folder rows,
  so every drop targets the model's folder — `FileView.cpp:1043-1048`
  answers `m_proxy->folder()` = the root), `openCursor()` and the
  `openRequested` handler (`:419-434` — flat rows are files, so they
  open; `sizeRequested` never fires, there are no folder rows).

[NEEDS CLARIFICATION: refresh while flat] — whether an external
change in the folder's own direct children (the watcher is
non-recursive, `PaneWidget.cpp:1254-1261`) should re-run the walk while
a flat list stands. **Recommendation: yes, keep today's shape** — the
watcher fires, the change timer debounces (150 ms, `:129`, `:231-235`),
`refresh()` re-walks; re-walks stay rare (subfolders are not watched)
and the list stays truthful. **Alternative:** a static snapshot —
only `Ctrl+R` and a finished operation re-walk — which saves a walk
on busy roots but lets the list go stale silently.

## §E Decision 4: Find big files — the ask, the memory, the order

- **The ask.** `findBigFiles()` asks through `Dialogs::askText`
  (`:1515` shape, the pane's rename ask): title "Find big files",
  label with the meaning,
  offering `humanSize(Settings::bigFilesMinBytes())`. The answer is
  parsed by a local `sizeInBytes` helper with the `SearchWindow`
  rules (`SearchWindow.cpp:65-89`: plain bytes, `k`/`M`/`G` with or
  without `b`, case-blind); a reading that cannot be understood (or a
  negative) tells via `m_dialogs.tell` and enters nothing; an empty
  answer or a cancel enters nothing. An accepted size is stored at
  once (`Settings::setBigFilesMinBytes`, §H) and entered as
  `enterFlat(BigFiles)` with `m_flat->setMinSize(bytes)`.
- **The order.** Biggest first is the proxy's sort, not a special
  mode: `m_view->sortByColumn(FileModel::SizeColumn,
  Qt::DescendingOrder)` on entering BigFiles (the same call a header
  click makes, `FileView.cpp:229-230`), so the header indicator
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
  (`FileView.cpp:229`), so a folder list after BigFiles is as before.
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
  `ExtensionColumn`, before `ColumnCount` (`FileModel.h:59-66`) —
  every earlier index stays stable (§0). The base's display and
  header switches need nothing: their `default:` answers empty
  (`FileModel.cpp:403-404`, `:482-483`), so a folder's list shows an
  empty cell it never sorts by — and the view's flag keeps the column
  hidden there anyway (below).
- **`FlatModel` fills it**: `data()` returns `entry->location` for
  `DisplayRole@LocationColumn` (and for `SortRole`, same text), the
  absolute folder in `ToolTipRole`'s first line as the base builds it
  (`FileModel.cpp:406-420` — the tooltip override appends to, not
  replaces, the base's tip), `headerData` the title **"In folder"** —
  the wording `SearchWindow` already uses (`SearchWindow.cpp:156`).
- **The column's text is decided, not open** — the requirement took
  the default: the cell shows the file's folder as a path **relative
  to the folder shown** (`b`, `b/c`, empty for a root-level file) and
  the tooltip's first line carries the **absolute** folder — exactly
  what REQ-FLAT-006 (`spec.md`), AC-006 (`acceptance.md`, hardcoded
  `b` / `b/c` cells) and §H above already say. This is not a
  `[NEEDS CLARIFICATION]`: changing it means changing the requirement
  and its criterion, which the run may not do silently.

- **The view conversions** (the only `FileView` edits; none of them
  changes today's look):
  - the four compile-time sites become the view's own column count:
    `rowRect`'s loop bound (`:453`), `toggleCurrent`'s range
    (`:960`), `sweepTo` (`:989`), `selectRubberRows` (`:1014`) —
    read on today's `main` and still compile-time there; THUMB's
    branch leaves them compile-time too (read on `WT-thumb-images`),
    so the conversion is entirely this SPEC's work;
  - `updateColumns` (`:508-530`) becomes **mode-aware**: the view
    gains `setShowsLocationColumn(bool)` (a plain flag, default
    false; `setFileModel` sets it false) and `updateColumns` treats
    `LocationColumn` as the give-way chain's **tail** — after
    Extension, so a narrow pane sheds it before any folder column —
    **only while the flag stands**; with the flag off the column is
    hidden and outside the chain. Without the mode check,
    `resizeEvent`'s call (`:532-536`) would un-hide the empty
    Location column in every folder list the moment the pane is
    resized with room to spare — contradicting REQ-FLAT-006 ("a
    folder's own list shall not show the column") and failing AC-012.
    `updateColumns` stays the column's only writer of the hidden
    state: `enterFlat`/`endFlat` flip the flag and call
    `updateColumns()` (§D). Location never joins the chosen-columns
    machinery (§0): not in `fileColumnIds()`, not in the chooser
    menu's loop (`FileView.cpp:303-309` skips it);
  - a `tests/fileview.cpp` slot pins it —
    `aFolderListNeverShowsTheLocationColumn`: with the flag off, a
    folder's list keeps the column hidden through wide and narrow
    resizes and the chooser menu offers no In-folder entry; with the
    flag on, a wide pane shows it and a narrow pane sheds it before
    the folder columns (AC-006's view half);
  - `setFileModel` (`:209-241`): `resizeSection(LocationColumn, 160)`
    beside the Modified width (`:223`), the flag set false — the
    folder default; entering flat shows the column, leaving hides it
    (§D).
- **Sorting by it**: `FileProxyModel::lessThan` gains one branch
  (`FileProxyModel.cpp:107-159`, the column switch), compared
  case-insensitively as the Type column is (`:131-133`); empty
  locations sort first — a root-level file's empty cell sorts before
  any subfolder's path, so an ascending location sort reads shallowest
  first.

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
(`PaneWidget.cpp:165-170`).

## §H File-by-file plan (file:line before the edit; re-read at M0, §0)

| File | Site | Change |
|---|---|---|
| `src/panels/FileModel.h` [MODIFY] | `FileEntry` `:15-27` | `QString location;` — the file's folder relative to a flat list's root; empty in a folder's listing |
| | `enum Column` `:59-66` | append `LocationColumn` before `ColumnCount` |
| | `:132` `load`, `:145-153` state | `load` becomes `protected virtual`; `m_path`, `m_listedPath`, `m_error`, `m_loading`, `m_entries`, `m_generation`, `m_cancel` become protected (the subclass overrides `load` and reads/writes these) |
| `src/panels/FlatModel.h`, `.cpp` [ADD] | new | §C: the walk on its own pool, the batch pulse, the stop flag, `LocationColumn`'s data and header, `setMinSize`/`isCapped`/`stop`, `~FlatModel` stops and waits |
| `src/panels/FileProxyModel.cpp` [MODIFY] | `lessThan` `:107-159` | the `LocationColumn` branch, case-insensitive on `entry->location` (§F) |
| `src/panels/FileView.cpp` [MODIFY] | `rowRect` `:453`, `toggleCurrent` `:960`, `sweepTo` `:989`, `selectRubberRows` `:1014` | the view's own column count instead of `FileModel::ColumnCount` (§F; still compile-time on `main` and on THUMB's branch, §0) |
| | `updateColumns` `:508-530` | mode-aware: Location is the chain's tail only while the flat flag stands; hidden and outside the chain in a folder's list (§F) |
| | `setFileModel` `:209-241` | Location width 160, the flag default false |
| | `buildHeaderMenu` `:293-327` | the chooser's column loop skips `LocationColumn` (§0, §F) |
| `src/panels/PaneWidget.h` [MODIFY] | beside `:186` `refresh`, `:198` `toggleFolderSizes` | the flat API of §D; `FlatKind`, `m_flat`, the snapshot members |
| `src/panels/PaneWidget.cpp` [MODIFY] | ctor `:226`, `:254-262` | `m_flat` made and wired (`listingFinished`/`Failed` → the guarded flat restore + status) |
| | `loadTab` `:1246-1271` | `endFlat()` first (§D) |
| | `refresh` `:1322-1336` | the flat branch: snapshot, `m_flat->reload()`, remember guarded |
| | `escapePressed` connect `:435-441` | end the flat list first |
| | `clipboardChanged` `:1681-1686` | `m_flat->setCutPaths(...)` beside the folder model's |
| | `updateStatus` `:1926-1988` | the flat branch and the M clause (§D) |
| | new | `enterFlat`/`endFlat`/`findBigFiles`/`setShowsBigFiles`, the local `sizeInBytes` helper (the `SearchWindow.cpp:65-89` rules) |
| `src/app/MainWindow.h` [MODIFY] | `Actions` `:25-76` | `QAction *flat`, `*bigFiles` |
| `src/app/MainWindow.cpp` [MODIFY] | actions, beside `:414-422` | `a.flat` ("Flat view", `Ctrl+B`, checkable, icon `list-tree`, `toggleFlat`), `a.bigFiles` ("Find big files", no key, checkable, icon `arrow-down-wide-narrow`, on: `findBigFiles`, off: `setShowsBigFiles(false)`) |
| | Go menu `:628-645` | after `typePath` (`:634`): separator, the two actions |
| | `menuActions` `:550-555` | the two appended (the pane context menu, empty lists included) |
| | `refreshActions` `:891-893` | the two `setChecked` from the pane |
| `src/app/Settings.h` [MODIFY] | beside `:75-81` | `bigFilesMinBytes()` / `setBigFilesMinBytes(qint64)` |
| `src/app/Settings.cpp` [MODIFY] | beside `:151-174` | key `files/bigFilesMinBytes`, default 100 MiB, clamp ≥ 0, written through (the per-pane key pattern) |
| `src/tools/FileSearch.h` [MODIFY] | `Query` `:21-78` | `bool skipBundles = false;` (§G) |
| `src/tools/FileSearch.cpp` [MODIFY] | enqueue `:423-425` | the skip condition |
| `resources/icons/list-tree.svg`, `arrow-down-wide-narrow.svg` [ADD], `resources/resources.qrc` [MODIFY] | the Lucide set (`LICENSE.lucide`) | the two icons, listed as their neighbours are |
| `CMakeLists.txt` [MODIFY] | `APP_TESTS` `:149-151` | `flatmodel` appended → 19 |
| `tests/filesearch.cpp` [MODIFY] | slots `:74-84` | +1 slot (§I) |
| `tests/fileview.cpp` [MODIFY] | slots `:332-357` | +2 slots (§I) |
| `tests/panewidget.cpp` [MODIFY] | slots `:408-501` | +11 slots (§I; the M0 spike is one of them) |
| `tests/mainwindow.cpp` [MODIFY] | slots `:172-253` | +2 slots (§I) |

Expected NOT modified (re-checked at M0): `src/panels/FileModel.cpp`
(the base's unknown-column branches already answer empty,
`:403-404`, `:459-460`, `:482-483`; `fileColumnIds()` `:52-59` gains
no `location` id — §0), `FileProxyModel.h`, `FileView.h`,
`PathBar.{h,cpp}`, everything in `src/ops/`, `src/viewer/`, `src/app/
Theme*`, `Icons`, `main.cpp`, `README.md` (sync phase).

## §I The tests (RED -> GREEN) and the expected totals

Fixtures as the house has them: `tests/flatmodel.cpp` builds folders
with `makeFolder`/`writeFile` (`tests/helpers.h:22-31`) and drives the
model directly, waiting with a `waitListed`-shaped helper on
`!isLoading()` (15 s deadline, `tests/helpers.h:53-60`); the pane
slots use the `tests/panewidget.cpp` fixture (`:84-144`, its
`OperationRunner` spy at `:91`) and `ScriptedDialogs`
(`tests/helpers.h:90-132`); the mainwindow slots use its fixture
(`:95-153`) and the clean-settings store redirect (`:258`). Menus are
never `exec`ed: the Go-menu slot asserts the actions and triggers
them; the ask is scripted. No slot waits on a wall-clock figure;
arrival is `QTRY_*` liveness.

| Milestone | AC | Slot (program) |
|---|---|---|
| M0 | AC-006 | `aFiveColumnSourceMarksAndOutlinesWholeRows` (fileview) |
| M0 | — | `thePaneSurvivesASourceSwap` (panewidget; the spike — see §J) |
| M1 | AC-002 | `theFlatListHoldsEveryFileUnderTheFolder` (flatmodel) |
| M1 | AC-004 | `resultsArriveWhileTheWalkGoes` (flatmodel) |
| M1 | AC-003 | `theWalkSkipsWhatBundlesHold` (filesearch), `bundlesAreNotLookedInto` (flatmodel) |
| M1 | AC-006 | `theInFolderColumnSaysWhereEachFileIs` (flatmodel), `aFolderListNeverShowsTheLocationColumn` (fileview) |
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
2026-12-05** — first at the plan's tree (`research.md` §6), then
re-measured at this revision on `main` at `9bdc7f4`, after COLS-001
and TABS-001 added slots to `fileview`, `panewidget` and `mainwindow`
(`0 failed, 0 skipped` each; the fixture-counting note of the house
applies — Qt counts `initTestCase` and `cleanupTestCase` beyond the
slots):

| Program | Slots now | Totals before | Slots after | Totals after |
|---|---|---|---|---|
| `test_filemodel` | 11 | **13** | 11 | 13 |
| `test_fileview` | 23 | **25** | 25 | 27 |
| `test_panewidget` | 64 | **66** | 75 | 77 |
| `test_mainwindow` | 56 | **58** | 58 | 60 |
| `test_filesearch` | 10 | **12** | 11 | 13 |
| `test_flatmodel` (new) | — | — | 6 | 8 |

Suite: `ctest` **18** programs today, all green → **19** after. The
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
  rows, the filter field narrows it, and the operations gate is
  asserted to stay true **because it reads the folder model's
  `listedPath`, which the swap never touches** (`showsTheFoldersRows`
  `:464-467` on `m_model`, ctor `:218` — the stub's `listedPath` is
  not what the gate reads, §B); swapping back leaves the folder's
  list, cursor and marks as they were. **Expected possibly green as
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
  `14`.
- **M2 — the pane mode.** `enterFlat`/`endFlat`, the `loadTab`
  funnel, the Esc branch, the refresh branch with the snapshot
  restore, the status branch, the clipboard dimming, `updateStatus`'s
  M clause. Seven panewidget slots green (`test_panewidget`
  `Totals: 74`: 66 + the M0 spike + these seven).
- **M3 — results as files.** The slots that work the results: open,
  copy/move to the other pane, drag out (the `RecordingView` shape,
  `tests/fileview.cpp:30-47`), context menu, trash with the re-walk
  and the by-path restore. Two panewidget slots green
  (`test_panewidget` `76`).
- **M4 — Find big files and the window.** The ask + `Settings` +
  biggest-first (the §E mechanism M0 chose), the two actions, the Go
  menu, the context-menu entries, `refreshActions`, the icons.
  `test_mainwindow` `Totals: 60`; `bigFilesListsTheBiggestFirst`
  (RED written here, GREEN with §E's mechanism) takes `test_panewidget`
  to `Totals: 77`.
- **M5 — build and verification.** The §K checks, the evidence in
  `progress.md` §E.2/§E.3.

## §K Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| flatmodel | `QT_QPA_PLATFORM=offscreen ./build/bin/test_flatmodel 2>&1 \| grep Totals` | `8 passed, 0 failed, 0 skipped` |
| filesearch | same for `test_filesearch` | `14 passed, 0 failed, 0 skipped` |
| fileview | same for `test_fileview` | `27 passed, 0 failed, 0 skipped` |
| panewidget | same for `test_panewidget` | `77 passed, 0 failed, 0 skipped` |
| mainwindow | same for `test_mainwindow` | `60 passed, 0 failed, 0 skipped` |
| Neighbours | `test_filemodel` | `13 passed, 0 failed, 0 skipped` |
| Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | `0 tests failed out of 19` |
| Scope | `git diff --name-only -- src tests CMakeLists.txt resources` | exactly §N |
| Frozen code | `git diff --stat -- src/ops src/viewer src/tools/Checksums.cpp src/tools/DuplicateFinder.cpp resources/README*` | empty |
| A pane untouched by the modes | `git diff src/panels/FileView.cpp \| grep '^[+-]'` | only the §F sites |

## §L Hazards and their handling

- **H-1 The tree moves under the plan.** COLS-001 and TABS-001 are
  merged into `main` (§0); THUMB-001 is in its sync phase on
  `WT-thumb-images` (15 commits ahead) and merges before this run
  starts; UNDO-001 is being run on `WT-undo-history` and — beyond
  `src/ops`, which this SPEC does not touch — edits `PaneWidget.{h,cpp}`,
  `MainWindow.{h,cpp}`, `tests/panewidget.cpp` and `CMakeLists.txt`,
  all of which this SPEC touches (branch diff read 2026-12-05). §0 is
  the rule: cite `main` as found, re-read every line at the start of
  the run, compose the enum and the give-way chain with whatever
  stands. The deltas of §I are the claim; absolutes re-measured.
- **H-2 Insertion order under a sort** (`research.md` §9 item 2): M0
  probes it before M4 sorts; the fallback mechanism is designed (§E),
  costs one pane call, and is recorded as a deviation if taken.
- **H-3 Re-walk storms.** The watcher is non-recursive (it watches the
  folder's direct entries only, `PaneWidget.cpp:1254-1261`), so ambient
  changes trigger re-walks rarely; each is debounced (150 ms,
  `:129`) and stoppable. If a burst-y root still makes flat unusable,
  the [NEEDS CLARIFICATION] alternative (static snapshot) is the
  fallback, and it is the owner's call.
- **H-4 Menus and dialogs block tests.** Nothing `exec`s: the Go-menu
  slot triggers the actions; the big-files ask goes through
  `ScriptedDialogs` (`tests/helpers.h:90-132`); the copy-or-move drop
  question is already scripted in the pane fixture's precedent slots.
- **H-5 Stale rows.** A file can vanish between walk and act (moved by
  another program): the operation works on absolute paths and reports
  like any file operation; the `OperationRunner::finished` hook
  (`MainWindow.cpp:177-180`) re-walks the flat list, which then tells
  the truth. What `FileOps` does with a missing trash path is not
  traced here (`research.md` §13) — the re-walk bounds the damage
  either way; AC-009 exercises the vanishing row explicitly.
- **H-6 Baselines drift.** Other SPECs add slots to `panewidget` and
  `mainwindow` in the same window (the roadmap's Stage F rows);
  M0 re-measures, the deltas are what is claimed.
- **H-7 The enum and the sites are contested.** COLS-001's appends
  (Created, Extension) are already in the enum this plan reads; this
  SPEC appends `LocationColumn` the same way. THUMB-001's branch
  reworks `FileView` heavily (tile look) but leaves the four
  compile-time column-count sites standing (read on
  `WT-thumb-images`); its merge will move the cited lines — §0's
  re-read composes, and the Location branch of `updateColumns`
  (§F) hangs off the flag, not off the chain's contents.
- **H-8 `init()` of `test_mainwindow` clears settings before every
  slot** (`tests/mainwindow.cpp:173-174`, the store redirect at
  `:258`); the remembered-size slot
  writes and cleans after itself, as `tabsAndDividerAreSavedOnClosing`
  does.
- **H-9 Windows knows no bundles.** `QFileInfo::isBundle()` is a
  macOS report; the skip slots assert the macOS skip and, on Windows
  (`Q_OS_WIN` branch), that the same walk descends — the honest
  difference, not a skip-with-a-lie.
- **H-10 Drag tests offscreen.** Drags are recorded, not run: the
  flat drag slot rides the fixture's `RecordingView` pattern
  (`tests/fileview.cpp:30-47`) or the pane's existing drop slots'
  `QMimeData` construction, whichever the run finds cheaper.

## §M Residual risks (not fixed here)

- Dragging a flat row onto the flat list itself is refused (the
  source format names the root as the drag's origin and the target is
  the root — `FileView.cpp:417-421`, `dropIsPossible`): consistent
  with a folder's list, but it forgoes "move this deep file into the
  root" by drag. F5/F6 and the clipboard do it. Accepted; noted for
  the review.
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
  start here — and with it the true gate story: operations stay
  enabled while a source stands because the pane's folder model
  (`m_model`) is untouched, not because the source's `listedPath`
  satisfies the gate.
- `@MX:WARN` above `FlatModel::load`: sets `m_listedPath` at once —
  it feeds `FileProxyModel::folder()` (`FileProxyModel.cpp:64-68`),
  i.e. the drop target (`FileView.cpp:1043-1048` answers the proxy's
  folder) and anything else that asks the proxy for "the folder";
  keep it equal to the walk root or drops land in a stale folder. It
  does **not** gate the pane's operations: `showsTheFoldersRows()`
  (`PaneWidget.cpp:464-467`) reads the folder model's `listedPath`,
  which a source swap never touches — `@MX:REASON:` the operations
  are path-driven and stay enabled while the folder model holds the
  folder shown.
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
  on a dead source, and only `endFlat` runs the folder's restore
  itself, because no `listingFinished` fires on exit (§D).
- `@MX:WARN` above the pane's `refresh()` flat branch: it must not
  call `rememberSelection` while flat — the flat rows would overwrite
  the folder's remembered cursor and marks (`PaneWidget.cpp:1338-1348`) —
  and the flat `listingFinished` connect stays guarded with
  `showsFlat()` so a walk's end after `endFlat` cannot mark the
  folder's list (§D).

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

The roadmap proposed M; the honest estimate is **L**: §N names 5 new
files and 17 modified ones (22 touched — over M's 15-file band), with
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
