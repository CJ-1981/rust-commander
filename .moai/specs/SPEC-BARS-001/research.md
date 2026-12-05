# SPEC-BARS-001 — Research

Read on the working tree of `main` at `b5fdc0b` on 2026-12-05. The
last commit that touched `src/`, `tests/` or `CMakeLists.txt` is
`e900de2` (15:27, the merge that landed `SPEC-OPS-002`'s operations
window; its `315a6f9` carries the commit proper) — everything after it
is roadmap and SPEC documents. Every line below was read in the source this
session; Qt behaviour taken from documentation or memory is marked
**Qt fact** and is confirmed first at the run (plan.md §J M0). The lines
are re-read at the start of the run: two run-phase branches are not on
`main` yet and both change the files this SPEC changes (§8).

Brief (`.moai/plans/roadmap.md`, "BARS-001 — Tool bar and context menu
customization (M)"): choose the buttons of the tool bars and their order;
choose which items the context menu shows and in what order. **Where:**
`PaneWidget` (tool bar, context menu), `MainWindow` (function-key row).
**Depends on:** stage A (`SPEC-THUMB-001` adds a tool bar button;
`SPEC-PATH-001` adds context menu items).

## §1 Where the tool bar and the context menu are built today

- The pane's tool bar is made in `buildUi`
  (`src/panels/PaneWidget.cpp:267-275`): a `QToolBar` named `paneToolBar`,
  not movable, not floatable, no focus of its own, 16 px icons,
  `ToolButtonIconOnly`. The comment above it says why it is a tool bar:
  what does not fit goes to a menu at its end, so the row never decides
  how wide a pane has to be. It sits left of the filter field
  (`PaneWidget.cpp:286-298`).
- **The pane's own two buttons** are pane members, not window actions:
  `m_openAction` ("Open", icon `folder-open`, no shortcut, made
  `PaneWidget.cpp:277-278`) and `m_terminalAction` ("Terminal", icon
  `terminal`, tooltip only, `:279-281`). Both are placed by
  `setActions` (`:488-489`) and both are also the context menu's first
  and last entries (`fillContextMenu`, `:574-582`).
- **The theme button** is not an action: a `QToolButton` with
  `InstantPopup` and the shared theme menu, icon `sun-moon`
  (`addThemeButton`, `PaneWidget.cpp:463-476`). `setActions` re-makes it
  on every rebuild (`:490`) and puts a separator after it when window
  buttons follow (`:491-493`).
- **The window's row of buttons** is one list built in
  `MainWindow::createActions` (`src/app/MainWindow.cpp:514-539`) and
  handed to both panes (`:540-541`): 19 buttons and 3 gaps
  (`:522`, `:528`, `:536`). `PaneWidget::setActions`
  (`PaneWidget.cpp:478-502`) clears the bar, re-places its own two and
  the theme button, and then rebuilds from the list. For every window
  action the pane makes a **mirror action** of its own
  (`ownAction`, `PaneWidget.cpp:516-533`: same text, tooltip, checkable
  state and icon name) whose trigger activates the pane and then triggers
  the window's action. The mirrors are deleted on every rebuild
  (`:481-485`). The pane keeps the pairs in `m_buttons`
  (`addButton`, `:504-514`) and `buttonFor` finds the button of a window
  action by the pair (`:535-543`).
- **Ready state.** Each list entry may carry a `Ready` member-function
  pointer (`PaneWidget::Button`, `PaneWidget.h:76-79`);
  `updateActions` (`PaneWidget.cpp:545-555`) enables or checks every
  button from it, on every status change (`updateStatus` calls it first,
  `:1510`) and after a rebuild.
- **The context menu** is assembled fresh on every show:
  `showContextMenu` (`PaneWidget.cpp:1500-1505`) builds a local `QMenu`
  and fills it from the public `fillContextMenu` (`:574-582`): the pane's
  Open, then the window's list stored by `setMenuActions`
  (`:557-560`, `m_actions`, `PaneWidget.h:263`), then a separator, then
  the pane's Terminal. The window's list is one shared list
  (`MainWindow.cpp:506-512`): view, edit, rename, copy, move, trash,
  erase, newFolder, newFile, cut, copyToClipboard, paste, the
  "Copy to clipboard" submenu's menu action, selectAll, properties — the
  same `QAction` objects the menu bar holds.
- **The "Copy to clipboard" submenu** exists for the context menu only:
  `m_copyTextMenu` (`MainWindow.cpp:283-288`) holds the three text copies
  (`a.copyPathAndName`, `a.copyName`, `a.copyPath`, made without icon and
  without shortcut on purpose, `MainWindow.cpp:271-279`); the Edit menu
  shows the three directly (`:581-583`), not the submenu.
- **The file list and its empty space share the one menu.**
  `FileView::contextMenuEvent` emits `contextMenuRequested` whatever the
  pointer is over — with an invalid index on empty space, after selecting
  the row under the pointer when there is one
  (`src/panels/FileView.cpp:434-445`). There is no second menu and no
  position passed to the filler.
- **The function-key row** is built by `createKeyRow`
  (`MainWindow.cpp:636-668`) into `m_keyRow` (`MainWindow.h:150`), added
  to the central layout in the constructor (`MainWindow.cpp:141-142`):
  eight `QToolButton`s — view, edit, copy, move, newFolder, rename,
  trash, erase (`:645-646`) — each labelled
  `shortcuts().first().toString() + "  " + text` (`:651`), then a
  stretch, **the command line** (`:665`) and the version label
  (`:666-667`). The buttons follow their actions' enabled state through
  `QAction::changed` (`:656-661`). A test pins the row at exactly eight
  own buttons (`thePaneToolbarHasAPasteButtonAndTheKeyRowStaysAsItIs`,
  `tests/mainwindow.cpp:1247-1252`). **Hiding `m_keyRow` hides the
  command line with it** — they are children of the one widget.
- `refreshActions` (`MainWindow.cpp:824-852`) keeps the window actions'
  enabled and checked states current from the active pane; it touches
  `QAction`s only, never the pane's mirrors directly — the mirrors follow
  through their own `updateActions`.

## §2 Inventory of the pane tool bar today (stable ids, 26 entries)

Read from `MainWindow.cpp:516-539` and `PaneWidget.cpp:488-493`. Ids are
this SPEC's proposal — stable, untranslated, never shown; nothing in the
code carries them yet. "Ready" is the `Ready` pointer of the list; a
"—" is always ready.

| # | id | button | icon | keys | ready |
|---|---|---|---|---|---|
| 1 | `pane.open` | Open | folder-open | — | hasCursor |
| 2 | `pane.terminal` | Terminal | terminal | — | — |
| 3 | `pane.theme` | Theme menu (a `QToolButton` with a menu, not an action) | sun-moon | — | — |
| 4 | `sep.tools` | separator | — | — | — |
| 5 | `win.folderTree` | Folder tree | folder-tree | Ctrl+Shift+T | showsFolderTree (checkable) |
| 6 | `win.hotlist` | Directory hotlist | star | Ctrl+D | — |
| 7 | `win.compare` | Compare files | git-compare | Ctrl+Shift+C | — |
| 8 | `win.biggerText` | Bigger text | a-arrow-up | Ctrl+Alt+= | — |
| 9 | `win.smallerText` | Smaller text | a-arrow-down | Ctrl+Alt+- | — |
| 10 | `sep.navigation` | separator | — | — | — |
| 11 | `win.back` | Back | arrow-left | Alt+Left | canGoBack |
| 12 | `win.forward` | Forward | arrow-right | Alt+Right | canGoForward |
| 13 | `win.up` | Up | arrow-up | Alt+Up | — |
| 14 | `win.home` | Home | house | Alt+Home | — |
| 15 | `win.refresh` | Refresh | refresh-cw | Ctrl+R | — |
| 16 | `sep.work` | separator | — | — | — |
| 17 | `win.paste` | Paste | clipboard-paste | Ctrl+V | canPaste |
| 18 | `win.newFolder` | New folder | folder-plus | F7 | — |
| 19 | `win.newFile` | New file | file-plus | Ctrl+N | — |
| 20 | `win.rename` | Rename | text-cursor-input | Shift+F6, F2 | hasCursor |
| 21 | `win.copy` | Copy (to the other pane) | copy | F5 | hasWork |
| 22 | `win.move` | Move (to the other pane) | folder-input | F6 | hasWork |
| 23 | `win.trash` | Delete | trash | F8, Del | hasWork |
| 24 | `sep.views` | separator | — | — | — |
| 25 | `win.hidden` | Show hidden files | eye-off / eye (swapped by `refreshActions`, `MainWindow.cpp:851`) | Ctrl+Shift+H (macOS) / Ctrl+H | showsHidden (checkable) |
| 26 | `win.folderSizes` | Show folder sizes | list-filter | Ctrl+L | showsFolderSizes (checkable) |

**22 buttons and 4 separators.** `SPEC-THUMB-001` (branch
`WT-thumb-images`) appends a 27th entry at the end:
`{a.thumbnails, &PaneWidget::showsThumbnails}` (`MainWindow.cpp:467` on
that branch; the action made at `:309-312` there — "Thumbnails", icon
`image`, no shortcut, checkable) — the working id here is
`win.thumbnails`. The same branch adds `a.tiles` (`Ctrl+1`,
`:314-316` there), which goes into no button row and no menu on the
branch as it stands today.

## §3 Inventory of the file list's context menu today (stable ids, 18 entries)

Read from `PaneWidget.cpp:574-582` and `MainWindow.cpp:507-510`. One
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
| 14 | `ctx.copyText` | submenu "Copy to clipboard": Copy path and name / Copy name / Copy path, none with a key (`MainWindow.cpp:283-288`, `:271-279`) | — |
| 15 | `ctx.selectAll` | Select all | Ctrl+A |
| 16 | `ctx.properties` | Properties | Alt+Enter, Ctrl+I (macOS) |
| 17 | `ctx.sep` | separator | — |
| 18 | `ctx.terminal` | Terminal (the pane's own action) | — |

**17 entries and 1 separator** — 15 window actions, one submenu-as-one
entry, the pane's own two. The three entries *inside* the submenu are not
entries of this menu and are not customized as single items here.

## §4 What is stored today, and the shape to follow

`Settings` (`src/app/Settings.h:64-69`, `Settings.cpp:124-147`) keeps
each pane's tab paths under `panes/<n>/tabs` and, since
`SPEC-SESS-001`, the tab names under `panes/<n>/tabNames` — a plain
`QStringList` beside the paths, index for index, written at quit
(`MainWindow.cpp:1097-1100`); a store without the key reads as all empty
(`Settings.cpp:139-142`, the `@MX:ANCHOR` names the layout the SSOT).
The command-line history is `cmdline/history`, newest last, capped 30
(`Settings.cpp:74-82`, written at `MainWindow.cpp:748-754`). The
favorites are a counted `QSettings` array (`Settings.cpp:149-177`).
Tests redirect the store with `Settings::storeIn(folder)`
(`Settings.cpp:39-45`) and clear it before every slot
(`tests/mainwindow.cpp:247-251`). Nothing under any of these keys
resembles a tool bar or a menu list today; the keys this SPEC adds are
new (grepped: no `toolbar/`, `contextmenu/`, `keyrow/` in `src/`).

## §5 The neighbours this SPEC must not break

- **`SPEC-PALETTE-001`** (planned, `status: planned`) gathers its
  commands by walking the menu bar **and** the active pane's context
  menu, and it reads the context menu through the public
  `fillContextMenu` (`SPEC-PALETTE-001/research.md` §2, plan.md §B; its
  REQ-PALETTE-002 lists "every command of the active pane's context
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
  §2).
- **`SPEC-TABS-001`** (running, `WT-tab-menus`) adds a context menu on
  the tab bar (`REQ-TABS-001`) — a different menu on a different widget,
  built by the new `TabBar`; nothing in this SPEC touches it. Its diff
  touches none of the pane's tool-bar or file-list-menu code (checked:
  no diff hunk of `WT-tab-menus` intersects `setActions`, `m_toolbar`,
  `setMenuActions`, `fillContextMenu`, `showContextMenu`).
- **`SPEC-THUMB-001`** (run complete, unmerged) appends the 27th
  toolbar entry (§2) in the same list literal this SPEC replaces with an
  id-carrying inventory — the one semantic overlap; it also adds two
  actions whose View-menu entries its plan still owes (the branch's
  `createMenus` has neither `a.thumbnails` nor `a.tiles` today).
- The settings file has no version marker; every reader treats a missing
  key as the default (the `tabNames` precedent, §4). Unknown stored ids
  are this SPEC's equivalent of `tabNames`' short list: ignored, never
  an error.

## §6 Precedents in the tests

- A toolbar's buttons are read through the tooltips of the
  `QToolButton`s found under it
  (`thePaneToolbarHoldsTheNewButtons`, `tests/mainwindow.cpp:545-582`);
  a button is found for a window action through the pane's public
  `buttonFor` (`:1228-1245`).
- A context menu is filled into a local `QMenu` and read there —
  `showContextMenu` itself `exec`s and is never called
  (`theContextMenuOffersCutCopyAndPaste`, `tests/mainwindow.cpp:1212-1224`).
- A modal dialog is driven offscreen with a `QTimer::singleShot` that
  finds it through `QApplication::activeModalWidget()`
  (`selectGroupMarksWhatThePatternAnswersTo`, `tests/mainwindow.cpp:947-951`,
  and twice more at `:970-974`, `:1006-1010`) — the house pattern for a
  dialog the window opens itself; a dialog can also be constructed
  directly without showing it.
- Keys go through `pressSequence` (`tests/mainwindow.cpp:51-55`); the
  restart pattern builds a second `MainWindow` over the same store
  (`tabsAndDividerAreSavedOnClosing`, `:605-639`).
- `tests/panewidget.cpp`'s `Fixture` (`:79-139`) builds a bare
  `PaneWidget` — **without `MainWindow`**, so its tool bar holds only
  the pane's own two buttons and its context menu only Open,
  separator, Terminal. Every test of the *inventory* or of the window's
  contributions belongs in `tests/mainwindow.cpp`; the pane-level
  assembly rule is testable alone in `tests/panewidget.cpp` by calling
  `setActions` / `setMenuActions` with hand-made actions.

## §7 The two run branches that move these lines

- **`WT-thumb-images`** (`SPEC-THUMB-001`, run complete, not merged).
  Beyond the toolbar row entry (§2): `PaneWidget.{h,cpp}` grow the
  thumbnails/tiles state and a `ThumbnailProvider`; `Settings` grows two
  keys; `MainWindow.{h,cpp}` grow `a.thumbnails`, `a.tiles`,
  `refreshActions` lines and an image-viewer path in `showViewer`. It
  does **not** touch `setActions`'s shape, `fillContextMenu` or the key
  row. Its plan adds two View-menu entries; the branch has not done it
  yet (§5).
- **`WT-tab-menus`** (`SPEC-TABS-001`, running). `PaneWidget.{h,cpp}`
  are heavily reworked around the tabs (`Tab` grows ticks, a new
  `TabBar` class, the closed list); `MainWindow.{h,cpp}` gain
  `a.reopenTab` ("Reopen closed tab", `Ctrl+Shift+W`, File menu after
  Close tab) and `Settings::tabFlags`. None of its hunks intersects the
  tool bar, the file-list context menu or the key row (checked, §5) —
  the overlap with this SPEC is the files, not the functions.
- Both branches add slots to both test programs (THUMB: +287 lines in
  `tests/mainwindow.cpp`, +280 in `tests/panewidget.cpp`; TABS: +104 and
  +841). **The baselines of plan.md §I are re-measured at M0** on the
  merged `main`; the deltas are the claim, not the absolutes.

## §8 Qt facts the run confirms first (M0)

1. A `QToolBar` that was never given to a `QMainWindow` (this one is a
   child in the pane's layout, `PaneWidget.cpp:269-289`) shows no
   context menu of its own; with
   `setContextMenuPolicy(Qt::CustomContextMenu)` it emits
   `customContextMenuRequested` on right-click. (**Qt fact**; the probe
   sends the signal directly offscreen, the way the drop tests send
   `QDragEnterEvent`.)
2. Toolbar separators are `QAction`s with `isSeparator() == true`, they
   appear in `QToolBar::actions()`, and `insertAction` can place them
   anywhere; what `widgetForAction` returns for a separator is not
   settled by what the app does today (`addButton` calls it for plain
   actions only, `PaneWidget.cpp:509`). The probe answers it; the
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
   `MainWindow.cpp:426-435`, `:438-440`). Carried over from
   `SPEC-PALETTE-001`'s research (§8-2 there); the dialog's labels strip
   the `&`.
5. A `QListWidget` pair with Up/Down buttons (the customize dialog) is
   driven offscreen by `row()`/`currentRow()` reads and
   `QTest::keyClick` — the palette SPEC plans the same widget with the
   same reads and no precedent exists yet in this suite. (**Qt fact**,
   light; the fallback is `QTest::mouseClick` on the dialog's own
   buttons, which `selectGroupMarksWhatThePatternAnswersTo` already does
   for a `QPushButton`.)

## §9 Not verified here, said honestly

- The final merged shape of `PaneWidget.{h,cpp}` and
  `MainWindow.{h,cpp}` after `WT-thumb-images` and `WT-tab-menus` land —
  both branches were read at their tips today; the merged tree may
  differ. M0 re-reads every cited line and re-counts the two
  inventories on the merged `main`.
- Whether THUMB-001's merge will add the two View-menu entries its plan
  promises (§5) — it changes nothing in this SPEC's inventories (the
  toolbar entry is in; the menu entries are actions this SPEC does not
  place), but it changes `createMenus`' line numbers.
- The measured totals of the two test programs after both branches add
  their slots (§7).
- Nothing about how the real platform shows the customize dialog (look,
  modal behaviour on macOS): one hand check is owed at M7 and said so in
  `progress.md`, as the house does for platform-only looks.
