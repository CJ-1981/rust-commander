# Rust Commander — Structure

Scope: the C++/Qt application (`src/`, `tests/`, `CMakeLists.txt`). Build output directories (`build/`, `build-icons/`, `out/`, `target/`) are not part of the source tree. Tooling and agent-configuration directories at the root (`.moai/`, `.claude/`, `.agents/`, `.zcode/`, `.git_hooks/`, `AGENTS.md`, `CLAUDE.md`, `.mcp.json`, `.claudeignore`, `.worktreeinclude`) are left out of the tree, as are the other workflow files under `.github/workflows/` (for example `label-sync.yml`), the rest of `.github/` (`actions/`, `labels.yml`, `branch-protection.json.gtmpl`) and the untracked `aqtinstall.log`; only `ci.yml`, which builds the app, is shown.

## Directory Tree

```
rust-commander/
├── CMakeLists.txt              # single build script: app_core, rust-commander, tests, macOS bundle
├── LICENSE                     # MIT
├── README.md                   # user-facing readme
├── .github/workflows/ci.yml    # build + test + package (macOS universal, Windows x64) + release on v* tags
│                               #   (other workflow files under .github/workflows/ are omitted)
├── installer/windows.nsi       # NSIS script for windows-setup.exe (VERSION / STAGE / SETUP defines)
├── scripts/
│   ├── upgrade.sh              # unattended macOS upgrade from a GitHub release
│   ├── upgrade.ps1             # unattended Windows upgrade from a GitHub release
│   └── gen-cert.sh             # self-signed code-signing cert for macOS (feeds CI's MACOS_CERT_P12)
├── resources/
│   ├── Info.plist              # macOS bundle plist (bundle id, version, LSMinimumSystemVersion 13.0)
│   ├── icon.png                # source of AppIcon.icns (generated at configure time)
│   ├── resources.qrc           # lists icons/ and licenses/; embedded as ":/icons/<name>.svg"
│   ├── icons/                  # 41 Lucide SVGs + LICENSE.lucide + README.md
│   └── licenses/               # lucide.txt, qt-lgpl-3.0.txt, qt-gpl-3.0.txt
├── docs/screenshots/           # 6 PNGs for the README
├── src/
│   ├── main.cpp                # entry point
│   ├── app/                    # application shell
│   ├── panels/                 # file panes (model/view, tabs, navigation, tile view)
│   ├── ops/                    # file operations, thumbnails and system integration (UI-free)
│   ├── tools/                  # built-in tools and their windows
│   └── viewer/                 # text viewer / editor, syntax highlighting, image viewer
└── tests/                      # Qt Test programs (one per CTest entry) + helpers.h
```

## Build Targets and the `app_core` Layering

`CMakeLists.txt` defines three kinds of targets:

| Target | Type | Contents | Why |
|---|---|---|---|
| `app_core` | `STATIC` library | Every `.cpp` under `src/` **except** `main.cpp` (the file list is explicit in `CMakeLists.txt`) | Tests link against it, so each test exercises the real code, not a copy. |
| `rust-commander` | `qt_add_executable` | `src/main.cpp`, links `app_core` PRIVATE | The program. `WIN32` subsystem on Windows (no console); macOS bundle with `AppIcon.icns`. |
| `test_<name>` | 20 executables | `tests/<name>.cpp`, link `app_core` + `Qt6::Test`, registered with CTest | One program per area (list below). |

Properties of `app_core`:
- `target_include_directories(app_core PUBLIC src)` — includes are written as `"app/MainWindow.h"`, `"ops/FileOps.h"`, etc.
- `target_compile_definitions(app_core PUBLIC APP_VERSION="0.3.0")` — the version comes from `project(... VERSION 0.3.0)`; `Updater::currentVersion()` reads it.
- `PUBLIC` link to `Qt6::Widgets`, `Qt6::Concurrent`, `Qt6::Svg`, `Qt6::Network`. `Qt6::Test` is linked only by tests.
- The resource collection is added with `qt_add_resources(app_core ...)`, reading the `<file>` entries from `resources/resources.qrc` one by one (a static library keeps only what is referenced, so a bare `.qrc` would be dropped by the linker).
- Adding a source file means adding it to the `app_core` list; adding a test means adding its name to `APP_TESTS`.

Test programs (`APP_TESTS`): `filemodel fileview fileops shell operationrunner pathbar panewidget mainwindow viewer multirename duplicates checksum clipboard filesearch compare dialogs commandline operationswindow thumbnails imageviewer` — 20, one `tests/<name>.cpp` each. `tests/helpers.h` holds shared test helpers (e.g. the scripted `Dialogs` used to answer prompts deterministically).

## Module Map

```
                 ┌─────────────────────────────── app ───────────────────────────────┐
                 │ MainWindow  Dialogs  Settings  Theme  Updater  CommandLine        │
                 │ AboutDialog  Icons                                                │
                 └──┬──────────────┬──────────────────┬──────────────┬───────────────┘
                    │ owns         │ creates         │ creates      │ creates
        ┌───────────▼───┐   ┌──────▼──────┐   ┌──────▼──────┐  ┌────▼───────┐
        │ panels        │   │ tools       │   │ viewer      │  │ ops        │
        │ PaneWidget    │   │ *Window     │   │ ViewerWindow│  │ Thumbnails │
        │ FileModel     │   │ FileSearch  │   │ ImageViewer │  │ Operation  │
        │ FileProxyModel│   │ RenameRules │   │ Highlighter │  │ Runner     │
        │ GridProxyModel│   │ Duplicate…  │   │             │  └────────────┘
        │ FileView      │   │ Checksums   │   │             │
        │ PathBar       │   │ LineDiff    │   │             │
        │ SelectGroup…  │   │             │   │             │
        └───────┬───────┘   └──────┬──────┘   └──────┬──────┘
                │ uses             │ uses            │ uses
        ┌───────▼──────────────────▼─────────────────▼───────────────────────────────┐
        │ ops: FileOps  Shell  Thumbnails        (no Qt widgets)                     │
        └────────────────────────────────────────────────────────────────────────────┘
```

### Who includes whom (verified from `#include` lines in `src/`)

| From | Includes |
|---|---|
| `app/MainWindow.cpp` | `app/*`, `ops/OperationRunner.h`, `ops/Shell.h`, `ops/Thumbnails.h`, `panels/*`, `tools/*Window.h`, `viewer/ImageViewerWindow.h`, `viewer/ViewerWindow.h` — the top of the tree |
| `panels/PaneWidget.cpp` | `app/Dialogs.h`, `app/Icons.h`, `app/Settings.h`, `ops/Clipboard.h`, `ops/FileOps.h`, `ops/OperationRunner.h`, `ops/Shell.h`, `ops/Thumbnails.h`, `panels/*` (no `app/Theme.h`) |
| `panels/FileView.cpp`, `panels/PathBar.cpp` | `app/Theme.h`; `FileView` also `panels/GridProxyModel.h` and `ops/Thumbnails.h` (image detection, the provider); `PathBar` also `ops/Shell.h` (volumes, free space) |
| `tools/SearchWindow.cpp`, `MultiRenameWindow.cpp`, `DuplicatesWindow.cpp`, `ChecksumWindow.cpp`, `CompareWindow.cpp` | `app/Dialogs.h`; `app/Theme.h` in Compare, MultiRename and Duplicates only; `ops/FileOps.h` (MultiRename, Duplicates) or `ops/Shell.h` (Search); `panels/FileModel.h` (Checksums, Duplicates); their own engine header, either directly or through their window header (`ChecksumWindow.h` includes `tools/Checksums.h`) |
| `tools/PropertiesWindow.cpp` | Only `PropertiesWindow.h` and `panels/FileModel.h`; no `Dialogs`, `Theme`, `ops/` or engine header (it has no engine) |
| `viewer/ViewerWindow.cpp` | `app/Dialogs.h`, `ops/Shell.h`, `viewer/Highlighter.h` |
| `viewer/ImageViewerWindow.cpp` | `app/Theme.h`, `ops/Shell.h` (the fallback button), `ops/Thumbnails.h` (image detection for next and previous) |
| `ops/Thumbnails.cpp` | Its own header only (Qt and the standard library besides) |
| `ops/OperationRunner.cpp` | `app/Dialogs.h` (the one place `ops` reaches into `app`) |
| `ops/FileOps.*`, `ops/Shell.*` | Qt + standard library only |

Rules that hold today:
- `ops/FileOps` and `ops/Shell` are namespaces with free functions and **no widget or dialog dependency**; they are the layer everything else stands on.
- `tools` never includes `app/MainWindow.h` or `panels/PaneWidget.h`; windows are opened by `MainWindow` and report back through `Dialogs`.
- `panels` does not include `tools` or `viewer`; `MainWindow` wires the signals (`viewRequested`, `editRequested`, `transferRequested`) to them.
- The abstract `Dialogs` seam (`src/app/Dialogs.h`) is included by `ops/OperationRunner.cpp`, `panels/PaneWidget.cpp`, every tool window except `PropertiesWindow.cpp`, and `viewer/ViewerWindow.cpp`; `tests/helpers.h` provides `ScriptedDialogs` so tests answer prompts from a script.
- `app/Settings.h` includes `app/Theme.h` (for `Theme::Mode`); `Theme.cpp` includes only `app/Icons.h` besides its own header, and `Icons` includes nothing else in `src/`.

## Modules in Detail

### `src/main.cpp` — entry point
- Parses `--render <png> [--theme light|dark] [--path <folder>] [--tiles]`: sets `QT_QPA_PLATFORM=offscreen`, redirects settings with `Settings::storeIn(<temp>/rust-commander-render)`, builds a `MainWindow` at 1180x660, pumps events, saves `window.grab()` and exits. `--tiles` turns both panes' thumbnails on and shows the tile view, waits until no thumbnail ask is in flight (at most 250 event-loop polls) and redirects the thumbnail store under the render's temp folder, so a look render never writes the user's cache.
- Otherwise: `QApplication`, organisation name `CJ-1981` / domain `io.github.CJ-1981` / application name `Rust Commander`, `Theme::apply(Settings::themeMode(), Settings::scheme())`, follows `QStyleHints::colorSchemeChanged`, shows `MainWindow`, `app.exec()`.

### `src/app` — application shell
| File | Role |
|---|---|
| `MainWindow.{h,cpp}` | `QMainWindow` owning the `QSplitter`, two `PaneWidget`s, `Dialogs`, `OperationRunner`, `Updater`, `CommandLine`; builds all `QAction`s (`MainWindow::Actions`), menus, key row, volumes and favourites menus, theme menu; tracks the active pane (`Tab` switches panes); `transfer()` copies/moves to the other pane; macOS Command-key shortcuts live in `MainWindow.cpp` ~192–285. |
| `Dialogs.{h,cpp}` | Abstract `Dialogs` (askText / ask / tell / askOverwrite / askMerge) and `GuiDialogs` implementation. Injected into `MainWindow`, `PaneWidget`, `OperationRunner` and every tool window so tests can answer from a script. |
| `Settings.{h,cpp}` | Static wrapper over `QSettings`; see §State Persistence. |
| `Theme.{h,cpp}` | Colour schemes (`kSchemes`: default, default-dark, solarized-light, solarized-dark, monokai, gruvbox-dark, dracula, nord, one-dark), `Mode` (System/Light/Dark), the five syntax colors (`SyntaxColors`, `syntaxColors()`, one set per scheme darkness), palette construction, `refreshSystem()`. |
| `Updater.{h,cpp}` | GitHub Releases self-update; see tech.md. |
| `CommandLine.{h,cpp}` | `QLineEdit`-based command line with completer and history. |
| `AboutDialog.{h,cpp}` | About box. |
| `Icons.{h,cpp}` | Loads `:/icons/<name>.svg` (Lucide), recolours them for the current theme. |

### `src/panels` — file panes
| File | Role |
|---|---|
| `PaneWidget.{h,cpp}` | One side of the window: tab bar (a `TabBar`; `Tab {path, title, history, position, locked, kept}`), `PathBar`, toolbar buttons bound to `MainWindow::Actions`, `FileView`, status line, optional folder tree (`QFileSystemModel` + `QTreeView`), `QFileSystemWatcher` + single-shot `QTimer` debounce that refreshes on outside changes. Owns a `FileModel` + `FileProxyModel`, the pane's `ThumbnailProvider` (built on the shared `ThumbnailStore` beside the view, asked for nothing until the previews are on), the per-session Thumbnails switch (`showsThumbnails` / `setShowsThumbnails` / `toggleThumbnails`) and the tiles look (`showsTiles` / `setShowsTiles` / `toggleTiles`); the setters emit `stateChanged` so the window's actions follow, and a switch turned off from tiles returns the detailed list first. Public API: `navigateTo/goBack/goForward/goUp/goHome/refresh`, `addTab/closeTab/nextTab/previousTab`, `copyTo/moveTo`, `copyToOtherPane/moveToOtherPane`, `deleteSelected`, `selectAll`, `showFilter`, `typePath`, `setShowsFolderSizes`, `toggleFolderTree`, `thumbnailsProvider`. Signals: `activated`, `stateChanged`, `transferRequested`, `viewRequested`, `editRequested`. |
| `TabBar.{h,cpp}` | A `QTabBar` subclass that only reports and leaves the decisions to the pane: the context menu asked on a tab, a file drag hovering or dropped on a tab (the tab under it is highlighted by painting), a drag held over a tab for the hover interval, and a tab dragged out of the bar (the mime names the tab's side button; `performTabDrag` is the test seam). |
| `FileModel.{h,cpp}` | `QAbstractTableModel` over `FileEntry` (name, size, type, modified, created; roles `PathRole`, `IsDirRole`, `IsSymLinkRole`, `FolderSizeRole`, `SortRole`). Reads the folder on a worker thread (`QtConcurrent::run` on a member `QThreadPool` capped at 2 threads, result via `QFutureWatcher<Listing>`); empty until the listing arrives. `requestFolderSizes()` computes folder sizes on a second member pool (`m_sizePool`); both take the model's cancel flag. Also defines `humanSize()`, `fileExtension()` (the one definition of an extension; the Extension column and the trimmed display both call it), `fileColumnIds()` / `fileColumnFromId()` (the stable column ids the settings store) and the `dragSourceFormat` MIME type. |
| `FileProxyModel.{h,cpp}` | `QSortFilterProxyModel`: hidden-file filter, live filter with `*`/`?` wildcards (`QRegularExpression`), folders first, natural sort via `QCollator`. Contains the single `QT_VERSION >= 6.10` guard (`FileProxyModel.cpp:35`). |
| `FileView.{h,cpp}` | `QTableView`: keyboard navigation, rubber-band and mark selection, quick search, drag and drop (accepts external drops; tags internal drags with `dragSourceFormat`), context menu, custom painting. Holds the one rule for what a drop of files means (`dropAction`, with `dropIsPossible`), which the tab bar's drops share. Owns the pane's column choice: the shown set and order (`setColumnsShown` / `columnsShown`, stable ids, Name always first) and the hide-extensions display (`setHideExtensions`, cut only in the `FileDelegate` paint, never in the model); the header's context menu (a tick per column, Move left / Move right, Hide extensions) edits it, and `columnsChanged` reports every change. Two looks swapped by `setLook` (`Look::Details`, `Look::Tiles`), one delegate each (`FileDelegate`, `TileDelegate` in the .cpp's anonymous namespace). With the pane's previews on (`setShowsPreviews`), the details list paints a 32 px thumbnail in place of the type icon and its rows are 40 px high (`applyDetailsRowHeight` holds the rule); `setThumbnailProvider` wires the pane's provider and `requestVisibleThumbnails` asks only for the rows on screen — on a listing, a scroll, a resize or a look change — and a late picture repaints its row alone (the model is not touched, no `dataChanged`). In tiles: `GridProxyModel` between the proxies and the view, square cells of the tile edge (`setTileEdge`, read back from `Settings::thumbnailEdge()` on entering tiles), names on up to two lines (`tileNameLines`), `Ctrl+wheel` → `resizeTiles` (a 16 px step per full 120 of angle, clamped 48..256, each step written to `Settings::setThumbnailEdge`), cursor and marks carried by path over every relayout (`changeGrid` with `setCurrentPath` / `setMarkedPaths` / `scrollToPath`), and `setCutPaths` dimming cut items in both looks. |
| `GridProxyModel.{h,cpp}` | The tile view's proxy between `FileProxyModel` and the view: the files as a grid with `columns` tiles to a row of the pane's width, cell (row, column) is file `row * columns + column`; the short last row's empty cells answer no index. Forwards only the roles the view draws (Display, Decoration, ToolTip, Foreground and the pane's custom roles), never sorts, never filters; `setColumnCount` relayouts on a width change, the view carrying cursor and marks over by path. |
| `PathBar.{h,cpp}` | Breadcrumb / editable path with `QCompleter`, favourites and volumes. |
| `SelectGroupDialog.{h,cpp}` | Wildcard "select group" / "unselect group" dialog. |

### `src/ops` — operations and system integration (UI-free)
| File | Role |
|---|---|
| `FileOps.{h,cpp}` | `namespace FileOps`: `copy`, `move` (rename on same volume or copy+delete), `remove` (permanent), `trash`, `makeFolder`, `makeFile`, `rename`, `sizeOf`, `isAllowedName` (strictest cross-platform name rules), `nextFreeName` (the numbered name of Keep both, `report 2.pdf`), `isProtected` (home and ancestors are never deleted). Long operations block and report through the `Progress` interface (return false to stop) and ask about overwrites through `OverwritePrompt` (`Existing` enum: Cancel / Skip / Overwrite / SkipAll / OverwriteAll / KeepBoth / Rename / Merge; `ask` returns an `Answer` of choice plus an optional typed name, `askMerge` is the folder question). Platform code: macOS `copyfile` with xattrs; Windows wide paths and case-insensitive comparison. |
| `Clipboard.{h,cpp}` | `class FileClipboard : QObject` (one per window, shared by both panes through `PaneWidget::setFileClipboard`): holds paths as a copy or a cut (`copy`, `cut`, `clear`, `paths`, `isCut`), publishes a copy to the system clipboard as local-file URLs, takes the sources of a paste from its own paths or else from the system clipboard (`pasteSources`, `hasSomethingToPaste`), drops a copy that another program has replaced on the system clipboard (`QClipboard::dataChanged`), and ends a cut after its move (`takeCut`, `cutId`, `clearCut`). Signal `changed()`. GUI thread only; no widget dependency. |
| `OperationRunner.{h,cpp}` | The threading wrapper around `FileOps`; see §Threading Model. |
| `Shell.{h,cpp}` | `namespace Shell`: `open`, `openTerminal` / `terminalCommand`, `volumes`, `freeBytes`, `volumeName`. Terminal choice is per OS. |
| `Thumbnails.{h,cpp}` | The thumbnail engine (SPEC-THUMB-001), UI-free: `namespace Thumbnails` (`readableSuffixes` — the process's `QImageReader` suffixes; `isImagePath` by suffix, case forgotten, a folder never an image; `keyFor` — SHA-256 over path, size, modification time, edge, pixel ratio; `render` — a scaled upright decode with the camera orientation applied, an SVG rendered from its bytes and refused when the bytes name a file outside itself, anything over a 256 MiB decoded size refused), `ThumbnailStore` (the store every pane of the process shares: a 64 MiB least-recently-used memory cache and a 200 MiB disk cache under the user's cache location, the folder made at the first write, atomic `QSaveFile` PNG writes named by the key, oldest shed first above the cap, a failed write silencing the disk for the session) and `ThumbnailProvider` (one per pane: its own two-thread pool, a key in flight is not asked twice, a stale ask's result is dropped before delivery, `ready(path, edge, image)` on the GUI thread). See §Threading Model. |
| `UndoJournal.{h,cpp}` | `class UndoJournal : QObject` (SPEC-UNDO-001): per-window undo/redo stacks and reversal executor for copy, move, rename, multi-rename, new folder, and trash operations; wired to `Edit` menu `Undo`/`Redo` actions in `MainWindow`. |

### `src/tools` — built-in tools
Each tool pairs a UI-free engine with a `QDialog` window:

| Engine | Window | Purpose |
|---|---|---|
| `FileSearch.{h,cpp}` (`namespace FileSearch`: `Query`, `Match`, `Summary`) | `SearchWindow.{h,cpp}` | Regex search in names and content; results table; runs on a `QtConcurrent` worker, results polled by a `QTimer`. |
| `RenameRules.{h,cpp}` (`namespace RenameRules`: `Settings`, `Source`, `Result`) | `MultiRenameWindow.{h,cpp}` | Rule-based rename with a preview model; preview rebuilt on a `QTimer` debounce. |
| `DuplicateFinder.{h,cpp}` (`namespace DuplicateFinder`: `Options`, `Group`, `Result`) | `DuplicatesWindow.{h,cpp}` | Size → partial hash → full hash scan on a worker (`QFutureWatcher`); removal also on a worker. |
| `Checksums.{h,cpp}` (`namespace Checksums`: `Algorithm`, `Entry`, `Item`, `Check`, `ChecksumFile`) | `ChecksumWindow.{h,cpp}` | Compute/verify MD5, SHA-1, SHA-256, SHA-512, CRC32; hashing on a dedicated `QThreadPool`. |
| `LineDiff.{h,cpp}` (`namespace LineDiff`: `Options`, `Row`, `Result`) | `CompareWindow.{h,cpp}` | Side-by-side compare with line diff (`DiffModel`). |
| — | `PropertiesWindow.{h,cpp}` | Size and counts of a selection, computed with `QtConcurrent::run`. |

The engines are plain data-in/data-out code and are what `tests/filesearch.cpp`, `multirename.cpp`, `duplicates.cpp`, `checksum.cpp` and `compare.cpp` exercise.

### `src/viewer`
- `ViewerWindow.{h,cpp}` — `QWidget` around `QPlainTextEdit`; view or edit mode; saves through `Dialogs` for confirmation. Opened by `MainWindow::showViewer(path, edit)`.
- `Highlighter.{h,cpp}` — a rule-based `QSyntaxHighlighter` that `ViewerWindow` attaches when a text file's type is known: the file name is matched first (`CMakeLists.txt`, `Makefile`, `Dockerfile`), then the extension, both without regard to case; ordered regular expressions per language, five token kinds, colors from `Theme::syntaxColors()`.
- `ImageViewerWindow.{h,cpp}` — a window of its own (`WA_DeleteOnClose`, 760 x 560, modeless) that shows a picture, opened by `MainWindow::showViewer` for any file `Thumbnails::isImagePath` calls one (`F3` and `F4` alike; `Enter` and a double-click still open the file with its application). Fitted on open and on `Enter`, `+`/`=`/`-`/`0` and `Ctrl+wheel` zoom, a drag or the arrow keys pan, `N`/`P`/`PgDn`/`PgUp` walk the folder's pictures (the pane's order; by name for a typed path), `QMovie` plays an animated image at every zoom, `Esc` closes. The file is read and decoded on the global pool under the 256 MiB bounds, the whole result travelling back in one struct through a child `QFutureWatcher`; a refused or undecodable picture gets a message and an *Open it with its application* button, and the window keeps working. The status line holds path, pixel size and zoom; the colours are the app palette's.

## Threading Model

All widget code runs on the GUI thread. Work that can take long is moved off it in one of three ways:

1. **`OperationRunner`** (`src/ops/OperationRunner.{h,cpp}`) — for copy / move / remove / trash.
   - Jobs go into a FIFO `QList<Job>`; **one job runs at a time**; `isBusy()` is true while a `QFutureWatcher<QString>` exists.
   - The job body is a `std::function<bool(Progress&, OverwritePrompt&, QString*)>` run with `QtConcurrent::run` on the global thread pool; the result string is the error (empty on success or user stop).
   - A nested `Bridge` class implements both `FileOps::Progress` and `FileOps::OverwritePrompt` on the worker thread. Progress is throttled (steady-clock based) and posted to the GUI thread with `QMetaObject::invokeMethod` to feed the operations window (`OperationsWindow`, `src/ops/OperationsWindow.{h,cpp}`): the running job's row, the waiting list and the estimate line.
   - An overwrite question (`askOnGuiThread`) is posted to the GUI thread and the worker **blocks** on `std::mutex` + `std::condition_variable` until `m_answered` or `m_abandoned`. When the runner is destroyed the question is abandoned and answered with `Existing::Cancel` so the worker can finish. The answer slot holds a `FileOps::Answer`, so a typed name crosses the same hand-off; the folder question goes over it too (`askGuiThreadQuestion`).
   - Cancellation is a `std::atomic<bool>` set by `cancel()` or the Stop button; `FileOps` sees `tick()` return false and stops, leaving `error` empty. The destructor sets `m_closing`, waits for the watcher (`waitForFinished`), then emits nothing.
   - Pause (`pause()`, `pauseAll()`, `resume()`, `resumeAll()`) is two flags under a second mutex, `m_holdMutex`: `m_held` for the running job and `m_holdAll` for the queue. At each report, before the cancel check, `Bridge::tick` calls `holdIfHeld()`, which posts one update that shows the window at once and then waits on `m_released` until the job is released, stopped or the runner is closing; `FileOps` never learns of it. `run()` starts a job held when `m_holdAll` is set; the end of the last queued job clears both. A job without reports (trash) cannot be held.
   - The operations window (`OperationsWindow`, a non-modal `QWidget` owned by the runner) replaces the per-job progress dialog. It opens by itself once the running job has reported for 400 ms, and at once from the Window menu item (`OperationRunner::showOperationsWindow()`, enabled while jobs exist). Closing it or `Esc` only hides it: the dialog's old `canceled` -> `cancel` connection is gone, and only the Stop button stops a job. The window is destroyed when the last job ends and before the runner's destructor waits for the worker.
   - Every job has an id (`quint64`, assigned in `enqueue`). The queue is touched on the GUI thread only: `enqueue`, the watcher's finished handler and `cancelQueued(id)`, which drops a waiting job and reports its end like a stopped job's (an empty error, `finished` once). `waitingJobs()` gives the window its list.
   - The report carries two counts: `FileOps::Progress::tick(done, total, bytesDone, bytesTotal, current)` is a second overload that forwards to the three-argument one, so a progress that needs no bytes (the tools' `NoProgress`) overrides nothing new. `m_done` stays units (bytes plus one per entry) for the bar and the hold; `m_doneBytes` is bytes only.
   - The estimate is computed in the window from a short ring of (time, bytesDone) samples; no timer exists. The text is recomputed at most every 500 ms, and it is left out until two samples are about a second apart, while the job is held, and when the bytes total is zero. A trash job reports nothing: it is listed by title with no bar.
   - Callbacks: `Done` (per job, GUI thread) and the `finished()` signal (any job).
2. **`QtConcurrent::run` + `QFutureWatcher`** — for search, duplicate scan and removal, checksum hashing (own `QThreadPool`), folder listings and folder sizes (`FileModel`), properties sizes, and the image viewer's load (the read and decode of a still picture; an animated one is a `QMovie` on the GUI thread). Results arrive in the watcher's `finished` signal on the GUI thread; search and duplicate scans take a stop flag (atomic / shared) so the window can cancel.
3. **`ThumbnailProvider`** (`src/ops/Thumbnails.{h,cpp}`) — for thumbnails. One provider per pane; its `QThreadPool` holds two threads of its own (never the global pool, never `FileModel`'s). `request()` coalesces by key — a key in flight is not asked twice, a key already in memory is answered with nothing — and the worker first tries the disk copy, then decodes. Each job's result travels back through its own `QFutureWatcher`, whose `finished` lands on the GUI thread: a stale generation is dropped before delivery, the picture is inserted into the shared `ThumbnailStore`, and `ready(path, edge, image)` lets the view repaint its row. The store's memory cache is touched on the GUI thread only; its disk folder is written from the worker (atomic `QSaveFile` PNGs) and read from any thread. A change of the edge or a new showing raises the generation, so an older ask can never land.

Everything else — rename, make folder/file, `Shell::*`, settings — is quick enough to run on the GUI thread.

## State Persistence

`src/app/Settings.{h,cpp}` is the only code that touches `QSettings`. `QCoreApplication` organisation/domain/application names set in `main.cpp` locate the store (native format by default). `Settings::storeIn(folder)` switches to `IniFormat` under a given folder for tests and `--render`.

| Key | Type | Accessor |
|---|---|---|
| `appearance/theme` | string | `themeMode()` / `setThemeMode()` |
| `appearance/scheme` | string (`default` or a scheme name) | `scheme()` / `setScheme()` |
| `appearance/textScale` | double (1.0) | `textScale()` / `setTextScale()` |
| `files/showHidden` | bool | `showHidden()` / `setShowHidden()` |
| `files/folderTree` | bool | `folderTree()` / `setFolderTree()` |
| `files/thumbnailEdge` | int (default 128, clamped 48..256 on read) | `thumbnailEdge()` / `setThumbnailEdge()` — the tile view's edge, written by every `Ctrl+wheel` step |
| `cmdline/history` | string list | `commandHistory()` / `setCommandHistory()` |
| `updates/checkOnStart` | bool (true) | `updatesAtStart()` / `setUpdatesAtStart()` (read only to set the Help-menu toggle's check mark; no startup check runs) |
| `panes/<n>/tabs` | string list | `tabPaths(pane)` / `setTabPaths()` |
| `panes/<n>/tabNames` | string list, one name per entry of `panes/<n>/tabs` (empty: the folder's name) | `tabNames(pane)` / `setTabNames()` |
| `panes/<n>/columns` | string list of stable column ids in display order (a column absent is hidden by choice; unknown names and repeats dropped, Name forced first; a store without the key reads as the original four columns; column widths are not saved) | `columns(pane)` / `setColumns()` |
| `panes/<n>/hideExtensions` | bool (false) | `extensionsHidden(pane)` / `setExtensionsHidden()` |
| `panes/<n>/locked`, `panes/<n>/kept` | string lists, one entry per tab (`1`: locked, kept) | `tabFlags(pane)` / `setTabFlags()` |
| `bookmarks/items` | array of `name` / `path` | `bookmarks()` / `setBookmarks()` |
| `workspaces/items` | array of `name`, `left/count`, `left/<j>/path`, `left/<j>/title`, and the same under `right/` | `workspaces()` / `setWorkspaces()` |
| `layout/window` | byte array (geometry) | `saveLayout()` / `restoreLayout()` |
| `layout/divider` | byte array (splitter state) | `saveLayout()` / `restoreLayout()` |

In-memory state not persisted: the active pane, the current tab index, per-tab history, the live filter text, the folder-sizes switch (per session, per `MainWindow.cpp` recent commit "Show folder sizes is a per-session switch again"), and the Thumbnails switch with the tiles look (per pane, per session; every pane starts with both off, and the thumbnail cache folder is not even chosen before the first write).

## Tests Layout

- `tests/<name>.cpp` — one Qt Test program per CTest entry (`QTEST_MAIN`), run with `QT_QPA_PLATFORM=offscreen`, `CTEST_TEST_TIMEOUT` 60.
- `tests/helpers.h` — shared helpers, including a scripted `Dialogs` implementation.
- Coverage by area: `app` (`mainwindow`, `dialogs`, `commandline`), `panels` (`filemodel`, `fileview`, `panewidget`, `pathbar`), `ops` (`fileops`, `shell`, `operationrunner`, `clipboard`, `thumbnails`), `tools` (`filesearch`, `multirename`, `duplicates`, `checksum`, `compare`), `viewer` (`viewer`, `imageviewer`). `Settings` and `Updater` are exercised indirectly by `tests/mainwindow.cpp` (settings round-trips, `Updater::isNewer`). No dedicated tests for `Updater`'s network/install path, `Icons`, `AboutDialog`, `SelectGroupDialog`, `PropertiesWindow`; `Theme` is exercised only through its syntax colors, by `tests/viewer.cpp`.
- `tests/panewidget.cpp` keeps `QTemporaryDir m_settings` in a trailing `private:` after all test slots (the pattern of `tests/mainwindow.cpp`); putting such a member before the declarations silently turns them into non-slot functions. The folder tree is a `QTreeView` over `FolderTreeModel` (a `QFileSystemModel` that always includes hidden folders) behind a `FolderTreeProxy` that hides rows unless they are on the path to the folder shown.
- `tests/fileops.cpp:485` skips the Trash test unless `RC_TEST_TRASH=1`; 26 other `QSKIP` statements guard platform or environment conditions (links, folder permissions, firmlinks, Windows file locking, the WebP/TIFF image-format plugins).

## Where to Change What

| Task | Files |
|---|---|
| Add or change a menu action / shortcut | `src/app/MainWindow.{h,cpp}` (`Actions`, `createActions`, `createMenus`); button placement in `PaneWidget::setActions` |
| Change listing, sorting, filtering | `src/panels/FileModel.*`, `src/panels/FileProxyModel.*` |
| Change file-operation semantics | `src/ops/FileOps.{h,cpp}` + `tests/fileops.cpp` |
| Change the thumbnail engine or its caches | `src/ops/Thumbnails.{h,cpp}` + `tests/thumbnails.cpp` |
| Change the list previews or the tile view | `src/panels/FileView.{h,cpp}` (the two delegates), `src/panels/GridProxyModel.{h,cpp}`, the switch in `src/panels/PaneWidget.{h,cpp}` + `tests/fileview.cpp`, `tests/panewidget.cpp` |
| Change the image viewer | `src/viewer/ImageViewerWindow.{h,cpp}`, its `F3`/`F4` branch in `src/app/MainWindow.cpp` + `tests/imageviewer.cpp`, `tests/mainwindow.cpp` |
| Add a tool | engine + window in `src/tools`, add both to `app_core` in `CMakeLists.txt`, open it from `MainWindow` |
| Add a persisted preference | accessor pair in `src/app/Settings.{h,cpp}` |
| Add a colour scheme | `kSchemes` in `src/app/Theme.cpp` |
| Add an icon | SVG in `resources/icons/`, listed in `resources/resources.qrc`, loaded via `src/app/Icons.{h,cpp}` |
| Add a test program | `tests/<name>.cpp`, name appended to `APP_TESTS` in `CMakeLists.txt` |
