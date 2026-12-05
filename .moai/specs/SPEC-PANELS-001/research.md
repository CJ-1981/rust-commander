# SPEC-PANELS-001 — Research

Read on the working tree of `main` at `5316d24` (the merge of
`WT-ops-window`) on 2026-12-05. The last commit that touched `src/`,
`tests/` or `CMakeLists.txt` is `e900de2`; the working tree carries no
`src`/`tests` change (`git status --porcelain`: only `.moai/state` and
untracked reports). Every line below was read in the source this
session; what rests on Qt documentation or memory is marked **Qt fact**
and is confirmed at M0 before any edit (plan.md §C). The lines are
re-read at the start of the run: three SPECs are running on branches
that edit the same files (§8).

Brief (`.moai/plans/roadmap.md:246-253`, "PANELS-001 — Single panel and
stacked layout (M)"): one panel or two — with one, the panel being
worked in stays, a command brings the second back; two panels one under
the other; the divider works the same way; double-click gives equal
sizes in both layouts; copy to the other panel, swap, the active pane,
the function keys and every shortcut act the same in every layout; the
layout, the orientation and the divider position are remembered between
starts; a saved workspace does not break. The brief also names dragging
a panel's header to move it — recommended out of this SPEC (plan.md
§B-5). `PREVIEW-001` (`roadmap.md:275-282`) is the largest consumer of
"where can a pane go": a preview that sits left of, right of, between,
above or below the panels, and names this SPEC as the door for a third
pane. §7 answers that without new code.

## §1 How the window lays the two panes out

- The container is one `QSplitter`: `m_splitter = new
  QSplitter(Qt::Horizontal, this)`, `setChildrenCollapsible(false)`,
  `setHandleWidth(7)` (`src/app/MainWindow.cpp:123-125`). The two panes
  are added in the constructor, `m_left = addPane(); m_right =
  addPane();` (`:130-131`); `addPane()` (`:201-215`) builds the
  `PaneWidget` directly into the splitter (`m_splitter->addWidget(pane)`
  at `:204`) and wires `activated` → `setActivePane`, `stateChanged` →
  `refreshActions`, `transferRequested` → `transfer`,
  `viewRequested`/`editRequested` → `showViewer`.
- The splitter fills the window above the function-key row: a
  `QVBoxLayout` with margins and spacing 0, `addWidget(m_splitter, 1)`
  (`:133-137`), then `layout->addWidget(m_keyRow)` (`:142`). The key
  row and the command line sit outside the splitter (`createKeyRow`,
  `:636-668`), so no layout of the panes touches them.
- The divider: a double-click on handle 1 gives both panes the same
  width — `m_splitter->handle(1)->installEventFilter(this)` (`:147`),
  and in the filter a `MouseButtonDblClick` runs
  `m_splitter->setSizes({1, 1})` and swallows the following release
  (`m_dividerJustReset`, `:1005-1020`). Handle 1 is the one between the
  two widgets; a `QSplitter` with n widgets has n-1 handles, so a
  hidden second widget still leaves handle(1) in place (**Qt fact** to
  confirm with the hidden-child probe, M0).
- There is no stacked layout anywhere today: the orientation is set
  once, at construction, and never changed. `grep -n "Qt::Vertical"
  src/` finds `PaneWidget`'s own *inner* splitter (`m_split`, the
  folder tree beside the file list, `src/panels/PaneWidget.cpp:301`)
  and nothing in `MainWindow`.

## §2 Swap, the active pane, and "the other pane"

- **Swap panes** (`a.swapPanes`, `Ctrl+U`) is one line:
  `m_splitter->addWidget(m_splitter->widget(0))` (`:396-399`) — the
  first widget is re-added, which moves it to the end. It works by
  *splitter index*, not by pane identity: with a third widget in the
  splitter, `widget(0)` need not be a file pane. `PREVIEW-001`'s third
  pane would break the meaning of this line; this SPEC replaces it with
  the two panes by name (plan.md §C).
- The test pins index behaviour in the two-pane world:
  `panesCanBeSwappedAndTheDividerReset`
  (`tests/mainwindow.cpp:434-456`): after the trigger,
  `widget(0)` is the right pane and `widget(1)` the left, the folders
  stayed with their panes, and a double-click on the divider equalises
  (`:451-455`).
- **The active pane** is a member, not a position: `m_active`
  (`MainWindow.h:130`), set by `setActivePane` (`:782-798`) — it marks
  both panes (`setActive`), hands the keyboard to the active pane's
  file list unless a text field holds it, and refreshes the actions.
  Nothing in it reads the splitter. `switchPane` (`:800-804`) — Tab —
  toggles `m_left`/`m_right` by member, not by geometry
  (`tabGoesToTheOtherPaneButNotFromAField`,
  `tests/mainwindow.cpp:271-288`).
- **Copy to the other panel**: `PaneWidget` does not know its
  neighbour. `copyToOtherPane`/`moveToOtherPane` emit
  `transferRequested(paths, move)` (`src/panels/PaneWidget.cpp:1271-1291`;
  the signal at `PaneWidget.h:176`), and `MainWindow::transfer`
  (`:806-822`) resolves the target: `PaneWidget *to = from == m_left ?
  m_right : m_left;` — by member again. The target pane's
  `directory()` is used even though nothing requires it to be visible.
  So F5/F6 already act on a hidden pane unchanged (**verified in the
  source**: `transfer` reads `to->directory()`, no visibility check).
- **The function-key row** is built once from the window's actions
  (`:645-663`), below the splitter; the buttons follow the actions'
  `changed` signal, and the actions' enabled state follows the *active
  pane* through `refreshActions()` (`:824-852`). No geometry anywhere.

## §3 What is remembered today, and where

- `Settings::saveLayout(QMainWindow *, const QByteArray
  &splitterState)` writes `layout/window` (geometry) and
  `layout/divider` (the splitter state) (`src/app/Settings.cpp:223-228`);
  `restoreLayout` restores the geometry and returns the divider
  (`:230-235`). Called only from `MainWindow::closeEvent`
  (`:1088-1103`, the call at `:1101`) — once, at quit, after the tab
  paths and names (`:1097-1100`).
- At start the divider is restored after the tabs are added:
  `const QByteArray divider = Settings::restoreLayout(this); if
  (!divider.isEmpty()) m_splitter->restoreState(divider); else
  m_splitter->setSizes({1, 1});` (`:186-191`). The focus and the active
  pane are set after that (`:193-194`): `m_left->setFocusToFiles();
  setActivePane(m_left);` — today the left pane is always the first
  active one.
- Every other remembered setting is written when it changes
  (favorites `MainWindow.cpp:905-906` inside `removeFavorite`, theme
  `:483-489`, the command-line history `:754`, and — the newest
  precedent — `SPEC-COLS-001`'s per-pane column choice, written at once
  on its branch). Only the window geometry and the divider wait for
  quit. `QSettings` is the only persistence
  (`src/app/Settings.cpp:39-51`); there is no schema version key
  anywhere, and a missing key reading as the default *is* the migration
  story of every SPEC before this one (tabNames' comment,
  `Settings.cpp:134-138`).
- The splitter state is opaque: whether the `QByteArray` of
  `saveState()` carries the orientation, and what `restoreState` does
  when the splitter's orientation has been set differently first, is
  **Qt fact** — M0 probes it before the restore order is fixed (plan.md
  §C-2).
- Workspaces (`SPEC-WORK-001`, merged): `Settings::Workspace` is
  `{name, left, right}`, two lists of `{path, title}`
  (`Settings.h:28-32`); the store is `workspaces/items`
  (`Settings.cpp:184-221`). Applying one replaces both panes' tab sets
  (`MainWindow.cpp:979-990`) and touches nothing else. A workspace
  carries no layout, and `SPEC-TABS-001` (running) grows the same
  entries with the two tab ticks only (its plan §E).

## §4 What a pane assumes about its neighbours and its parent

- `PaneWidget` is a plain `QWidget` (`src/panels/PaneWidget.h:36-42`);
  its constructor takes the dialogs, the runner, a parent widget and
  the theme menu — no sibling, no splitter. Its parent today is the
  splitter (`MainWindow.cpp:203`), but nothing in the class reads it.
- Its own inner splitter (`m_split`, `PaneWidget.cpp:301-330`) holds
  the folder tree and the file list; the tree is hidden unless asked
  (`:329`) — a pane already lives with a hidden child inside a
  splitter, offscreen-tested every run.
- Activation is self-contained: any click, focus-in or wheel on its
  children flips it active through its event filter
  (`PaneWidget.cpp:631-640`; the filters are installed on every child
  at `:224-226`), which emits `activated` and drives the window's
  `setActivePane`. A hidden pane receives no mouse or focus events, so
  it cannot steal the active mark (**Qt fact** — trivially, events are
  not delivered to hidden widgets; the M0 hidden-child probe observes
  it once anyway).
- `setActive(bool)` restyles the mark line and the view only
  (`PaneWidget.cpp:605-624`); nothing resizes. The pane's minimum width
  is governed by its contents (the filter field is pinned 110-240 px,
  `:294-295`; the status label gives up its end, `:140-158`); the
  splitter's `setChildrenCollapsible(false)` (`MainWindow.cpp:124`)
  keeps a drag from folding a pane away — a programmatic hide is a
  different call and is not blocked by it.

## §5 The `--render` switch and the screenshots

`src/main.cpp:43-60` parses `--render <png> [--theme] [--path]`, forces
the offscreen platform (`:59`), keeps out of the user's settings
(`Settings::storeIn` of a temp folder, `:70`), builds one `MainWindow`
and grabs it (`renderTo`, `:18-37`). Both panes are built whatever the
store says (`MainWindow.cpp:130-131`), so a store that says
single-panel would render single-panel — the screenshots and the tests
see the same window. Nothing in `main.cpp` pins the layout.

## §6 Tests: the seams this SPEC uses, and the baseline

- Everything lands in `tests/mainwindow.cpp` (1873 lines); no pane-level
  change means `tests/panewidget.cpp` is not touched. The seams:
  - `Fixture` (`:94-153`): a window over `<tmp>/a` and `<tmp>/b`,
    `ScriptedDialogs` (`tests/helpers.h:90-132`), `settle()` waits for
    both listings (`:121-127`).
  - A second `MainWindow` over the same store proves a restart —
    `tabsAndDividerAreSavedOnClosing` closes, then builds `next`
    (`:682-724`; the divider checked through a probe `QMainWindow` and
    a two-widget checker `QSplitter`, `:699-710`). This SPEC's
    between-starts tests use exactly this pattern.
  - A checkable action's state is read and triggered directly
    (`theThemeChoiceIsRemembered` triggers actions from the group,
    `:501-534`); a key is asserted from `shortcuts()` —
    `compareWaitsForItsKey` (`:492-499`) — and pressed through
    `pressSequence` (`:51-56`).
  - Visibility is `isVisible()` on the pane (a `QWidget`); a hidden
    pane's tabs are read through `tabPaths()`/`tabStates()` — both
    public (`PaneWidget.h:52-59`) — whether shown or not.
- **Baseline, measured 2026-12-05 offscreen**, the existing `build/bin`
  binaries (built 15:29 from `src` at `e900de2` = the tree of HEAD
  `5316d24`; nothing in `src`/`tests` after it):
  - `test_mainwindow` `Totals: 52 passed, 0 failed, 0 skipped`
    (50 test slots + QtTest's `initTestCase` and `cleanupTestCase`;
    the counting correction `SPEC-OPS-001` first recorded).
  - `test_panewidget` `Totals: 48 passed, 0 failed, 0 skipped`
    — untouched by this SPEC.
  - Suite: `100% tests passed, 0 tests failed out of 18` — the 18th
    program is `operationswindow`, which `SPEC-OPS-002` brought to
    `main` at `5316d24`.
- Two existing tests guard the behaviour this SPEC grows; neither
  changes:
  - `panesCanBeSwappedAndTheDividerReset` (`:434-456`) — two panes,
    horizontal: swap by index and the equalising double-click. The
    index-based assertion keeps holding: this SPEC's swap change is
    identity-based and identical to watch in the two-widget case.
  - `tabsAndDividerAreSavedOnClosing` (`:682-724`) — the divider is
    saved at quit and restored into a checker. This SPEC keeps the key,
    the format and the quit-time write in the both-panes case.

## §7 The third pane `PREVIEW-001` needs

`PREVIEW-001`'s brief (`roadmap.md:275-282`) wants a preview left of,
right of, between, above or below the panels, and depends on this SPEC
"for a third pane". The answer this SPEC gives, without building any of
it:

- The splitter stays the one pane container. A third pane is
  `m_splitter->addWidget(preview)` (left/right at index 0/2), or
  `insertWidget(1, preview)` (between), and the same splitter in its
  vertical orientation gives above/below. No new container, no second
  splitter to keep in step.
- Everything this SPEC adds keys off the two file panes **by member**,
  never by splitter index: the hide command hides `m_left`/`m_right`
  (`§2`), the orientation command sets the splitter's orientation, the
  divider commands use `handle(1)` and `setSizes` (which degrade
  gracefully to equal thirds when a third widget sits in), and the swap
  is rewritten from `addWidget(m_splitter->widget(0))` (`:396-399`) to
  the two panes by name, so a preview widget can never be dragged into
  a swap. `transfer()` (`:806-822`) and `switchPane()` (`:800-804`)
  already address the panes by member.
- What `PREVIEW-001` then adds on its own: its widget, its placement
  commands, and — if it wants the double-click to equalise only the
  file panes — its own refinement of the equal-sizes rule. Nothing in
  this SPEC's code path needs redoing.

## §8 Branches and plans that move these lines, and how they coexist

The roadmap's "In progress" table (`.moai/plans/roadmap.md:30-45`) and
the branches as read this session. **`SPEC-OPS-002` is already on
`main`** (`5316d24`, the merge this research read; its Window menu is
`MainWindow.cpp:623-624`) — the session brief still called it
in-flight; it is not, and nothing of it is waited for.

- **`SPEC-THUMB-001`** (`WT-thumb-images`, committed through M4
  `d8fdaf1`, unmerged; the worktree carries a dirty
  `tests/fileview.cpp`). On this SPEC's files: `MainWindow.h` gains
  `Actions::thumbnails` between `folderSizes` and `folderTree`;
  `MainWindow.cpp` gains the action beside `a.folderSizes`
  (`createActions` region `:376-381`), one `setChecked` line in
  `refreshActions` (`:849` region), a reworked `showViewer` with a new
  private `imageSiblings`, and an image-viewer closing loop at the top
  of `closeEvent`. It touches **no menu** (the thumbnails switch is a
  pane button only) and **no `PaneWidget` line this SPEC needs** (its
  pane changes are the thumbnails switch and the cursor-by-path
  rework). Conflict surface with this SPEC: the `Actions` struct (their
  insert and this SPEC's sit a few lines apart, around `swapPanes`) and
  `closeEvent` (their loop before the tab saves; this SPEC's guard on
  the `saveLayout` line itself). Trivial, whoever merges second.
- **`SPEC-TABS-001`** (`WT-tab-menus`, committed through M6 `03fec72`,
  unmerged; the worktree carries dirty `Theme.cpp`, `TabBar.{h,cpp}`,
  `tests/panewidget.cpp`). On this SPEC's files: `MainWindow.h` gains
  `Actions::reopenTab` right after `closeTab` — immediately before the
  `swapPanes` line this SPEC inserts beside; the File menu gains
  Reopen closed tab; the constructor gains `setTabFlags` after each
  pane's tab loop — directly above the divider-restore block this SPEC
  extends; `closeEvent` gains two `setTabFlags` writes just before
  `saveLayout` — the line this SPEC guards. `PaneWidget` is reworked
  heavily (a `TabBar` subclass, lock/keep, drops and drags, the pane as
  a tab drop site) — **none of it on this SPEC's path**, which never
  touches `PaneWidget`. The tab drag-out of `REQ-TABS-007` is also the
  strongest reason to leave a pane-header drag out of this SPEC (plan.md
  §B-5): both would start a drag from the pane's top edge. Conflict
  surface: the `Actions` struct, the constructor's restore region,
  `closeEvent`. This is the tightest of the three.
- **`SPEC-COLS-001`** (`WT-cols-columns`, committed through M4
  `3ed1649`, unmerged; the worktree carries dirty `Settings.cpp`,
  `FileView.cpp`, `tests/mainwindow.cpp`). On this SPEC's files: the
  constructor gains the per-pane columns restore and the
  `columnsChanged` saves **immediately after the divider-restore block**
  this SPEC extends; `Settings.h` gains `columns`/`extensionsHidden`
  beside `tabNames` (`:69`) — this SPEC's two pairs go beside
  `saveLayout` (`:78-81`), below them. Conflict surface: the same
  constructor region as TABS-001's and this SPEC's — the three-way
  adjacency the run resolves by re-reading.
- **Merge order and `depends_on`.** None of the three delivers an API
  this SPEC builds on — the overlap is textual, in the `Actions`
  struct, the constructor's restore region and `closeEvent`, and in the
  test counts (all three append to `tests/mainwindow.cpp`). The
  `depends_on` therefore lists all three: the run starts from a `main`
  that carries them, re-reads every line, and re-measures the baselines
  before the first edit. The roadmap's own order — THUMB before TABS
  (TABS-001's plan §0 waits for it), COLS beside them — is the
  recommended order; this SPEC's run goes last of the four.

## §9 Shortcuts in use, and the free ones

Grepped `src/` at `5316d24`: F2-F8, Shift+F6, Shift+F8, Del,
Shift+Del, Ctrl+A C D F G K L M N Q R T U V W X, Ctrl++, Ctrl+-,
Ctrl+F3, Ctrl+Shift+C, Ctrl+Shift+D, Ctrl+Shift+T, Ctrl+Alt+T,
Ctrl+Alt+=, Ctrl+Alt+-, Alt+Left/Right/Up/Home, Alt+Enter, the macOS
additions (`MainWindow.cpp:291-297`, `:350-353`, `:367-371`,
`:384-391`), and `QKeySequence::Quit` (`:495`). In flight on branches:
`Ctrl+Shift+W` (TABS-001, reopen tab). Planned by sibling SPECs:
`Ctrl+Z`/`Ctrl+Shift+Z` (UNDO-001), `Ctrl+Shift+P` (PALETTE-001's
recommendation), `Ctrl+1` (THUMB-001's tiles, per its plan).
**Free and verified this session** (no hit in `src/`): `Ctrl+Shift+U`,
`Ctrl+Shift+B`, `Ctrl+Shift+E`, `Ctrl+Shift+K`, `Ctrl+Shift+N`,
`Ctrl+Shift+O`, F9, F11, F12. The recommendation of plan.md §B-2 takes
`Ctrl+Shift+U` for the Second pane command (the `Ctrl+U` family is the
pane commands) and no key for One under the other.

## §10 Qt facts to confirm at M0, before any edit

1. **The splitter state and the orientation.** What
   `QSplitter::saveState()` stores and what `restoreState()` does when
   the splitter's orientation was set to the other value first: does
   the blob carry the orientation and win, is it refused, or ignored?
   The restore order of the constructor (set orientation first, then
   restore the blob) is written after this probe. *Not verified here —
   documentation read, not probed.*
2. **A hidden child of a `QSplitter`.** That a hidden child takes no
   space and the other fills; that `handle(1)` stays installed and
   quiet while one child is hidden; what `sizes()` returns then; and
   that `show()` on the child brings back a sane split. *Not probed
   offscreen yet.*
3. **`setOrientation()` mid-session.** That children, their visibility
   and their state survive an orientation change, and what sizes result
   (this SPEC re-applies a saved or equal split right after).
4. **The double-click offscreen in vertical.** `QTest::mouseDClick` on
   `handle(1)` of a vertical splitter reaches the event filter — the
   horizontal case is proven by `tests/mainwindow.cpp:451`; the
   vertical one is the same path through a differently-oriented
   handle (**Qt fact**, symmetric by construction, observed once at M0).
5. **`setSizes({1, 1})` equalises in vertical.** The horizontal case is
   pinned by `:451-455`; vertical is the same scaled-sizes rule
   (**Qt fact**).

## §11 Not verified here

- Nothing about the Windows registry form of `QSettings` (the INI form
  is what every test and this SPEC's store keys use; the keys are plain
  scalars and carry no escaping question).
- Nothing about native menu bar relocation of the two new commands on
  macOS (plain texts, no system role matches — `a.operations`'s NoRole
  precedent at `MainWindow.cpp:498-504` is followed; a person's one
  look on macOS at M-final covers it, as the house does for
  platform-only looks).
- The real-drag feel of the divider in the stacked layout: the tests
  cover the double-click and the saved sizes; a person drags it once on
  macOS at the final milestone and says so in `progress.md`.
