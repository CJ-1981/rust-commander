# SPEC-TABS-001 — Research

Read on the working tree of `main` at `cce646d` on 2026-12-05. The lines
are to be re-read at the start of the run: two branches that are not on
`main` yet move them (§8).

Brief (`.moai/plans/roadmap.md`, "TABS-001 — Tab lock, keep open, drop on a
tab, drag to the other pane (M)"): lock a tab to its folder, keep a tab
open, drop files on a tab, hold a drag over a tab to switch to it, drag a
tab to the other pane (copy with a modifier), close the other tabs, reopen
a closed tab. **Where:** `src/panels/PaneWidget.{h,cpp}`.

## §1 Tab state and the tab bar

- The tab is `PaneWidget::Tab {path, title, history, position}`
  (`src/panels/PaneWidget.h:175-180`), held in `QList<Tab> m_tabList`
  (`PaneWidget.h:250`). `tab()` and its `const` twin return a static
  "nowhere" tab for an index out of range (`PaneWidget.cpp:630-642`).
  There is no flag of any kind on a tab today.
- The bar is a plain `QTabBar *m_tabs` (`PaneWidget.h:242`), not a
  subclass. Set up at `PaneWidget.cpp:245-252`: not closable (closability
  is faked, below), movable, not expanding, elided in the middle, scroll
  buttons on, document mode, `ClickFocus`. A `QToolButton` with the plus
  icon stands right of it (`PaneWidget.cpp:254-260`).
- **Close buttons are the pane's own.** `closeButton()`
  (`PaneWidget.cpp:687-705`) makes a 16×16 `QToolButton` named `tabClose`
  ("×", tooltip "Close tab (Ctrl+W)") whose `clicked` finds its own tab
  by scanning `m_tabs->tabButton(i, QTabBar::RightSide)`. So a moved tab's
  button stays wired to the right tab. It is installed in `addTab`
  (`:676`). `tabCloseRequested` is still connected (`:351`) but never
  fires from the bar's own chrome.
- **Label:** `tabTitle(int)` (`PaneWidget.cpp:644-653`) — the user's
  `title`, else the folder's name, else the volume's name at a root. The
  tooltip is the full path (`:675`, refreshed in `loadTab` at `:795`).
- **Creation:** `addTab(const QString &path = {})`
  (`PaneWidget.cpp:655-683`) — empty path means the folder shown, else
  home; a file path becomes its folder with `m_selectNext` set; history
  is seeded `{path}`; the bar calls run under a `QSignalBlocker` so
  `loadTab()` runs exactly once. `addTab` **also makes the tab current**:
  there is no way to add a tab in the background, and no way to add one
  in the middle.
- **Switch:** the `currentChanged` lambda (`PaneWidget.cpp:340-350`)
  remembers the selection, resets `m_selectNext`, `m_lastCursorRow`,
  `m_reloading`, calls `loadTab()`, emits `stateChanged()`.
  `nextTab()` / `previousTab()` (`:572-586`) do nothing under two tabs.
- **Close:** `closeTab(int)` (`PaneWidget.cpp:707-726`) **refuses while
  fewer than two tabs exist** (`:710`, "The last tab stays: a pane always
  shows a folder"). Otherwise it removes the tab from the list and the
  bar under a blocker, and reloads when the closed one was current. The
  `Tab` is destroyed: **no closed-tab stack exists** (grep
  `reopen|closedTab|m_closed`: nothing in `src/`).
- **Rename:** `renameTab(int)` on `tabBarDoubleClicked` (`:352`, body
  `:728-742`) — `m_dialogs.askText("Name the tab", …)`; an empty answer
  clears the name.
- **Reorder:** the bar's own move, `tabMoved` → `m_tabList.move(from, to)`
  (`PaneWidget.cpp:353-356`). There is no tear-off anywhere.
- **No tab context menu.** `showContextMenu` (`PaneWidget.cpp:1430-1435`)
  is wired to the file view only (`:385`); `m_tabs` has no
  `customContextMenuRequested`.
- `loadTab()` (`PaneWidget.cpp:788-811`): path bar, tab text and tooltip,
  watcher path, `m_model->setPath`, selection, `updateStatus()`.

Public members that concern tabs (`PaneWidget.h`): `directory()` :45,
`isActive()` :50, `tabPaths()` :52, `nextTab()` :85, `previousTab()` :86,
`closeCurrentTab()` :87, `setActive()` :100, `addTab` :105, `closeTab`
:106, `navigateTo` :110, `goBack/Forward/Up/Home` :111-114, `refresh`
:115; signals `activated(PaneWidget*)` :164, `transferRequested` :165,
`stateChanged()` :169; `eventFilter` :172 (activates the pane on a press,
a focus-in or a wheel turn over any child, `PaneWidget.cpp:619-628`).

Callers outside the pane: `MainWindow::addPane` connects the three
signals (`src/app/MainWindow.cpp:152-155`); the startup adds one tab per
stored path (`:126-131`, `startFolders` `:64-71`); the actions `newTab`
Ctrl+T (`:329`), `nextTab` / `previousTab` (`:332-340`), `closeTab` Ctrl+W
(`:341`); the File menu holds `closeTab` (`:508`), the View menu the three
tab actions (`:543-546`); `closeEvent` saves the paths (`:932-933`).

## §2 What is stored

`Settings::tabPaths(int pane)` / `setTabPaths(int pane, const QStringList &)`
(`src/app/Settings.h:50-52`, `Settings.cpp:91-99`) under
`panes/<0|1>/tabs`: a plain list of folder paths. No names, no flags.
The list is written in `MainWindow::closeEvent` only (`:932-933`) and
restored in the constructor through `addTab`. Tests redirect the store
with `Settings::storeIn(folder)` (`Settings.cpp:6-12`).

**A settings file cannot hold a flag today, and the shape is moving.**
`SPEC-WORK-001`'s branch (§8) adds `workspaces/items`; `SPEC-SESS-001`
(draft, being planned on that branch) grows the restart state from paths
to paths plus names, index for index. Both plans hand the growth to
TABS-001 in so many words (`SPEC-WORK-001/plan.md:137`, its `spec.md`
§F). TABS-001 follows SESS-001's shape and does not invent a second one.

## §3 Navigation

- `navigateTo(const QString &path)` (`PaneWidget.cpp:744-764`): cleans the
  path; a file becomes its folder with `m_selectNext`; a missing or
  unreadable folder is refused with `m_dialogs.tell` and nothing changes
  (`:751-758`); ends in `showFolder(target)`. Callers: the path bar
  (`:360`), the tree (`:192-194`), the view (`:372-373`), `goHome`
  (`:859-862`), `MainWindow` volumes (`:801`), favorites (`:821`), the
  command line (`:687`).
- `showFolder(folder)` (`PaneWidget.cpp:766-786`) is the one funnel that
  changes a tab's folder: it remembers the selection, truncates the
  forward branch, appends to `history`, sets `position` and `tab().path`,
  calls `loadTab()`, emits `stateChanged()`.
- `goBack` / `goForward` (`:813-843`) move `position`, set `path` from
  `history`, reload. `goUp` (`:845-857`) sets `m_selectNext` and calls
  `showFolder`.
- A folder that disappears: `navigateTo` refuses with a dialog; a folder
  that vanishes while shown leaves "Nothing here" on the status line and
  `goUp` still works (`tests/panewidget.cpp:902-925`).
- **No lock, pin or keep-open concept exists** (grep `lock|pinned|keep
  open` in `src/`: only unrelated hits).

A lock therefore has one place to act: `showFolder`. Every road but
Back and Forward goes through it.

## §4 Drag and drop today

- **Source:** `FileView::startDrag` (`src/panels/FileView.cpp:839-875`)
  builds `mime` from the selection model and calls the virtual
  `performDrag(QMimeData *, QPixmap, QPoint)` (`:877-886`), which runs
  `QDrag::exec(Qt::CopyAction, Qt::CopyAction)` — always copy-only, the
  **drop site decides**. `performDrag` is virtual for the tests
  (`FileView.h:103-105`; `RecordingView`, `tests/fileview.cpp:23-40`).
- **MIME:** `text/uri-list` plus `application/x-rust-commander-source`
  (the source folder; `FileModel.h:33`, `FileModel.cpp:443-470`).
- **Target:** `FileView` is the only drop site in a pane
  (`FileView.cpp:165-167`). `updateDrag` (`:888-912`) highlights a
  folder row under the pointer (`updateDropRow` `:820-830`);
  `dropIsPossible` (`:243-254`) refuses a folder dropped into itself.
- **The copy-or-move rule** is in `FileView::dropEvent` (`:920-954`):
  Ctrl means copy; Shift or Alt means move; without a modifier, a drag
  that carries the app's own format asks (a Copy here / Move here menu),
  and a drag from another program is a copy (`:941-944`). It emits
  `dropped(urls, targetFolder, action, ask)` (`FileView.h:83`).
- `PaneWidget::dropped` (`PaneWidget.cpp:1390-1428`, connected `:386`)
  turns urls into paths, defers with `Qt::QueuedConnection` ("the drag is
  still being wound down"), shows the ask menu when asked, and ends in
  `m_runner.move` / `m_runner.copy` (`:1422-1424`).
- **The tab bar takes no drop.** `setAcceptDrops` appears in `src/` only
  in `ChecksumWindow.cpp`. `PaneWidget::eventFilter` watches every child
  but only for press, focus-in and wheel.
- **No hover timer exists anywhere.** A drag held over the other pane
  highlights a folder row there and does nothing else. The pane's filter
  does not react to a drag, so a drag never activates a pane.
- Finder and Explorer: in and out on `text/uri-list`; the app always
  announces copy, so the other side never deletes.

For a drop on a tab, the rule at `:941-944` should be reached, not
copied: one helper that `dropEvent` and the tab bar both call.

## §5 The two panes

`MainWindow` owns `QSplitter *m_splitter`, `PaneWidget *m_left`, `m_right`,
`m_active` (`src/app/MainWindow.h:120-123`); `leftPane()`, `rightPane()`,
`activePane()` (`:83-86`). `activated` → `setActivePane`
(`MainWindow.cpp:711-727`) draws the 2-px accent line above the tabs
(`PaneWidget.cpp:593-612`, `Theme.cpp:148`) and moves the focus.
`transfer` (`:735-751`) is F5/F6 between the panes. Swap (Ctrl+U) re-parents
the whole panes and moves no tab.

**A pane cannot reach the other pane.** There is no pointer to a sibling
and no "open in the other pane". A dragged tab needs a route that does
not add one: the drag's own `source()` — the bar it left — has the pane
as its parent, so the drop site can find the source without `MainWindow`
wiring them together.

## §6 Nothing to reuse for "close others" and "reopen"

No closed-tab stack, no recent-folders list, no tab menu. The nearest
things are the favorites submenu (`MainWindow.cpp:805-825`) and the
command-line history (`:676-683`).

Shortcuts taken (grep `Ctrl+Shift+`, `src/app/MainWindow.cpp`):
`Ctrl+Shift+T` is **Folder tree** (`:325`), `Ctrl+Shift+Tab` is the
previous tab (`:336`), `Ctrl+Shift+W` is free.

## §7 Tests

CMake with Ninja; one executable per file under `build/bin`, the offscreen
platform, `ctest --test-dir build --output-on-failure --timeout 120`
(`CMakeLists.txt:139-153`, `README.md:259`).

**Baseline, measured 2026-12-05 at `cce646d`** (`cmake --build build`:
nothing to do, so the binaries match the tree; `Totals` is QtTest's own
count, which includes `initTestCase()` and `cleanupTestCase()`): `17/17`
programs pass in
about 20 s; `test_panewidget` `Totals: 44 passed, 0 failed`,
`test_mainwindow` `42 passed, 0 failed`, `test_fileview`
`18 passed, 0 failed`.

- `tests/panewidget.cpp`: `Fixture` (`:72-132`) builds a temporary tree, a
  real `OperationRunner` and a `PaneWidget` in a shown widget. A drop is
  a `QDragEnterEvent` followed by a `QDropEvent` sent to the view's
  viewport (`:121-131`); `dropFromOutside` builds the uri-list
  (`:134-144`). Existing: `tabsCanBeAddedSwitchedAndClosed` (`:580-599`,
  the last tab stays), `aDropFromOutsideCopies` (`:805-820`),
  `aDropFromTheOtherPaneAsksFirst` (`:822-847`).
- `tests/mainwindow.cpp`: `Fixture` (`:92`) writes `setTabPaths` and
  builds a `MainWindow(nullptr, &dialogs)`; keys go through
  `QTest::keyClick` / `pressSequence`. Existing:
  `tabsHaveTheirKeys` (`:333-343`), `tabsAndDividerAreSavedOnClosing`
  (`:605-639`, which builds a second `MainWindow` to check the restore).
- `tests/fileview.cpp`: `RecordingView` overrides `performDrag`; presses
  are driven with `QTest::mousePress` / `mouseMove` (`:107-114`).
- **No test drops on a `QTabBar`, and none drags a tab.** Both are new
  ground: a tab drag needs a real or intercepted `QDrag` (the `performDrag`
  seam of `FileView` is the precedent to copy into the new bar).

## §8 Branches that move these lines

- **`WT-work-spaces`** (`SPEC-WORK-001`, committed `127ae9a`, not merged
  to `main` at the time of writing; the roadmap row is closed). It adds
  `struct TabState {path, title}` and `tabStates()` to `PaneWidget.h:54-59`
  and `setTabStates(const QVector<TabState> &)` at `:116`, whose body is
  about 47 lines after `closeTab` — it rebuilds the whole bar and lands on
  tab 0. It also grows `Settings`, `MainWindow` (a Workspaces submenu) and
  both test programs (+3 and +7 tests).
- **`SPEC-SESS-001`** (draft) is planned in that worktree, on top of the
  workspaces code: the tab names join the restart state.
- **`WT-thumb-images`** (`SPEC-THUMB-001`, running; no commit ahead of
  `main` yet, its work uncommitted in its worktree). It rewrites
  `FileView::updateDropRow` and `startDrag` and renames
  `m_lastCursorRow` to a path at eight places in `PaneWidget.cpp`
  (`addTab`, `closeTab`, `showFolder`, `goBack`, `goForward`, `refresh`,
  the `currentChanged` lambda, `restoreSelection`). It says nothing about
  tabs.
- `SPEC-UI-001` is on `main` (its folder is tracked; no branch remains),
  so it is no longer a source of drift.

Consequence: TABS-001's **run** starts from a `main` that has
`WT-work-spaces` and SESS-001 on it, and should wait for THUMB-001 too —
both re-drop machinery (`updateDropRow`, `startDrag`) that this SPEC's
helper touches.

## §9 Conventions

- SPEC frontmatter: `id, title, version, status, created, updated, author,
  priority, phase, module, lifecycle, tier, tags`; sections `HISTORY`,
  `§A`…`§G`; requirements `REQ-<STEM>-NNN` under "§C Requirements (GEARS)"
  (`SPEC-WORK-001/spec.md`). A Tier M SPEC has an `acceptance.md`
  (`SPEC-CLASH-001`, `SPEC-OPS-002`).
- Qt 6.5 minimum (`CMakeLists.txt:17`), tested on Qt 6.10.3
  (`README.md:217`); C++20 (`CMakeLists.txt:12`); macOS 13 deployment.
- `@MX` tags: `NOTE` / `WARN` / `REASON` / `TODO`, usually tagged
  `[SPEC-ID]` (`PaneWidget.cpp:88-89`, `MainWindow.cpp:194-196`).
- Lucide icons (ISC) as SVG under `resources/icons/`, listed in
  `resources/resources.qrc`, recoloured at load (`src/app/Icons.h:10-15`).
  37 names today; **no lock and no pin**.

## §10 Design

There is no `.moai/design/system.md`. The look of a tab is the style sheet
in `src/app/Theme.cpp:142-149` (`QTabBar::tab`, `:hover`, `:selected`,
`#paneMark[active="true"]`, `#tabClose`), built from palette tokens such
as `@accent@`, `@hover@`, `@muted@` (`Theme.cpp:23-40`). No colour is
defined for a locked or a kept tab.

## §11 Risks and open questions

1. **Dragged tab out of a movable `QTabBar`.** The bar owns the press; a
   drag that leaves the bar has to be taken over. The plan relies on Qt
   behaviour taken from documentation and not probed: the run probes it
   first (plan M0).
2. **`updateDropRow` and `startDrag` are being rewritten by THUMB-001.**
   The helper this SPEC extracts from `dropEvent` sits next to them.
3. **The bar's geometry.** A tab under the pointer is `tabAt(pos)`, but
   whether the close button or the new lock button sits under it is not
   known yet (`tabAt` counts the whole tab).
4. **The same modifier set** means copy (Ctrl) and move (Shift, Alt) for
   files; the tab drag uses Ctrl for copy and nothing for move, the same
   meaning for the same key.
5. **Storage shape is SESS-001's to set.** It is a draft; this SPEC's keys
   follow it and are fixed at the run.
6. **No precedent in the tests** for a drop on a bar or a dragged tab.
7. **Not verified:** whether `FileView` *ignores* a drag without urls (a
   tab drag over the file list) or accepts it; whether `QTabBar::tabAt`
   distinguishes a side button from the tab body. Both are checked at M0.
