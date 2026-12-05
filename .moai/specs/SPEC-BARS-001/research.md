# SPEC-BARS-001 — Research

First read on the working tree of `main` at `b5fdc0b` on 2026-12-05;
**re-read and re-counted on today's `main` the same day**, after
`SPEC-TABS-001` merged (`efb7a99`) and `SPEC-COLS-001` merged
(`7e5cc5d`) — both moved `PaneWidget` and `MainWindow`, so every line
below is pinned to **today's `main`** unless a branch is named. The
lines are re-read once more at the start of the run (plan.md §0, §J
H-1). Citations of `SPEC-THUMB-001`'s code are read on its branch
`WT-thumb-images` at `fb4283f` (its sync is still adding follow-ups,
so those numbers may move again before the merge) — **they are not
`main`'s lines**. Every line below was read in the source this
session; Qt behaviour taken from documentation or memory is marked
**Qt fact** and is confirmed first at the run (plan.md §J M0).

Brief (`.moai/plans/roadmap.md`, "BARS-001 — Tool bar and context menu
customization (M)"): choose the buttons of the tool bars and their order;
choose which items the context menu shows and in what order. **Where:**
`PaneWidget` (tool bar, context menu), `MainWindow` (function-key row).
**Depends on:** stage A (`SPEC-THUMB-001` adds a tool bar button;
`SPEC-PATH-001` adds context menu items).

## §1 Where the tool bar and the context menu are built today

- The pane's tool bar is made in `buildUi`
  (`src/panels/PaneWidget.cpp:317-325`): a `QToolBar` named `paneToolBar`,
  not movable, not floatable, no focus of its own, 16 px icons,
  `ToolButtonIconOnly`. The comment above it says why it is a tool bar:
  what does not fit goes to a menu at its end, so the row never decides
  how wide a pane has to be. It sits left of the filter field
  (`PaneWidget.cpp:336-348`).
- **The pane's own two buttons** are pane members, not window actions:
  `m_openAction` ("Open", icon `folder-open`, no shortcut, made
  `PaneWidget.cpp:327-328`) and `m_terminalAction` ("Terminal", icon
  `terminal`, tooltip only, `:329-331`). Both are placed by
  `setActions` (`:564-565`) and both are also the context menu's first
  and last entries (`fillContextMenu`, `:650-658`). No menu-bar action
  is these two: the menu bar's "Open" (`a.open`,
  `MainWindow.cpp:280`) and "Terminal" (`a.terminal`, added to the File
  menu at `:604`) are the **window's** actions and act on the active
  pane.
- **The theme button** is not an action: a `QToolButton` with
  `InstantPopup` and the shared theme menu, icon `sun-moon`
  (`addThemeButton`, `PaneWidget.cpp:536-552`). `setActions` re-makes it
  on every rebuild (`:566`). **`addThemeButton` ends with its own
  separator** (`m_toolbar->addWidget(themeButton); m_toolbar->addSeparator();`,
  `:550-551`), and `setActions` then adds **a second** separator before
  the window buttons when the row is non-empty (`:567-569`) — so today's
  bar carries **two adjacent separators** between the theme door and
  Folder tree. The bar the app builds is modelled entry for entry in §2;
  whether the pair paints as one wider gap or two lines is an M0 probe
  (§8-6), but the inventory counts what the code builds, not what the
  style paints.
- **The window's row of buttons** is one list built in
  `MainWindow::createActions` (`src/app/MainWindow.cpp:559-582`) and
  handed to both panes (`:583-584`): 19 buttons and 3 gaps
  (`:565`, `:571`, `:579`). `PaneWidget::setActions`
  (`PaneWidget.cpp:554-578`) clears the bar, re-places its own two and
  the theme button, and then rebuilds from the list. For every window
  action the pane makes a **mirror action** of its own
  (`ownAction`, `PaneWidget.cpp:592-609`: same text, tooltip, checkable
  state and icon name) whose trigger activates the pane and then triggers
  the window's action. The mirrors are deleted on every rebuild
  (`:556-561`). The pane keeps the pairs in `m_buttons`
  (`addButton`, `:580-590`) and `buttonFor` finds the button of a window
  action by the pair (`:611-619`).
- **Ready state.** Each list entry may carry a `Ready` member-function
  pointer (`PaneWidget::Button`, `PaneWidget.h:93-99`);
  `updateActions` (`PaneWidget.cpp:621-631`) enables or checks every
  button from it, on every status change (`updateStatus` calls it first,
  `:1929`) and after a rebuild.
- **The context menu** is assembled fresh on every show:
  `showContextMenu` (`PaneWidget.cpp:1919-1924`) builds a local `QMenu`
  and fills it from the public `fillContextMenu` (`:650-658`): the pane's
  Open, then the window's list stored by `setMenuActions`
  (`:633-636`, `m_actions`, `PaneWidget.h:355`), then a separator, then
  the pane's Terminal. The window's list is one shared list
  (`MainWindow.cpp:549-555`): view, edit, rename, copy, move, trash,
  erase, newFolder, newFile, cut, copyToClipboard, paste, the
  "Copy to clipboard" submenu's menu action, selectAll, properties — the
  same `QAction` objects the menu bar holds.
- **The "Copy to clipboard" submenu** exists for the context menu only:
  `m_copyTextMenu` (`MainWindow.cpp:326-329`) holds the three text copies
  (`a.copyPathAndName`, `a.copyName`, `a.copyPath`, made without icon and
  without shortcut on purpose, `MainWindow.cpp:312-322`); the Edit menu
  shows the three directly (`:625-627`), not the submenu.
- **The file list and its empty space share the one menu.**
  `FileView::contextMenuEvent` emits `contextMenuRequested` whatever the
  pointer is over — with an invalid index on empty space, after selecting
  the row under the pointer when there is one
  (`src/panels/FileView.cpp:645-656`). There is no second menu and no
  position passed to the filler — which is also why "an entry that is
  meaningful for rows only" (`ctx.properties`, say) cannot be treated
  differently on empty space without a change this SPEC does not make:
  the one stored choice governs both shows.
- **The function-key row** is built by `createKeyRow`
  (`MainWindow.cpp:680-712`) into `m_keyRow` (`MainWindow.h:151`), added
  to the central layout in the constructor (`MainWindow.cpp:163-164`):
  eight `QToolButton`s — view, edit, copy, move, newFolder, rename,
  trash, erase (`:689-690`) — each labelled
  `shortcuts().first().toString() + "  " + text` (`:695`), then a
  stretch, **the command line** (`:709`) and the version label
  (`:710-711`). The buttons follow their actions' enabled state through
  `QAction::changed` (`:704`). A test pins the row at exactly eight
  own buttons (`thePaneToolbarHasAPasteButtonAndTheKeyRowStaysAsItIs`,
  `tests/mainwindow.cpp:1338-1366`, the key-row half at `:1357-1365`).
  **Hiding `m_keyRow` hides the command line with it** — they are
  children of the one widget.
- `refreshActions` (`MainWindow.cpp:868-896`) keeps the window actions'
  enabled and checked states current from the active pane; it touches
  `QAction`s only, never the pane's mirrors directly — the mirrors follow
  through their own `updateActions`.

## §2 Inventory of the pane tool bar today (stable ids, 27 entries)

Read from `MainWindow.cpp:559-582` and `PaneWidget.cpp:550-551`,
`:564-569`. Ids are this SPEC's proposal — stable, untranslated, never
shown; nothing in the code carries them yet. "Ready" is the `Ready`
pointer of the list; a "—" is always ready. **The two separators at #4
and #5 are both really built today** — one by `addThemeButton`
(`:551`), one by `setActions` (`:568`) — so the faithful default
carries both (`sep.theme`, `sep.tools`); the audit of iteration 1
(B-1) caught the first draft counting only one.

| # | id | button | icon | keys | ready |
|---|---|---|---|---|---|
| 1 | `pane.open` | Open | folder-open | — | hasCursor |
| 2 | `pane.terminal` | Terminal | terminal | — | — |
| 3 | `pane.theme` | Theme menu (a `QToolButton` with a menu, not an action) | sun-moon | — | — |
| 4 | `sep.theme` | separator (added by `addThemeButton`, `PaneWidget.cpp:551`) | — | — | — |
| 5 | `sep.tools` | separator (added by `setActions`, `:568`) | — | — | — |
| 6 | `win.folderTree` | Folder tree | folder-tree | Ctrl+Shift+T | showsFolderTree (checkable) |
| 7 | `win.hotlist` | Directory hotlist | star | Ctrl+D | — |
| 8 | `win.compare` | Compare files | git-compare | Ctrl+Shift+C | — |
| 9 | `win.biggerText` | Bigger text | a-arrow-up | Ctrl+Alt+= | — |
| 10 | `win.smallerText` | Smaller text | a-arrow-down | Ctrl+Alt+- | — |
| 11 | `sep.navigation` | separator | — | — | — |
| 12 | `win.back` | Back | arrow-left | Alt+Left | canGoBack |
| 13 | `win.forward` | Forward | arrow-right | Alt+Right | canGoForward |
| 14 | `win.up` | Up | arrow-up | Alt+Up | — |
| 15 | `win.home` | Home | house | Alt+Home | — |
| 16 | `win.refresh` | Refresh | refresh-cw | Ctrl+R | — |
| 17 | `sep.work` | separator | — | — | — |
| 18 | `win.paste` | Paste | clipboard-paste | Ctrl+V | canPaste |
| 19 | `win.newFolder` | New folder | folder-plus | F7 | — |
| 20 | `win.newFile` | New file | file-plus | Ctrl+N | — |
| 21 | `win.rename` | Rename | text-cursor-input | Shift+F6, F2 | hasCursor |
| 22 | `win.copy` | Copy (to the other pane) | copy | F5 | hasWork |
| 23 | `win.move` | Move (to the other pane) | folder-input | F6 | hasWork |
| 24 | `win.trash` | Delete | trash | F8, Del | hasWork |
| 25 | `sep.views` | separator | — | — | — |
| 26 | `win.hidden` | Show hidden files | eye-off / eye (swapped by `refreshActions`, `MainWindow.cpp:895`) | Ctrl+Shift+H (macOS) / Ctrl+H | showsHidden (checkable) |
| 27 | `win.folderSizes` | Show folder sizes | list-filter | Ctrl+L | showsFolderSizes (checkable) |

**22 buttons and 5 separators — 27 entries.** `SPEC-THUMB-001` (branch
`WT-thumb-images`, in its sync phase) appends the 28th entry at the
end: `{a.thumbnails, &PaneWidget::showsThumbnails}` — read on that
branch, where the row literal is `MainWindow.cpp:445-469` and the
entry is `:468`; the action is made at `:311-313` there ("Thumbnails",
icon `image`, **Ctrl+Shift+1** since the branch's first run follow-up,
checkable) — the working id here is `win.thumbnails`. The same branch
adds `a.tiles` ("Tiles", `Ctrl+1`, `:317-319` there), whose View-menu
entry landed in the sync (`:533-534` there) and which goes into no
button row. **The 27-entry table is today's `main`; `win.thumbnails`
joins as #28 only on the merged tree the run starts from.**

## §3 Inventory of the file list's context menu today (stable ids, 18 entries)

Read from `PaneWidget.cpp:650-658` and `MainWindow.cpp:549-553`. One
menu serves the rows and the empty space both (§1).

| # | id | entry | keys |
|---|---|---|---|
| 1 | `ctx.open` | Open (the pane's own action) | — |
| 2 | `ctx.view` | View | F3 |
| 3 | `ctx.edit` | Edit | F4 |
| 4 | `ctx.rename` | Rename | Shift+F6, F2 |
| 5 | `ctx.copy` | Copy (to the other pane) | F5 |
| 6 | `ctx.move` | Move (to the other pane) | F6 |
| 7 | `ctx.trash` | Delete | F8, Del |
| 8 | `ctx.erase` | Delete for good | Shift+F8, Shift+Del |
| 9 | `ctx.newFolder` | New folder | F7 |
| 10 | `ctx.newFile` | New file | Ctrl+N |
| 11 | `ctx.cut` | Cut | Ctrl+X |
| 12 | `ctx.copyToClipboard` | Copy (to the clipboard) | Ctrl+C |
| 13 | `ctx.paste` | Paste | Ctrl+V |
| 14 | `ctx.copyText` | submenu "Copy to clipboard": Copy path and name / Copy name / Copy path, none with a key (`MainWindow.cpp:326-329`, `:312-322`) | — |
| 15 | `ctx.selectAll` | Select all | Ctrl+A |
| 16 | `ctx.properties` | Properties | Alt+Enter, Ctrl+I (macOS) |
| 17 | `ctx.sep` | separator | — |
| 18 | `ctx.terminal` | Terminal (the pane's own action) | — |

**17 entries and 1 separator** — 15 window actions, one submenu-as-one
entry, the pane's own two. The three entries *inside* the submenu are not
entries of this menu and are not customized as single items here.

## §4 What is stored today, and the shape to follow

`Settings` (`src/app/Settings.h:73-77`, `Settings.cpp:141-149`) keeps
each pane's tab paths under `panes/<n>/tabs` and, since
`SPEC-SESS-001`, the tab names under `panes/<n>/tabNames` — a plain
`QStringList` beside the paths, index for index, written at quit
(`MainWindow.cpp:1141-1146`); a store without the key reads as all empty
(`Settings.cpp:143`, the `@MX:ANCHOR` names the layout the SSOT).
The command-line history is `cmdline/history`, newest last, capped 30
(`Settings.cpp:76-84`, written at `MainWindow.cpp:798`). The
favorites are a counted `QSettings` array (`Settings.cpp:217-245`).
Tests redirect the store with `Settings::storeIn(folder)`
(`Settings.cpp:41-47`) and clear it before every slot
(`tests/mainwindow.cpp:261-264`).

**The closest precedent for a stored id list is `Settings::columns()`
(`Settings.cpp:151-170`, `SPEC-COLS-001`, merged on `main`)**, and it
answers two questions this SPEC's resolve also has to answer:

- **Duplicates.** A known id appearing twice in the stored list
  collapses to its first occurrence — `if (fileColumnFromId(id) >= 0 &&
  !chosen.contains(id))` (`:161`). This SPEC's resolver does the same
  (the dialog cannot produce a duplicate, so this is the hand-edited
  list only).
- **Empty vs missing — deliberately different here.** `columns()` reads
  a present-but-**empty** list as the defaults (`:156-158`) because a
  file list with no column is unusable. A tool bar or a context menu
  with no entry is legitimate, though — that is the whole point of the
  choice — so this SPEC reads the two states differently: **the key
  present but empty means "hide every entry"; the key absent means the
  defaults** (the `tabNames` shape). The resolve rule of plan.md §B
  special-cases the empty list for exactly this reason.

## §5 The neighbours this SPEC must not break

- **`SPEC-PALETTE-001`** (planned, `status: planned`) gathers its
  commands by walking the menu bar **and** the active pane's context
  menu, and it reads the context menu through the public
  `fillContextMenu` (`SPEC-PALETTE-001/research.md` §2, its plan §B;
  its REQ-PALETTE-002 lists "every command of the active pane's context
  menu"). **If this SPEC made `fillContextMenu` return the customized
  menu, a hidden context-menu item would vanish from the palette** and
  from every later gatherer. Its own rule already answers the owner's
  question from the other side: a command is listable iff its action
  sits in a menu-bar menu or a pane's context menu. Recommendation
  carried into the plan: `fillContextMenu` stays the complete,
  uncustomized filler; the shown menu is a resolved view built beside
  it. A hidden context-menu item then still appears in the palette —
  every one of them except the pane's own Terminal is a menu-bar
  command too (the pane's Open shares its text and empty keys with the
  menu bar's Open and dedupes into it, `SPEC-PALETTE-001/research.md`
  §2). The contract is the **function** — public, complete, in the
  default order — not a line number: PALETTE's own plan pins
  `fillContextMenu` at `PaneWidget.cpp:574-582`, which today's `main`
  has moved to `:650-658`; their run re-pins their own lines, and this
  SPEC keeps the signature and the completeness so the pin holds once
  this SPEC and any planned SPEC have added items.
- **`SPEC-TABS-001`** (merged at `efb7a99`, on `main`) added a context
  menu on the tab bar (`REQ-TABS-001`) — a different menu on a
  different widget, built by the new `TabBar`; nothing in this SPEC
  touches it. Its merge touched none of the pane's tool-bar or
  file-list-menu code (checked on `main`: `setActions`, `m_toolbar`,
  `setMenuActions`, `fillContextMenu`, `showContextMenu` are as the
  OPS-002-era tree had them, moved by the tab rework's insertions
  only). It added `a.reopenTab` to `MainWindow` (File menu) and the
  tab state members — none of them in either inventory of this SPEC.
- **`SPEC-THUMB-001`** (run complete, in its sync phase, unmerged on
  `WT-thumb-images`) appends the toolbar's 28th entry (§2) in the same
  list literal this SPEC replaces with an id-carrying inventory — the
  one semantic overlap; it is about to merge, and the run starts only
  after it has.
- The settings file has no version marker; every reader treats a missing
  key as the default (the `tabNames` precedent, §4). Unknown stored ids
  are this SPEC's equivalent of `tabNames`' short list: ignored, never
  an error; a repeated id collapses to its first occurrence (the
  `columns()` precedent, §4). An id a later version **removes** is
  simply an unknown one to the older store that carried it — dropped in
  silence, no migration.

## §6 Precedents in the tests

- A toolbar's buttons are read through the tooltips of the
  `QToolButton`s found under it
  (`thePaneToolbarHoldsTheNewButtons`, `tests/mainwindow.cpp:559-596`);
  a button is found for a window action through the pane's public
  `buttonFor` (`thePaneToolbarHasAPasteButtonAndTheKeyRowStaysAsItIs`,
  `:1338-1366`, the `buttonFor` calls at `:1344-1345`).
- A context menu is filled into a local `QMenu` and read there —
  `showContextMenu` itself `exec`s and is never called
  (`theContextMenuOffersCutCopyAndPaste`, `tests/mainwindow.cpp:1322-1334`).
- A modal dialog is driven offscreen with a `QTimer::singleShot` that
  finds it through `QApplication::activeModalWidget()`
  (`selectGroupMarksWhatThePatternAnswersTo`, `tests/mainwindow.cpp:1050`,
  pattern at `:1057-1062`, used five times today — `:1059`, `:1082`,
  `:1118`, `:1998`, `:2017`) — the house pattern for a
  dialog the window opens itself; a dialog can also be constructed
  directly without showing it.
- Keys go through `pressSequence` (`tests/mainwindow.cpp:52`); the
  restart pattern builds a second `MainWindow` over the same store
  (`tabsAndDividerAreSavedOnClosing`, `:696-738`).
- `tests/panewidget.cpp`'s `Fixture` (`:84-137`) builds a bare
  `PaneWidget` — **without `MainWindow`**, so its tool bar holds only
  the pane's own two buttons and its context menu only Open,
  separator, Terminal. Every test of the *inventory* or of the window's
  contributions belongs in `tests/mainwindow.cpp`; the pane-level
  assembly rule is testable alone in `tests/panewidget.cpp` by calling
  `setActions` / `setMenuActions` with hand-made actions.
- **Isolation from the developer's real settings.** Both programs
  redirect the store before anything runs: `initTestCase` calls
  `Settings::storeIn` into a `QTemporaryDir`
  (`tests/mainwindow.cpp:255-259`, `:258`; `tests/panewidget.cpp:503-507`,
  `:506`), and `tests/mainwindow.cpp`'s `init()` additionally clears
  the values before **every** slot (`:261-264`, the clear at `:263`),
  so a key one slot wrote is gone before the next. The new window-level
  slots inherit this — each starts from an empty store and writes the
  keys it names; the new pane-level slots use hand-made inventories and
  touch no key at all.
- **Existing tests that depend on a menu's or the bar's order, checked
  against this SPEC (none breaks):** the two file-list-menu tests read
  the **complete** filler, which REQ-BARS-007 keeps whole —
  `theContextMenuOffersCutCopyAndPaste` (`:1322-1334`, Cut/Copy/Paste
  relative order) and
  `theEditMenuAndTheContextMenuOfferTheThreeWithoutKeysOrButtons`
  (`:1891-1937`, the Edit menu read by position and the submenu directly
  after Paste in the complete filler); no test clicks the context menu's
  items by position or text, and `showContextMenu` is never driven. The
  menu-bar tests (Edit `:1897-1904`, File's reopenTab `:832-844`, the
  theme menus `:564-592`, `:598-625`) are out of this SPEC's reach — the
  menu bar is not customized. The bar tests
  (`thePaneToolbarHoldsTheNewButtons` `:559-596` tooltip scan,
  `thePaneToolbarHasAPasteButtonAndTheKeyRowStaysAsItIs` `:1338-1366`)
  read the bar at the defaults, which every slot sees because `init()`
  cleared the store.

## §7 The branches that moved and move these lines

- **`WT-tab-menus`** (`SPEC-TABS-001`) — **merged at `efb7a99`, on
  `main` since the first read.** It reworked `PaneWidget.{h,cpp}`
  around the tabs (`Tab` grew ticks, a `TabBar` class, the closed
  list), gave `MainWindow.{h,cpp}` `a.reopenTab` ("Reopen closed tab",
  `Ctrl+Shift+W`, File menu after Close tab) and `Settings::tabFlags`,
  and added +104 test lines to `tests/mainwindow.cpp` and +841 to
  `tests/panewidget.cpp` — the reason today's baselines are 58 and 66,
  not the 52 and 48 first measured at `b5fdc0b`. None of its hunks
  intersects the tool bar, the file-list context menu or the key row
  (checked on `main`, §5) — the overlap with this SPEC was the files,
  not the functions. It no longer gates the run.
- **`WT-thumb-images`** (`SPEC-THUMB-001`, run complete, in its sync
  phase, **still gates the run**). Beyond the toolbar row entry (§2):
  `PaneWidget.{h,cpp}` grow the thumbnails/tiles state and a
  `ThumbnailProvider`; `Settings` grows two keys; `MainWindow.{h,cpp}`
  grow `a.thumbnails` (`Ctrl+Shift+1` since the first follow-up) and
  `a.tiles` (`Ctrl+1`), their View-menu entries (`:533-534` on the
  branch — the sync has landed them), `refreshActions` lines and an
  image-viewer path in `showViewer`. It does **not** touch
  `setActions`'s shape, `fillContextMenu` or the key row. It adds
  **two** test programs (`tests/thumbnails.cpp`, `tests/imageviewer.cpp`
  in its `CMakeLists.txt`), so the suite is **20** programs once it
  merges, not 19.
- **The baselines of plan.md §H are re-measured at M0** on the merged
  `main`; the deltas are the claim, not the absolutes.

## §8 Qt facts the run confirms first (M0)

1. A `QToolBar` that was never given to a `QMainWindow` (this one is a
   child in the pane's layout, `PaneWidget.cpp:319-339`) shows no
   context menu of its own; with
   `setContextMenuPolicy(Qt::CustomContextMenu)` it emits
   `customContextMenuRequested` on right-click. (**Qt fact**; the probe
   sends the signal directly offscreen, the way the drop tests send
   `QDragEnterEvent`.)
2. Toolbar separators are `QAction`s with `isSeparator() == true`, they
   appear in `QToolBar::actions()`, and `insertAction` can place them
   anywhere; what `widgetForAction` returns for a separator is not
   settled by what the app does today (`addButton` calls it for plain
   actions only, `PaneWidget.cpp:585`). The probe answers it; the
   fallback is to add separators with `addSeparator` in the walk and
   keep them out of `m_buttons`.
3. A dynamic property (the id this SPEC hangs on each placed action for
   the tests and the dialog) set on a `QAction` stays with the action
   while the toolbar rebuilds around it; the pane's mirror actions are
   recreated per rebuild, so the property is set in `addButton`, after
   the mirror exists. (Not a Qt fact — a design consequence of §1;
   listed here so M0 checks the seam once.)
4. `QAction::text()` returns mnemonic ampersands raw — five actions
   carry one (`"&Bigger text"`, `"&Smaller text"`, `"&Normal size"`,
   `"Check for &updates…"`, `"Check for updates at &startup"`,
   `MainWindow.cpp:469-477`, `:481-483`). Carried over from
   `SPEC-PALETTE-001`'s research (§8-2 there); the dialog's labels strip
   the `&`.
5. A `QListWidget` pair with Up/Down buttons (the customize dialog) is
   driven offscreen by `row()`/`currentRow()` reads and
   `QTest::keyClick` — the palette SPEC plans the same widget with the
   same reads and no precedent exists yet in this suite. (**Qt fact**,
   light; the fallback is `QTest::mouseClick` on the dialog's own
   buttons, which `selectGroupMarksWhatThePatternAnswersTo` already does
   for a `QPushButton`.)
6. **How today's adjacent separator pair paints** — `sep.theme` +
   `sep.tools` (`PaneWidget.cpp:551`, `:568`) as one wider gap or as
   two lines. The default inventory carries both entries either way
   (§2: the requirement is the bar as the code builds it); the probe
   only records what the user sees today, into `progress.md`, so the
   acceptance test's expectation about `actions()` (27 entries, both
   separators present) is never confused with a style's painting.

## §9 Not verified here, said honestly

- The final merged shape of `PaneWidget.{h,cpp}` and
  `MainWindow.{h,cpp}` after `WT-thumb-images` lands — the branch is
  still in its sync and its follow-ups move its own lines (its row
  literal moved twice since the audit read it). M0 re-reads every
  cited line and re-counts the two inventories on the merged `main`.
  `SPEC-TABS-001`'s shape is no longer a question: it merged and its
  result is what §1 pins.
- How the doubled separator paints (§8-6): recorded at M0, no weight on
  the inventory's count.
- The measured totals of the two test programs after THUMB-001 adds its
  slots (§7) — measured 66 and 58 today on `main`, before THUMB's.
- Nothing about how the real platform shows the customize dialog (look,
  modal behaviour on macOS): one hand check is owed at M7 and said so in
  `progress.md`, as the house does for platform-only looks.
