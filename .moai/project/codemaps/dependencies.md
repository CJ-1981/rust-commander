# Rust Commander — Dependencies

Derived from the `#include` lines of every file under `src/` and `tests/`, and from `CMakeLists.txt`. Includes are written as `"app/MainWindow.h"` because `app_core` exports `src` as a public include directory.

## 1. Build-level dependencies (`CMakeLists.txt`)

```
Qt6 6.5+ ── find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Concurrent Svg Network)
Qt6::Test ── find_package inside if(BUILD_TESTING)

app_core (STATIC)            link PUBLIC: Qt6::Widgets Qt6::Concurrent Qt6::Svg Qt6::Network
                             define PUBLIC: APP_VERSION="0.3.0"
                             resources: qt_add_resources from resources/resources.qrc
rust-commander (qt_add_executable, src/main.cpp)   link PRIVATE: app_core
test_<name> × 16                                   link PRIVATE: app_core Qt6::Test
```

Consequences of `PUBLIC`: every target that links `app_core` (the executable and all 16 tests) also links all four Qt modules, regardless of what it includes.

| External package | Minimum | Used in exactly these files | For |
|---|---|---|---|
| Qt6::Widgets | 6.5 | all widget classes; `src/ops/OperationRunner.cpp` (`QProgressDialog`) | the UI |
| Qt6::Concurrent | 6.5 | `src/panels/FileModel.cpp`, `src/ops/OperationRunner.cpp`, `src/tools/SearchWindow.cpp`, `DuplicatesWindow.cpp`, `ChecksumWindow.cpp`, `PropertiesWindow.cpp` | `QtConcurrent::run` |
| Qt6::Svg | 6.5 | `src/app/Icons.cpp` | `QSvgRenderer` for the Lucide icons |
| Qt6::Network | 6.5 | `src/app/Updater.cpp` | `QNetworkAccessManager` (GitHub Releases API + download) |
| Qt6::Test | 6.5 | `tests/*.cpp` | `QTEST_MAIN`, `QVERIFY`, … |
| Qt Core pieces worth naming | — | `QCryptographicHash`: `src/app/Updater.cpp`, `src/tools/Checksums.cpp`, `src/tools/DuplicateFinder.cpp`; `QJson*`: `Updater.cpp`; `QStorageInfo`: `src/ops/FileOps.cpp`, `src/ops/Shell.cpp`; `QFileSystemModel`: `src/app/CommandLine.cpp` (completer), `src/panels/PathBar.cpp`, `src/panels/PaneWidget.cpp` | hashing, release JSON, volumes / same-volume check, path completion |
| `std::filesystem` | C++17 (project is C++20) | `src/ops/FileOps.cpp`, `src/tools/FileSearch.cpp`, `src/tools/DuplicateFinder.cpp` | recursive remove / copy / walk |
| `std::atomic`, `std::mutex`, `std::condition_variable` | — | `src/ops/OperationRunner.{h,cpp}`, `src/panels/FileModel.{h,cpp}`, all tool windows, engines (`FileSearch.h`, `DuplicateFinder.h`) | stop flags, the overwrite handshake |
| `copyfile.h` | macOS | `src/ops/FileOps.cpp:13` (under `Q_OS_MACOS`) | `copyfile(..., COPYFILE_XATTR)` to keep extended attributes |
| `sys/stat.h` | POSIX | `src/tools/DuplicateFinder.cpp:17` | `::stat` for `st_dev:st_ino` hard-link identity |
| Lucide icons (ISC) | — | `resources/icons/` — 35 SVGs; `resources/resources.qrc` lists 38 files (35 icons + 3 licence texts); loaded by `src/app/Icons.cpp:32` (`:/icons/<name>.svg`) and `src/app/AboutDialog.cpp:30` (`:/licenses/<name>`) | toolbar, menu and button icons |

Version guards: one `QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)` guard at `src/panels/FileProxyModel.cpp:35` (`beginFilterChange`/`endFilterChange` instead of `invalidateFilter`). CI pins Qt 6.10.3; the minimum is 6.5.

## 2. Module-to-module include matrix

Count of `#include "..."` lines (headers and sources) from the row module to the column module, excluding the module's own headers.

| From \ To | `app` | `panels` | `ops` | `tools` | `viewer` |
|---|---|---|---|---|---|
| `main.cpp` | 3 (`MainWindow.h`, `Settings.h`, `Theme.h`) | 0 | 0 | 0 | 0 |
| `app` | — (see §3) | 4 | 3 | 6 | 1 |
| `panels` | 5 | — (see §3) | 4 | 0 | 0 |
| `ops` | **1** | 0 | — | 0 | 0 |
| `tools` | 8 | 3 | 4 | — (see §3) | 0 |
| `viewer` | 2 | 0 | 1 | 0 | — |
| `tests` (+ `helpers.h`) | 6 distinct headers | 6 distinct headers | 2 distinct headers | 10 distinct headers | 2 |

Every cell, file by file:

| From | Includes |
|---|---|
| `src/main.cpp` | `app/MainWindow.h`, `app/Settings.h`, `app/Theme.h` |
| `src/app/MainWindow.cpp` | `app/`: `AboutDialog.h`, `CommandLine.h`, `Dialogs.h`, `Icons.h`, `Settings.h`, `Theme.h`, `Updater.h` · `ops/OperationRunner.h`, `ops/Shell.h` · `panels/FileModel.h`, `FileProxyModel.h`, `FileView.h`, `PaneWidget.h`, `SelectGroupDialog.h` · `tools/ChecksumWindow.h`, `CompareWindow.h`, `DuplicatesWindow.h`, `MultiRenameWindow.h`, `PropertiesWindow.h`, `SearchWindow.h` · `viewer/ViewerWindow.h` |
| `src/app/Dialogs.h` | `ops/FileOps.h` (for `FileOps::Existing`) |
| `src/app/Settings.h` | `Theme.h` |
| `src/app/Theme.cpp` | `Icons.h` |
| `src/app/Updater.cpp` | `app/Theme.h` |
| `src/app/Icons.*`, `AboutDialog.*`, `CommandLine.*`, `Dialogs.cpp`, `Settings.cpp` | nothing else from `src/` beyond their own header (`Settings.cpp`: `Settings.h`) |
| `src/panels/PaneWidget.cpp` | `panels/`: `FileModel.h`, `FileProxyModel.h`, `FileView.h`, `PathBar.h` · `app/Dialogs.h`, `app/Icons.h`, `app/Settings.h` · `ops/FileOps.h`, `ops/OperationRunner.h`, `ops/Shell.h` |
| `src/panels/FileView.cpp` | `panels/FileModel.h`, `FileProxyModel.h` · `app/Theme.h` |
| `src/panels/PathBar.cpp` | `app/Theme.h` · `ops/Shell.h` |
| `src/panels/FileProxyModel.{h,cpp}` | `FileModel.h` (forward declaration in the header, include in the `.cpp`) |
| `src/panels/FileModel.*`, `SelectGroupDialog.*`, `FileView.h`, `PathBar.h`, `PaneWidget.h` | no include from another module (forward declarations only) |
| `src/ops/OperationRunner.cpp` | **`app/Dialogs.h`** · `ops/FileOps.h` (through `OperationRunner.h`) |
| `src/ops/OperationRunner.h` | `ops/FileOps.h`; forward-declares `class Dialogs;` |
| `src/ops/FileOps.*`, `src/ops/Shell.*` | Qt and standard library only |
| `src/tools/SearchWindow.cpp` | `app/Dialogs.h` · `ops/Shell.h` |
| `src/tools/MultiRenameWindow.cpp` | `app/Dialogs.h`, `app/Theme.h` · `ops/FileOps.h` |
| `src/tools/DuplicatesWindow.cpp` | `app/Dialogs.h`, `app/Theme.h` · `ops/FileOps.h` · `panels/FileModel.h` |
| `src/tools/ChecksumWindow.cpp` | `app/Dialogs.h` · `panels/FileModel.h` |
| `src/tools/CompareWindow.cpp` | `app/Dialogs.h`, `app/Theme.h` |
| `src/tools/PropertiesWindow.cpp` | `panels/FileModel.h` only |
| `src/tools/RenameRules.cpp` | `ops/FileOps.h` (`FileOps::isAllowedName`) |
| `src/tools/FileSearch.cpp`, `DuplicateFinder.cpp`, `Checksums.cpp`, `LineDiff.cpp` | own header + Qt + standard library |
| `src/viewer/ViewerWindow.cpp` | `app/Dialogs.h` · `ops/Shell.h` · `viewer/Highlighter.h` |

Tests (which `src/` headers each program includes directly):

| Test | Headers from `src/` |
|---|---|
| `tests/helpers.h` | `app/Dialogs.h`, `panels/FileModel.h` |
| `mainwindow.cpp` | `app/CommandLine.h`, `app/Updater.h`, `app/MainWindow.h`, `app/Settings.h`, `app/Theme.h`, `panels/SelectGroupDialog.h`, `panels/FileProxyModel.h`, `panels/FileView.h`, `panels/PaneWidget.h`, `tools/PropertiesWindow.h`, `viewer/ViewerWindow.h` |
| `panewidget.cpp` | `app/Dialogs.h`, `app/Settings.h`, `ops/OperationRunner.h`, `panels/FileModel.h`, `FileProxyModel.h`, `FileView.h`, `PaneWidget.h` |
| `filemodel.cpp`, `fileview.cpp` | `panels/FileProxyModel.h` (+ `FileView.h` for `fileview`) |
| `pathbar.cpp` | `panels/PathBar.h` |
| `fileops.cpp` | `ops/FileOps.h` |
| `operationrunner.cpp` | `app/Dialogs.h`, `ops/OperationRunner.h` |
| `shell.cpp` | `ops/Shell.h` |
| `dialogs.cpp` | `app/Dialogs.h`, `ops/FileOps.h` |
| `commandline.cpp` | `app/CommandLine.h` |
| `viewer.cpp` | `app/Theme.h`, `viewer/Highlighter.h`, `viewer/ViewerWindow.h` |
| `multirename.cpp` | `app/Theme.h`, `ops/FileOps.h`, `tools/MultiRenameWindow.h`, `tools/RenameRules.h` |
| `duplicates.cpp` | `tools/DuplicateFinder.h`, `tools/DuplicatesWindow.h` |
| `checksum.cpp` | `tools/ChecksumWindow.h` |
| `filesearch.cpp` | `tools/FileSearch.h`, `tools/SearchWindow.h` |
| `compare.cpp` | `tools/CompareWindow.h`, `tools/LineDiff.h` |

## 3. Intra-module includes

- `app`: `MainWindow.cpp` → every other `app` header; `Updater.cpp` → `Theme.h`; `Theme.cpp` → `Icons.h`; `Settings.h` → `Theme.h`. `Icons.h`, `Dialogs.h` (apart from `ops/FileOps.h`), `CommandLine.h`, `AboutDialog.h`, `Updater.h` include nothing from `src/`.
- `panels`: `PaneWidget.cpp` → `FileModel.h`, `FileProxyModel.h`, `FileView.h`, `PathBar.h`; `FileView.cpp` → `FileModel.h`, `FileProxyModel.h`; `FileProxyModel.cpp` → `FileModel.h`. `SelectGroupDialog.*` stands alone.
- `ops`: `OperationRunner.h` → `FileOps.h`. `FileOps` and `Shell` do not include each other.
- `tools`: each window header includes its engine (`SearchWindow.h` → `FileSearch.h`, `MultiRenameWindow.h` → `RenameRules.h`, `DuplicatesWindow.h` → `DuplicateFinder.h`, `ChecksumWindow.h` → `Checksums.h`, `CompareWindow.h` → `LineDiff.h`). No engine includes another engine or a window; `PropertiesWindow.h` has no engine.

## 4. Layering rules that hold today

1. `ops/FileOps` and `ops/Shell` are the bottom layer: Qt Core / Gui types and the standard library only. Nothing in them includes another `src/` module.
2. Engines (`FileSearch`, `RenameRules`, `DuplicateFinder`, `Checksums`, `LineDiff`) include no widget header. They depend on Qt Core types (`QString`, `QDateTime`, `QCryptographicHash`, `QCollator`, `QRegularExpression`) plus — for `RenameRules` — `ops/FileOps.h`.
3. `panels` never includes `tools`, `viewer` or `app/MainWindow.h`.
4. `tools` and `viewer` never include `app/MainWindow.h` or `panels/PaneWidget.h`; they are opened by `MainWindow` and report through signals.
5. `app` is not a leaf: `MainWindow.cpp` is the top of the tree and includes `app`, `panels`, `ops`, `tools` and `viewer`.

## 5. Exceptions to the layering

| Exception | Where | Why it exists / what it means |
|---|---|---|
| `ops` → `app` | `src/ops/OperationRunner.cpp` includes `app/Dialogs.h` and calls `m_dialogs.tell(...)` and `m_dialogs.askOverwrite(...)` | The only place `ops` reaches into `app`. `OperationRunner.h` keeps a forward declaration (`class Dialogs;`) so the header itself stays clean, but `OperationRunner` is not UI-free in the sense `FileOps`/`Shell` are: it needs the `Dialogs` type and `QProgressDialog`. The rest of `ops` does not depend on it. |
| `app` → everything | `src/app/MainWindow.cpp` | By design: the composition root. But it means `app` cannot be built or reasoned about without `panels`, `tools`, `viewer` and `ops`. |
| `tools` → `panels` | `ChecksumWindow.cpp`, `DuplicatesWindow.cpp`, `PropertiesWindow.cpp` include `panels/FileModel.h` | Only for `FileEntry`, `FileModel::ColumnCount`/`humanSize` — not for a widget. A small shared-types header would remove this edge. |
| `app/Dialogs.h` → `ops/FileOps.h` | `src/app/Dialogs.h` | `askOverwrite` returns `FileOps::Existing`; so everything that includes `Dialogs.h` transitively includes `FileOps.h`. |
| Engine → ops | `src/tools/RenameRules.cpp` includes `ops/FileOps.h` | `FileOps::isAllowedName` is the single name-policy function. |
| `QFileSystemModel` in three places | `src/app/CommandLine.cpp`, `src/panels/PathBar.cpp`, `src/panels/PaneWidget.cpp` | Three separate `QFileSystemModel` instances (path completion in the command line, completion in the path bar, the optional folder tree). |
| `Shell.cpp` has a Linux branch | `src/ops/Shell.cpp:42` (`Q_OS_LINUX` volume filter) and the `#else` branch at `:80` (Linux terminal candidates) | Linux is not built or tested; the branch is dead code for the supported platforms. |

## 6. Cycles

No `#include` cycle exists between modules (the include graph is a DAG: `main` → `app` → {`panels`, `tools`, `viewer`, `ops`} → `ops`, plus the one `ops/OperationRunner.cpp` → `app/Dialogs.h` edge, which does not close a cycle because `Dialogs.h` includes only `ops/FileOps.h`).

At the *class ownership* level there is one cycle by design: `MainWindow` owns `OperationRunner` and `PaneWidget`s; each `PaneWidget` holds `OperationRunner &` and `Dialogs &` that belong to the `MainWindow`.

## 7. High fan-in

| Header | Included directly by (files under `src/`) |
|---|---|
| `ops/FileOps.h` | `Dialogs.h`, `OperationRunner.h`, `MainWindow.cpp`, `PaneWidget.cpp`, `MultiRenameWindow.cpp`, `DuplicatesWindow.cpp`, `RenameRules.cpp` (7) |
| `app/Dialogs.h` | `MainWindow.cpp`, `PaneWidget.cpp`, `OperationRunner.cpp`, `SearchWindow.cpp`, `MultiRenameWindow.cpp`, `DuplicatesWindow.cpp`, `ChecksumWindow.cpp`, `CompareWindow.cpp`, `ViewerWindow.cpp` (9) — every tool window except `PropertiesWindow.cpp` |
| `panels/FileModel.h` | `MainWindow.cpp`, `PaneWidget.cpp`, `FileProxyModel.cpp`, `FileView.cpp`, `ChecksumWindow.cpp`, `DuplicatesWindow.cpp`, `PropertiesWindow.cpp` (7) |
| `app/Theme.h` | `main.cpp`, `Settings.h`, `MainWindow.cpp`, `Updater.cpp`, `FileView.cpp`, `PathBar.cpp`, `MultiRenameWindow.cpp`, `DuplicatesWindow.cpp`, `CompareWindow.cpp` (9) |
| `ops/Shell.h` | `MainWindow.cpp`, `PaneWidget.cpp`, `PathBar.cpp`, `SearchWindow.cpp`, `ViewerWindow.cpp` (5) |
