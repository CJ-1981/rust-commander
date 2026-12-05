# SPEC-FLAT-001 — Research

Date: 2026-12-05; **revised the same day** after plan-audit iteration
1. Line numbers were those of `main` at `46cf3fd` when first written;
**at the revision they were re-pinned to `main` at `9bdc7f4`, where
SPEC-COLS-001 (`7e5cc5d`) and SPEC-TABS-001 (`efb7a99`) have merged**
— the citations below name that tree. Citations of SPEC-THUMB-001's
code are read on `WT-thumb-images` and say so. Each section says how
it was established: **[code]** read in
this repository; **[run]** measured by running an existing test binary
offscreen (no build); **[Qt docs]** from the Qt documentation from
memory, not probed; **[not verified]** could not be established in the
plan phase.

## 0. State of the tree [code]

- **At the plan's first writing** HEAD was `46cf3fd`; the roadmap's
  Crossing out rows claimed COLS-001/TABS-001 merged, but `main`'s
  history carried no implementation commits for them — a contradiction
  recorded here and in the first draft of `plan.md` §0.
- **At the revision (later the same day)** the contradiction is gone:
  SPEC-COLS-001 was merged at `7e5cc5d` (the Created and Extension
  columns, the chosen-columns machinery) and SPEC-TABS-001 at
  `efb7a99` (tab menus; `PaneWidget`, `MainWindow`, `Settings`,
  `FileView`, three test programs); HEAD is `9bdc7f4` ("Roadmap:
  SPEC-THUMB-001 taken on for its sync and merge"). **SPEC-THUMB-001
  is not merged**: it stands on `WT-thumb-images`, 15 commits ahead,
  in its sync phase and about to merge (branch diff read, §7).
  SPEC-UNDO-001 is being run on `WT-undo-history` (it touches
  `src/ops`, `PaneWidget`, `MainWindow`, `tests/panewidget.cpp`).
- The code now on `main` has **six** columns (`FileModel.h:59-66`)
  and no `FileView::setLook` (that is THUMB's, on its branch only).
  `plan.md` §0 names what this SPEC builds on that is already on
  `main` and what still waits for THUMB-001's merge.
- `origin/main` is far behind (`ab70298`, the 0.3.1 release); this
  checkout's local `main` is the live history.
- Modified at the revision: only `.moai/state/` telemetry (not
  committed) and this SPEC's own folder. No other source file is
  modified in the main checkout; the sibling work happens on its
  branches.

## 1. How a pane shows a list today [code]

- The file list is **not** `QFileSystemModel`. It is a custom table
  model over per-entry records: `FileModel : QAbstractTableModel`
  (`src/panels/FileModel.h:54`), records `FileEntry { name, path, type,
  suffix, size, modified, created, isDir, isSymLink, isHidden }`
  (`:15-27`; `created` is COLS-001's), columns
  Name/Size/Type/Modified/Created/Extension (`:59-66`), roles
  Path/IsDir/IsSymLink/FolderSize/Sort (`:67-73`). The roadmap brief's
  premise ("how a pane can show something other than a
  `QFileSystemModel` folder") is out of date: the pane never showed a
  `QFileSystemModel` list; the tree beside it does
  (`PaneWidget.cpp:361-364`).
- One `FileProxyModel : QSortFilterProxyModel` sits between the model
  and the view (`PaneWidget.h:335`, `PaneWidget.cpp:226`):
  show-hidden and live filter (`FileProxyModel.h:21-26`,
  `filterAcceptsRow` `FileProxyModel.cpp:89-105`), natural sort with
  folders first (`lessThan` `:107-159`), `entry()` maps to source
  (`:58-62`), `indexForPath` (`:82-87`). **It reaches its source only
  through `qobject_cast<FileModel *>(sourceModel())`**
  (`FileProxyModel.cpp:19-21`) — every service it offers (entry,
  folder, isLoading, error, indexForPath, filter, sort) dead-ends on
  that cast (`:61`, `:66`, `:72`, `:78`, `:85`, `:92`, `:110`).
- `FileView : QTableView` holds `FileProxyModel *m_model`
  (`FileView.h:192`) and talks to it by name: `entry(index)`
  (`FileView.cpp:390`, `:399`, `:1035`, `:1046`), `index(row, …)`
  (`:488`, `:989`, `:992`, `:1014`, `:1018`), `folder()` (`:1047`),
  plus the model's own `mimeData` through `model()->`
  (`:1063`). `setFileModel` (`:209-241`) connects the cursor repaint on
  `selectionModel()` (`:216-217`) and hardcodes the header (Name
  stretch, Size 92, Type 196, Modified 136, Created 136,
  Extension 72, `:221-225`).
- Four places in the view assume the compile-time column count:
  `rowRect`'s walk over the columns (`FileModel::ColumnCount` as the
  bound, `:453` — COLS-001 reworked the body to end at the header's
  visually last section), `toggleCurrent`'s range
  `siblingAtColumn(ColumnCount - 1)` (`:960`),
  `sweepTo` (`:989`), `selectRubberRows` (`:1014`). A fifth column on
  the source would fall outside all of them.
- `FileModel::load` is **private and not virtual** (`FileModel.h:132`);
  `setPath`/`reload` call it (`:93-107`). Its worker machinery — the
  generation counter, the cancel flag, the two pools — is private
  (`:145-153`); the listing arrives in ONE reset
  (`FileModel.cpp:109-146`), not in batches.

## 2. What "the folder shown" means to the pane [code]

- The pane's operations never touch rows directly; they read **paths**
  from the view (`selectedPaths` `PaneWidget.cpp:469-472` →
  `FileView.cpp:378-395`; `cursorPath` `:474-477` →
  `FileView.cpp:397-405`) and hand them to `OperationRunner`
  (`deleteSelected` `:1528-1553`, `copyTo`/`moveTo` `:1641-1657`,
  `paste` `:1773-1846`) or `Shell::open` (`openCursor` `:1415-1435`,
  the `openRequested` handler `:419-434` — folder rows navigate,
  packages launch, files open).
- The one gate on all of it: `showsTheFoldersRows()`
  (`PaneWidget.cpp:464-467`) — `m_model->listedPath() == directory()`,
  where `m_model` is the pane's **folder** `FileModel` (ctor `:218`).
  Until the listing of the folder gone to arrives, the old rows are
  shown but nothing may be done to them (`selectedPaths`/`cursorPath`
  return empty, `:469-477`).
- `directory()` is `tab().path` (`:456-459`). Every navigation funnel
  ends in `loadTab()` (`:1246-1271`): `showFolder` (`:1242`), `goBack`
  (`:1283`), `goForward` (`:1299`), `addTab` — via `insertTab` (`:775`)
  —, `closeTab` (`:937`), `setTabStates` (`:983`), and the tab-change
  and reopen roads (`:398`, `:1087`). `loadTab` sets the path bar
  (`:1249`), re-points the watcher at the folder (`:1254-1261`), and
  calls `m_model->setPath(folder)` (`:1265`).
- The watcher + change timer refresh the pane by themselves
  (`:231-235`); `refresh()` (`:1322-1336`) remembers the cursor row
  (`m_lastCursorRow`, `:1332`), sets `m_reloading`, remembers the
  selection and calls `m_model->reload()`. After any operation,
  `OperationRunner::finished` refreshes **both** panes
  (`MainWindow.cpp:177-180`).
- `rememberSelection` keys the marks by `m_model->path()`
  (`:1338-1348`); `restoreSelection(folder)` brings them back by path
  through `m_proxy->indexForPath` (`:1350-1412`). A path that is not in
  the listing finds no index and is dropped; what is left restores the
  cursor to row 0 or `m_lastCursorRow` (`:1393-1411`).
- `updateStatus` (`:1926-1988`) counts rows through the proxy
  (`:1931-1946`), sums selected sizes through `SortRole`
  (`:1953-1978`), and says "N of M shown" against `m_model->rowCount()`
  (`:1950`) — the **folder's** row count, which would lie while a
  result list is shown.
- `pasteTarget()` pastes into the folder shown, or a single selected
  folder (`:1754-1765`). `dropTarget` in the view drops on a folder row
  or the model's folder (`FileView.cpp:1043-1048`).
- Cut dimming is a model feature: `setCutPaths` → dimmed icons by path
  (`FileModel.cpp:285-301`, the `DecorationRole` branch `:422`).
  `clipboardChanged` feeds it (`PaneWidget.cpp:1681-1686`).

## 3. The walk that exists [code]

- `src/tools/FileSearch.{h,cpp}` is a complete, worker-safe recursive
  walk: `Query` with `folders`, `name`, `What::Files`, `minSize`/
  `maxSize`, `includeHidden`, `recursive`, `maxResults`
  (`FileSearch.h:21-78`); results as `Match { path, folder, name, size,
  modified, isDir, hidden, … }` (`:87-105`); a `Callback` called on the
  worker thread with progress in between (`:116`); a shared
  `std::atomic<bool> &stop` checked every folder and every 256 entries
  (`:27`, `:351-357`, `:405-411`); a `Summary` that says `stopped` /
  `capped` (`:119-126`). Breadth-first, links to folders not followed,
  depth capped at 64 (`:22`, `:359-377`, `:423-425`).
- Nothing in `FileSearch` skips app bundles or packages: every readable
  folder is entered (`:389-395`, `:423-425`). `Query` has no skip hook.
- The batch-arrival pattern exists twice: `SearchWindow` runs the walk
  on `QtConcurrent::run`, a `Shared{QMutex, pending, progress}` channel
  fills on the worker, and a 100 ms `QTimer` (`kBatchEvery`,
  `SearchWindow.cpp:39`, `:212-217`, `:529-545`, `:578-595`) takes the
  batches onto the GUI thread; `FileModel::requestSizeFor` uses its own
  one-thread pool + `QFutureWatcher` (`FileModel.cpp:201-231`).
- `SearchWindow`'s result table (`ResultsModel`/`ResultProxy`,
  `SearchWindow.cpp:95-210`) is a standalone dialog: its rows open
  (`:657-668`) and copy as text (`:670-712`), but are not files to the
  app — no mark, no trash, no drag, no filter field. The brief's "the
  results work like files" is exactly the difference.

## 4. Background hashing and long jobs [code]

- `DuplicateFinder` walks with `std::filesystem`, `kMaxDepth 64`, and
  reports every 64 entries (`src/tools/DuplicateFinder.cpp:26-31`);
  `Checksums` hashes chunk by chunk (`Checksums.cpp:14-16`). Neither
  holds a pane list; both go to windows.
- `OperationRunner` runs one job at a time with a queue, asks questions
  on the GUI thread, and emits `finished()` when an operation is over
  "whether it was stopped, failed or done: what it touched may have
  changed" (`src/ops/OperationRunner.h:22-57`). `FileOps` takes
  absolute paths (`src/ops/FileOps.h:92-103`) — nothing in it depends
  on a "current folder".

## 5. Where the entries come from — entering and leaving flat [code]

- The Go menu is built at `MainWindow.cpp:628-645` (back, forward, up,
  home, type path, volumes, favorites, workspaces, hotlist). Actions
  are made by the `make` lambda with an icon name (`:263`); the
  checkable per-pane switches are `a.hidden`/`a.folderSizes`/
  `a.folderTree` (`:414-422`) and are synced in `refreshActions`
  (`:868-894`, the checks at `:891-893`).
- The pane context menu always exists: `FileView::contextMenuEvent`
  (`FileView.cpp:645`) → `PaneWidget::showContextMenu`
  (`:1919-1924`) → `fillContextMenu` (`:650-658`): the pane's own two
  actions, then the window's `m_actions` list
  (`MainWindow.cpp:550-555`, set via `setMenuActions`). An empty list
  still opens it (the menu is not gated on rows anywhere).
- `PathBar` is fed by `loadTab` (`m_path->setPath(folder)`,
  `PaneWidget.cpp:1249`) and shows the folder's crumbs
  (`PathBar.h:11-27`); a chosen crumb navigates (`:360-361`) — which
  ends in `loadTab`.
- `Esc` in the list emits `escapePressed` (`FileView.cpp:741-743`);
  the pane's handler clears a cut (`PaneWidget.cpp:435-441`).
- Per-pane, per-session switches follow `m_folderSizes`
  (`PaneWidget.h:364`, setters `PaneWidget.cpp:1581`, `:1621`),
  nothing stored.
- Settings are one INI store with write-through setters
  (`Settings.h:44-81`; `storeIn` `Settings.cpp:41-46`); per-pane keys
  like `panes/<n>/tabs` exist (`Settings.cpp:128-133`, the columns
  keys at `:151-174`). The remembered
  big-file size wants one global key.

## 6. Tests [run] and [code]

- Slot counts, read from the source at the revision:
  `tests/filemodel.cpp` 11 slots (`:37-51`), `tests/fileview.cpp` 23
  (`:332-357`), `tests/panewidget.cpp` 64 test slots (`:408-501`,
  `initTestCase` at `:409` the only fixture), `tests/mainwindow.cpp`
  56 test slots (`:172-253`; `initTestCase` `:173` and `init` `:174`
  are fixtures), `tests/filesearch.cpp` 10 (`:74-84`). TABS-001 and
  COLS-001 added slots to `fileview` (+7), `panewidget` (+17) and
  `mainwindow` (+7) since the first writing.
- **Measured by running the existing binaries offscreen**
  (`QT_QPA_PLATFORM=offscreen ./build/bin/test_<name>`; first at the
  plan's tree, **re-measured at the revision on `main` at `9bdc7f4`**):
  `test_filemodel` **13**, `test_fileview` **25**, `test_panewidget`
  **66**, `test_mainwindow` **58**, `test_filesearch` **12** — all
  `0 failed, 0 skipped`. Qt's framework counts fixtures beyond the
  slots (the house pattern: 23 slots → 25). The full suite:
  `RC_TEST_TRASH=1 ctest …` — **18 programs**
  (`CMakeLists.txt:149-151` lists the names; timeout 60 s at `:145`;
  offscreen env at `:155`).
- Fixtures: `tests/fileview.cpp:51-111` (its `RecordingView`
  `:30-47`) — a temp folder with two folders
  and ten files, model+proxy+view; helpers
  `writeFile`/`makeFolder`/`waitListed`/`names`/`rowOfName`
  (`tests/helpers.h:22-77`) and `ScriptedDialogs`
  (`tests/helpers.h:90-132`). `tests/panewidget.cpp:84-144` — a pane in
  a window over `<temp>/home/a` (holds folder `b/c`, files `one.txt`,
  `two.txt`, `b/three.md`), with its own `OperationRunner` and a
  `QSignalSpy` on `finished` (`:91`).
- `tests/filesearch.cpp` drives the engine directly and the window
  (`theWindowSearchesAndLists`), with `Query` fixtures — the shape the
  new model's tests can reuse.

## 7. SPEC-THUMB-001, read from its branch [code]

`git diff main...WT-thumb-images -- src tests CMakeLists.txt` (read
2026-12-05): new `src/ops/Thumbnails.{h,cpp}`,
`src/panels/GridProxyModel.{h,cpp}`, `tests/thumbnails.cpp`; heavy
edits in `FileView.{h,cpp}` and `PaneWidget.{h,cpp}`. The decisions it
bakes in, which this SPEC builds on and must not break:

- **`FileView` stays the single view class of a pane** (its `spec.md`
  §D); a grid proxy (`GridProxyModel`, a one-column
  `QSortFilterProxyModel`) sits **between `FileProxyModel` and the
  view** in the tile look. The view gains `setLook(Look)`,
  `fileIndexOf` / `viewIndexOfFile` / `viewIndexOfPath` / `entryOf`,
  `bindSelectionModel()` (the selection-model connections live there
  and nowhere else, re-made after every `setModel`), the path-based
  trio `setMarkedPaths` / `setCurrentPath` / `scrollToPath`, and the
  view-level signals `cursorChanged()` / `selectionChanged()`
  (`FileView.h` diff hunks). It never swaps to a second view.
- `PaneWidget` moves its status-line connections from the selection
  model to the view's signals and keeps cursor/marks by path
  (`PaneWidget.cpp` diff; today `PaneWidget.cpp:446-450`).
- Its tests pin the details look's 16 behaviours
  (`tests/fileview.cpp` on the branch: 23+ slots).

What this SPEC must not break: the tile look over the flat list
(the grid proxy hangs off `m_proxy` and is source-agnostic), the
path-based restore trio (it is exactly the restore a flat re-walk
needs), and `bindSelectionModel`'s rule that connections to the
selection model are made after every `setModel` — under this SPEC the
view's model never changes, so none of THUMB's seams is stressed.

## 8. The candidates for "how a pane shows a non-folder list" [code]

Weighed against §1-§2:

- **(a) A second source pair the pane switches to** (the view is
  re-pointed with `setFileModel(flatProxy)`): the swap resets the
  view's model — `setModel` installs a new selection model, exactly the
  dead-connection hazard THUMB-001 just built `bindSelectionModel` to
  survive for one swap (`FileView.cpp:216-217`,
  `PaneWidget.cpp:446-450`); `setFileModel` also re-runs header widths
  and sorting (`:209-241`). Two full model+proxy pairs per pane, every
  pane entry point branching on the mode. It keeps `FileProxyModel`
  untouched only if the flat pair is also a `FileProxyModel` over a
  `FileModel` — which inherits (9)'s constraint anyway.
- **(b) Rows injected into the folder's `FileModel`/`FileProxyModel`**:
  breaks the model's own invariants — `listedPath` ("the entries are
  those of this folder", `FileModel.h:80-83`), `rowOf`/`restoreSelection`
  over a mixture, `m_sizeRequests`, the watcher contract, and
  `pasteTarget`'s "rows are children of the shown folder" reading
  (`PaneWidget.cpp:1754-1765`). Rejected: it makes results lie about
  being folder content.
- **(c) A different source model under the pane's existing proxy**
  (`m_proxy->setSourceModel(flat)`), the view untouched: the proxy's
  cast (`FileProxyModel.cpp:19-21`) is the one seam; everything above
  it — filter, sort, `indexForPath`, marks, quick search, drag,
  operations — is path-driven over the proxy and survives the swap.
  Requires the flat model to satisfy the `FileModel` contract, i.e. to
  BE a `FileModel` (subclass) or the cast to learn an interface.
  **Chosen** — see `plan.md` §B for the full argument and the M0 spike.

Sub-decision, inheritance vs interface: `FileModel::load` is private
and non-virtual with private worker state (`FileModel.h:132-153`), but
the batched walk does not fit its one-reset `Listing` shape anyway —
the subclass overrides `load` wholesale and reuses the record type, the
row/path services, `setCutPaths`, the icons, `flags`/`mimeTypes`,
`data`'s display switch (its `default:` already returns empty for an
unknown column, `FileModel.cpp:403-404`) and the listing signals. The
interface variant would rework `FileProxyModel`'s cast and declare a
protocol both models implement — cleaner axis for SOURCES that are not
folders on disk (archives, SFTP), more churn now. The plan takes the
subclass and records the interface as the documented extension path
(`plan.md` §B, "what the four dependent SPECs reuse").

## 9. Qt facts this plan leans on [Qt docs] — confirm at M0

- `QSortFilterProxyModel::setSourceModel` re-maps through a model reset
  and clears the proxy's persistent indexes; the **view's** model
  pointer is unchanged, so the view's selection model is not swapped.
  [not verified on a live QTableView]
- With a sort set on the proxy, rows inserted into the source are
  inserted **at their sorted positions** even when
  `setDynamicSortFilter(false)` (dynamic governs re-sorting on
  dataChanged, not insertion). [not verified — this decides the
  biggest-first mechanism; the fallback design is in `plan.md` §E]
- `QFileInfo::isBundle()` reports macOS bundles; on Windows it is
  false for ordinary directories, so the bundle skip is a macOS
  behaviour by construction. [not verified on Windows]
- `QAbstractItemView::sortByColumn` sets the view's sort and updates
  the header indicator when sorting is enabled. [in-repo evidence:
  header clicks do exactly this today, `FileView.cpp:229-230`]
- `QThreadPool` + `QtConcurrent::run` + `QFutureWatcher` + a
  `QMutex`-guarded pending list + a batching timer: the pattern of
  `SearchWindow.cpp:529-545` and `FileModel.cpp:109-146` (in-repo, not
  a doc claim).

## 10. What has to be confirmed first (M0)

1. The source swap under the real pane: a `tests/panewidget.cpp` test
   swaps a five-column-ish source in under `m_proxy` and runs the pane's
   own behaviours (status, operations gate, filter) — RED first, then
   GREEN with the flat model.
2. Insertion order under an active sort with `dynamicSortFilter(false)`
   (§9 item 2) — decides `plan.md` §E's mechanism; recorded in
   `progress.md` before the criteria that depend on it.
3. The runtime column-count conversion on the real view with a
   five-column source: Space marks the whole row, the outline spans it
   (a `tests/fileview.cpp` slot with a local five-column stub model).
4. Which of SPEC-THUMB-001 / SPEC-COLS-001 had merged into the run's
   `main`: every cited line of `plan.md` §H is re-read, and the view's
   four column-count sites are converted here only where they still
   stand.
5. The §6 baselines re-measured on the run's tree (the deltas are the
   claim, not the absolutes).

## 11. Contradictions and differences with the brief

- The roadmap's premise "the panes are built on `QFileSystemModel`"
  (also behind COLS-001's and ARCH-002's notes) is wrong for the list:
  the custom `FileModel` has been the list since the beginning
  (`FileModel.h:54`). The question survives unchanged — "how does a
  pane show a list that is not a folder" — but its answer is model
  work, not a `QFileSystemModel` substitution.
- The roadmap says COLS-001/TABS-001 are merged (§0): the tree says
  not yet. The plan cites `main` as found and handles both futures at
  M0.
- The brief's "a column that says where each file is": `FileSearch::Match`
  already carries `folder` absolute (`FileSearch.h:89`); shown relative
  to the walk root, with the absolute path in the tooltip — the
  SearchWindow column "In folder" (`SearchWindow.cpp:156`) is the
  wording precedent.
- The brief's "Ferry shows up to 20,000" is taken as the cap figure.
- "Skip the inside of app bundles and packages": `FileSearch` has no
  skip hook today (§3); the pane's own package rule is
  `QFileInfo::isBundle()` (`PaneWidget.cpp:165-170`) — one rule, both
  platforms, macOS-effective.
- The SearchWindow results table is NOT a precedent for pane
  integration (§3): its rows are not files to the app. Nothing in it
  needs to change for this SPEC.
- `updateStatus`'s "N of M shown" would read the folder's count while
  flat (`PaneWidget.cpp:1950`) — it gets flat-aware text instead.

## 12. What this SPEC hands the four dependents (not designed here)

BASKET-001, SEARCH-001, ARCH-002, SFTP-001 (roadmap briefs) all wait
for "the non-folder listing of FLAT-001". What they would reuse:

- **The source contract**: a pane list is a `FileModel`(-shaped)
  `QAbstractTableModel` over `FileEntry` records — same columns and
  roles (`FileModel.h:59-73`), same services the proxy and pane call
  (`entry`, `rowOf`, `folder`/`path`, `isLoading`, `error`, the
  `listingStarted/Finished/Failed` signals), the query entered through
  the overridden `load`. Flat view is the first non-folder source.
- **The pane seam**: `PaneWidget`'s flat enter/exit (the `loadTab`
  funnel, the source swap, the status text) is the place a second
  source kind is added; the gate `showsTheFoldersRows` and the
  path-driven operations are what make rows "work like files" wherever
  they live — and the gate's mechanism, stated so a dependent cannot
  inherit the wrong story: it reads the pane's **folder model's**
  `listedPath` (`m_model`, ctor `:218`), which a source swap never
  touches; that is why operations stay enabled while a source stands —
  not because the source's own `listedPath` names the folder (that
  feeds the proxy's `folder()`, i.e. drop targets).
- **The engine**: `FileSearch::search` is a stoppable, capped,
  worker-safe walk with progress — reusable as-is for whole-machine
  search (SEARCH-001) and as the local-disk half of the others.
- Not here: how a source resolves a row that is not a disk path
  (navigate-into-an-archive, a remote folder) — ARCH-002/SFTP-001's
  own question, noted as the contract's open end in `plan.md` §B.

## 13. Confidence and gaps

Confirmed by reading the code: §1-§8, §11-§12 — every cited line read
on `main` at `46cf3fd` when first written and **re-read on `main` at
`9bdc7f4` at the revision** (the re-pinned numbers above), plus the
branch diff of §7 on `WT-thumb-images`.

Measured by running: the §6 totals (first measured on the plan's
binaries, re-measured at the revision on the rebuilt `9bdc7f4`
binaries) and the 18-program suite.

Not confirmed (no build, no run of new code in the plan phase):

- Everything in §9-§10 (the Qt behaviours and the swap mechanics).
- How a 20,000-row insert stream feels onscreen offscreen and on a
  real disk; no timing criterion is fixed beyond liveness bounds.
- Whether `QFileInfo::isBundle()` covers "packages" as the brief means
  them on Windows (it does not — there are none to skip there).
- The exact interaction of the Location column with SPEC-COLS-001's
  chosen-columns machinery, should both land: worked out at M0 from
  what `updateColumns` looks like then (`plan.md` §F).
- Whether trash/move of a row whose file vanished mid-walk reports a
  per-path error quietly or stops the job (`FileOps` behaviour for a
  missing trash path is not traced here); the re-walk on
  `OperationRunner::finished` cleans the list either way.
