# SPEC-DIRCMP-001 — Research

Read on `main` at `46cf3fd` on 2026-12-05, in the main checkout. Every
`file:line` below was read in this session. The lines are to be re-read
at the start of the run: `SPEC-THUMB-001` is still running on
`WT-thumb-images` and moves lines this SPEC builds beside (§8).

Brief (`.moai/plans/roadmap.md`, "DIRCMP-001 — Compare folders (M)"):
what is missing or newer on either side of two folders gets selected in
both panes; a summary window; compare by content. **Where:** a new tool
in `src/tools/`, beside `LineDiff` and `Checksums`. **Depends on:**
nothing beyond stage A — read as "no SPEC must land first", but the
selection seam this SPEC uses is being reshaped by the unmerged
`SPEC-THUMB-001` (§8), so the run waits for it.

## §1 The tools, and the shapes to follow

- **The compare of two texts** lives in `LineDiff` (a namespace of plain
  functions, `src/tools/LineDiff.h:10-81`) and `CompareWindow` (a
  `QDialog` with a static `open(...)` factory that shows and deletes
  itself on close, `src/tools/CompareWindow.h:22-35`,
  `CompareWindow.cpp:247-260`, `WA_DeleteOnClose` at
  `CompareWindow.cpp:266`). It refuses non-text files by a zero byte in
  the first 8 KiB (`looksBinary`, `CompareWindow.cpp:51-54`). It is a
  file compare only; there is no folder compare anywhere (grepped
  `FolderCompare|compareFolders|Compare folders|folder compare` in
  `src/`, `tests/`, `README.md`: nothing).
- **The namespace-engine pattern** — a tool is a namespace of plain
  functions with `Options` / `Progress` / `Result` structs and an
  `std::atomic<bool> &stop` parameter, no window inside, so it can run
  on a worker thread: `FileSearch` (`src/tools/FileSearch.h:15-147`:
  `Query`, `Match`, `Progress`, `Summary`, `validate`,
  `search(query, callback, stop)` at `:147`) and `DuplicateFinder`
  (`src/tools/DuplicateFinder.h:15-110`: `Options`, `Progress` with two
  stages, `Result` with `stopped`, `find(options, stop, report)` at
  `:80`). The windows that drive them are separate classes:
  `DuplicatesWindow`, `SearchWindow`.
- **The worker-thread pattern** is `DuplicatesWindow::startScan`
  (`src/tools/DuplicatesWindow.cpp:1146-1185`): a
  `std::shared_ptr<std::atomic<bool>> m_stopFlag` (`:1162`, declared
  `DuplicatesWindow.h:168`), a `QFutureWatcher<df::Result>` whose
  `finished` lambda takes the result and deletes the watcher
  (`:1163-1170`), a report lambda that hops to the GUI thread with
  `QMetaObject::invokeMethod(this, …, Qt::QueuedConnection)`
  (`:1171-1175`), and
  `watcher->setFuture(QtConcurrent::run([…]() -> df::Result { … }))`
  (`:1176-1178`). `stopScan` only sets the flag (`:1187-1192`). The
  destructor sets the flag and **waits** for the watcher so the window
  is never destroyed under a reporting thread
  (`DuplicatesWindow.cpp:943-956`). `Qt6::Concurrent` is already linked
  (`CMakeLists.txt:78`).
- **The listing primitive of the engines** is `std::filesystem`, not
  `QDir`: `namespace fs = std::filesystem` (`DuplicateFinder.cpp:16`),
  `fs::directory_iterator` walked with a `system_error` check
  (`FileSearch.cpp:390-402`), attributes through `QFileInfo`
  (`DuplicateFinder.cpp:292-295` — `fileName()`, size,
  `lastModified()`). Progress is reported every 64 entries
  (`kEntriesPerReport`, `DuplicateFinder.cpp:23`), and reads go in
  1 MiB chunks (`kChunkSize`, `DuplicateFinder.cpp:20`).
- **Summary strings** have a house shape: `Checksums::summary` —
  "18 OK, 1 different, 2 missing" (`src/tools/Checksums.h:136`,
  `Checksums.cpp:594`); `CompareWindow::compare` writes
  "%1 differences: %2 removed, %3 added." into a status label
  (`CompareWindow.cpp:428-442`). A bottom `QLabel` with an objectName
  is the test seam (`CompareWindow.cpp:376-378`,
  `DuplicatesWindow::statusText`).
- **`FileEntry`** (`src/panels/FileModel.h:15-25`) is the pane's record:
  name, path, size, `modified` (`QDateTime`, filled from
  `info.lastModified()` in the listing loop,
  `FileModel.cpp:150`), `isDir`. The listing runs on a worker thread of
  the model's own pool with a shared cancel flag
  (`FileModel.h:120-128`).

## §2 What exists for comparing content, and what does not

- Nothing compares **two named files byte by byte**. The nearest
  neighbours: `DuplicateFinder` hashes candidates by SHA-256 — head
  first (`kHeadSize` 64 KiB, `DuplicateFinder.h:18`), then the whole
  file (`Scan::digest`, `DuplicateFinder.cpp:228-253`) — which finds
  sameness, not the first difference; `Checksums::hashFile` reads in
  chunks with a per-chunk progress report
  (`src/tools/Checksums.cpp:320-341`); `CompareWindow` refuses binaries
  and compares text lines. A byte-by-byte loop (chunked read of both
  files, first differing byte decides) has to be written; it is a
  small function beside the ones above.
- `Checksums::Progress::bytes(done, total)`
  (`Checksums.h:66-76`) is the shape of per-file byte progress; the
  duplicate scan reports whole-file counters
  (`DuplicateFinder.h:50-61`).

## §3 The panes: how a selection is made, and what is missing

- `PaneWidget` (`src/panels/PaneWidget.h:36-273`) owns `FileModel *m_model`,
  `FileProxyModel *m_proxy`, `FileView *m_view` (`:243-245`); the view
  is public as `files()` (`:67`). `selectedPaths()` walks the view's
  selection (`PaneWidget.cpp:414`), `cursorPath()` reads the cursor.
- **There is no "mark these paths" API on a pane.** The one place code
  marks rows after a listing is `PaneWidget::restoreSelection`
  (`PaneWidget.cpp:962-1030`): for every path,
  `m_proxy->indexForPath(path)` (`src/panels/FileProxyModel.cpp:82-89`)
  gives the row; the rows are collected into one `QItemSelection` of
  full-row ranges (`index … index.siblingAtColumn(FileModel::ColumnCount
  - 1)`), selected with `QItemSelectionModel::ClearAndSelect`, the
  cursor set with `NoUpdate` and `scrollTo`. `MainWindow::selectGroup`
  builds the same shape for pattern matches
  (`src/app/MainWindow.cpp:689-719`). A pane seam for the compare's
  marks is this shape lifted into one method.
- `FileView::selectedPaths()` reads `m_model->entry(index)` per row
  (`src/panels/FileView.cpp:211-227`); `FileModel::rowOf(path)` exists
  for the source model (`FileModel.h:71`), but the pane's rows go
  through the proxy, so `indexForPath` is the lookup to use.
- **Name equality**: `FileView::samePath` compares with `kPathCase` —
  `Qt::CaseInsensitive` on Windows, `CaseSensitive` elsewhere
  (`FileView.cpp:41-44`, `:143-146`). That is the house rule for "is
  this the same name"; the compare engine needs the same rule for
  pairing names (an engine-local constant, since the view's is private
  to its .cpp).
- The panes' models refresh themselves on file-system changes
  (`QFileSystemWatcher` wired in `PaneWidget.cpp:209-217`), so marks
  applied right after a compare land on a listing that is current.

## §4 The entry point: where the tool hangs

- Tools are made in `MainWindow::createActions` with
  `make(&a.x, "icon", tr("…"), {keys}, lambda)`; the tool block is
  `MainWindow.cpp:301-326`: multi-rename `:301`, duplicates `:308`,
  search `:311`, checksums `:314` (no key), compare files `:323`
  (`Ctrl+Shift+C`). The File menu lists them at `:549-553`; a new
  action goes after `a.compare` (`:553`).
- The two folders to compare: the active pane's `directory()`, and the
  other pane's — the other pane is found the way `transfer` finds it:
  `from == m_left ? m_right : m_left`
  (`MainWindow.cpp:735-742`). `leftPane()` / `rightPane()` /
  `activePane()` are public (`MainWindow.h:84-87`).
- `DuplicatesWindow::open(startFolder, dialogs, parent)` is the
  factory precedent that pre-fills from a pane
  (`DuplicatesWindow.h:33`, called at `MainWindow.cpp:309`).
- Icons are Lucide SVGs under `resources/icons/`, loaded by name
  through the action's `make(...)` argument. `arrow-left-right.svg`
  exists (listed in `resources/icons/`); no new icon is needed.
- The context-menu list (`MainWindow.cpp:493-496`) and the pane button
  row (`:502-524`) are separate lists; nothing there changes unless the
  owner wants a button.

## §5 What F5/F6 act on

`a.copy` / `a.move` (F5/F6) call `transfer` from the **active** pane
with its `selectedPaths()` (`MainWindow.cpp:283-285` for the keys, the
`make` calls near `:283-290`, `transfer` at `:735-751`): marks in both
panes are exactly what a copy needs — the user clicks a pane (which
activates it) and presses F5. Nothing in the copy path changes in this
SPEC; the marks are its whole interface. The test
`f5CopiesToTheOtherPane` (`tests/mainwindow.cpp:316`) already pins the
copy of a marked selection.

## §6 Tests: the programs, the fixtures, the baselines

- 17 programs, one per file under `tests/`, each with
  `QT_QPA_PLATFORM=offscreen` (`CMakeLists.txt:145-153`); the list is
  the `set(APP_TESTS …)` at `:145-146`. A new tool adds one line there
  and one executable.
- `tests/compare.cpp` is the closest house shape: engine tests first
  (`:61-261`), window tests after (`:263-387`), a `QTemporaryDir` per
  test, `ScriptedDialogs` from `tests/helpers.h:90-132`, accessors on
  the window for the buttons (`CompareWindow.h:42-52`). 12 slots; its
  `Totals` today is 14 (`initTestCase` + `cleanupTestCase` are counted
  by QtTest beyond the slots — measured, see below).
- `tests/mainwindow.cpp`: `Fixture` (`:92-131`) builds a window whose
  left pane shows `<temp>/a` (holds `one.txt`, `two.txt`, `sub/`) and
  right `<temp>/b` (`note.txt`), waits for both listings
  (`settle()`, `:113-119`), and can click a row (`:121-127`).
  Settings are redirected with `Settings::storeIn`
  (`:242`); `init()` clears the store (`:245-249`).
- `tests/panewidget.cpp`: `Fixture` (`:79-137`) builds one pane over a
  temp tree in a shown window; `select(name)` marks one row
  (`:124-129`).
- `tests/helpers.h`: `writeFile` (`:22-26`), `makeFolder` (`:28-31`),
  `setModified` (`:33-39` — sets a file's mtime, what the date tests
  need), `waitListed` (`:53-60`).
- **Baselines, measured on 2026-12-05** by running the binaries in
  `build/bin` (built today, 12:37, matching this tree) offscreen:
  `test_compare` `Totals: 14 passed, 0 failed`; `test_mainwindow`
  `Totals: 51 passed, 0 failed`; `test_panewidget` `Totals: 48 passed,
  0 failed`; the whole suite `ctest --test-dir build --timeout 120` →
  **`100% tests passed, 0 tests failed out of 17`** in 23.4 s.

## §7 Threads, stop flags, and what the UI does meanwhile

- `DuplicatesWindow` disables Compare and enables Stop while scanning
  (`updateControls`), reports progress into a `QProgressBar` in
  indeterminate mode while walking and determinate while reading
  (`showProgress`, `DuplicatesWindow.cpp:1214-1233`), and keeps the
  partial results on a stop (`scanDone`, `:1194-1212` —
  `result.stopped` is remembered and said in the status line).
- `FileModel`'s listing cancel flag is the same shared-atomic idea
  inside a model (`FileModel.h:126`).
- A queued report that arrives after the window died is dropped by
  construction: `invokeMethod(this, …)` with a destroyed receiver does
  not run; the destructor's `waitForFinished()` keeps the *worker* from
  touching freed data (`DuplicatesWindow.cpp:943-956`).

## §8 Branches and SPECs in flight

- **`SPEC-THUMB-001`** is being run on `WT-thumb-images` (worktree
  `../rust-commander-spec-thumb-001`, unmerged). Its diff against
  `main` was read in this session. It touches **`FileView.{h,cpp}`**
  heavily: a `Look` enum (Details/Tiles) and a `GridProxyModel`, and —
  the part this SPEC cares about — **new path-based selection APIs**:
  `FileView::setMarkedPaths(const QStringList &)`,
  `setCurrentPath(const QString &)`, `scrollToPath(const QString &)`
  and the signals `cursorChanged()` / `selectionChanged()`
  (`git diff main...WT-thumb-images -- src/panels/FileView.h`, the
  public block after `currentPath()`). It **rewrites
  `PaneWidget::restoreSelection`** to call those instead of building
  `QItemSelection` ranges, adds `m_lastCursorPath` beside
  `m_lastCursorRow` (`git diff main...WT-thumb-images --
  src/panels/PaneWidget.h`), and adds `Thumbnails`/`GridProxyModel` to
  `CMakeLists.txt` and a `thumbnails` test to `APP_TESTS`
  (the diff's CMakeLists hunks). It does **not** touch
  `MainWindow.{h,cpp}`, `Settings`, or anything under `src/tools/`.
  **Consequence for this SPEC:** the pane seam of REQ-DIRCMP-008 is
  written against THUMB's `setMarkedPaths` — three calls, no
  selection-model arithmetic — and the run waits for THUMB-001 to
  merge. `depends_on: [SPEC-THUMB-001]`.
- **`SPEC-UNDO-001`** (being planned by another session; its `spec.md`
  was read to stay apart) touches `src/ops/*`, the **Edit** menu
  (`MainWindow.cpp:562-569` region), `PaneWidget`'s GUI-thread quick
  ops (`PaneWidget.cpp:1017-1062`) and `MultiRenameWindow`. No overlap
  with this SPEC's files or regions of `MainWindow.cpp` (the tools
  block `:301-326` and the File menu `:549-553` vs UNDO's Edit menu).
  What a later **`SYNC-001`** reuses from this one (the roadmap makes
  DIRCMP-001 a dependency of SYNC-001): the whole `FolderCompare`
  engine — its pairing and verdicts are the first half of a sync —
  plus the recursion it deliberately leaves out, and the
  mark-both-panes seam.
- Four other plans are being written in parallel (CLIPHIST, FLAT,
  PALETTE, and this one — the roadmap's "In progress" table): they
  write only under `.moai/specs/`; no `src/` conflict is possible in
  the plan phase.

## §9 Conventions observed

- SPEC frontmatter: the 12 canonical fields; `status: planned` is what
  the current unplanned SPEC carries (`SPEC-UNDO-001/spec.md:5`);
  `phase` names a release target, never a stage. Sections HISTORY,
  §A…§H; requirements `REQ-<STEM>-NNN` in GEARS form under "§C
  Requirements (GEARS)" with delta markers; acceptance criteria as a
  summary table in `spec.md` and Given-When-Then in `acceptance.md`
  (the TABS-001 form); `### Out of Scope — <topic>` H3 headings with
  `-` bullets.
- Qt floor 6.5 (`CMakeLists.txt:17`), C++20 (`:12`), tested on Qt
  6.10.3 (`README.md:218`).
- CTest timeout 60 s (`CMakeLists.txt:142`) — a test that waits on a
  real long compare must not exist; the engine tests use tiny folders
  and a stop flag the test itself sets.

## §10 Open questions this research leaves to the plan

1. **Hidden entries.** `std::filesystem::directory_iterator` lists
   hidden entries everywhere (unlike `QDir`'s default filters); the
   panes hide them only in the view. Recommendation: the compare
   compares what is on the disk, hidden entries included, with no
   choice about it (a choice would be a second option to test for no
   reason). [NEEDS CLARIFICATION]
2. **Time comparison.** `QFileInfo::lastModified()` returns a
   `QDateTime` that represents the file's mtime instant; `QDateTime::
   msecsTo` compares instants, so files listed on both sides compare
   correctly across time-zone offsets. **Qt fact** (from the
   documentation, not probed): `msecsTo` is exact between two valid
   `QDateTime`s regardless of their time specification. The run
   confirms it first (plan M0); the engine can also compare
   `toMSecsSinceEpoch()` values to make it explicit.
3. **Same content, different dates.** With content compare on, equal
   bytes win over differing dates (the pair is identical) — Total
   Commander's behaviour, and the one that makes the checkbox worth
   having. Decided in the plan (§B), not by the brief.
4. **Symlinks.** A link to a file is listed as a file (that is what
   `QFileInfo` tells); a link to a folder as a folder on its side —
   and since folders are never descended into, no cycle is possible.
   Stated as a constraint; nothing to probe.
5. **The 2-second tolerance** is from the brief (FAT/USB store mtimes
   in 2-second steps). Inclusive (≤ 2000 ms) is the reading that makes
   two copies of the same file identical; the plan pins the exact
   boundary in a test.
