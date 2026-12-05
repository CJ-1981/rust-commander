# Rust Commander — Architecture Overview

Scope: the C++20 / Qt 6 Widgets application (`src/`, `tests/`, `CMakeLists.txt`). The earlier Rust/egui implementation and Linux support are out of scope. All statements below were checked against the source; line counts are `wc -l` of the files named.

## 1. What the program is

A keyboard-driven, dual-pane file manager (`QMainWindow`) with tabs per pane, a set of built-in tools (search, multi-rename, duplicates, checksums, compare, properties) and a text viewer/editor. Everything except `main()` lives in one static library; the executable is a single translation unit that boots Qt and shows the window.

## 2. System boundaries

| Boundary | What is on each side | How it is enforced |
|---|---|---|
| `app_core` ↔ `rust-commander` | `app_core` = every `.cpp` under `src/` except `main.cpp` (29 `.cpp` files listed explicitly in `CMakeLists.txt`). `rust-commander` = `src/main.cpp` alone, links `app_core` `PRIVATE`. | The build: `add_library(app_core STATIC ...)`, `qt_add_executable(rust-commander src/main.cpp)`. `main.cpp` includes only `app/MainWindow.h`, `app/Settings.h`, `app/Theme.h`. |
| `app_core` ↔ tests | Each of the 16 `test_<name>` programs is `tests/<name>.cpp`, links `app_core` + `Qt6::Test`, and is registered with CTest. | `include(CTest)`, `APP_TESTS` list, `add_test`. `target_include_directories(app_core PUBLIC src)` is why tests write `#include "app/Dialogs.h"`. |
| UI layers ↔ UI-free layer | `app` (shell) and `panels` (file panes) are widget code. `ops/FileOps` and `ops/Shell` are namespaces of free functions with no widget or dialog dependency. | Include direction: `panels` and `tools` include `ops/`; `ops` includes only Qt and the standard library — with one exception, `ops/OperationRunner.cpp` includes `app/Dialogs.h` (see §5). |
| Windows ↔ engines | Each tool pairs a `QDialog` window with a UI-free engine namespace (`FileSearch`, `RenameRules`, `DuplicateFinder`, `Checksums`, `LineDiff`). | The engines include only Qt Core types and the standard library, except `RenameRules.cpp`, which includes `ops/FileOps.h` to call `FileOps::isAllowedName`. |
| Asking the user | Every confirmation goes through the abstract `Dialogs` interface (`src/app/Dialogs.h`). | `GuiDialogs` is created only by `MainWindow` when no `Dialogs` is passed; `tests/helpers.h` supplies `ScriptedDialogs`. |

## 3. Layers

```
main.cpp                      boot: QApplication, org/app names, Theme::apply, MainWindow
  │
  ▼
app            shell: MainWindow, Dialogs, Settings, Theme, Icons, Updater, CommandLine, AboutDialog
  │ owns / creates
  ├──────────────► panels   file panes: PaneWidget, FileModel, FileProxyModel, FileView, PathBar, SelectGroupDialog
  ├──────────────► tools    tool windows + engines: SearchWindow/FileSearch, MultiRenameWindow/RenameRules,
  │                          DuplicatesWindow/DuplicateFinder, ChecksumWindow/Checksums, CompareWindow/LineDiff,
  │                          PropertiesWindow
  ├──────────────► viewer   ViewerWindow, Highlighter
  └──────────────► ops      FileOps, OperationRunner, Shell
panels    ──────► ops
tools     ──────► ops, panels/FileModel.h (for FileEntry / humanSize)
viewer    ──────► ops/Shell.h, app/Theme.h (syntax colors)
ops       ──────► app/Dialogs.h   (OperationRunner.cpp only)
tests     ──────► app_core (everything above)
```

Dependency direction is downwards: `panels` never includes `tools`, `viewer` or `app/MainWindow.h`; `tools` never includes `app/MainWindow.h` or `panels/PaneWidget.h`. `MainWindow` is the only class that opens tool windows and the viewer, and the only class that wires pane signals to them.

## 4. Module diagram

```mermaid
flowchart TB
    subgraph Exec["rust-commander (executable)"]
        MAIN["src/main.cpp"]
    end
    subgraph Core["app_core (static library)"]
        subgraph App["app"]
            MW["MainWindow"]
            DLG["Dialogs / GuiDialogs"]
            SET["Settings"]
            THM["Theme"]
            ICO["Icons"]
            UPD["Updater"]
            CMD["CommandLine"]
            ABD["AboutDialog"]
        end
        subgraph Panels["panels"]
            PW["PaneWidget"]
            FM["FileModel"]
            FPM["FileProxyModel"]
            FV["FileView"]
            PB["PathBar"]
            SGD["SelectGroupDialog"]
        end
        subgraph Ops["ops (UI-free)"]
            FO["FileOps (namespace)"]
            OR["OperationRunner"]
            SH["Shell (namespace)"]
        end
        subgraph Tools["tools"]
            SW["SearchWindow ← FileSearch"]
            MRW["MultiRenameWindow ← RenameRules"]
            DW["DuplicatesWindow ← DuplicateFinder"]
            CW["ChecksumWindow ← Checksums"]
            CPW["CompareWindow ← LineDiff"]
            PRW["PropertiesWindow"]
        end
        subgraph Viewer["viewer"]
            VW["ViewerWindow"]
            HL["Highlighter"]
        end
    end
    subgraph Tests["tests (16 programs, QTEST_MAIN)"]
        T["test_<name> → app_core + Qt6::Test"]
    end

    MAIN --> MW
    MW --> PW
    MW --> SW & MRW & DW & CW & CPW & PRW
    MW --> VW
    MW --> OR
    MW --> UPD & CMD & ABD
    MW --> DLG & SET & THM & ICO
    PW --> FM --> FPM --> FV
    PW --> PB
    MW --> SGD
    PW --> FO & OR & SH
    PW --> DLG & SET & ICO
    PB --> SH & THM
    OR --> FO
    OR --> DLG
    SW --> SH & DLG
    MRW --> FO & DLG & THM
    DW --> FO & FM & DLG & THM
    CW --> FM & DLG
    CPW --> DLG & THM
    PRW --> FM
    VW --> SH & DLG
    HL --> THM
    SET --> THM
    THM --> ICO
    UPD --> THM
    T --> Core
```

(`→` inside the `tools` boxes means "window includes its engine header".)

## 5. Design patterns in use

| Pattern | Where | Notes |
|---|---|---|
| Model / View | `FileModel` (`QAbstractTableModel`) → `FileProxyModel` (`QSortFilterProxyModel`) → `FileView` (`QTableView`), one chain per `PaneWidget` | `MainWindow::selectGroup` reads the proxy's model directly for `IsDirRole`. The optional folder tree uses Qt's own `QFileSystemModel` + `QTreeView` inside `PaneWidget`. |
| Dependency injection through an interface | `Dialogs &` is passed by reference into `MainWindow` (optional pointer; defaults to `GuiDialogs`), `PaneWidget`, `OperationRunner`, every tool window and `ViewerWindow` | `MultiRenameWindow` takes it but does not use it (its header says so). `PropertiesWindow` takes none. |
| Worker + bridge | `OperationRunner::Bridge` implements `FileOps::Progress` and `FileOps::OverwritePrompt` on the worker thread and posts to the GUI thread with `QMetaObject::invokeMethod(..., Qt::QueuedConnection)` | Overwrite questions block the worker on a `std::condition_variable` until the GUI thread answers. |
| `QtConcurrent::run` + `QFutureWatcher` | `FileModel` (listings, folder sizes), `SearchWindow`, `DuplicatesWindow`, `ChecksumWindow`, `PropertiesWindow`, `OperationRunner` | Results arrive in the watcher's `finished` signal on the GUI thread. Search results are polled by a `QTimer` (100 ms) from a mutex-guarded shared buffer. |
| Static facade | `Settings` (over one function-local `static QSettings`), `Theme`, `Icons` | File-scope globals in `Theme.cpp` (`g_mode`, `g_scheme`) and a static cache in `Icons.cpp`. |
| Factory `open()` + self-deleting windows | `SearchWindow::open`, `MultiRenameWindow::open`, `DuplicatesWindow::open`, `ChecksumWindow::open`, `CompareWindow::open`, `ViewerWindow::open` | Each sets `Qt::WA_DeleteOnClose`; `PropertiesWindow` is created directly by `MainWindow` with the same attribute. |
| Single owner of actions | `MainWindow::Actions` + `MainWindow::createActions()` | Menus, shortcuts, pane toolbars (`PaneWidget::setActions`), context menus (`setMenuActions`) and the key row all reuse the same `QAction`s. |
| Callback interfaces for long engine work | `FileOps::Progress`, `FileOps::OverwritePrompt`, `Checksums::Progress`, `FileSearch::Callback`, `DuplicateFinder::Report` | Returning `false` (or setting an `std::atomic<bool>` stop flag) stops the work. |

## 6. Size of the modules

| Module | Files (`.h` + `.cpp`) | `.cpp` lines | Largest files |
|---|---|---|---|
| `main.cpp` | 1 | 82 | — |
| `app` | 16 | 2,210 | `MainWindow.cpp` 875, `Theme.cpp` 368, `Updater.cpp` 281 |
| `panels` | 12 | 3,232 | `PaneWidget.cpp` 1,222, `FileView.cpp` 943, `PathBar.cpp` 435, `FileModel.cpp` 417 |
| `ops` | 6 | 1,229 | `FileOps.cpp` 820, `OperationRunner.cpp` 247, `Shell.cpp` 162 |
| `tools` | 22 | 8,115 | `DuplicatesWindow.cpp` 1,447, `ChecksumWindow.cpp` 1,301, `SearchWindow.cpp` 712, `Checksums.cpp` 676, `LineDiff.cpp` 663, `RenameRules.cpp` 605, `DuplicateFinder.cpp` 556, `FileSearch.cpp` 540 |
| `viewer` | 4 | 631 | `Highlighter.cpp` 406, `ViewerWindow.cpp` 225 |
| `tests/` | 17 (16 programs + `helpers.h`) | 8,548 | `duplicates.cpp` 1,225, `multirename.cpp` 1,156 |

## 7. External dependencies at a glance

Qt is the only `find_package`. `app_core` links `Qt6::Widgets`, `Qt6::Concurrent`, `Qt6::Svg`, `Qt6::Network` `PUBLIC`; `Qt6::Test` is linked only by the test targets. The Qt modules are used by exactly these files:

| Dependency | Used by |
|---|---|
| Qt6::Svg (`QSvgRenderer`) | `src/app/Icons.cpp` only — Lucide SVGs from `:/icons/<name>.svg`, recoloured per theme |
| Qt6::Network (`QNetworkAccessManager`) | `src/app/Updater.cpp` only — GitHub Releases API and asset download |
| Qt6::Concurrent | `src/panels/FileModel.cpp`, `src/ops/OperationRunner.cpp`, `src/tools/{SearchWindow,DuplicatesWindow,ChecksumWindow,PropertiesWindow}.cpp` |
| Qt6::Widgets | every widget class; also `ops/OperationRunner.cpp` (`QProgressDialog`) |
| Qt6::Test | `tests/*.cpp` only |
| `std::filesystem` | `src/ops/FileOps.cpp`, `src/tools/FileSearch.cpp`, `src/tools/DuplicateFinder.cpp` (plus `tests/fileops.cpp`, `tests/duplicates.cpp`) |
| Platform APIs | `copyfile.h` (`FileOps.cpp`, macOS xattrs), `sys/stat.h` (`DuplicateFinder.cpp`, Unix `stat` for hard-link identity), `windows.h` (`tests/helpers.h`) |

Details and the include matrix are in `dependencies.md`.

## 8. Threading model in one paragraph

All widget code runs on the GUI thread. Long work leaves it in one of two ways: `OperationRunner` for copy / move / remove / trash (a FIFO queue, one job at a time, progress window after 400 ms, overwrite prompts marshalled to the GUI thread), and `QtConcurrent::run` + `QFutureWatcher` for everything else. Quick operations — rename, make folder/file, `Shell::*`, settings — run on the GUI thread. `data-flow.md` walks each path.
