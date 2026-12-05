# SPEC-WORK-001 — Research

Date: 2026-12-05. All line numbers are from the working tree of the main
checkout as read on 2026-12-05 (HEAD `575939e` "Roadmap: WORK-001 taken on
for its plan", plus uncommitted `.moai/state/` and roadmap edits).
**The tree is moving:** two SPECs are being run right now in sibling
worktrees (`SPEC-VIEW-001` in `WT-view-highlight`,
`SPEC-PATH-001` in `WT-path-copies`, see the roadmap's "In progress"
table), and `SPEC-THUMB-001` is planned and waiting. None of them has
landed on `main` yet; each of them touches `PaneWidget`, `MainWindow` or
their tests, so every line number here must be re-read at the run phase.
The baselines in §6 were measured on this checkout today.

The feature: save the tabs of both panes, with their folders and names,
under a name; bring a set back in one step; manage the list. The brief
(`.moai/plans/roadmap.md:181-188`) says to keep to folders and tab names
only — TABS-001 will grow the tab state later.

## 1. Tab state today

- `src/panels/PaneWidget.h:167-172` — the `Tab` struct, private inside
  `PaneWidget`: `path` ("the folder shown"), `title` ("when the user gave
  the tab a name"), `history` (QStringList, for Back and Forward) and
  `position` (int, where in the history the tab stands). There is no
  active flag: the current tab is wherever `QTabBar::currentIndex()`
  points. The list is owned by the pane: `QList<Tab> m_tabList`
  (`PaneWidget.h:239`) next to `QTabBar *m_tabs` (`PaneWidget.h:231`).
  Nothing else holds tab state — no model, no separate tab class.
- Reading it back: `tabPaths()` (`src/panels/PaneWidget.cpp:422-429`)
  returns only the paths, left to right — **the tab names are not
  reachable from outside the pane today**, and they are not persisted
  either (see §2). `directory()` (`:399-402`) is the current tab's path;
  `tab()` (`:628-640`) is the current `Tab`, with a static `nowhere`
  fallback when there is none.
- Adding: `addTab(const QString &path = {})` (`:653-681`). An empty path
  means the folder shown, or the home folder when the pane has none
  (`:657-660`); a file path is replaced by its folder, with the file
  asked for as the next selection (`:662-666`). The path is
  `QDir::cleanPath`-ed, the `Tab` is appended with `history = {path}`,
  `position = 0` (`:667-669`), and then — behind a
  `QSignalBlocker block(m_tabs)` (`:671`) — the `QTabBar` tab is added,
  given a tooltip with the path and a custom close button
  (`closeButton()`, `:685-703`: a `QToolButton` on the tab's RightSide
  that finds its own tab again by scanning the bar, so moving tabs does
  not move the closing), `setCurrentIndex(index)` is called, and the tab
  is loaded once by hand (`loadTab()`, `:679`). `stateChanged()` ends it
  (`:680`). **Because every tab is made current as it is added, a pane
  that gets its tabs in a loop ends up on its last tab.**
- Closing: `closeTab(int index)` (`:705-724`) refuses when it is the
  last tab ("The last tab stays: a pane always shows a folder",
  `:707-708`), removes the `Tab` and the bar's tab (the bar's signals
  blocked), reloads when the closed one was current, emits
  `stateChanged()`. `closeCurrentTab()` (`:586-589`) forwards the
  current index. The custom close buttons land in the same function.
- Renaming: `renameTab(int index)` (`:726-740`), reached only by
  double-clicking a tab (`tabBarDoubleClicked` → `renameTab`,
  `:350`). It asks through the `Dialogs` seam
  (`m_dialogs.askText(tr("Name the tab"), ...)`), trims, stores — an
  empty answer clears the name back to the folder-derived one — and
  `setTabText` + `stateChanged()`. There is no menu entry for renaming.
- Reordering: the bar is movable (`setMovable(true)`, `:245`);
  `QTabBar::tabMoved` → `m_tabList.move(from, to)` + `stateChanged()`
  (`:351-354`). That is the only place tab order changes after adding.
- Switching: `nextTab()` / `previousTab()` (`:570-584`) step
  round-robin, only while there are two or more. The `currentChanged`
  connection (`:338-348`) remembers the outgoing folder's selection,
  clears the pending-selection state, reloads and emits
  `stateChanged()`.
- Loading a tab: `loadTab()` (`:786-809`) sets the path bar, the tab's
  text and tooltip, re-points the `QFileSystemWatcher` at the folder
  (`:795-801`) and hands the folder to the model (`m_model->setPath`).
  Navigation inside a tab goes through `navigateTo`
  (`:742-762`, refuses missing or unreadable folders with
  `m_dialogs.tell`) and `showFolder` (`:764-784`), which truncates the
  forward history and appends.
- Titles: `tabTitle(int index)` (`:642-651`) shows the custom
  `title`, else `QDir(path).dirName()`, else `Shell::volumeName(path)`
  for the root of a volume.
- Signals: `stateChanged()` covers every tab change (add, close,
  rename, move, switch, navigate — and every listing or selection
  change, emitted at the end of `updateStatus()`, `:1454`).
  `MainWindow` connects it to `refreshActions()`
  (`src/app/MainWindow.cpp:153`). There is no per-tab signal (no
  tabAdded/tabClosed/tabRenamed). The other signals are `activated`,
  `transferRequested`, `viewRequested`, `editRequested`
  (`PaneWidget.h:154-161`).
- Per-pane state that is *not* per tab: the filter field is one
  `QLineEdit` per pane (`m_filter`, `:288-295`, wired to
  `FileProxyModel::setFilterText` at `:359`) and is **never cleared on a
  tab switch** — `loadTab()` does not touch it. The sort indicator is a
  per-pane `QHeaderView` state (`src/panels/FileView.cpp:206-207`),
  not per tab. The remembered cursor/selection per folder lives in
  `m_remembered` (`PaneWidget.h:245`, `rememberSelection` `:878-888`,
  `restoreSelection` `:890-952`), is never persisted and never cleared
  for the pane's lifetime.

## 2. Persistence today

- Backend: `QSettings`, and nothing else. `Settings::values()`
  (`src/app/Settings.cpp:14-18`) returns a function-local static
  `QSettings`. `Settings::storeIn(folder)` (`:6-12`) redirects every
  later `QSettings` to `IniFormat` files under `folder` — for tests and
  `--render` only ("Call before anything else here is used",
  `src/app/Settings.h:24-27`), because the static is created on first
  use. No JSON file is involved; the only `QJson*` use in `src/` is the
  updater parsing GitHub's answer (`src/app/Updater.cpp:10-12, 112`).
- Where on disk: the organisation and application names are set in
  `src/main.cpp:63-65` (`CJ-1981` / `io.github.CJ-1981` /
  `Rust Commander`). With the native format this is, verified on this
  machine, `~/Library/Preferences/com.io-github-cj-1981.Rust Commander.plist`
  on macOS, and the registry under `HKCU\Software\CJ-1981\Rust Commander`
  on Windows (Qt's standard mapping; no Windows machine was used here).
  Linux is not built for (`.moai/project/tech.md:96`).
- The keys (the full table is in `.moai/project/structure.md:170-183`):
  - Tabs: `panes/0/tabs` and `panes/1/tabs`, plain `QStringList` —
    `Settings::tabPaths(int pane)` / `setTabPaths(int pane, const
    QStringList &paths)` (`Settings.cpp:91-99`). Paths only; no names,
    no active index, no per-tab anything.
  - Favorites: `bookmarks/items`, a `QSettings` array of `name`/`path`
    — `bookmarks()` / `setBookmarks(const QVector<Bookmark> &)`
    (`:101-129`). Read: `beginReadArray`, one `Bookmark {name, path}`
    per entry (`Bookmark` is `Settings.h:16-19`). Write: `remove`
    then `beginWriteArray` — the whole list is replaced every time.
  - Layout: `layout/window` (geometry) and `layout/divider` (splitter
    state, byte arrays) — `saveLayout(QMainWindow*, const QByteArray
    &splitterState)` / `restoreLayout(QMainWindow*)`
    (`:131-143`).
  - The rest: `appearance/theme`, `appearance/scheme`,
    `appearance/textScale`, `files/showHidden`, `files/folderTree`,
    `cmdline/history`, `updates/checkOnStart` (`Settings.cpp:20-89`).
- When things are saved:
  - **Tabs are saved only at quit.** `MainWindow::closeEvent`
    (`src/app/MainWindow.cpp:898-911`): first every `ViewerWindow`
    child is asked to close, and one that stays open vetoes the quit
    (`:901-906`); then `Settings::setTabPaths(0, m_left->tabPaths())`
    and `setTabPaths(1, m_right->tabPaths())` (`:907-908`), then
    `Settings::saveLayout(this, m_splitter->saveState())` (`:909`).
    Nothing writes the tab keys at any other time (the only other
    writer is `--render`, `src/main.cpp:22-23`).
  - Everything else is written immediately on change: bookmarks on
    add/remove (`MainWindow.cpp:349, 810`), theme on pick
    (`:408-413`), history on each command line run (`:660`),
    text scale on zoom (`:599`). `QSettings` batches the disk writes
    itself.
- Restore at startup: `startFolders(int pane)` (`MainWindow.cpp:64-71`)
  reads `Settings::tabPaths(pane)` and falls back to `{QDir::homePath()}`
  when the list is empty. The constructor adds one tab per saved path,
  left pane first (`:126-131`). Then `Settings::restoreLayout(this)`
  (`:132-137`): the geometry is applied inside `restoreLayout`
  (`Settings.cpp:141`), the splitter state is restored only when
  non-empty, else `setSizes({1, 1})`. The active pane is always the
  left one at start (`setActivePane(m_left)`, `:140`), the focus goes to
  the left file list (`:139`). The active tab index is **not**
  stored — the pane ends up on its last tab because of the
  `setCurrentIndex` in `addTab` (§1); `tabsAndDividerAreSavedOnClosing`
  asserts exactly that (`tests/mainwindow.cpp:626-632`: after restart
  the left pane's directory is `f.b`, the second tab). The active pane,
  per-tab history, filter text and the folder-sizes switch are not
  persisted either (`.moai/project/structure.md:184` says so
  explicitly).
- Invalid or missing folders on restore: nothing checks them. `addTab`
  does not test existence (`PaneWidget.cpp:653-681`), so a saved folder
  that has vanished becomes a normal tab whose listing fails:
  `FileModel::setPath` → `listingFailed` → `updateStatus`
  (`PaneWidget.cpp:215`), the status line says "Nothing here"
  (`:1406-1407`), no dialog appears. (The refusal with a message exists
  only in `navigateTo`, `:749-756`, which is not on the startup path.)
- Schema versioning and migration: none. There is no version key
  anywhere in `Settings`, no migration code, no `contains()` fallback
  chains; readers just take the default when a key is missing. New keys
  appear without ceremony (e.g. `files/folderTree` was added later the
  same way).

## 3. Favorites / hotlist today

This is the one existing "named list the user manages", and the pattern
a workspace list should follow.

- Data model: `Settings::Bookmark {QString name; QString path;}`
  (`Settings.h:16-19`), kept as a `QVector<Bookmark>` and stored as the
  `bookmarks/items` array (§2). `setBookmarks` writes the whole array
  every time; there is no incremental API, no order guarantee beyond
  append order, no rename operation (rename = read, change, write all).
- Adding: the `a.addFavorite` action (`MainWindow.cpp:333-350`) — no
  shortcut, no dialog: the name is `QDir(folder).dirName()`, a folder
  already in the list (by path) is skipped silently, and the whole
  updated vector is written back. **The user cannot rename a favorite,
  and cannot reorder them.**
- Showing: the Go menu holds the *Favorites* submenu
  (`createMenus`, `MainWindow.cpp:507-509`), refilled from scratch on
  every `aboutToShow` by `fillFavorites()` (`:780-800`): the
  `addFavorite` action first, then — when the list is empty — a
  disabled "(nothing yet)" entry and an early return; otherwise a
  separator, a *Remove* submenu, and one action per bookmark with the
  name as text and the path as tooltip, each triggering
  `m_active->navigateTo(path)` (`:796`). Removal goes through
  `removeFavorite(path)` (`:802-811`), a read-filter-write. The same
  refill-on-aboutToShow pattern is used for *Volumes* (`fillVolumes`,
  `:768-778`, from `Shell::volumes()`).
- The hotlist: `a.hotlist` (`Ctrl+D`, `:330-332`) pops the very same
  favorites menu over the active pane
  (`m_favorites->popup(m_active->mapToGlobal(QPoint(6, 0)))`). The
  comment at `:328-329` records the intent: Ctrl+D is Total Commander's
  hotlist; "Adding a folder is in the list itself".
- Shortcuts involved: only `Ctrl+D` (`:330`); `addFavorite` has none.
  Note the README says "`Ctrl+D` adds the folder shown" at
  `README.md:116` — imprecise; `README.md:179` has it right (the popup
  opens, and adding is an entry in it).
- Accessors for tests: `favoritesMenu()` and `volumesMenu()`
  (`MainWindow.h:88, 87`).
- Tests: `favoritesCanBeAddedAndRemoved`
  (`tests/mainwindow.cpp:559-597`) — triggers `addFavorite` twice
  (once is enough), reads `Settings::bookmarks()`, fills the menu by
  invoking its `aboutToShow`, finds the entry and the Remove submenu,
  navigates by triggering the entry, and removes it; and
  `ctrlDOpensTheHotlistAndEntriesNavigate` (`:748-771`) — presses
  Ctrl+D, finds the popup among `QApplication::activePopupWidget()`,
  triggers the entry, and asserts **nothing was asked**: a hotlist
  entry goes there without questions.
- What earlier SPECs decided about such lists: nothing. SPEC-UI-001 is
  the folder-tree SPEC (`SPEC-UI-001/spec-compact.md`); its only
  test-infra decision of note for this SPEC is the trailing
  `QTemporaryDir m_settings` member pattern. SPEC-THUMB-001's plan
  claims `Ctrl+1` for its Tiles toggle (`SPEC-THUMB-001/plan.md:452-455`)
  — a shortcut a workspaces menu must not take. The roadmap's gap table
  lists "Changelog in Help, accessibility, export settings in one file"
  as things the app does not have (`.moai/plans/roadmap.md:91`); no
  SPEC decided how a manager dialog should look, because none exists.

## 4. Applying a tab set

- There is **no "set tabs" function**. The pane's API is per-tab:
  `addTab` / `closeTab` / `nextTab` / `previousTab` /
  `closeCurrentTab` (`PaneWidget.h:104-107, 84-87`). Only the
  constructor's loop over `startFolders` (`MainWindow.cpp:126-131`)
  builds a whole pane's row of tabs, by calling `addTab` repeatedly —
  and it demonstrates the current-index behavior of §1.
  Replacing a pane's tabs with a given list in one step is new code in
  `PaneWidget`: it cannot be composed from the existing API, because
  the last tab cannot be closed (`:707-708`) and each `addTab` reloads
  and emits. The shape to follow is `addTab`'s own: build the
  `m_tabList` entries, rebuild the bar behind a `QSignalBlocker`, then
  one `loadTab()` and one `stateChanged()`.
- What breaks if a pane's folder changes under it:
  - Copy/move jobs: `OperationRunner` jobs carry absolute source and
    target paths fixed at enqueue time — `MainWindow::transfer`
    (`:712-728`) reads the other pane's `directory()` when F5/F6 is
    triggered, and `PaneWidget::paste` (`PaneWidget.cpp:1271-1344`)
    likewise; nothing re-reads the pane's folder while the job runs.
    On `OperationRunner::finished`, `MainWindow` refreshes **both**
    panes (`:121-124`) — each pane refreshes whatever it shows then,
    so a pane that has moved on simply reloads its new folder. The
    progress dialog is parented to the window. Quit mid-job is safe:
    the runner's destructor cancels and waits
    (`src/ops/OperationRunner.h:35-42`, 76-84; threading story in
    `.moai/project/structure.md` §Threading Model). So applying a
    workspace while a copy runs is functionally safe; the copy keeps
    going into the folder it was given, and the pane shows the new
    tabs while the progress window is still up.
  - Selection memory: `m_remembered` (§1) is per pane and keyed by
    folder, so folders that were open before the apply keep their old
    cursor/selection for when the user goes back to them.
  - The watcher is re-pointed by `loadTab` (`:795-801`); a stale
    watch on an abandoned folder is removed.
  - Viewer windows: each holds its own path
    (`src/viewer/ViewerWindow.h:25`) and is unaffected. The command
    line parses against the active pane's folder at Enter time
    (`MainWindow.cpp:647`).
- An "open folder in the other pane" path: none exists as such.
  Menu-driven navigation always acts on the *active* pane
  (`m_active->navigateTo(...)` in `fillVolumes` `:776` and
  `fillFavorites` `:796`). Programmatically,
  `rightPane()->addTab(path)` is all it takes — the tests do exactly
  that (`tests/mainwindow.cpp:603`). A workspace apply is the first
  code that sets a specific pane's tabs from outside its own user
  actions.

## 5. Menus, shortcuts and actions

- Building: `MainWindow::createMenus()` (`src/app/MainWindow.cpp:460-540`)
  — one `menuBar()->addMenu(tr("&..."))` per menu, actions added by
  pointer in a fixed order with `addSeparator()` between groups. The
  tab actions sit in the View menu (`:520-523`); the favorites/hotlist
  machinery sits in the Go menu (`:497-509`). A new menu would follow
  the same shape and keep a `QMenu *` member beside `m_favorites` /
  `m_volumes` (`MainWindow.h:126-127`).
- Making actions: `createActions()` (`:163-458`) and its `make` lambda
  (`:168-181`): every action gets an icon by name
  (`Icons::setIcon(action, QLatin1String(icon))`), its shortcuts, a
  tool tip "Text (key)", a handler, and — when the first argument is a
  slot address — a place in the `Actions` struct
  (`MainWindow.h:25-70`). Actions not made with `make` (text-size
  trio `:351-360`, quit `:417-421`, updater pair `:363-370`) are plain
  `new QAction` + `Icons::setIcon`. The clipboard actions carry
  `QAction::NoRole` for macOS (`:194-210`) — a menu action whose text
  Qt's heuristic might merge (a workspace menu action named like a
  system role) would need the same, though no current name collides.
- Shortcut registration: `action->setShortcuts(list)` through `make`,
  with `QKeySequence(QLatin1String(...))` via the `key` helper
  (`:73-76`). Platform differences are inline `#ifdef Q_OS_MACOS`
  blocks (`:219-225` trash, `:276-281` properties, `:295-299` hidden
  files, `:312-319` tab switching). The three clipboard shortcuts are
  `WidgetWithChildrenShortcut` attached to each pane's `FileView`
  (`:211-216`) so they stay field keys inside text fields; everything
  else is a window shortcut. **There is no conflict-checking code** —
  no app-level shortcut map, no `QShortcutMap` inspection, nothing
  greps for "conflict" in `src/`. Qt resolves an ambiguous key to the
  most recently enabled applicable action silently. A planned
  SETTINGS-001 (editable shortcuts) will have to discover them all in
  `createActions` / the `Actions` struct; nothing today names them
  (no `setObjectName` on actions, no objectName convention beyond
  widgets like `m_filter` → "filter").
- Which keys are taken: the README's keyboard tables
  (`README.md:126-191`) are the faithful inventory (F2-F8, Del,
  Ctrl+A/C/F/G/H/K/L/M/N/R/T/U/W/X/V, Ctrl++/-, Ctrl+Alt+=/-, Alt +
  arrows/Home/Enter, Ctrl+Shift+C/D/H/T, Ctrl+F3, Ctrl+D, Ctrl+Q,
  Ctrl+wheel, plus macOS variants Ctrl+I, Ctrl+Alt+Left/Right,
  Ctrl+Backspace, Alt+Backspace, Ctrl+Shift+Backspace). Free-ish
  families: `Alt+1..9`, `Ctrl+Shift+1..9`, F9-F12, and plain
  `Ctrl+1..9` **except Ctrl+1**, which SPEC-THUMB-001's plan claims for
  Tiles (`SPEC-THUMB-001/plan.md:452-455`) — a plan, not yet code, but
  the roadmap says it runs before any stage-B work.
- Dynamic section pattern: the one-item-per-saved-thing pattern is
  `fillFavorites`/`fillVolumes` (§3): clear on `aboutToShow`, refill,
  a trailing management affordance inside the same menu (favorites
  use a *Remove* submenu; there is **no "Manage…" item anywhere** in
  the app yet, and no dialog that manages a list — the closest thing
  to a small dialog is `SelectGroupDialog`
  (`src/panels/SelectGroupDialog.{h,cpp}`), a plain `QDialog` built in
  code, and the naming input seam is `Dialogs::askText`
  (`src/app/Dialogs.h:24-25`), already scripted in tests.

## 6. Test infrastructure

- Framework: Qt Test, one program per area. Sources in `tests/<name>.cpp`
  (17 programs), registered in `CMakeLists.txt:143-150` — each becomes
  `test_<name>`, links `app_core` + `Qt6::Test`, and is registered with
  CTest with `QT_QPA_PLATFORM=offscreen` and `CTEST_TEST_TIMEOUT` 60
  (`CMakeLists.txt:140, 149`). Programs end with `QTEST_MAIN` (or
  `QTEST_GUILESS_MAIN`? — no: they use `#include <QTest>` +
  `QTEST_MAIN(...)`, e.g. `tests/mainwindow.cpp` last lines) and declare
  tests as `private slots:`.
- Settings under test: no dedicated Settings program, and none is
  needed — every program that touches settings calls
  `Settings::storeIn(<QTemporaryDir>)` in `initTestCase`
  (`tests/mainwindow.cpp:208-212`, `tests/panewidget.cpp:264-269`)
  **before** anything else uses `Settings`, and `tests/mainwindow.cpp`
  additionally clears the store in `init()` of every test
  (`:214-218`) so tests do not see each other's keys. Assertions go
  through the `Settings::` statics directly
  (`QCOMPARE(Settings::tabPaths(0), ...)` in
  `tabsAndDividerAreSavedOnClosing`, `:609-610`). The temp dir is a
  **trailing member** of the test class (`private: QTemporaryDir
  m_settings;` after all slots, `tests/mainwindow.cpp:204-205`) —
  putting it before the slots silently turns them into non-slot
  functions (`.moai/project/structure.md:191` warns about exactly
  this).
- Helpers: `tests/helpers.h` — `writeFile`, `makeFolder`, `waitListed`
  (polls until a `FileModel` has its listing, 15 s cap), `names`,
  `rowOfName`, `readFile`, and `ScriptedDialogs` (`:90-125`), which
  answers `askText`/`ask`/`tell`/`askOverwrite` from fields the test
  sets and records what was asked (`textsAsked`, `questions`,
  `told`, `offered`). `renamingIsAskedFor`
  (`tests/panewidget.cpp:676`) shows the askText scripting pattern that
  a "name the workspace" flow would use.
- Fixtures: `tests/mainwindow.cpp:92-151` — a real `MainWindow` with
  left pane on `<temp>/a` and right on `<temp>/b` (or a folder passed
  in), `settle()` waits for both listings, `click(pane, name)` makes a
  pane active; the window starts with the left pane active
  (`MainWindow.cpp:140`). `tests/panewidget.cpp:72-98` — one
  `PaneWidget` in a bare `QWidget` window over `<temp>/home/a`.
- Counting convention: Qt's `Totals:` figure counts every executed
  slot **including `initTestCase()` and `cleanupTestCase()`**, but not
  the per-test `init()`/`cleanup()` — so "38" for `test_mainwindow`
  means 36 test functions. `SPEC-THUMB-001/plan.md:522` documents the
  same off-by-two.
- Baselines, measured on this checkout today (Ninja `build/`,
  `cmake --build build` no-op, offscreen):
  - `test_mainwindow`: `Totals: 38 passed, 0 failed, 0 skipped` —
    36 test functions (34 declared no-arg slots + `f5…`/`f3…` names a
    naive grep misses; the PASS list is authoritative).
  - `test_panewidget`: `Totals: 41 passed, 0 failed` — 39 test
    functions.
  - `test_dialogs`: 6; `test_commandline`: 9; `test_clipboard`: 4.
  - Whole suite: `RC_TEST_TRASH=1 ctest --test-dir build
    --output-on-failure --timeout 120` → `100% tests passed, 0 tests
    failed out of 17`, ~21 s.
  - These are the same figures SPEC-PATH-001 recorded at its plan
    phase (`SPEC-PATH-001/research.md` §5: 38 and 41), and its plan
    expects 44 / 42 **after** PATH-001 runs (`plan.md:147, 156, 182-183`).
    SPEC-VIEW-001's plan expects `test_viewer` to go 9 → 23
    (`SPEC-VIEW-001/plan.md:156, 206, 227`). A workspaces SPEC must
    re-measure both figures at its own run phase, since two of those
    SPECs are running now.
- Commands (README.md:229 and 250-262, tech.md:40-68; this machine's
  `build/CMakeCache.txt` confirms `CMAKE_PREFIX_PATH=/Users/chimin/Qt/6.10.3/macos`):
  - Configure: `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    -DCMAKE_PREFIX_PATH="$HOME/Qt/6.10.3/macos"`
  - Build: `cmake --build build`
  - One program: `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow`
    (CTest sets the platform; running by hand must set it)
  - Suite: `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure
    --timeout 120` (the trash test needs the env var, README.md:258)

## 7. Documentation that will need a change

- `README.md`:
  - `:65` — tabs ("...a double-click on a tab gives it a name... The
    tabs of both panes are back at the next start") — workspaces
    extend this sentence.
  - `:116` — Favorites/volumes bullet (and its Ctrl+D imprecision,
    §3) — the Workspaces bullet goes beside it.
  - `:120` — "The window size and position, the divider, the theme,
    the favorites and the tabs are remembered between starts." —
    add workspaces.
  - `:166-191` — the "Tabs, panes and the view" keyboard table — a row
    for whatever shortcut the menu gets (if any).
  - `:256` — "seventeen test programs" — only if this SPEC adds a
    program (it likely does not; see §Recommendation).
- `.moai/project/structure.md`:
  - `:107` MainWindow row, `:109` Settings row ("see §State
    Persistence"), the persistence table `:170-183` (new key rows),
    the not-persisted note `:184`, the tests layout `:186-192`,
    and "Where to Change What" `:194-206` ("Add a persisted
    preference → accessor pair in `src/app/Settings.{h,cpp}`").
- `.moai/project/tech.md`: the Settings row of the stack table
  (`:13`, "no database"), and `:65` — its test count line is stale
  ("16 CTest entries ... 236 declared test functions"; today it is 17
  programs; this SPEC's sync should not have to fix that, but the plan
  should not quote it).
- `.moai/project/product.md` — updated by SPEC-CLIP-001 together with
  README (its commit `f3900bf` carried `README.md`, `product.md`,
  `structure.md` and the SPEC folder in one commit).
- CHANGELOG convention: **there is no app changelog.** No CHANGELOG
  file exists anywhere in the repository; `.moai/evolution/changelog.md`
  is MoAI tooling, not the app; the roadmap lists "Changelog in Help"
  as a gap (`.moai/plans/roadmap.md:91`). The convention to follow is
  SPEC-CLIP-001's: "`README.md` and `.moai/project/product.md` are
  updated in the sync phase, not here" (`SPEC-CLIP-001/plan.md:285-286`),
  and the SPEC's single commit carries code + docs + SPEC folder
  together (`f3900bf`).

## 8. Conventions

- Comment language: English, full sentences, plain declarative tone —
  "The last tab stays: a pane always shows a folder."
  (`PaneWidget.cpp:707`); "Adding a folder is in the list itself."
  (`MainWindow.cpp:329`). Reasons in comments, not restatements.
- @MX tags, real examples in the files this SPEC touches:
  - `@MX:NOTE: [SPEC-CLIP-001] ...` — `MainWindow.cpp:194-196` (why the
    clipboard actions carry `NoRole`), `:199-201` (why they are
    `WidgetWithChildrenShortcut`, "Do not make these
    WindowShortcuts").
  - `@MX:WARN: [AUTO] ...` + `@MX:REASON: ...` —
    `PaneWidget.cpp:86-87` (GUI-thread freeze in `filterAcceptsRow`),
    `:106-107` (Qt 6.10-only API guarded), `:1139-1140` (stale proxy
    index crash in `syncTree`), with an `@MX:TODO` at `:1141`.
  - `@MX:WARN:` without marker + `@MX:REASON:` — `PaneWidget.cpp:1269-1270`
    (paste rules before the runner), `FileModel.cpp:264-265`,
    `Clipboard.cpp:81, 104-105`.
  Pattern: tag on the first line, `[SPEC-ID]` or `[AUTO]` marker,
  `@MX:REASON:` line directly after carrying the why.
- Naming: functions and tests lowerCamelCase with no underscores
  (`addTab`, `fillFavorites`, `tabsCanBeAddedSwitchedAndClosed`);
  members `m_camelCase`; `Settings` accessors are paired
  `thing()` / `setThing(...)` statics; keys are `group/name` strings.
- Error handling: no exceptions anywhere (the `throw` hits in `src/`
  are prose in comments). Forms seen: `bool` + `QString *error`
  out-param (`FileOps`), `std::optional<QString>` for asked text
  (`Dialogs::askText`, consumed in `renameTab`,
  `PaneWidget.cpp:731-737`), user-facing refusals via
  `m_dialogs.tell(title, message)` (`navigateTo`, `:750-755`), and
  silent early returns for impossible states (`closeTab` `:708`,
  `nextTab` `:573`). A workspace "apply" that meets a vanished folder
  should follow `addTab`/`navigateTo`'s split: silently create the
  tab (restore path, §2) or tell and stay (user-navigation path).
- String literals: `tr(...)` through a file-local helper that fixes
  the context (`MainWindow.cpp:51-54`, `PaneWidget.cpp:125-128` —
  `QCoreApplication::translate("MainWindow", text)`);
  `QStringLiteral`, `QLatin1String`, `QLatin1Char`; no `u8` literals;
  no translation files ship, so `translate` returns the source text.
  `QStringList` and `QVector<Struct>` are the container norms.
- JSON handling: none outside `Updater` (§2). Persistence is
  `QSettings` only.

## 9. Risks and implicit contracts

- **The active-tab contract.** Restore leaves each pane on its *last*
  tab, and the tests assert it (`tests/mainwindow.cpp:626-632`; the
  mechanism is `addTab`'s `setCurrentIndex`, §1). If a workspace
  records and restores an active tab per pane, that test's "on the tab
  that was open" expectation stays true only by accident (both panes
  had one tab). The plan should decide explicitly and, if it records
  an index, clamp it (`tab()` guards `:631-632`; `closeTab` of the
  current one falls to the neighbour).
- **Names are the first persisted consumer of `Tab.title`.**
  `tabPaths()` cannot carry them (§1), so saving names means a new
  pane accessor or a wider return type — `PaneWidget.h/.cpp` will
  change even under a narrow reading of the brief ("Settings + a
  menu").
- **Per-pane leftovers after an apply.** The filter text survives
  (§1) — applying a workspace while "txt" is in the filter shows
  filtered listings of the new folders; the sort indicator and the
  folder-tree/folder-sizes switches are per pane too. The brief says
  keep to folders and names, so the plan must decide: clear the
  filter on apply, or leave it.
- **Fixed names vs derived names.** `tabTitle` derives from the folder
  when `title` is empty (`:642-651`); a workspace entry should store
  the empty title as empty and re-derive at apply time, or a workspace
  restored after the folder was renamed keeps a stale caption.
  Renaming a tab *then* saving is the case to test.
- **Two instances share the settings file.** `QSettings` has no
  locking; each process caches and syncs lazily, last writer wins per
  key. Tabs already have this (written once at quit); a workspace list
  written immediately on save is *more* exposed to the second
  instance's own writes overwriting it (its `setTabPaths` at quit does
  not touch `workspaces/items`, so per-key contention is limited to
  two instances saving workspaces simultaneously — rare, but the
  whole-array rewrite pattern of `setBookmarks` means no merge).
- **Save-at-quit ordering.** Tabs are saved after viewers agree to
  close (`:901-906`) — a vetoed quit leaves the tab keys untouched
  (good), and a crash loses the session's tab changes (today's
  behavior, unchanged by this SPEC unless the SPEC also starts saving
  tabs eagerly, which it should not). A saved workspace must be
  written when the user saves it, not at quit, so it survives both.
- **Tab-count and size.** No cap exists on tabs; a workspace can hold
  dozens of paths. `QTabBar` scrolls (`:248`) and restores fine, but
  the INI format stores a `QStringList` value comma-separated with
  Qt's escaping — exotic folder names (commas, `=`, newlines) must
  round-trip; Qt escapes them, and a test should prove it for a
  workspace entry, since bookmarks store two scalar strings per array
  entry and never hit this.
- **Applying into a pane mid-copy.** Functionally safe (§4), but the
  progress dialog stays up over a pane that has changed under it, and
  the refresh on `finished` reloads the new folder. A "disable apply
  while `m_runner->isBusy()`" guard is possible (`OperationRunner.h:35`)
  but has no precedent — the app never disables navigation during
  jobs today.
- **Pane identity vs screen side.** `swapPanes` re-adds widget(0)
  (`:324-327`): `m_left`/`m_right` keep pointing at the same panes; the
  keys `panes/0`, `panes/1` follow the pane objects, not the screen
  sides, after a swap-and-quit. Workspaces inherit whatever this means
  today; storing per-pane lists under 0/1 keeps the current semantics.
- **Shortcut collisions with running SPECs.** THUMB-001's plan claims
  `Ctrl+1` (§3); TABS-001 will add tab verbs. With no conflict
  checker in the app, an accidental collision is silent — the new
  menu's shortcuts (if any) should be chosen from the free families
  in §5 and asserted in a test the way `theEditMenuHolds...` asserts
  menu contents.
- **Pre-existing probe noise.** `MainWindow.cpp:605` has an unguarded
  `qWarning() << "PROBE selectGroup"` (the other probes are
  env-guarded: `RC_KEY_PROBE` `PaneWidget.cpp:864, 892`,
  `RC_PAINT_PROBE` `FileView.cpp:108, 270`). Not this SPEC's to fix,
  but it will show in offscreen runs.

## 10. File inventory

Line counts as of this reading; function ranges are the load-bearing
ones.

- `src/app/Settings.h` — 61 lines. `Bookmark` `:16-19`; `values()`
  `:22`, `storeIn()` `:27`; `tabPaths`/`setTabPaths` `:51-52`;
  `bookmarks`/`setBookmarks` `:54-55`; `saveLayout`/`restoreLayout`
  `:58-60`. A workspace pair slots beside `:54-55`, copying the
  Bookmark pattern.
- `src/app/Settings.cpp` — 143 lines. `storeIn` `:6-12`; `values`
  `:14-18`; `tabPaths` `:91-94`; `setTabPaths` `:96-99`;
  `bookmarks` `:101-114`; `setBookmarks` `:116-129`; `saveLayout`
  `:131-136`; `restoreLayout` `:138-143`.
- `src/app/MainWindow.h` — 142 lines. `Actions` `:25-70` (new action
  slots beside `addFavorite`/`hotlist` `:58, 66`); menu members
  `:126-129` (a `m_workspaces` beside `m_favorites`); method
  declarations `:113-115` (`fillFavorites`/`removeFavorite` — the
  fill/remove pair a workspaces menu would mirror).
- `src/app/MainWindow.cpp` — 911 lines. `startFolders` `:64-71`;
  constructor `:80-143` (tab restore `:126-131`, layout `:132-137`);
  `addPane` `:147-161`; `createActions` `:163-458` (hotlist `:330-332`,
  addFavorite `:333-350`); `createMenus` `:460-540` (Go menu
  `:497-509`); `refreshActions` `:730-756`; `fillVolumes` `:768-778`;
  `fillFavorites` `:780-800`; `removeFavorite` `:802-811`;
  `closeEvent` `:898-911` (tab save `:907-908`).
- `src/panels/PaneWidget.h` — 251 lines. `Tab` `:167-172`; public tab
  API `:84-87, 104-106`; `m_tabList` `:239`. **This file changes** for
  whatever reads/writes full tab state (a `struct TabState` or a
  title-aware accessor, plus a `setTabs(...)`).
- `src/panels/PaneWidget.cpp` — 1455 lines. Tab wiring in `buildUi`
  `:237-355` (bar setup `:239-259`, `currentChanged` `:338-348`,
  `tabMoved` `:351-354`); `tabPaths` `:422-429`; `nextTab`/`previousTab`
  `:570-584`; `tab()` `:628-640`; `tabTitle` `:642-651`; `addTab`
  `:653-681`; `closeButton` `:685-703`; `closeTab` `:705-724`;
  `renameTab` `:726-740`; `navigateTo` `:742-762`; `showFolder`
  `:764-784`; `loadTab` `:786-809`; `updateStatus` ends with
  `stateChanged()` `:1454`.
- `tests/mainwindow.cpp` — 1217 lines, 36 test functions (`Totals:
  38`). Fixtures/helpers `:42-153`; settings setup `:208-218`;
  `favoritesCanBeAddedAndRemoved` `:559-597`;
  `tabsAndDividerAreSavedOnClosing` `:599-633`;
  `ctrlDOpensTheHotlistAndEntriesNavigate` `:748-771`; the
  Edit-menu-exact test that a new menu must not break
  (`theEditMenuHoldsCutCopyAndPasteAndF5StaysTheOtherPane`,
  `:1002-1030`, compares one menu's actions exactly — a workspaces
  menu is separate, so it survives untouched).
- `tests/panewidget.cpp` — 1307 lines, 39 test functions (`Totals:
  41`). Fixture `:70-98`; `tabsCanBeAddedSwitchedAndClosed` `:575-594`;
  `renamingIsAskedFor` `:676-702` (the askText scripting a
  save-workspace prompt test would copy).
- `tests/helpers.h` — 125 lines (`ScriptedDialogs` `:90-125`).
- `CMakeLists.txt` — 151 lines. `APP_TESTS` `:143-144` — only touched
  if a new program is added (recommendation: not).
- Docs: `README.md` 278 lines (§7 lists the lines);
  `.moai/project/structure.md` 206 lines; `.moai/project/tech.md`
  113 lines; `.moai/project/product.md`.

Does PaneWidget need to change? **Yes.** It owns `m_tabList` and
`m_tabs`; no other class can read titles or replace the tab set. The
minimum change is one accessor that returns `{path, title}` pairs (or
the active index with them) and one function that replaces the whole
set in one step, both in the shape of `addTab` (`QSignalBlocker`, one
`loadTab()`, one `stateChanged()`). Settings and MainWindow alone
cannot deliver the brief's "with their folders and names".

## Not verified here

- The Windows registry path and the INI round-trip of exotic paths in
  a `QStringList` value (Qt's documented escaping was not exercised;
  no Windows machine in the plan phase).
- Whether a `QTabBar::tabMoved`-driven reorder reaches
  `m_tabList.move` in every drag case (connected at
  `PaneWidget.cpp:351-354`, but no test drags a tab today — the
  reorder path is untested code a workspace save would read).
- What the native macOS settings plist holds after a real
  `storeIn`-less run on this machine (the plist exists — its exact key
  spelling for `panes/0/tabs` was read from the code, not from the
  file).
- Line numbers against the moment the run phase starts: two SPECs are
  running in worktrees and THUMB-001 waits; each touches the files in
  §10 (hazard as in SPEC-PATH-001 research §6, H-10 in its plan).
- Whether THUMB-001 keeps its claim on `Ctrl+1` (a plan, not code).
- The exact behavior of `Settings::values()` when `storeIn` is called
  *after* a first accidental use (the static would already point at
  the native store; every test avoids it, and the plan should keep
  that ordering sacred).

## Recommendation

Three candidate shapes, cheapest first:

- **A. A `workspaces/items` QSettings array, mirroring bookmarks
  (recommended).** `Settings::Workspace {QString name; QString left;
  QString right;}` where `left`/`right` are the two panes' tab paths —
  and, for names, either a third pair of string lists or a small
  per-tab sub-shape: `Settings::WorkspaceTab {QString path; QString
  title;}` held as `QVector<WorkspaceTab>` per pane inside the array
  entry (the QSettings array allows nested scalars; a
  `tabs/<i>/path` + `tabs/<i>/title` sub-array inside each entry).
  Accessor pair `workspaces()` / `setWorkspaces()` copied line-for-line
  from `bookmarks()`/`setBookmarks()` (`Settings.cpp:101-129`). The
  menu is a fourth Go-menu entry refilled on `aboutToShow` after
  `fillFavorites` (`MainWindow.cpp:780-800`): *Save current tabs…*
  (asks the name via `Dialogs::askText`), one entry per workspace,
  a *Remove* submenu — the exact favorites anatomy, which the two
  existing tests (`:559-597`, `:748-771`) already know how to drive.
  The pane grows `tabStates()`/`setTabs(...)` (§10). Costs: ~1
  accessor pair in Settings, 1 menu + 2-3 actions in MainWindow, 2
  functions in PaneWidget, ~4-6 new tests in `tests/mainwindow.cpp`
  (+1-2 in `tests/panewidget.cpp` for `setTabs`), one README bullet +
  table row, structure.md rows. Nothing new conceptually; every piece
  has a precedent the tests already exercise. TABS-001 later adds its
  fields to the same array entries without breaking old ones.
- **B. Paths only, names derived at apply.** Store just the path
  lists (today's `tabPaths()` shape, per pane, under a name) and let
  `tabTitle` re-derive. Smallest possible change — arguably reachable
  without touching PaneWidget if apply loops `addTab`. But it drops
  "with their ... names" from the brief: a renamed tab saved into a
  workspace loses its name, which the user will read as a bug, and
  TABS-001 would rewrite the storage anyway.
- **C. A JSON file beside the settings.** A versioned
  `workspaces.json` in the `storeIn` folder (and beside the native
  store for real runs), with the schema free to grow for TABS-001.
  Cleanest migration story and exact string semantics. Cost: a second
  persistence mechanism where the code base has exactly one; a new
  "where does the file live when `storeIn` was not called" question
  (the native-store folder is not otherwise exposed by the app); more
  tests. Nothing else in the app keeps structured state this way.

Recommendation: **A.** It stays inside the one settings mechanism the
app has, reuses the two strongest precedents (the bookmarks array for
storage, the favorites menu for management), satisfies folders and
names, and is fully testable offscreen through the existing
`ScriptedDialogs` + `storeIn` seams. Option C's versioning worry is
real but premature: QSettings entries can gain sub-keys later (missing
keys read as defaults, §2), so TABS-001 can evolve A without a
migration.

Open decisions for a human:

1. **Scope of one workspace.** Only the two panes' tab folders and
   names (the brief's letter); or also each pane's active tab index
   (cheap, fixes the "ends on the last tab" surprise for restores);
   or also the active pane and the divider (the divider is stored
   globally at quit today — a per-workspace divider would be
   overwritten by the next quit).
2. **Where the list is managed.** Inline in the menu, favorites-style
   (*Save current tabs…* / entries / *Remove* submenu, no rename, no
   reorder — exactly what favorites offer today), or a proper manager
   dialog (rename + reorder; none exists in the app yet to copy).
3. **What applying does to the current tabs.** Replace silently (the
   hotlist precedent asserts "nothing was asked", `:769-770`), or ask
   when the current tabs differ from any saved state. And: replace
   both panes always, or per pane from the entry's submenu?
4. **Shortcuts.** None per workspace (the list is unbounded), or
   `Ctrl+Shift+1..9` for the first nine (family free today; `Ctrl+1`
   itself is claimed by THUMB-001's plan).
5. **Duplicate names on save.** Overwrite the existing workspace, or
   refuse, or auto-suffix ("name 2" — the app already has
   `unusedName` for files, `PaneWidget.cpp:984-996`).
6. **Filter and view leftovers on apply.** Clear the pane's filter
   text or keep it; leave sort, folder-tree and folder-sizes switches
   alone (the brief's "folders and names only" suggests yes).
