# SPEC-PANELS-001 — Research

Read on the working tree of `main` at `6717231` on 2026-12-05; the
working tree carries no `src`/`tests` change. The first draft read
`main` at `5316d24` (last `src`/`tests` commit `e900de2`); the audit
iteration 1 found `SPEC-TABS-001` and `SPEC-COLS-001` merged under it,
and every line below was re-pinned to today's `main` in the revision
(`git show` per line; the last `src`/`tests`/`CMakeLists.txt` commit
is the merge `f8fafd7`). `SPEC-THUMB-001`'s lines are read on its
branch `WT-thumb-images` and marked so where they appear (§8). Every
line was read in the source this session; what rests on Qt
documentation or memory is marked **Qt fact** and is confirmed at M0
before any edit (plan.md §C). The lines are re-read at the start of
the run: one SPEC is still unmerged on a branch that edits the same
files (§8).

Brief (`.moai/plans/roadmap.md:275-282`, "PANELS-001 — Single panel and
stacked layout (M)"): one panel or two — with one, the panel being
worked in stays, a command brings the second back; two panels one under
the other; the divider works the same way; double-click gives equal
sizes in both layouts; copy to the other panel, swap, the active pane,
the function keys and every shortcut act the same in every layout; the
layout, the orientation and the divider position are remembered between
starts; a saved workspace does not break. The brief also names dragging
a panel's header to move it — recommended out of this SPEC (plan.md
§B-5). `PREVIEW-001` (`roadmap.md:304-311`; roadmap-proposed, no
`.moai/specs/` folder yet) is the largest consumer of
"where can a pane go": a preview that sits left of, right of, between,
above or below the panels, and names this SPEC as the door for a third
pane. §7 answers that without new code.

## §1 How the window lays the two panes out

- The container is one `QSplitter`: `m_splitter = new
  QSplitter(Qt::Horizontal, this)`, `setChildrenCollapsible(false)`,
  `setHandleWidth(7)` (`src/app/MainWindow.cpp:145-147`). The two panes
  are added in the constructor, `m_left = addPane(); m_right =
  addPane();` (`:152-153`); `addPane()` (`:242-256`) builds the
  `PaneWidget` directly into the splitter (`m_splitter->addWidget(pane)`
  at `:245`) and wires `activated` → `setActivePane`, `stateChanged` →
  `refreshActions`, `transferRequested` → `transfer`,
  `viewRequested`/`editRequested` → `showViewer`.
- The splitter fills the window above the function-key row: a
  `QVBoxLayout` with margins and spacing 0, `addWidget(m_splitter, 1)`
  (`:155-159`), then `layout->addWidget(m_keyRow)` (`:164`). The key
  row and the command line sit outside the splitter (`createKeyRow`,
  `:680-712`), so no layout of the panes touches them.
- The divider: a double-click on handle 1 gives both panes the same
  width — `m_splitter->handle(1)->installEventFilter(this)` (`:169`),
  and in the filter a `MouseButtonDblClick` runs
  `m_splitter->setSizes({1, 1})` and swallows the following release
  (`m_dividerJustReset`, `:1049-1064`). Handle 1 is the one between the
  two widgets; a `QSplitter` with n widgets has n-1 handles, so a
  hidden second widget still leaves handle(1) in place (**Qt fact** to
  confirm with the hidden-child probe, M0).
- There is no stacked layout anywhere today: the orientation is set
  once, at construction, and never changed. `grep -n "Qt::Vertical"
  src/` finds `PaneWidget`'s own *inner* splitter (`m_split`, the
  folder tree beside the file list, `src/panels/PaneWidget.cpp:351`)
  and nothing in `MainWindow`.

## §2 Swap, the active pane, and "the other pane"

- **Swap panes** (`a.swapPanes`, `Ctrl+U`) is one line:
  `m_splitter->addWidget(m_splitter->widget(0))` (`:439-442`) — the
  first widget is re-added, which moves it to the end. It works by
  *splitter index*, not by pane identity: with a third widget in the
  splitter, `widget(0)` need not be a file pane. `PREVIEW-001`'s third
  pane would break the meaning of this line; this SPEC replaces it with
  the two panes by name (plan.md §C).
- The test pins index behaviour in the two-pane world:
  `panesCanBeSwappedAndTheDividerReset`
  (`tests/mainwindow.cpp:448-470`): after the trigger,
  `widget(0)` is the right pane and `widget(1)` the left, the folders
  stayed with their panes, and a double-click on the divider equalises
  (`:465-469`).
- **The active pane** is a member, not a position: `m_active`
  (`MainWindow.h:134`), set by `setActivePane` (`:826-842`) — it marks
  both panes (`setActive`), hands the keyboard to the active pane's
  file list unless a text field holds it, and refreshes the actions.
  Nothing in it reads the splitter. `switchPane` (`:844-848`) — Tab —
  toggles `m_left`/`m_right` by member, not by geometry
  (`tabGoesToTheOtherPaneButNotFromAField`,
  `tests/mainwindow.cpp:285-302`). It is reached for **any** plain Tab
  or Shift+Tab press in the window outside a text field, through the
  `qApp` filter's forwarding (`:1080-1096`).
- **Copy to the other panel**: `PaneWidget` does not know its
  neighbour. `copyToOtherPane`/`moveToOtherPane` emit
  `transferRequested(paths, move)` (`src/panels/PaneWidget.cpp:1659-1678`;
  the signal at `PaneWidget.h:236`), and `MainWindow::transfer`
  (`:850-866`) resolves the target: `PaneWidget *to = from == m_left ?
  m_right : m_left;` — by member again. The target pane's
  `directory()` is used even though nothing requires it to be visible;
  where both panes show the same folder the handler tells
  "Both panes show the same folder." and stops (`:857-859`).
  So F5/F6 already act on a hidden pane unchanged (**verified in the
  source**: `transfer` reads `to->directory()`, no visibility check).
- **The function-key row** is built once from the window's actions
  (`:689-707`), below the splitter; the buttons follow the actions'
  `changed` signal, and the actions' enabled state follows the *active
  pane* through `refreshActions()` (`:868-896`). No geometry anywhere.

## §3 What is remembered today, and where

- `Settings::saveLayout(QMainWindow *, const QByteArray
  &splitterState)` writes `layout/window` (geometry) and
  `layout/divider` (the splitter state) (`src/app/Settings.cpp:291-296`);
  `restoreLayout` restores the geometry and returns the divider
  (`:298-303`). Called only from `MainWindow::closeEvent`
  (`:1132-1149`, the call at `:1147`) — once, at quit, after the tab
  paths, names and flags (`:1141-1146`, TABS-001's flag writes among
  them).
- At start the divider is restored after the tabs are added:
  `const QByteArray divider = Settings::restoreLayout(this); if
  (!divider.isEmpty()) m_splitter->restoreState(divider); else
  m_splitter->setSizes({1, 1});` (`:210-215`). COLS-001's per-pane
  columns restore and its saving connects come after that block
  (`:218-221`, `:226-232`). The focus and the active pane are set
  last (`:234-235`): `m_left->setFocusToFiles(); setActivePane(m_left);`
  — today the left pane is always the first active one.
- Every other remembered setting is written when it changes
  (favorites `MainWindow.cpp:949-950` inside `removeFavorite`, theme
  `:521-533`, the command-line history `:798`, and — the newest
  precedent — `SPEC-COLS-001`'s per-pane column choice, written at
  once, merged at `:226-232`). Only the window geometry and the divider
  wait for quit. `QSettings` is the only persistence
  (`src/app/Settings.cpp:41-55`); there is no schema version key
  anywhere, and a missing key reading as the default *is* the migration
  story of every SPEC before this one (tabNames' comment,
  `Settings.cpp:136-138`).
- The splitter state is opaque: whether the `QByteArray` of
  `saveState()` carries the orientation, and what `restoreState` does
  when the splitter's orientation has been set differently first, is
  **Qt fact** — M0 probes it before the restore order is fixed (plan.md
  §C-2).
- Workspaces (`SPEC-WORK-001`, merged): `Settings::Workspace` is
  `{name, left, right}`, two lists of `{path, title}`
  (`Settings.h:35-40`); the store is `workspaces/items`
  (`Settings.cpp:247-288`). Applying one replaces both panes' tab sets
  (`MainWindow.cpp:1023-1034`) and touches nothing else. A workspace
  carries no layout, and `SPEC-TABS-001` (merged) grew the same
  entries with the two tab ticks only (its plan §E).

## §4 What a pane assumes about its neighbours and its parent

- `PaneWidget` is a plain `QWidget` (`src/panels/PaneWidget.h:41-43`);
  its constructor takes the dialogs, the runner, a parent widget and
  the theme menu — no sibling, no splitter. Its parent today is the
  splitter (`MainWindow.cpp:244`), but nothing in the class reads it.
- Its own inner splitter (`m_split`, `PaneWidget.cpp:350-380`) holds
  the folder tree and the file list; the tree is hidden unless asked
  (`:379`) — a pane already lives with a hidden child inside a
  splitter, offscreen-tested every run.
- Activation is self-contained: any click, focus-in or wheel on its
  children flips it active through its event filter
  (`PaneWidget.cpp:707-716`; the filters are installed on every child
  at `:268-271`), which emits `activated` and drives the window's
  `setActivePane`. A hidden pane receives no mouse or focus events, so
  it cannot steal the active mark (**Qt fact** — trivially, events are
  not delivered to hidden widgets; the M0 hidden-child probe observes
  it once anyway).
- `setActive(bool)` restyles the mark line and the view only
  (`PaneWidget.cpp:681-703`); nothing resizes. The pane's minimum width
  is governed by its contents (the filter field is pinned 110-240 px,
  `:344-345`; the status label gives up its end, `:383-386`); the
  splitter's `setChildrenCollapsible(false)` (`MainWindow.cpp:146`)
  keeps a drag from folding a pane away — a programmatic hide is a
  different call and is not blocked by it.

## §5 The `--render` switch and the screenshots

`src/main.cpp:43-60` parses `--render <png> [--theme] [--path]`, forces
the offscreen platform (`:59`), keeps out of the user's settings
(`Settings::storeIn` of a temp folder, `:70`), builds one `MainWindow`
and grabs it (`renderTo`, `:18-37`). Both panes are built whatever the
store says (`MainWindow.cpp:152-153`), so a store that says
single-panel would render single-panel — the screenshots and the tests
see the same window. Nothing in `main.cpp` pins the layout.

## §6 Tests: the seams this SPEC uses, and the baseline

- Everything lands in `tests/mainwindow.cpp` (2100 lines on today's
  `main`); no pane-level change means `tests/panewidget.cpp` is not
  touched. The seams:
  - `Fixture` (`:95-154`): a window over `<tmp>/a` and `<tmp>/b`,
    `ScriptedDialogs` (`tests/helpers.h:90-132`), `settle()` waits for
    both listings (`:121-128`).
  - A second `MainWindow` over the same store proves a restart —
    `tabsAndDividerAreSavedOnClosing` closes, then builds `next`
    (`:696-738`; the divider checked through a probe `QMainWindow` and
    a two-widget checker `QSplitter`, `:713-727`). This SPEC's
    between-starts tests use exactly this pattern.
  - A checkable action's state is read and triggered directly
    (`theThemeChoiceIsRemembered` triggers actions from the group,
    `:628-654`); a key is asserted from `shortcuts()` —
    `compareWaitsForItsKey` (`:506-513`) — and pressed through
    `pressSequence` (`:52-56`). A notice a handler tells is read from
    the scripted dialogs' `told` list (`tests/helpers.h:106-109`,
    `:128`).
  - Visibility is `isVisible()` on the pane (a `QWidget`); a hidden
    pane's tabs are read through `tabPaths()`/`tabStates()` — both
    public (`PaneWidget.h:59-71`) — whether shown or not.
- **Baseline and the counting rule** (m-1 of the audit; re-measured
  2026-12-05 offscreen on today's binaries of `build/bin`, built from
  `src` at HEAD `6717231`). The rule: QtTest's `Totals` counts each
  executed test function once, plus the executed `initTestCase()`,
  plus a `cleanupTestCase()` — and that one runs and is counted
  whether or not the class declares it (neither class here declares
  it; both binaries print its `PASS` line; `git log -S cleanupTestCase`
  over both files is empty). The per-test `init()` fixture is never
  counted:
  - `test_mainwindow` `Totals: 58 passed, 0 failed, 0 skipped` —
    the file declares 58 slots (`initTestCase`, `init`, and 56 test
    functions; slots block `:172-249`), so 56 + 2 = 58. At the first
    draft's base `e900de2` the same rule gave the then-measured 52:
    50 test functions + `initTestCase` + the framework's
    `cleanupTestCase` (the draft's "(50 test slots + 2)" was the right
    story; the audit's "51 + 1, no cleanupTestCase" was not).
  - `test_panewidget` `Totals: 66 passed, 0 failed, 0 skipped` —
    declares 65 slots (`initTestCase` + 64 test functions, no
    `init()`), 64 + 2 = 66. Untouched by this SPEC.
  - Suite: `100% tests passed, 0 tests failed out of 18` — the 18th
    program is `operationswindow`, which `SPEC-OPS-002` brought to
    `main`; `APP_TESTS` at `CMakeLists.txt:149-151`.
- Two existing tests guard the behaviour this SPEC grows; neither
  changes:
  - `panesCanBeSwappedAndTheDividerReset` (`:448-470`) — two panes,
    horizontal: swap by index and the equalising double-click. The
    index-based assertion keeps holding: this SPEC's swap change is
    identity-based and identical to watch in the two-widget case.
  - `tabsAndDividerAreSavedOnClosing` (`:696-738`) — the divider is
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
  is rewritten from `addWidget(m_splitter->widget(0))` (`:439-442`) to
  the two panes by name, so a preview widget can never be dragged into
  a swap. `transfer()` (`:850-866`) and `switchPane()` (`:844-848`)
  already address the panes by member.
- What `PREVIEW-001` then adds on its own: its widget, its placement
  commands, and — if it wants the double-click to equalise only the
  file panes — its own refinement of the equal-sizes rule. Nothing in
  this SPEC's code path needs redoing.

## §8 Branches and plans that move these lines, and how they coexist

The roadmap's "In progress" table (`.moai/plans/roadmap.md:30-45`) and
the branches as read this session. **`SPEC-TABS-001` and
`SPEC-COLS-001` are merged** — their lines are part of today's `main`
and of every citation above. **`SPEC-OPS-002` is on `main`** (its
Window menu is `MainWindow.cpp:667-668`). **`SPEC-THUMB-001` is the
one branch still outstanding**, read where it stands.

- **`SPEC-THUMB-001`** (`WT-thumb-images`, unmerged — 17 commits
  ahead of `main`, in its sync phase; **the lines below are read on
  the branch**, `git show WT-thumb-images:<path>`, not on `main`, and
  re-read at the run's start). On this SPEC's files the branch adds
  **two** `Actions` members, `thumbnails` and `tiles` — the first
  draft named only `thumbnails`; the follow-up that fixed the owner's
  `Ctrl+1` added the tiles action — and, also newer than the first
  draft, **two View-menu entries** (`view->addAction(a.thumbnails);
  view->addAction(a.tiles);`): they sit above the tab group, below
  `folderTree`, while this SPEC inserts below `swapPanes` — the two
  inserts do not share a hunk. The branch also adds one `setChecked`
  line in `refreshActions`, a reworked `showViewer` with a new private
  `imageSiblings`, and an image-viewer closing loop at the top of
  `closeEvent`, before the tab saves. **No `PaneWidget` line this SPEC
  needs** (its pane changes are the thumbnails switch and the
  cursor-by-path rework). Conflict surface with this SPEC: the
  `Actions` struct (their insert sits near `folderSizes`/`folderTree`,
  this SPEC's beside `swapPanes`) and `closeEvent` (their loop before
  the tab saves; this SPEC's guard on the `saveLayout` line itself).
  Trivial, whoever merges second.
- **`SPEC-TABS-001`, merged** (`efb7a99`): on this SPEC's files it
  left `Actions::reopenTab` right before the `swapPanes` member this
  SPEC inserts beside (`MainWindow.h:60-61`), the File menu's
  Reopen-closed-tab entry, `setTabFlags` after each pane's tab loop
  (`MainWindow.cpp:200`, `:209`) — directly above the divider-restore
  block this SPEC extends — and two `setTabFlags` writes in
  `closeEvent` just before `saveLayout` (`:1145-1146` before `:1147`),
  the line this SPEC guards. Its `PaneWidget` rework (a `TabBar`
  subclass, lock/keep, drops and drags) is untouched by this SPEC,
  which modifies no pane line at all. The tab drag-out of
  `REQ-TABS-007` remains the strongest reason to leave a pane-header
  drag out of this SPEC (plan.md §B-5).
- **`SPEC-COLS-001`, merged** (its content landed with the
  `WT-cols-columns` work, `f8fafd7`'s merge into `main`): on this
  SPEC's files it left the per-pane columns restore and the
  `columnsChanged` saves **after the divider-restore block** this SPEC
  extends (`MainWindow.cpp:218-221`, `:226-232`), and
  `columns`/`extensionsHidden` in `Settings.h` (`:81`, `:84-85`) — this
  SPEC's two pairs go beside `saveLayout` (`:99-101`), below them.
  The first draft's total restore order put the columns lines before
  the orientation insert; the merged code has them after the divider
  restore, which is why plan.md §H-2 states pairwise constraints only.
- **Merge order and `depends_on`.** None of the three delivers an API
  this SPEC builds on — the overlap is textual, in the `Actions`
  struct, the constructor's restore region and `closeEvent`, and in
  the test counts (TABS-001 and COLS-001 already raised
  `tests/mainwindow.cpp` to 58 slots; THUMB-001 appends further). The
  `depends_on` therefore lists all three: TABS-001 and COLS-001 as the
  discharged merge-order record (their lines are what §0 re-reads),
  THUMB-001 as the one merge that still gates the run. The run
  re-reads every line and re-measures the baselines before the first
  edit, and goes last.

## §9 Shortcuts in use, and the free ones

Grepped `src/` at `6717231`: F2-F8, Shift+F6, Shift+F8, Del,
Shift+Del, Ctrl+A C D F G K L M N Q R T U V W X, Ctrl++, Ctrl+-,
Ctrl+F3, Ctrl+Shift+C, Ctrl+Shift+D, Ctrl+Shift+T, Ctrl+Shift+W
(TABS-001's reopen tab, merged), Ctrl+Alt+T,
Ctrl+Alt+=, Ctrl+Alt+-, Alt+Left/Right/Up/Home, Alt+Enter, the macOS
additions (`MainWindow.cpp:332-338`, `:391-393`, `:408-412`,
`:425-432`), and `QKeySequence::Quit` (`:538`). In flight on branches:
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
   horizontal case is proven by `tests/mainwindow.cpp:465`; the
   vertical one is the same path through a differently-oriented
   handle (**Qt fact**, symmetric by construction, observed once at M0).
5. **`setSizes({1, 1})` equalises in vertical.** The horizontal case is
   pinned by `:465-469`; vertical is the same scaled-sizes rule
   (**Qt fact**).
6. **A small window and a stored vertical divider.** Stacked, the two
   panes' minimums (tab row, toolbar, status line each) stack above
   the key row, so the window's minimum height grows; and a window
   smaller than a stored divider's absolute sizes meets
   `restoreState` — that the stored sizes scale to the window it has
   (as the horizontal restart already shows at small widths) is
   **Qt fact**, observed once at M0 (`plan.md` §H-11). Nothing is
   guarded before the probe says what is true.

## §11 Not verified here

- Nothing about the Windows registry form of `QSettings` (the INI form
  is what every test and this SPEC's store keys use; the keys are plain
  scalars and carry no escaping question).
- Nothing about native menu bar relocation of the two new commands on
  macOS (plain texts, no system role matches — `a.operations`'s NoRole
  precedent at `MainWindow.cpp:544-547` is followed; a person's one
  look on macOS at M-final covers it, as the house does for
  platform-only looks).
- The real-drag feel of the divider in the stacked layout: the tests
  cover the double-click and the saved sizes; a person drags it once on
  macOS at the final milestone and says so in `progress.md`.
