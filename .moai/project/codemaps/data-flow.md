# Rust Commander — Data Flow

## 1. File listing: `FileModel` → `FileProxyModel` → `FileView`

Chain (one per `PaneWidget`, built in `PaneWidget::buildUi`, `src/panels/PaneWidget.cpp:152`):

```
QDir entry list ──(worker: QtConcurrent::run on m_pool, max 2 threads)──► Listing {path, entries, error}
      │                                                                      │ QFutureWatcher<Listing>::finished (GUI thread)
      │                                                                      ▼
      │                                                          FileModel::m_entries  (QAbstractTableModel, FileEntry rows)
      │                                                                      │ source model
      │                                                                      ▼
      │                                                          FileProxyModel (QSortFilterProxyModel)
      │                                                              filterAcceptsRow: hidden flag + filter words
      │                                                              lessThan: folders first, column, natural name order
      │                                                                      │
      │                                                                      ▼
      └──────────────────────────────────────────────────────────►  FileView (QTableView) ◄── PaneWidget owns all three
```

Steps:

1. **Request.** `PaneWidget::showFolder(folder)` → `loadTab()` → `FileModel::setPath(path)` (`FileModel.cpp:63`) → `load(path)` (`:78`). `load` sets `m_path`, clears `m_error`, sets `m_loading = true`, bumps `m_generation` and emits `listingStarted(path)`. The previous entries stay on screen until the new listing arrives.
2. **Read.** `QtConcurrent::run(&m_pool, ...)` (`:116`) checks that the folder exists and is readable, iterates `QDir::entryInfoList()` (`AllEntries | NoDotAndDotDot | Hidden | System`, unsorted), builds a `FileEntry` per item (`QMimeDatabase` for the type text), checks the shared cancel flag every 256 entries, then sorts (folders first, `QCollator` numeric, case-insensitive) so the list does not jump before the view sorts it.
3. **Deliver.** The watcher's `finished` lambda (`:88–115`) drops the result if `generation != m_generation` (a newer request superseded it), otherwise swaps `m_entries` inside `beginResetModel` / `endResetModel`, clears folder sizes when they were marked stale (`reload()` sets `m_sizesStale`), and emits `listingFinished(path)` or `listingFailed(path, error)`.
4. **React.** `PaneWidget` connects `listingFinished` (`PaneWidget.cpp:132`) to restore the selection / cursor for that folder (`restoreSelection`) and to request folder sizes when the switch is on; `listingFailed` → `updateStatus`.
5. **Filter and sort.** `PaneWidget` connects the filter field's `textChanged` to `FileProxyModel::setFilterText` (`PaneWidget.cpp:280`), which splits the text on spaces into `QRegularExpression::fromWildcard("*word*")` terms and re-runs the filter (`beginFilterChange` / `endFilterChange` on Qt ≥ 6.10, else `invalidateFilter` — the only version guard). `setShowHidden` does the same for the hidden flag. Sorting is driven by the view's header through `QSortFilterProxyModel`; `lessThan` (`FileProxyModel.cpp:107`) keeps folders on top in both sort orders and falls back to `QCollator` on the name.
6. **Display.** `FileView` paints rows through the proxy; `PaneWidget::updateStatus` shows the counts.

**Folder sizes.** `FileModel::requestFolderSizes()` (`:179`) / `requestSizeFor(path)` (`:188`, connected to `FileView::sizeRequested`) run `sizeOf` on `m_sizePool` (one thread, separate from listings) and call `setFolderSize` (`:227`), which emits `dataChanged` on the Size and Name columns.

**Outside changes.** `PaneWidget` adds the current folder to a `QFileSystemWatcher` (`PaneWidget.cpp:688–693`); `directoryChanged` starts a single-shot `QTimer` (`kChangeDelay` 150 ms) whose `timeout` is `PaneWidget::refresh` → `FileModel::reload()`.

**Quick search** (`FileView::openQuickSearch`) is view-local: it moves the cursor over rows matching the typed prefix and does not go through `FileProxyModel`.

## 2. A file operation: user action → `OperationRunner` → `FileOps`

Path for copy / move / remove / trash:

```
 user (F5, button, drop, context menu)
   │
   ▼
 PaneWidget::copyToOtherPane() ──emit transferRequested(paths, move)──► MainWindow::transfer(from, paths, move)   [cross-pane]
 PaneWidget::copyTo / moveTo(target)                                                           [same pane / drop]
 PaneWidget::deleteSelected(permanently) ── Dialogs::ask ──► m_runner.remove / trash
   │
   ▼
 OperationRunner::copy/move/remove/trash(sources, target, done = {})
   │  enqueue(Job{title, work-lambda, done})            (OperationRunner.cpp:145)
   │    busy? → m_queue.append(job) and return         (FIFO, one job at a time)
   │    else  → run(job)                                (OperationRunner.cpp:154)
   ▼
 run(job): m_cancelled = false; new QFutureWatcher<QString>; connect finished → completion handler;
           watcher->setFuture(QtConcurrent::run([this, job] { Bridge bridge(this); QString error;
                                                             job.work(bridge, bridge, &error) … }))   [global thread pool]
   │
   │  worker thread                                    GUI thread
   │  ─────────────                                    ─────────
   │  FileOps::copy(sources, target, prompt = bridge, progress = bridge, &error)
   │    for each item:
   │      target exists? → OverwritePrompt::ask(target)  ──────────► OperationRunner::askOnGuiThread(target)
   │                                                              │  lock; if m_abandoned → Cancel
   │                                                              │  QMetaObject::invokeMethod(this, lambda, QueuedConnection)
   │                                                              │      lambda: m_closing ? Cancel : m_dialogs.askOverwrite(target)
   │                                                              │             lock; m_answer = …; m_answered = true; notify_all
   │      ◄── condition_variable wait until m_answered || m_abandoned ┘
   │      Progress::tick(done, total, current)
   │        if m_cancelled → return false (FileOps stops; error stays empty)
   │        elapsed < 400 ms → no window yet
   │        first time ≥ 400 ms → invokeMethod(showProgress)   ─────► new QProgressDialog(title, "Stop", 0..1000),
   │                                                                    window-modal, autoClose/reset off;
   │        then every ≥ 80 ms → invokeMethod(updateProgress) ───► setValue(done*1000/total), label = file name
   │    returns true on success / user stop; false with `error` set on failure
   │  run's lambda: result = error (empty when job.work returned true)
   ▼
 QFutureWatcher<QString>::finished  (GUI thread, OperationRunner.cpp:159–178)
   error = result; delete watcher; m_watcher = nullptr; delete progress dialog;
   if (!error.isEmpty() && !m_closing) m_dialogs.tell(title, error);
   if (job.done) job.done(error);
   emit finished();                       ──► MainWindow: m_left->refresh(); m_right->refresh()   (MainWindow.cpp:116)
   if (!m_queue.isEmpty()) run(m_queue.takeFirst());
```

Cancel paths:

- **Stop button** — `QProgressDialog::canceled` → `OperationRunner::cancel()` → `m_cancelled = true`; the worker sees `tick()` return false at its next report and stops with `error` empty.
- **Destructor** — `~OperationRunner()` sets `m_closing` and `m_cancelled`, sets `m_abandoned` under the mutex, `notify_all()`, then `m_watcher->waitForFinished()`. A blocked overwrite question wakes, returns `Existing::Cancel`, and the job ends without touching dialogs (`showProgress` and the `tell` are guarded by `m_closing`).

Notes:

- The overwrite prompt is the only point where the worker blocks on the GUI thread. `FileOps` itself never blocks on UI; it only calls `OverwritePrompt::ask` and `Progress::tick`.
- `FileOps::copy` merging a folder into a same-named folder asks per existing file unless `SkipAll` / `OverwriteAll` was chosen (`Existing` enum).
- Quick operations bypass `OperationRunner`: `PaneWidget::newFolder` / `newFile` / `renameCursor` call `FileOps::makeFolder` / `makeFile` / `rename` on the GUI thread after asking through `Dialogs::askText` and `FileOps::isAllowedName`.
- `DuplicatesWindow::removeChecked` removes through `FileOps::remove` / `FileOps::trash` on its own worker (`removeMarked`), not through `OperationRunner`.

## 3. Drops and drags

- **Drag out:** `FileView::startDrag` builds `QMimeData` via `FileModel::mimeData` (urls + `dragSourceFormat` = the source folder) and calls `performDrag` (virtual, so tests can intercept).
- **Drop in:** `FileView::dropEvent` (`FileView.cpp:917`) computes the target folder (`dropTarget`: the folder row under the pointer, else the listed folder), checks `dropIsPossible` (no dropping a folder into itself; external URLs accepted), sets `ask` when the data carries `dragSourceFormat` and no modifier chose copy vs. move, and emits `dropped(urls, target, action, ask)`.
- **PaneWidget::dropped** (`PaneWidget.cpp:1108`) converts URLs to local paths and, via a queued `invokeMethod` (so the drag is fully wound down), shows a "Copy here / Move here / Cancel" menu when `ask`, then calls `m_runner.move` or `m_runner.copy`.

## 4. Settings read / write — `Settings` / `QSettings`

`Settings::values()` (`src/app/Settings.cpp:14`) is a function-local `static QSettings` — created on first use with the default format and the organisation / application names set in `main()`. `Settings::storeIn(folder)` (`:6`) must be called before first use: it switches the default format to `IniFormat` and points `UserScope` and `SystemScope` at `folder` (used by `main.cpp --render` and by `tests/mainwindow.cpp`, `tests/panewidget.cpp`).

| Key | Type (default) | Accessor | Read by | Written by |
|---|---|---|---|---|
| `appearance/theme` | string (`System`) | `themeMode()` / `setThemeMode()` | `main.cpp`, `MainWindow` (theme menu check state) | theme menu handler |
| `appearance/scheme` | string (`default`) | `scheme()` / `setScheme()` | `main.cpp`, `MainWindow` | theme menu handler |
| `appearance/textScale` | double (1.0) | `textScale()` / `setTextScale()` | `MainWindow` ctor, `zoomText` | `zoomText` |
| `files/showHidden` | bool (false) | `showHidden()` / `setShowHidden()` | `PaneWidget` | — (`setShowHidden` has no caller) |
| `files/folderTree` | bool (false) | `folderTree()` / `setFolderTree()` | `PaneWidget` | `PaneWidget::setShowsFolderTree` |
| `cmdline/history` | string list | `commandHistory()` / `setCommandHistory()` | `MainWindow` (Ctrl+K, after a command) | `MainWindow::runCommandLine` (≤ 30 entries) |
| `updates/checkOnStart` | bool (true) | `updatesAtStart()` / `setUpdatesAtStart()` | `MainWindow` (menu check state only) | Help-menu toggle |
| `panes/0/tabs`, `panes/1/tabs` | string list | `tabPaths(pane)` / `setTabPaths()` | `MainWindow` ctor (`startFolders`), `main.cpp --render` | `MainWindow::closeEvent`, `main.cpp --render` |
| `bookmarks/items` | array of `name` / `path` | `bookmarks()` / `setBookmarks()` | `MainWindow::fillFavorites`, `addFavorite` | `addFavorite`, `removeFavorite` |
| `layout/window` | byte array (`saveGeometry`) | `saveLayout()` / `restoreLayout()` | `MainWindow` ctor | `MainWindow::closeEvent` |
| `layout/divider` | byte array (`QSplitter::saveState`) | same | `MainWindow` ctor | `MainWindow::closeEvent` |

Flow: **read** at start — `main()` reads theme + scheme; `MainWindow` ctor reads tab paths, layout, text scale, scheme, theme mode, updates-at-start. **write** at exit — `MainWindow::closeEvent` (`src/app/MainWindow.cpp:862`) first closes every child `ViewerWindow` (`saveIfAsked`; an editor that refuses to close cancels the close), then `setTabPaths(0/1)`, then `saveLayout(this, m_splitter->saveState())`. Preferences are written when changed. `QSettings` syncs on destruction / periodically.

Not persisted: the active pane, current tab index, per-tab history and selection (in-memory `Tab::history`, `m_remembered`), the live filter text, the folder-sizes switch.

## 5. Update check flow — `Updater`

```
 Help ▸ "Check for updates…"                                     Updater::check(parent)        (Updater.cpp:81)
 (no startup path: checkQuietly() has no caller,                  Updater::checkQuietly()       (:86)
  updatesAtStart() is never read to start a check)
   │
   ▼
 report(parent, …, quiet)                                                        (:91)
   new QNetworkAccessManager(this); GET kReleasesUrl
     headers: User-Agent "Rust Commander", Accept "application/vnd.github+json"
   reply finished:
     error?        → quiet ? nothing : QMessageBox::warning
     JSON          → tag_name → latest (leading "v" removed); body → notes; assets[]
     asset         → first whose name contains "-macos" (or "-windows" on Windows) and ends ".zip"
                     → assetName, browser_download_url, digest
     not newer?    → quiet ? nothing : QMessageBox::information("This is the newest version")
     newer         → non-modal QDialog: headline, first 600 chars of notes (HTML-escaped),
                     [Install now] [Open the releases page] [Later]
                       Open page → QDesktopServices::openUrl(github.com/…/releases/tag/<tag>), reject
                       Install  → accept → install(parent, latest, assetName, assetUrl, digest)
   │
   ▼
 install(parent, version, assetName, assetUrl, digest)                           (:179)
   QProgressDialog("Downloading …", "Cancel", 0..total, minimumDuration 300 ms)
   GET assetUrl (NoLessSafeRedirectPolicy); downloadProgress → setValue; canceled → reply->abort()
   reply finished:
     payload = readAll()
     error and not canceled → QMessageBox::warning, stop
     got      = SHA-256(payload) hex
     expected = digest after the first ':'      (GitHub "sha256:<hex>"); empty when the asset has no digest
     expected non-empty and got != expected → warning "does not match the release's checksum", stop
     work = TempLocation + "/rust-commander-update"; removeRecursively(work); mkpath(work)
     write payload to work/<assetName>          (whole archive in memory)
     macOS:    write work/install.sh:
                 ditto -x -k "<archive>" "<work>"; sleep 1; rm -rf "<installDir>/rust-commander.app";
                 ditto "<work>/rust-commander.app" "<installDir>/rust-commander.app"; open "<target>"
               QProcess::startDetached("/bin/bash", {script})
     Windows:  write work/install.ps1:
                 Expand-Archive → stage; Stop-Process rust-commander; Copy-Item stage\* → installDir;
                 Start-Process rust-commander.exe
               QProcess::startDetached("powershell", {-ExecutionPolicy Bypass -File script})
     QApplication::quit()
```

`currentInstallDir()` (`Updater.cpp:42`): on macOS the folder holding the bundle (three `cdUp()` from `applicationDirPath`), on Windows the executable's folder. The helper script does the swap after the app has quit — `sleep 1` on macOS, `Stop-Process` on Windows.

## 6. Tool data flows (worker → GUI)

| Tool | Worker | Hand-off to GUI | Stop |
|---|---|---|---|
| `SearchWindow` | `FileSearch::search(query, callback, stop)` via `QtConcurrent::run` (`SearchWindow.cpp:529`) | `callback` appends matches to a mutex-guarded `Shared::pending`; a 100 ms `QTimer` calls `takeResults()` (`:578`) which moves the batch into `ResultsModel`; `QFutureWatcher<Summary>::finished` → `searchEnded` | `*m_stop = true` (`stopSearch`, `:548`) |
| `DuplicatesWindow` | `DuplicateFinder::find(options, stopFlag, report)` on `QtConcurrent::run`; `m_scanWatcher` | `Report` → `showProgress` (queued); finished → `scanDone` (`:1194`); removal on a second watcher → `removalDone` (`:1392`) | shared `m_stopFlag` |
| `ChecksumWindow` | `Checksums::check` / `hashFile` on its own one-thread `QThreadPool`; `QFutureWatcher<QList<Check>>` | `Bridge` posts `Advance` / `Check` with the request id; `showAdvance`, `showCheck`, `finishedJob` | shared `m_cancel`; per-page newest-request ids |
| `MultiRenameWindow` | none — `RenameRules::newName` runs on the GUI thread | field `textChanged` → `scheduleUpdate()` → `QTimer` → `rebuild()` → `PreviewModel` reset; `renameAll()` / `undo()` call `FileOps::rename` on the GUI thread | n/a |
| `CompareWindow` | none — files read and `LineDiff::compare` run in `compare()` on the GUI thread | `DiffModel` reset | n/a |
| `PropertiesWindow` | `QtConcurrent::run` for folder sizes (`:152`, `:173`) | `QFutureWatcher` finished → label text | n/a |

## 7. State management patterns

| Pattern | Where | Notes |
|---|---|---|
| Qt model / view notifications | `FileModel` (`beginResetModel`, `dataChanged`), `FileProxyModel` (filter change), `ResultsModel`, `PreviewModel`, `DiffModel`, `DuplicatesWindow::Model` | Views never hold data; they ask the model. |
| `QAction` as shared state | `MainWindow::Actions` | `refreshActions()` enables / checks actions from the active pane; pane toolbars follow through `PaneWidget::updateActions()` on `stateChanged`. |
| Signals up, references down | `PaneWidget` emits `activated`, `stateChanged`, `transferRequested`, `viewRequested`, `editRequested`; it holds `Dialogs &` and `OperationRunner &` owned by `MainWindow` | `MainWindow` wires the signals; panes know nothing about tools or the viewer. |
| Unconnected result signals | `SearchWindow::revealRequested` / `searchFinished`, `MultiRenameWindow::filesChanged`, `DuplicatesWindow::scanFinished` / `removalFinished`, `CompareWindow::swapped` | `MainWindow` connects none of them. Panes learn about renamed or removed files only through `QFileSystemWatcher`; `revealRequested` falls back to `Shell::open` when nobody listens (`SearchWindow.cpp:691`). |
| Per-tab history | `PaneWidget::Tab { path, title, history, position }` + `QHash<QString, Selection> m_remembered` | `showFolder` appends to history; `goBack` / `goForward` move `position`; `restoreSelection` re-selects what was selected in a folder. |
| Generation counters / request ids | `FileModel::m_generation`, `ChecksumWindow::Request::id` + `m_newest[page]`, `ChecksumWindow::m_halted` | Late results from superseded requests are dropped. |
| Shared stop flags | `shared_ptr<atomic<bool>>` in `FileModel`, `SearchWindow::m_stop`, `DuplicatesWindow::m_stopFlag`, `ChecksumWindow::m_cancel` | The worker holds a second reference; the owner sets the flag and the destructor waits (`waitForFinished` / `waitForDone`). |
| Process-wide globals | `Theme`: `g_mode`, `g_scheme`, `g_dark` in an anonymous namespace (`Theme.cpp:232–244`); `Icons`: static `QHash<QString, QIcon>` cache; `Settings`: static `QSettings` | Theme change: `Theme::apply` rebuilds palette / stylesheet and calls `Icons::reload()`. |
| Self-deleting secondary windows | every tool window, `ViewerWindow`, `PropertiesWindow` (`WA_DeleteOnClose`) | `MainWindow::closeEvent` iterates `findChildren<ViewerWindow *>()` to ask about unsaved changes. |
| Undo as a batch stack | `MultiRenameWindow::m_batches` (`QList<QList<Renaming>>`) | `undo()` restores the last batch first. |
