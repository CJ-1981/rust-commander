# Rust Commander — Entry Points

## 1. Process entry: `main()` — `src/main.cpp:41`

```
int main(int argc, char *argv[])
```

Argument scan (`main.cpp:44–59`): a hand-written loop over `argv` that recognises exactly three options; anything else is ignored.

| Option | Value | Effect |
|---|---|---|
| `--render <png>` | path of the image to write | Switches to render mode (see §2). |
| `--theme <light\|dark>` | theme name | Passed through `Theme::modeFromName(renderTheme, Theme::Mode::System)`; an unknown value means System. |
| `--path <folder>` | folder path | Written into the render-only settings store as the start folder of both panes. |

Normal mode (`main.cpp:62–81`):

1. `QApplication app(argc, argv)`.
2. `QCoreApplication::setOrganizationName("CJ-1981")`, `setOrganizationDomain("io.github.CJ-1981")`, `setApplicationName("Rust Commander")`, `setApplicationVersion(APP_VERSION)` — these locate the `QSettings` store.
3. `Theme::apply(Settings::themeMode(), Settings::scheme())`.
4. `connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, &app, [](Qt::ColorScheme) { Theme::refreshSystem(); })`.
5. `MainWindow window; window.show(); return app.exec();`.

Shutdown goes through `MainWindow::closeEvent` (`src/app/MainWindow.cpp:862`), which saves tab paths and layout (see `data-flow.md` §4).

## 2. `--render` mode — `renderTo()` — `src/main.cpp:18`

When `--render` is present, `qputenv("QT_QPA_PLATFORM", "offscreen")` is set before `QApplication` is built, and after the names are set:

1. `Settings::storeIn(QDir::temp().filePath("rust-commander-render"))` — the run must not touch the user's real settings (`main.cpp:70`).
2. `renderTo(renderTarget, mode, startPath)`:
   - `Theme::apply(mode)`;
   - if `--path` was given, `Settings::setTabPaths(0, {startPath})` and `setTabPaths(1, {startPath})`;
   - `MainWindow window; window.resize(1180, 660); window.show();`
   - 40 × (`QCoreApplication::processEvents(AllEvents, 20)` + `QThread::msleep(10)`), then one more `processEvents(AllEvents, 50)` — enough for layouts and the first listings;
   - `window.grab().save(renderTarget)`; `window.close()`;
   - returns 0 when the PNG was saved, 1 otherwise, and `main` returns that value directly (no `app.exec()`).

Usage: `rust-commander --render shot.png --theme dark --path <folder>`. For a local run use the build-tree binary; the CI-made macOS bundle lacks the `offscreen` platform plugin unless it is added (CI adds it for its own smoke test).

## 3. Main window construction — `MainWindow::MainWindow()` — `src/app/MainWindow.cpp:79`

Called from `main()` in both modes. Tests construct `MainWindow` themselves (`tests/mainwindow.cpp`, `tests/panewidget.cpp`); each test class sets `Settings::storeIn(...)` in `initTestCase` so the real settings are never touched. Order inside the constructor:

| Step | Call | Produces |
|---|---|---|
| 1 | member initialisers | `m_dialogs` (given or `new GuiDialogs(this)`), `m_runner = new OperationRunner(*m_dialogs, this)` |
| 2 | `new QSplitter(Qt::Horizontal)`, `m_themeMenu = new QMenu("&Theme")` | the frame the panes are added to |
| 3 | `m_left = addPane(); m_right = addPane();` | two `PaneWidget(*m_dialogs, *m_runner, m_splitter, m_themeMenu)` + their signal wiring (`addPane`, `:142`) |
| 4 | `createActions()` (`:157`) | all `QAction`s of `MainWindow::Actions` (40), the text-size actions, updater actions, theme `QActionGroup`, `m_quit`; hands context-menu and toolbar actions to both panes |
| 5 | `createMenus()` (`:432`) | menus File, Go (with Volumes and Favorites sub-menus), View (with Theme), Help |
| 6 | `createCommandLine()` (`:545`) | `m_commandLine = new CommandLine` + `commandEntered` → `runCommandLine` |
| 7 | `createKeyRow()` (`:509`) | the bottom row: eight function-key buttons, the command line, the version label |
| 8 | central widget, `statusBar()->hide()`, event filters on `qApp` and the splitter handle | |
| 9 | `connect(m_runner, &OperationRunner::finished, ...)` | both panes refresh after any operation |
| 10 | `startFolders(0)` / `startFolders(1)` → `addTab(path)` per entry | tabs from `Settings::tabPaths`, home folder when empty |
| 11 | `Settings::restoreLayout(this)` → `m_splitter->restoreState` | window geometry and divider |
| 12 | `m_left->setFocusToFiles(); setActivePane(m_left); Theme::applyTextScale(...)` | initial active pane and text size |

## 4. Menu and shortcut dispatch — `src/app/MainWindow.cpp`

Every command is a `QAction` created in `createActions()` through the local helper `make(slot, icon, text, keys, handler)` (`:162–175`), which creates the action, attaches the icon name (`Icons::setIcon`), sets the shortcuts, connects `triggered` to `handler`, and stores it in `Actions`. Handlers capture `pane` = a lambda returning `m_active`, so **every action acts on the pane used last**. The same `QAction` objects are then placed in the menu bar (`createMenus`), in each pane's toolbar (`PaneWidget::setActions`; the button list is built in `MainWindow.cpp:405–429`), in the pane context menus (`setMenuActions`) and in the key row (`createKeyRow`), so one `triggered` path serves all.

Shortcuts (from `createActions`; macOS additions in `#ifdef Q_OS_MACOS`):

| Action | Keys | Handler |
|---|---|---|
| open | — | `pane()->openCursor()` |
| view / edit | F3 / F4 | `showViewer(pane()->cursorPath(), false / true)` |
| newFolder / newFile | F7 / Ctrl+N | `pane()->newFolder()` / `newFile()` |
| rename | Shift+F6, F2 | `pane()->renameCursor()` |
| copy / move | F5 / F6 | `pane()->copyToOtherPane()` / `moveToOtherPane()` → `transferRequested` → `MainWindow::transfer` (`:679`) |
| trash / erase | F8, Del / Shift+F8, Shift+Del (+ Ctrl+Backspace, Alt+Backspace / Ctrl+Shift+Backspace on macOS) | `pane()->deleteSelected(false / true)` |
| terminal | Ctrl+Alt+T | `pane()->openTerminalHere()` |
| multiRename / duplicates / search | Ctrl+M / Ctrl+Shift+D / Ctrl+F3 | `MultiRenameWindow::open`, `DuplicatesWindow::open`, `SearchWindow::open` with `*m_dialogs, this` |
| checksum / compare | — / Ctrl+Shift+C | `ChecksumWindow::open(cursor or directory)`, `CompareWindow::open(selected[0], selected[1])` |
| commandLine | Ctrl+K | focus `m_commandLine`, reload history from `Settings` |
| back / forward / up / home | Alt+Left / Alt+Right / Alt+Up / Alt+Home | `goBack / goForward / goUp / goHome` |
| typePath | Ctrl+G | `pane()->typePath()` |
| selectGroup / unselectGroup | Ctrl++ , Ctrl+= / Ctrl+- | `MainWindow::selectGroup(true / false)` (`:570`) |
| properties | Alt+Enter (+ Ctrl+I on macOS) | `new PropertiesWindow(paths, this)` |
| refresh / filter / selectAll | Ctrl+R / Ctrl+F / Ctrl+A | `refresh / showFilter / selectAll` |
| hidden | Ctrl+H (Ctrl+Shift+H on macOS) | `pane()->toggleHidden()` — checkable |
| folderSizes | Ctrl+L | `pane()->toggleFolderSizes()` — checkable |
| folderTree | Ctrl+Shift+T | `pane()->toggleFolderTree()` — checkable |
| newTab / closeTab | Ctrl+T / Ctrl+W | `addTab / closeCurrentTab` |
| nextTab / previousTab | Ctrl+Tab, Ctrl+Shift+Tab (Ctrl+Alt+Right / Left on macOS) | `nextTab / previousTab` |
| swapPanes | Ctrl+U | moves the first splitter widget to the end |
| hotlist | Ctrl+D | pops up `m_favorites` at the active pane |
| addFavorite | — (inside the Favorites menu) | `Settings::bookmarks` → append → `Settings::setBookmarks` |
| biggerText / smallerText / normalText | Ctrl+Alt+= / Ctrl+Alt+- / — | `zoomText(1.1)`, `zoomText(1/1.1)`, `zoomText(-1)` |
| updaterCheck / updaterAtStart | — (Help menu) | `m_updater->check(this)` / `Settings::setUpdatesAtStart(on)` |
| about | — | `AboutDialog(this).exec()` |
| quit | `QKeySequence::Quit`, Ctrl+Q | `QWidget::close` |
| theme group | — (View → Theme menu) | `Settings::setThemeMode` + `setScheme` + `Theme::apply` |

Menus (`createMenus`, `:432–507`): **File** (open, view, edit, newFolder, newFile, rename, copy, move, trash, erase, terminal, search, multiRename, duplicates, checksum, compare, selectGroup, unselectGroup, properties, closeTab, quit) · **Go** (back, forward, up, home, typePath, Volumes ▸, Favorites ▸, hotlist) · **View** (refresh, filter, selectAll, hidden, folderSizes, folderTree, newTab, nextTab, previousTab, swapPanes, Theme ▸, biggerText, smallerText, normalText) · **Help** (updaterCheck, updaterAtStart, about). `Volumes` and `Favorites` are filled on `QMenu::aboutToShow` by `fillVolumes()` (`:732`, from `Shell::volumes()`) and `fillFavorites()` (`:744`, from `Settings::bookmarks()`).

Key handling outside actions — `MainWindow::eventFilter` (`:777`, installed on `qApp` and on the splitter handle):

- Splitter handle: double-click resets both panes to equal width; the following release is swallowed.
- Ctrl/Cmd + wheel anywhere in the window: `zoomText`.
- Tab / Shift+Tab / Backtab without modifiers: `switchPane(backwards)` — unless the focus is in a text field (`QLineEdit`, `QPlainTextEdit`, `QTextEdit`) or a popup is open.
- Space, Insert, Return, Enter, Backspace, Menu and bare printable keys, when the focus is on a non-text widget of this window: forwarded to the active pane's `FileView` with `QApplication::sendEvent`.

Active-pane tracking: `PaneWidget::activated` → `MainWindow::setActivePane` (`:655`) sets both panes' `active` property, moves focus to the file list, and calls `refreshActions()` (`:697`) which enables / disables and checks the actions from the active pane's state.

## 5. The command line — `src/app/CommandLine.{h,cpp}`

- Widget: `CommandLine::CommandLine()` (`CommandLine.cpp:56`) builds a `QFileSystemModel`-backed `QCompleter`. Enter emits `commandEntered(text)`; Escape emits `focusRequested()`; Up/Down walk `m_history` (`stepHistory`, `:107`).
- Parsing: `static bool CommandLine::parse(const QString &line, const QString &folder, Command *command, QString *error)` (`CommandLine.cpp:134`) → `Command { Kind, path, program, arguments }` with `Kind ∈ { Navigate, View, Edit, Open, Launch }`. `Navigate` is `cd <path>` or a bare folder path; `View` / `Edit` are `view <file>` / `edit <file>`; `Open` is a file that exists; `Launch` is anything else, read as program + arguments.
- Execution: `MainWindow::runCommandLine()` (`MainWindow.cpp:608`) parses against `m_active->directory()`, reports `error` through `Dialogs::tell`, stores the line in `Settings::commandHistory()` (newest last, at most 30 entries — although the comment says "newest first"), then dispatches:

| Kind | Effect |
|---|---|
| `Navigate` | `m_active->navigateTo(command.path)` |
| `View` / `Edit` | `showViewer(path, false / true)` |
| `Open` | `Shell::open(path)`; on failure `Dialogs::tell` |
| `Launch` | `QProcess::startDetached(program, arguments)`; on failure `Dialogs::tell` |

Afterwards focus returns to the active pane's file list.

## 6. Self-updater entry points — `src/app/Updater.{h,cpp}`

| Entry point | Line | Called by | Behaviour |
|---|---|---|---|
| `void Updater::check(QWidget *parent)` | `Updater.cpp:81` | `MainWindow` Help-menu action "Check for &updates…" (`MainWindow.cpp:337`) | `report(parent, …, quiet = false)`: always reports the outcome, even when this build is the newest. |
| `void Updater::checkQuietly()` | `Updater.cpp:86` | **no caller** | Same as `check` with `quiet = true`: silent on "up to date" and on network error. |
| `static QString Updater::currentVersion()` | `:62` | `report` | `APP_VERSION` (`"0.3.0"` from CMake). |
| `static bool Updater::isNewer(candidate, current)` | `:67` | `report`; `tests/mainwindow.cpp::theUpdaterKnowsNewerVersions` | Numeric, dot-separated compare. |
| `void Updater::report(...)` (private) | `:91` | `check` / `checkQuietly` | `GET https://api.github.com/repos/CJ-1981/rust-commander/releases/latest`; picks the first `.zip` asset whose name contains `-macos` / `-windows`; compares versions; on a newer release shows an "Install now / Open the releases page / Later" dialog. |
| `void Updater::install(...)` (private) | `:179` | accepted report dialog | Downloads the asset, verifies SHA-256, writes the helper script, starts it detached, `QApplication::quit()` (`:279`). |

The data flow is in `data-flow.md` §5. The Help-menu toggle "Check for updates at &startup" writes `Settings::setUpdatesAtStart`, but nothing reads `updatesAtStart()` to start a check, and `checkQuietly()` is never called — there is no update check at startup today.

## 7. Tool and viewer entry points (static `open()` factories)

All are called from `MainWindow::createActions()` handlers with `*m_dialogs, this`; each factory sets `Qt::WA_DeleteOnClose` and returns the window.

| Factory | File | Opened by |
|---|---|---|
| `SearchWindow::open(startFolder, dialogs, parent)` | `src/tools/SearchWindow.cpp:238` | action `search` |
| `MultiRenameWindow::open(files, dialogs, parent)` | `src/tools/MultiRenameWindow.cpp` | action `multiRename` |
| `DuplicatesWindow::open(startFolder, dialogs, parent)` | `src/tools/DuplicatesWindow.cpp` | action `duplicates` |
| `ChecksumWindow::open(file, dialogs, parent)` | `src/tools/ChecksumWindow.cpp:294` | action `checksum` |
| `CompareWindow::open(left, right, dialogs, parent)` | `src/tools/CompareWindow.cpp` | action `compare` |
| `ViewerWindow::open(path, mode, dialogs, parent)` | `src/viewer/ViewerWindow.cpp:55` | `MainWindow::showViewer` (view / edit actions, pane `viewRequested` / `editRequested`, command line `view` / `edit`) |
| `new PropertiesWindow(paths, this)` — no factory | `src/tools/PropertiesWindow.cpp` | action `properties` (`MainWindow.cpp:260`) |
| `SelectGroupDialog dialog(this); dialog.exec()` — modal, no factory | `src/panels/SelectGroupDialog.cpp` | `MainWindow::selectGroup` |
| `AboutDialog(this).exec()` — modal | `src/app/AboutDialog.cpp` | action `about` |

## 8. Operation entry points (not user-facing entry points of the process, but the way work enters `ops`)

- `OperationRunner::copy / move / remove / trash` (`src/ops/OperationRunner.cpp:102–139`) — called from `PaneWidget::copyTo`, `moveTo`, `dropped` (`src/panels/PaneWidget.cpp:1074, 1083, 1140, 1142`) and `deleteSelected` (`:982, 984`).
- `FileOps::rename` — `PaneWidget::renameCursor`, `MultiRenameWindow::renameAll` / `undo`.
- `FileOps::remove` / `FileOps::trash` — `DuplicatesWindow::removeMarked` (its own worker thread, not `OperationRunner`).
- `FileOps::makeFolder` / `makeFile` — `PaneWidget::newFolder` / `newFile`.
- `Shell::open` — `PaneWidget::openCursor`, `ViewerWindow`, `MainWindow::runCommandLine`, `SearchWindow::revealRequested` fallback.

## 9. Test program entry points

Each `tests/<name>.cpp` ends with `QTEST_MAIN(Test<Name>)`, which supplies the `main()` (a `QApplication` on the offscreen platform, then `QTest::qExec`). CTest runs each binary with `QT_QPA_PLATFORM=offscreen` and a 60 s timeout (`CTEST_TEST_TIMEOUT`, `CMakeLists.txt`).

| CTest name | Source | Test class | `QTEST_MAIN` at line | Declared slots |
|---|---|---|---|---|
| `filemodel` | `tests/filemodel.cpp` | `TestFileModel` | 479 | 11 |
| `fileview` | `tests/fileview.cpp` | `TestFileView` | 700 | 16 |
| `fileops` | `tests/fileops.cpp` | `TestFileOps` | 795 | 23 |
| `shell` | `tests/shell.cpp` | `TestShell` | 63 | 3 |
| `operationrunner` | `tests/operationrunner.cpp` | `TestOperationRunner` | 330 | 9 |
| `pathbar` | `tests/pathbar.cpp` | `TestPathBar` | 281 | 7 |
| `panewidget` | `tests/panewidget.cpp` | `TestPaneWidget` | 702 | 26 (see note) |
| `mainwindow` | `tests/mainwindow.cpp` | `TestMainWindow` | 907 | 31 |
| `viewer` | `tests/viewer.cpp` | `TestViewer` | 809 | 23 |
| `multirename` | `tests/multirename.cpp` | `TestMultiRename` | 1155 | 28 |
| `duplicates` | `tests/duplicates.cpp` | `TestDuplicates` | 1224 | 30 |
| `checksum` | `tests/checksum.cpp` | `TestChecksum` | 493 | 10 |
| `filesearch` | `tests/filesearch.cpp` | `TestFileSearch` | 444 | 10 |
| `compare` | `tests/compare.cpp` | `TestCompare` | 389 | 12 |
| `dialogs` | `tests/dialogs.cpp` | `TestDialogs` | 126 | 4 |
| `commandline` | `tests/commandline.cpp` | `TestCommandLine` | 198 | 7 |

Total declared: 236. Note on `panewidget`: in `tests/panewidget.cpp` the access specifier `private:` at line 146 comes right after `initTestCase();` and before the other 25 declarations, so those 25 are private member functions rather than test slots; by reading the source, `test_panewidget` registers only `initTestCase`. Confirmed by running `build/bin/test_panewidget` with `QT_QPA_PLATFORM=offscreen`: only `initTestCase` and `cleanupTestCase` execute (2 passed, 0 failed).

Environment variables used by tests: `RC_TEST_TRASH=1` enables the Trash test in `tests/fileops.cpp:412` (skipped otherwise). `RC_KEY_PROBE` and `RC_PAINT_PROBE` turn on debug logging in `src/panels/{PaneWidget,FileModel,FileView}.cpp` but are not set by any test.
