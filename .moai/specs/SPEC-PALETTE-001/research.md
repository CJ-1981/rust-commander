# SPEC-PALETTE-001 — Research

Read on `main` at `3daebc6` on 2026-12-05, re-pinned the same day at
`1f887e8`, and again on 2026-12-12 at `333f556`, after plan audit 1
(SPEC-COLS-001, SPEC-TABS-001, SPEC-OPS-001/002, then THUMB-001,
UNDO-001 and seven more SPECs merged in between). Every line below was
read in the source; Qt facts taken from documentation or memory are
marked **Qt fact** and are confirmed first at the run (plan.md §J M0).
The lines are re-read at the start of the run: other sessions merge into
this checkout (§7).

Brief (`.moai/plans/roadmap.md`, "PALETTE-001 — Command palette (S–M)"):
one shortcut opens every action the window has; type part of its name;
Return runs the top hit. **Where:** a small widget over the list of
actions that `MainWindow::createMenus()` already collects. `SETTINGS-001`
depends on this SPEC as "the first consumer of a list of every action
with its shortcut". The owner's decided-first question (substring or
fuzzy) is answered by recommendation in `plan.md` §D.

## §1 The actions and the menus

- The window's actions live in `MainWindow::Actions`
  (`src/app/MainWindow.h:27-94`): 62 `QAction *` members (counted at
  lines 28-93 on `main` at `333f556`), every one made in
  `createActions()` and placed in a menu or the panes by hand. Three
  more actions stand outside the struct with accessors
  (`biggerText`/`smallerText`/`normalText`, `MainWindow.h:96-98`, made
  at `MainWindow.cpp:649-658`), and the rest are plain members:
  `m_quit` (`:715-719`), `m_updaterCheck` / `m_updaterAtStart`
  (`:661-667`), and the theme group's ten actions (`m_theme`,
  `MainWindow.h:172`, filled `MainWindow.cpp:672-713`). Sixteen outside
  the struct in all. A hand list of "every command" would have to name
  all of these and grow with every SPEC — that is the list this SPEC
  refuses to maintain.
- `createMenus()` (`MainWindow.cpp:770-888`) builds six menus:
  File (`:773-807`), Edit (`:809-819`), Go (`:821-851`), View
  (`:853-875`), Window (`:877-878`), Help (`:880-884`).
  `menuBar()->actions()` yields the six menu-title actions; each
  title's `menu()` is the `QMenu`. Submenus: Theme under View (`:869`;
  filled at `:672-713`, 10 entries + separator), and under Go: Volumes
  (`:835-837`), Favorites (`:838-847`, a `FavoritesMenu`
  subclass — still a `QMenu`)), Workspaces (`:848-850`), and the theme
  menu's entries. The three text copies sit in the Edit menu directly
  (`:817-819`); their "Copy to clipboard" submenu exists for the
  context menu only (`m_copyTextMenu`, `MainWindow.cpp:447-450`, its
  `menuAction()` in the pane list `:730-735`) — see §2.
- **Three submenus are filled only when shown.** Each has an
  `aboutToShow` connection that clears and refills: `fillVolumes`
  (`MainWindow.cpp:1260-1270`), `fillFavorites` (`:1272-1293`),
  `fillWorkspaces` (`:1309-1340`). All three clear first (`:1262`,
  `:1274`, `:1311`), so a second fill does not pile up entries;
  `fillWorkspaces` also deletes stale submenus (`:1315-1318`). An empty
  favorites or workspaces list gets a **disabled "(nothing yet)" entry**
  (`:1278-1281`, `:1322-1325`) — a filler, not a command. The tests fill
  these menus without showing them by invoking the signal:
  `QMetaObject::invokeMethod(menu, "aboutToShow")`
  (`tests/mainwindow.cpp:743`, `:1973`) — the pattern the palette reuses.
- The action factory `make` (`MainWindow.cpp:366-379`) sets an icon from
  a name (`:369`), the shortcuts (`:370`), and a tooltip
  `"%1 (%2)"` — text and the **first** shortcut (`:371-373`). Every
  action made without `make` keeps that shape by hand (the three text
  copies set `toolTip == text`, `:438-441`).
- The function-key row renders a shortcut exactly one way:
  `action->shortcuts().first().toString()` (`MainWindow.cpp:905`) —
  plain `toString()`, which is `QKeySequence::PortableText`
  ("Ctrl+Shift+P") by default (**Qt fact**; `NativeText` would give the
  platform glyphs; the app never uses it — grepped). The palette rows
  use the same expression, so they show keys as the app shows them by
  construction. `shortcuts()` lists the keys in the order they were set;
  `first()` is the primary (**Qt fact**, relied on by the key row
  already: Rename's first key is Shift+F6, `MainWindow.cpp:388-389`).
- `refreshActions()` (`MainWindow.cpp:1087-1139`) sets every action's
  enabled state from the active pane on every `stateChanged` and
  clipboard change (`:346`, `:263`). So at the moment the palette opens,
  `isEnabled()` is current; nothing needs recomputing.
- Shortcuts in use (grepped `src/` again on `main` at `333f556`):
  F2, F3, F4, F5, F6, F7, F8, Shift+F6, Shift+F8, Del, Shift+Del,
  Ctrl+A, B, C, D, F, G, I (macOS), K, L, M, N, Q, R, T, U, W, X, V,
  Ctrl++, Ctrl+-, Ctrl+=, Ctrl+F3, Ctrl+1 and Ctrl+Shift+1 (THUMB-001),
  Ctrl+Shift+C, Ctrl+Shift+D, Ctrl+Shift+T, Ctrl+Shift+W (TABS-001),
  Ctrl+Alt+T, Ctrl+Alt+=, Ctrl+Alt+-, Alt+Left/Right/Up/Home,
  Alt+Enter; on macOS additionally Ctrl+Shift+H (hidden),
  Ctrl+Backspace, Alt+Backspace, Ctrl+Shift+Backspace (trash/erase,
  `:457-458`), Ctrl+Alt+Left/Right (tabs, `:607-610`);
  `QKeySequence::Quit` on `m_quit` (`:718`); `QKeySequence::Undo` /
  `Redo` (Ctrl+Z / Ctrl+Shift+Z) since UNDO-001 merged. **Ctrl+P and
  Ctrl+Shift+P are free** (grepped `src/app` and `src/panels` for both
  spellings and `Key_P`: only `Key_PageUp/PageDown` in
  `FileView.cpp:1515-1516`).

## §2 The pane's context menu

- The pane keeps the window's actions for its context menu in
  `m_actions` (filled by `setMenuActions`, `PaneWidget.cpp:669-672`),
  handed over by `MainWindow::createActions()` with one shared list
  (`MainWindow.cpp:730-737`): view, edit, rename, copy, move, trash,
  erase, the five archive commands (compress to zip / tar, extract here
  / to a folder of its own / to the other pane), newFolder, newFile,
  cut, copyToClipboard, paste, the "Copy to clipboard" submenu
  (`m_copyTextMenu->menuAction()`), selectAll, properties, flat, bigFiles
  — all the same `QAction *` objects the menus hold.
- `fillContextMenu(QMenu *)` (`PaneWidget.cpp:691-699`,
  `PaneWidget.h:116`) is public: the pane's own **Open**
  (`m_openAction`, `PaneWidget.cpp:354-355`, wired `:488`) + the window's list + a
  separator + the pane's own **Terminal** (`m_terminalAction`, `PaneWidget.cpp:356-358`,
  wired `:489`). `showContextMenu` (`:2126-2131`) builds a
  fresh `QMenu`, fills it and `exec`s it — the tests reuse
  `fillContextMenu` on a local menu instead
  (`tests/mainwindow.cpp:1398-1410`). The palette gathers through the
  same public method and never execs.
- The two pane-owned actions duplicate window commands by behaviour
  (both Opens call `openCursor`; the pane's Terminal calls
  `openTerminalHere`, as the window's does, `MainWindow.cpp:465-466`)
  but not by text ("Open" vs "Open" — identical text, both without
  keys; "Terminal" vs "Open terminal here"). A palette that lists both
  menu and context menu without dedupe shows "Open" twice with the same
  key label; the two "Copy" commands (F5 to the other pane,
  `MainWindow.cpp:390`; Ctrl+C to the clipboard, `:420`) are two
  different commands that must both stay. Dedupe therefore works on the
  pair (text, shortcuts) — plan.md §B.

## §3 Precedents for type-to-act and overlays

- **CommandLine** (`src/app/CommandLine.{h,cpp}`) is the app's
  type-to-act field: a `QLineEdit` whose `keyPressEvent` takes Esc
  (clear + `focusRequested`, `CommandLine.cpp:85-89`) and Up/Down
  (history walk, `:90-97`, `:107-123`); Return emits `commandEntered`
  (`:74`). Its completer is `Qt::MatchContains`,
  `Qt::CaseInsensitive` (`:70-71`) — the app's own notion of "matches
  somewhere in the name, case does not matter". MainWindow hands the
  keyboard back to the file list on `focusRequested`
  (`MainWindow.cpp:933-934`) and after a run (`:1033`). Its run history
  is stored: `cmdline/history`, newest last, capped 30
  (`MainWindow.cpp:1002-1008`, `Settings.cpp:76-83`).
- **The quick search** is the app's one overlay: a `QLabel` child of the
  view's viewport, created on first use, positioned over the list
  (`FileView.h:267-268`, `:336`; `FileView.cpp:1574-1593`, shown and raised
  `:1590-1591`). Its match rule is substring, case-insensitive, with
  wildcards when the pattern has `*` or `?` (`FileView.cpp:1563-1572`) —
  the house's plain-matching precedent. `SPEC-CLIP-001` ruled out fuzzy
  matching for it.
- **Popups work offscreen in this repo's tests.** The hotlist test pops
  the favorites menu (`QMenu::popup`), reads
  `QApplication::activePopupWidget()`, triggers an entry and closes it
  (`tests/mainwindow.cpp:1099-1122`) — passing today, offscreen. While
  any popup is active, `MainWindow`'s event filter stands down: both the
  Tab-switch branch and the file-list key forwarding check
  `!QApplication::activePopupWidget()` (`MainWindow.cpp:1463`, `:1483`).
  A `QFrame` with the `Qt::Popup` window flag is the same mechanism
  (**Qt fact** to probe: that a non-`QMenu` popup takes `QTest::keyClick`
  and closes as expected — plan.md M0). The fallback if it misbehaves:
  a plain child frame — the filter also stands down when the focus is a
  field (`typesText`, `MainWindow.cpp:69-73`, used at `:1462`, `:1481`),
  so the palette's `QLineEdit` keeps its keys either way.
- `PaneWidget::showFilter()` (`PaneWidget.cpp:1792-1796`) is how a field
  is handed the keyboard today: `setFocus` + `selectAll`.

## §4 The look

- One application-wide style sheet built from palette tokens
  (`Theme.cpp:131-202`): `QMenu` rules (`:176-179`), `QLineEdit`
  (`:166-168`). A new overlay gets one small block in the same string,
  keyed on an objectName; `Theme::apply` re-installs the sheet on every
  scheme change (`:315-346`). No palette-specific rule exists yet.
- Icons: 44 Lucide SVGs in `resources/resources.qrc`, loaded and
  recoloured through `Icons::icon` (`src/app/Icons.h:15-20`). **No
  `command` icon ships** (list grepped); `make()` always sets one
  (`MainWindow.cpp:369`), so the palette action needs one added or an
  iconless action like the three text copies (`:433-441`).
  `SPEC-TABS-001` added two icons (lock, pin, `resources.qrc:38-39`) —
  the precedent for growing the set; five more landed with the later
  merges.

## §5 Where a new command has to sit to be listed

A command is listable exactly when its `QAction` is reachable from (a)
the menu bar's menus, at any depth, or (b) a pane's context menu —
either through `setMenuActions` (`MainWindow.cpp:736-737`) or as one of
the pane's own two in `fillContextMenu`. A tool-bar-only action, or one
added only to a pane's button row, appears in no palette. Nothing today
is menu-less (the button rows are built from menu actions,
`MainWindow.cpp:741-767`, plus the theme menu that View holds). This is
the registration rule the roadmap asks the plan to state; `@MX:ANCHOR`
marks it (plan.md §O).

## §6 Tests and the baseline

- 25 programs today (`CMakeLists.txt:212-216`: 24 in the list plus
  `spotlightsearch` on Apple), one binary per file under `build/bin`,
  the offscreen platform (`:222`), 60 s timeout (`:209`). This SPEC adds
  no program; the count stays 25.
- **Baseline, re-measured 2026-12-12, offscreen** (the `build/bin`
  binaries of `main` at `333f556`, built Dec 6 07:22 just after the last
  merge; the plan's earlier readings, at `fd8de03` and `1f887e8`, were
  51 / 9 / 48 with 17 programs and 58 / 9 / 66 with 18):
  `test_mainwindow` `Totals: 83 passed, 0 failed, 0 skipped` (81 test
  slots, `tests/mainwindow.cpp:208-324`, + QtTest's `initTestCase` and
  `cleanupTestCase`); `test_commandline` `9 passed` (7 slots,
  `tests/commandline.cpp:23-29`); `test_panewidget` `81 passed`.
  Re-measured again at the start of the run, because other sessions
  merge into this checkout.
- The mainwindow fixture (`Fixture`, `tests/mainwindow.cpp:101-181`)
  builds a window over two temporary folders with `ScriptedDialogs`
  (`tests/helpers.h:90-132`); `pressSequence` (`tests/mainwindow.cpp:58-62`) presses a
  portable key the way the platform spells it. Menu walks, the popup
  pattern and the fill-by-signal pattern are all in place (§1, §3).
- `init()` clears the store before every slot
  (`tests/mainwindow.cpp:335-339`), so a palette test sees a fresh
  settings file unless it writes one.

## §7 The SPECs that moved these lines

- **All merged; this SPEC waits for nothing.** The plan's first version
  carried `depends_on: [SPEC-THUMB-001]` because THUMB-001 was unmerged
  and edited `createActions`/`createMenus`; it is merged, and the field
  is dropped.
- **`SPEC-THUMB-001`** (merged): `a.thumbnails` (`Ctrl+Shift+1`,
  checkable) and `a.tiles` (`Ctrl+1`, checkable), made beside the
  folder sizes (`MainWindow.cpp:579-585`) and in the View menu before
  the tab block (`:862-863`) and on the pane button row. The palette's
  entry goes after the text sizes (`:873-875`): same menu, different
  block. The gathering picks both up at the first open.
- **`SPEC-UNDO-001`** (merged): `a.undo` / `a.redo` in `Actions`
  (`MainWindow.h:39-40`), `QKeySequence::Undo`/`Redo`, at the **top of
  the Edit menu** before `a.cut` with a separator (`MainWindow.cpp:810-812`;
  REQ-UNDO-015). Undo and Redo are in the list with their keys — no
  `depends_on`, no palette change. `a.undo`'s text changes at run time
  ("Undo Move"), gathered fresh at each opening.
- **The other merged SPECs** add menu entries the same way: the five
  archive commands and `a.bigFiles` also joined the context-menu list
  (`:730-735`), `a.flat` and `a.bigFiles` sit in the Go menu
  (`MainWindow.cpp:828-829`), `a.spotlightSearch` and `a.recents` in the Go menu on
  macOS only (`MainWindow.cpp:830-833`), `a.quickPreview` in the View menu (`:861`).
  Each is a command the palette lists with no change here. They also
  moved `tests/mainwindow.cpp`, `CMakeLists.txt` and
  `resources.qrc`: the counts of §4 and §6 are today's.
- Plans still in flight in this checkout (`SPEC-CLIP-001`,
  `SPEC-SETTINGS-001` and others in the roadmap): any menu entry they
  add joins the palette by the gathering rule.

## §8 Conventions and Qt facts to confirm first

- House conventions: `REQ-<STEM>-NNN` GEARS requirements; frontmatter
  12 fields (`spec-frontmatter-schema.md`); `status: planned` as
  `SPEC-UNDO-001` carries; `phase` a release target, never a stage name;
  `### Out of Scope — <topic>` sub-headings with `-` bullets; Tier M =
  3 artifacts + compact + research + progress, ceilings 16/16.
- **Qt facts the run confirms at M0 before any edit** (none is
  load-bearing enough to write code against blind):
  1. A `QFrame` with `Qt::Popup` offscreen: `show()` makes it the
     active popup widget; `QTest::keyClick` on it reaches its field;
     clicking the parent or pressing Esc closes it. Probed with a
     throwaway test, kept as the pattern for AC-001/AC-008 only if it
     holds; the child-frame fallback of §3 is the alternative.
  2. `QKeySequence::toString()` default is PortableText on both
     platforms (the key row's output is the proof by construction;
     AC-004 compares a palette row against the same expression, so the
     test passes either way — what M0 confirms is that macOS does not
     substitute glyphs through some global default).
  3. Triggering a disabled `QAction` is a no-op (**Qt fact**); the
     palette checks `isEnabled()` itself before triggering, so the
     requirement does not rest on the framework.
  4. `QMetaObject::invokeMethod(menu, "aboutToShow")` runs the fill
     slots — already proven by the two passing menu tests
     (`tests/mainwindow.cpp:743`, `:1973`); the palette does the same
     for Volumes/Favorites/Workspaces at gather time.
- Not verified here (said honestly): nothing about macOS native menu
  bar relocation (`m_quit` carries `QuitRole`, `MainWindow.cpp:717`, so
  on macOS it sits in the app menu; the `QAction` object stays where it
  was added, and the palette lists it from the File menu's children —
  **Qt fact**, confirmed at M0 by the gather count test).
