# SPEC-PALETTE-001 — Research

Read on the working tree of `main` at `3daebc6` on 2026-12-05 (the last
commit that touched `src/`, `tests/` or `CMakeLists.txt` is `fd8de03`,
12:36; everything after is roadmap and SPEC documents). Every line below
was read in the source this session; Qt facts taken from documentation or
memory are marked **Qt fact** and are confirmed first at the run (plan.md
§J M0). The lines are re-read at the start of the run: three other plans
are live in this checkout and one SPEC is running on a branch (§7).

Brief (`.moai/plans/roadmap.md`, "PALETTE-001 — Command palette (S–M)"):
one shortcut opens every action the window has; type part of its name;
Return runs the top hit. **Where:** a small widget over the list of
actions that `MainWindow::createMenus()` already collects. `SETTINGS-001`
depends on this SPEC as "the first consumer of a list of every action
with its shortcut". The owner's decided-first question (substring or
fuzzy) is answered by recommendation in `plan.md` §D.

## §1 The actions and the menus

- The window's actions live in `MainWindow::Actions`
  (`src/app/MainWindow.h:25-74`): 45 `QAction *` members, every one made
  in `createActions()` and placed in a menu or the panes by hand. Three
  more actions stand outside the struct with accessors
  (`biggerText`/`smallerText`/`normalText`, `MainWindow.h:76-78`, made
  at `MainWindow.cpp:420-429`), and the rest are plain members:
  `m_quit` (`:486-490`), `m_updaterCheck` / `m_updaterAtStart`
  (`:431-439`), and the theme group's ten actions (`m_theme`,
  `MainWindow.h:138`, filled `MainWindow.cpp:443-465`). A hand list of
  "every command" would have to name all of these and grow with every
  SPEC — that is the list this SPEC refuses to maintain.
- `createMenus()` (`MainWindow.cpp:530-617`) builds five menus:
  File (`:533-560`), Edit (`:562-569`), Go (`:571-586`), View
  (`:588-607`), Help (`:609-613`). `menuBar()->actions()` yields the five
  menu-title actions; each title's `menu()` is the `QMenu`. Submenus:
  Theme under View (`:601`; filled at `:443-465`, 10 entries + separator),
  and under Go: Volumes (`:578-580`), Favorites (`:581-582`), Workspaces
  (`:583-585`), and the theme menu's entries. The three text copies sit
  in the Edit menu directly (`:567-569`); their "Copy to clipboard"
  submenu exists for the context menu only (`m_copyTextMenu`,
  `MainWindow.cpp:279-283`, its `menuAction()` in the pane list
  `:493-496`) — see §2.
- **Three submenus are filled only when shown.** Each has an
  `aboutToShow` connection that clears and refills: `fillVolumes`
  (`MainWindow.cpp:847-857`), `fillFavorites` (`:859-879`),
  `fillWorkspaces` (`:895-926`). All three clear first (`:849`, `:861`,
  `:897`), so a second fill does not pile up entries; `fillWorkspaces`
  also deletes stale submenus (`:901-904`). An empty favorites or
  workspaces list gets a **disabled "(nothing yet)" entry**
  (`:864-867`, `:907-910`) — a filler, not a command. The tests fill
  these menus without showing them by invoking the signal:
  `QMetaObject::invokeMethod(menu, "aboutToShow")`
  (`tests/mainwindow.cpp:603`, `:1427`) — the pattern the palette reuses.
- The action factory `make` (`MainWindow.cpp:216-229`) sets an icon from
  a name (`:219`), the shortcuts (`:220`), and a tooltip
  `"%1 (%2)"` — text and the **first** shortcut (`:221-223`). Every
  action made without `make` keeps that shape by hand (the three text
  copies set `toolTip == text`, `:270-273`).
- The function-key row renders a shortcut exactly one way:
  `action->shortcuts().first().toString()` (`MainWindow.cpp:634`) —
  plain `toString()`, which is `QKeySequence::PortableText`
  ("Ctrl+Shift+P") by default (**Qt fact**; `NativeText` would give the
  platform glyphs; the app never uses it — grepped). The palette rows
  use the same expression, so they show keys as the app shows them by
  construction. `shortcuts()` lists the keys in the order they were set;
  `first()` is the primary (**Qt fact**, relied on by the key row
  already: Rename's first key is Shift+F6, `MainWindow.cpp:238-239`).
- `refreshActions()` (`MainWindow.cpp:807-835`) sets every action's
  enabled state from the active pane on every `stateChanged` and
  clipboard change (`:152`, `:201`). So at the moment the palette opens,
  `isEnabled()` is current; nothing needs recomputing.
- Shortcuts in use (grepped `src/`, `MainWindow.cpp:233-491`): F2, F3,
  F4, F5, F6, F7, F8, Shift+F6, Shift+F8, Del, Shift+Del, Ctrl+A, C, D,
  F, G, K, L, M, N, Q, R, T, U, W, X, V, Ctrl++, Ctrl+-, Ctrl+F3,
  Ctrl+Shift+C, Ctrl+Shift+D, Ctrl+Shift+T, Ctrl+Alt+T, Ctrl+Alt+=,
  Ctrl+Alt+-, Alt+Left/Right/Up/Home, Alt+Enter; on macOS additionally
  Ctrl+Shift+H (hidden), Ctrl+I (properties), Ctrl+Backspace,
  Alt+Backspace, Ctrl+Shift+Backspace (trash/erase, `:285-291`),
  Ctrl+Alt+Left/Right (tabs, `:378-385`); `QKeySequence::Quit` on
  `m_quit` (`:489`). **Ctrl+P and Ctrl+Shift+P are free** (grepped
  `src/` for both spellings and `Key_P`: only `Key_PageUp/PageDown` in
  `FileView.cpp:520-521`). `SPEC-UNDO-001` plans `QKeySequence::Undo` /
  `Redo` (Ctrl+Z / Ctrl+Shift+Z) — no clash with either.

## §2 The pane's context menu

- The pane keeps the window's actions for its context menu in
  `m_actions` (`PaneWidget.cpp:557-560`), filled by
  `MainWindow::createActions()` with one shared list
  (`MainWindow.cpp:493-498`): view, edit, rename, copy, move, trash,
  erase, newFolder, newFile, cut, copyToClipboard, the "Copy to
  clipboard" submenu (`m_copyTextMenu->menuAction()`), selectAll,
  properties — all the same `QAction *` objects the menus hold.
- `fillContextMenu(QMenu *)` (`PaneWidget.cpp:574-582`) is public:
  the pane's own **Open** (`m_openAction`, `:277`, wired `:397`) + the
  window's list + a separator + the pane's own **Terminal**
  (`m_terminalAction`, `:279-281`, wired `:398`). `showContextMenu`
  (`:1500-1505`) builds a fresh `QMenu`, fills it and `exec`s it — the
  tests reuse `fillContextMenu` on a local menu instead
  (`tests/mainwindow.cpp:1160-1172`). The palette gathers through the
  same public method and never execs.
- The two pane-owned actions duplicate window commands by behaviour
  (both Opens call `openCursor`; the pane's Terminal calls
  `openTerminalHere`, as the window's does, `MainWindow.cpp:297-298`)
  but not by text ("Open" vs "Open" — identical text, both without
  keys; "Terminal" vs "Open terminal here"). A palette that lists both
  menu and context menu without dedupe shows "Open" twice with the same
  key label; the two "Copy" commands (F5 to the other pane,
  `MainWindow.cpp:240`; Ctrl+C to the clipboard, `:252`) are two
  different commands that must both stay. Dedupe therefore works on the
  pair (text, shortcuts) — plan.md §B.

## §3 Precedents for type-to-act and overlays

- **CommandLine** (`src/app/CommandLine.{h,cpp}`) is the app's
  type-to-act field: a `QLineEdit` whose `keyPressEvent` takes Esc
  (clear + `focusRequested`, `CommandLine.cpp:85-89`) and Up/Down
  (history walk, `:90-97`, `:107-123`); Return emits `commandEntered`
  (`:74`). Its completer is `Qt::MatchContains`,
  `Qt::CaseInsensitive` (`:67-72`) — the app's own notion of "matches
  somewhere in the name, case does not matter". MainWindow hands the
  keyboard back to the file list on `focusRequested`
  (`MainWindow.cpp:662-663`) and after a run (`:762`). Its run history
  is stored: `cmdline/history`, newest last, capped 30
  (`MainWindow.cpp:730-737`, `Settings.cpp:74-82`).
- **The quick search** is the app's one overlay: a `QLabel` child of the
  view's viewport, created on first use, positioned over the list
  (`FileView.h:146-166`, `FileView.cpp:580-582`, `:656`). Its match rule
  is substring, case-insensitive, with wildcards when the pattern has
  `*` or `?` (`FileView.cpp:562-571`) — the house's plain-matching
  precedent. `SPEC-CLIP-001` ruled out fuzzy matching for it.
- **Popups work offscreen in this repo's tests.** The hotlist test pops
  the favorites menu (`QMenu::popup`), reads
  `QApplication::activePopupWidget()`, triggers an entry and closes it
  (`tests/mainwindow.cpp:863-886`) — passing today, offscreen. While any
  popup is active, `MainWindow`'s event filter stands down: both the
  Tab-switch branch and the file-list key forwarding check
  `!QApplication::activePopupWidget()` (`MainWindow.cpp:1030`, `:1050`).
  A `QFrame` with the `Qt::Popup` window flag is the same mechanism
  (**Qt fact** to probe: that a non-`QMenu` popup takes `QTest::keyClick`
  and closes as expected — plan.md M0). The fallback if it misbehaves:
  a plain child frame — the filter also stands down when the focus is a
  field (`typesText`, `MainWindow.cpp:57-61`, used at `:1029`, `:1048`),
  so the palette's `QLineEdit` keeps its keys either way.
- `PaneWidget::showFilter()` (`PaneWidget.cpp:1242-1246`) is how a field
  is handed the keyboard today: `setFocus` + `selectAll`.

## §4 The look

- One application-wide style sheet built from palette tokens
  (`Theme.cpp:131-202`): `QMenu` rules (`:176-179`), `QLineEdit`
  (`:166-168`). A new overlay gets one small block in the same string,
  keyed on an objectName; `Theme::apply` re-installs the sheet on every
  scheme change (`:315-335`). No palette-specific rule exists yet.
- Icons: 37 Lucide SVGs in `resources/resources.qrc`, loaded and
  recoloured through `Icons::icon` (`src/app/Icons.h:8-15`). **No
  `command` icon ships** (list grepped); `make()` always sets one
  (`MainWindow.cpp:219`), so the palette action needs one added or an
  iconless action like the three text copies (`:265-276`). `SPEC-TABS-001`
  added two icons (lock, pin) — the precedent for growing the set.

## §5 Where a new command has to sit to be listed

A command is listable exactly when its `QAction` is reachable from (a)
the menu bar's menus, at any depth, or (b) a pane's context menu —
either through `setMenuActions` (`MainWindow.cpp:497-498`) or as one of
the pane's own two in `fillContextMenu`. A tool-bar-only action, or one
added only to a pane's button row, appears in no palette. Nothing today
is menu-less (the button rows are built from menu actions,
`MainWindow.cpp:502-527`, plus the theme menu that View holds). This is
the registration rule the roadmap asks the plan to state; `@MX:ANCHOR`
marks it (plan.md §O).

## §6 Tests and the baseline

- 17 programs (`CMakeLists.txt:145-146`), one binary per file under
  `build/bin`, the offscreen platform (`:151`), 60 s timeout (`:142`).
- **Baseline, measured 2026-12-05, offscreen** (binaries built 12:37
  from `src` at `fd8de03`; no `src`/`tests` commit after it):
  `test_mainwindow` `Totals: 51 passed, 0 failed, 0 skipped` (49 test
  slots, `tests/mainwindow.cpp:173-233`, + QtTest's `initTestCase` and
  `cleanupTestCase`); `test_commandline` `9 passed` (7 slots,
  `tests/commandline.cpp:23-29`); `test_panewidget` `48 passed`.
  Re-measured at the start of the run: `SPEC-THUMB-001` adds a
  `thumbnails` program (18th) and slots of its own.
- The mainwindow fixture (`Fixture`, `tests/mainwindow.cpp:93-152`)
  builds a window over two temporary folders with `ScriptedDialogs`
  (`tests/helpers.h:90-132`); `pressSequence` (`:50-54`) presses a
  portable key the way the platform spells it. Menu walks, the popup
  pattern and the fill-by-signal pattern are all in place (§1, §3).
- `init()` clears the store before every slot
  (`tests/mainwindow.cpp:245-249`), so a palette test sees a fresh
  settings file unless it writes one.

## §7 Branches and plans that move these lines

- **`SPEC-THUMB-001`** (`WT-thumb-images`, running, unmerged). The
  branch today (`git diff main...WT-thumb-images`) touches
  `FileView.{h,cpp}`, `GridProxyModel.{h,cpp}` (new),
  `PaneWidget.{h,cpp}` (cursor tracked by path
  (`m_lastCursorPath`); the selection-model connections moved to two new
  view signals), `src/ops/Thumbnails.{h,cpp}` (new), `CMakeLists.txt`
  (three new sources, an 18th test program) and the tests — **and, so
  far, nothing in `src/app`**. Its plan adds `a.thumbnails` (checkable,
  no shortcut) and `a.tiles` (`Ctrl+1`) beside `a.folderSizes`
  (`SPEC-THUMB-001/plan.md`, the `MainWindow.cpp` rows), into the View
  menu and the pane button row. Consequence: the palette's own edits to
  `createActions`/`createMenus` sit in the same functions — the run
  waits for THUMB-001 to merge (the stage-A order the roadmap already
  sets), and re-reads the lines first. The palette needs no change for
  its actions: they land in the View menu, and the gathering picks them
  up at the first open.
- **`SPEC-UNDO-001`** (planned in this checkout, `status: planned`):
  `a.undo` / `a.redo` in `Actions`, `QKeySequence::Undo`/`Redo`,
  `NoRole`, `WidgetWithChildrenShortcut`, added to the **top of the Edit
  menu** before `a.cut` with a separator (`SPEC-UNDO-001/spec.md`
  REQ-UNDO-015; its plan's `MainWindow.cpp` rows). The palette reads the
  menus at open, so Undo and Redo appear in the list with their keys
  whether UNDO-001 lands before or after this SPEC — no `depends_on`,
  no palette change.
- `SPEC-DIRCMP-001`, `SPEC-CLIPHIST-001`, `SPEC-FLAT-001` (in plan,
  roadmap "In progress"): briefs put them in `src/tools` and `src/ops`.
  If any adds a File-menu entry, the palette lists it automatically.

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
     (`tests/mainwindow.cpp:603`, `:1427`); the palette does the same
     for Volumes/Favorites/Workspaces at gather time.
- Not verified here (said honestly): nothing about macOS native menu
  bar relocation (`m_quit` carries `QuitRole`, `MainWindow.cpp:488`, so
  on macOS it sits in the app menu; the `QAction` object stays where it
  was added, and the palette lists it from the File menu's children —
  **Qt fact**, confirmed at M0 by the gather count test).
