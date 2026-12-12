# SPEC-SETTINGS-001 — Research

Read on the working tree of `main` at `b5fdc0b` on 2026-12-05. The last
commits that touched `src/`, `tests/` or `CMakeLists.txt` are `315a6f9`
(SPEC-OPS-002's operations window) and the merge that brought it into
`main`, `e900de2` (15:27); nothing after them touches code. The test
binaries of `build/bin` were built at 15:29 from that tree, and the tree
is clean (`git status --porcelain -- src tests CMakeLists.txt` is empty),
so the baselines of §11 were measured on today's `main`. Every line below
was read in the source this session; what rests on Qt documentation or
memory is marked **Qt fact** and is confirmed first at the run (plan.md
§L M0). Three SPECs are running on branches, and the eight planned
SPECs plus a fresh UNDO-001 draft are live in this checkout
(§8) — every cited line is re-read at the start of the run.

Brief (`.moai/plans/roadmap.md` § "SETTINGS-001 — Settings dialog with
search, shortcut editor, terminal choice (M)"): find a setting by typing
part of its name; change any shortcut; pick the terminal app. **Where:**
`src/app/Settings.{h,cpp}` (a dialog over what it stores today), the
shortcuts as they are created in `MainWindow`. **Depends on:** PALETTE-001,
"the first consumer of a list of every action with its shortcut". The
roadmap's "In progress" table carries this SPEC's row already (plan,
2026-12-05, this session).


> **Pinned tree (2026-12-12).** The inventories below were read at
> `b5fdc0b` on 2026-12-05: 13 setting-key groups, 63 window commands,
> 41 with a shortcut. `main` has moved since (TABS-001, COLS-001,
> THUMB-001, UNDO-001 and the SPECs merged on 2026-12-06), and the
> `Actions` struct alone now holds 62 `QAction *` members. The counts
> and the line numbers of the tables are the ones of that tree; M0
> re-reads them on the run's `main`, as `plan.md` §0 says.

## §1 The settings store today

`Settings` is a thin static shell over one `QSettings`
(`Settings::values()`, `src/app/Settings.cpp:47-51`); the tests point it
at a temporary folder with `Settings::storeIn()`
(`Settings.cpp:39-45`, called from `tests/mainwindow.cpp:244`). Every key
that exists today, with its reader and writer:

| Key | Type, default | Read / written at |
|---|---|---|
| `appearance/theme` | Theme::Mode name, "system" | `Settings.cpp:53-62` |
| `appearance/textScale` | double, 1.0 (clamped 0.5–3.0 on use, `MainWindow.cpp:196`, `:692`) | `Settings.cpp:84-92` |
| `appearance/scheme` | QString, "default" | `Settings.cpp:104-112` |
| `files/showHidden` | bool, false | `Settings.cpp:64-72` — **half-wired: the setter `setShowHidden` has no caller** (grepped `src/`; the getter is read once, to seed the folder-tree proxy, `src/panels/PaneWidget.cpp:316`). The View-menu switch toggles the proxy directly (`PaneWidget.cpp:1168-1175`) and nothing is stored. `SPEC-SORT-001` leaves repairing this out of its own scope (its spec, "Out of Scope — persistence and wiring") |
| `files/folderTree` | bool, false | `Settings.cpp:94-102`; read at pane construction (`PaneWidget.cpp:179`), written on the toggle (`PaneWidget.cpp:1196`) |
| `cmdline/history` | QStringList, oldest last, cap 30 | `Settings.cpp:74-82`; written after every run (`MainWindow.cpp:747-754`) |
| `updates/checkOnStart` | bool, true | `Settings.cpp:114-122`; mirrors `m_updaterAtStart` (`MainWindow.cpp:440-445`) |
| `panes/<n>/tabs` | QStringList (folder paths) | `Settings.cpp:124-132`; written at quit (`MainWindow.cpp:1097-1098`) |
| `panes/<n>/tabNames` | QStringList, index for index | `Settings.cpp:139-147`; written at quit (`MainWindow.cpp:1099-1100`) |
| `bookmarks/items` | array of name+path | `Settings.cpp:149-177` |
| `workspaces/items` | array of name + left/right tab lists | `Settings.cpp:184-221` |
| `layout/window`, `layout/divider` | QByteArray geometry / splitter state | `Settings.cpp:223-235`; written at quit (`MainWindow.cpp:1101`) |

That is 13 key groups. **"Show folder sizes" has no stored key**: it is a
per-pane, session-only flag (`PaneWidget::m_folderSizes`,
`PaneWidget.h:272`; `setShowsFolderSizes`,
`PaneWidget.cpp:1233-1240` — the header comment at `PaneWidget.h:104`
that says it remembers is stale). The tile-view edge
`files/thumbnailEdge` is a fourteenth key **on the unmerged
`WT-thumb-images` branch only** (`git diff main...WT-thumb-images -- src/app/Settings.cpp`).

So what a dialog can honestly mirror today is: theme mode, colour
scheme, text size, folder tree, the updater's startup check — all stored
— plus hidden files and folder sizes, which are live per-pane switches
of the View menu. The dialog rows for those two mirror the menu commands
(they act on the active pane); giving them stored keys is not this
SPEC's work (spec.md §F; SORT-001's own out-of-scope note leaves the
half-wired `setShowHidden` unclaimed).

## §2 Every action with a shortcut today

All window commands are made in `createActions()`
(`src/app/MainWindow.cpp:217-542`) and placed in the menus by
`createMenus()` (`:544-634`). The factory `make`
(`MainWindow.cpp:222-235`) sets the icon (`:225`), the shortcuts
(`:226`) and a tooltip `"%1 (%2)"` — text and the **first** key
(`:227-229`). The `Actions` struct holds 45 of them
(`MainWindow.h:25-75`); eight more live outside it: the three text sizes
(`MainWindow.h:144-146`, made `MainWindow.cpp:426-435`), the two updater
items (`:147-148`, made `:438-445`), `m_quit` (`:152`, `:492-496`) and
the theme group's ten actions (`MainWindow.h:139`, `:449-490`). The pane
keeps two actions of its own for its context menu and tool bar — Open
and Terminal, neither with a key (`src/panels/PaneWidget.cpp:277-282`,
wired `:397-398`) — plus per-window copies of the window's actions for
its buttons (`ownAction`, `PaneWidget.cpp:516-533`).

The window holds 63 commands: 47 `QAction *` members in the `Actions`
struct (`MainWindow.h:25-75`; 17 + 11 + 19 as the blocks fall), the
three text sizes, `m_quit`, the two updater items and the theme group's
ten. **41 of them carry at least one key**; 22 have none. The inventory
of the 41 (keys in Qt's portable spelling; macOS variants noted; context
"WWCS" = `Qt::WidgetWithChildrenShortcut`, set for the clipboard trio at
`MainWindow.cpp:265-270`):

| # | Action | Text | Keys | Context | Menu |
|---|---|---|---|---|---|
| 1 | `a.view` | View | F3 | window | File (`:549`) |
| 2 | `a.edit` | Edit | F4 | window | File (`:550`) |
| 3 | `a.newFolder` | New folder | F7 | window | File (`:552`) |
| 4 | `a.newFile` | New file | Ctrl+N | window | File (`:553`) |
| 5 | `a.rename` | Rename | Shift+F6, F2 | window | File (`:554`) |
| 6 | `a.copy` | Copy | F5 | window | File (`:556`) |
| 7 | `a.move` | Move | F6 | window | File (`:557`) |
| 8 | `a.trash` | Delete | F8, Del (+macOS Ctrl+Backspace, Alt+Backspace) | window | File (`:558`) |
| 9 | `a.erase` | Delete for good | Shift+F8, Shift+Del (+macOS Ctrl+Shift+Backspace) | window | File (`:559`) |
| 10 | `a.terminal` | Open terminal here | Ctrl+Alt+T | window | File (`:561`) |
| 11 | `a.search` | Search files | Ctrl+F3 | window | File (`:563`) |
| 12 | `a.multiRename` | Multi-rename | Ctrl+M | window | File (`:564`) |
| 13 | `a.duplicates` | Find duplicate files | Ctrl+Shift+D | window | File (`:565`) |
| 14 | `a.checksum` | Checksums | — none | — | File (`:566`) |
| 15 | `a.compare` | Compare files | Ctrl+Shift+C | window | File (`:567`) |
| 16 | `a.selectGroup` | Select group | Ctrl++, Ctrl+= | window | File (`:569`) |
| 17 | `a.unselectGroup` | Unselect group | Ctrl+- | window | File (`:570`) |
| 18 | `a.properties` | Properties | Alt+Enter (+macOS Ctrl+I) | window | File (`:571`) |
| 19 | `a.closeTab` | Close tab | Ctrl+W | window | File (`:573`) |
| 20 | `a.cut` | Cut | Ctrl+X | WWCS (`:265-270`) | Edit (`:577`) |
| 21 | `a.copyToClipboard` | Copy | Ctrl+C | WWCS | Edit (`:578`) |
| 22 | `a.paste` | Paste | Ctrl+V | WWCS | Edit (`:579`) |
| 23 | `a.copyPathAndName` | Copy path and name | — none, on purpose (`:271-273`) | — | Edit (`:581`) |
| 24 | `a.copyName` | Copy name | — none | — | Edit (`:582`) |
| 25 | `a.copyPath` | Copy path | — none | — | Edit (`:583`) |
| 26 | `a.back` | Back | Alt+Left | window | Go (`:586`) |
| 27 | `a.forward` | Forward | Alt+Right | window | Go (`:587`) |
| 28 | `a.up` | Up | Alt+Up | window | Go (`:588`) |
| 29 | `a.home` | Home | Alt+Home | window | Go (`:589`) |
| 30 | `a.typePath` | Type a path | Ctrl+G | window | Go (`:590`) |
| 31 | `a.hotlist` | Directory hotlist | Ctrl+D | window | Go (`:600`) |
| 32 | `a.refresh` | Refresh | Ctrl+R | window | View (`:603`) |
| 33 | `a.filter` | Filter | Ctrl+F | window | View (`:604`) |
| 34 | `a.selectAll` | Select all | Ctrl+A | window | View (`:605`) |
| 35 | `a.hidden` | Show hidden files | Ctrl+Shift+H on macOS, else Ctrl+H (`:367-374`) | window | View (`:607`) |
| 36 | `a.folderSizes` | Show folder sizes | Ctrl+L | window | View (`:608`) |
| 37 | `a.folderTree` | Folder tree | Ctrl+Shift+T | window | View (`:609`) |
| 38 | `a.newTab` | New tab | Ctrl+T | window | View (`:611`) |
| 39 | `a.nextTab` | Next tab | Ctrl+Alt+Right on macOS, else Ctrl+Tab (`:384-392`) | window | View (`:612`) |
| 40 | `a.previousTab` | Previous tab | Ctrl+Alt+Left on macOS, else Ctrl+Shift+Tab | window | View (`:613`) |
| 41 | `a.swapPanes` | Swap panes | Ctrl+U | window | View (`:614`) |
| 42 | `m_biggerText` | &Bigger text | Ctrl+Alt+= | window | View (`:619`) |
| 43 | `m_smallerText` | &Smaller text | Ctrl+Alt+- | window | View (`:620`) |
| 44 | `m_normalText` | &Normal size | — none | — | View (`:621`) |
| 45 | `m_quit` | Quit | `QKeySequence::Quit`, Ctrl+Q (`:495`) | window | File (`:574`) |

| 46 | `a.commandLine` | Command line | Ctrl+K | window | — no menu (made `:334-338`, never added to one; reached only through its key) |

(The table numbers rows, not commands: rows 14, 23, 24, 25 and 44 are
the five keyless commands met on the way — `a.checksum`, the three text
copies and *Normal size* — listed so the menu picture stays complete.
The 41 keyed commands are rows 1–13, 15–22, 26–43, 45 and 46.)

The 22 keyless commands, for completeness: `a.open`, `a.checksum`, the
three text copies, `m_normalText`, `a.about`, `a.addFavorite`,
`a.saveWorkspace`, `a.operations` (11, all in the struct), the two
updater items, and the theme group's ten. They belong on the palette's
command list but not on the shortcut page.

`Ctrl+,`, `Ctrl+J` and `Ctrl+B` are free (grepped `src/` for all three
spellings and their `Key_` forms: no hit).

The viewer window has one action with a key of its own — Save,
`QKeySequence::Save`, `src/viewer/ViewerWindow.cpp:133-136` — a tool
window, out of this SPEC's reach (spec.md §F), as the palette's are.

## §3 How a shortcut is shown, and what a change would leave stale

- The function-key row builds each button's label once:
  `action->shortcuts().first().toString() + "  " + action->text()`
  (`MainWindow.cpp:651`). Its `follow` slot re-reads only
  `isEnabled()` and `toolTip()` on `QAction::changed`
  (`:656-661`) — **not the label**. A changed key would leave the bottom
  row showing the old key until this SPEC teaches `follow` the label too.
- Tooltips: `make()` derives them from the keys (`:227-229`), and seven
  commands get hand-written tooltips that end with the key in
  parentheses — Copy `(F5)` `:247`, Move `(F6)` `:252`, Cut `(Ctrl+X)`
  `:257`, Copy-to-clipboard `(Ctrl+C)` `:259`, Paste `(Ctrl+V)` `:261`,
  Delete `(F8)` `:299`, Delete for good `(Shift+F8)` `:302`. Every other
  keyed command's tooltip is the factory's `"%1 (%2)"`. **All keyed
  tooltips today end with the key in parentheses**, so one refresh rule
  covers them: replace the key in the trailing parentheses. The three
  text copies have `toolTip == text` (`:277`) and no key — untouched.
- The pane's tool bar buttons are per-pane copies
  (`ownAction`, `PaneWidget.cpp:516-533`): text, tooltip (`:522`),
  checkable and icon are copied **once**, at construction; their
  `triggered` re-triggers the window's action (`:525-531`). A changed key
  would leave the copied tooltip stale unless `ownAction` also follows
  the window action's `changed` (a two-line addition there).
- The menus re-render the key from the action: that is Qt's own work
  (**Qt fact**, §10-1; on macOS the native menu bar is a hand check,
  like the palette's H-5).
- `refreshActions()` (`MainWindow.cpp:824-852`) keeps enabled states and
  the three View checkables' ticks current (`:847-849`); a dialog row
  that drives the same action inherits that for free.
- The pane-switching Tab is **not an action**: it is read in the window's
  event filter (`MainWindow.cpp:1036-1052`), as the README says
  (`README.md:180`). It cannot be listed in a shortcut editor and no
  command can take it.
- The file list consumes its keys directly in `keyPressEvent`
  (`src/panels/FileView.cpp:490-535`: Space, Insert, Enter, Backspace,
  Esc, arrows, PgUp/PgDn, Home/End; letters open the quick search,
  `:466-468` and the forwarding rule `MainWindow.cpp:1058-1083`;
  Ctrl+Alt+Space marks on macOS, `FileView.cpp:458-465`). None of these
  is a `QAction` — they are nobody's to re-assign, and a new command key
  equal to one of them would shadow the list. They are the "fixed keys"
  list of plan.md §G.

## §4 The terminal today

- `Shell::terminalCommand(folder, &program, &arguments)`
  (`src/ops/Shell.cpp:60-109`) is the one decider, and
  `Shell::openTerminal` (`:111-120`) starts what it named. Per platform:
  - **Windows**: Windows Terminal (`wt.exe` found through
    `QStandardPaths::findExecutable`, started with `-d <folder>`)
    when installed, Command Prompt (`cmd.exe /k`) otherwise
    (`Shell.cpp:65-75`). This is the distinction the README states
    (`README.md:124`).
  - **macOS**: always `open -a Terminal <folder>` — **hardcoded**
    (`Shell.cpp:76-79`). There is no choice today.
  - (Linux keeps a candidate list, `Shell.cpp:80-108` — not this
    project's platforms, left as it is.)
- The callers: the pane's context-menu/button Terminal
  (`PaneWidget::openTerminalHere`, `PaneWidget.cpp:1049-1053` →
  `Shell::openTerminal`) and the command line's Launch is unrelated
  (`MainWindow.cpp:771-776`). The window's `a.terminal` also funnels to
  the pane method (`MainWindow.cpp:303-304`).
- A test that names a terminal without starting one exists:
  `tests/shell.cpp` `findsATerminal` (`tests/shell.cpp:49-61`) asks only
  for the command. The same shape carries the choice tests. `tests/shell.cpp`
  has **no** `init()`/settings isolation today — the new slots add
  `Settings::storeIn()` of their own (plan.md §I).
- Detection stock for macOS: `Terminal.app` always (system,
  `/System/Applications/Utilities/Terminal.app`); iTerm2 ships the
  bundle id `com.googlecode.iterm2`. The task names "a bundle id on
  disk" as the detector; the honest cheap form is a small known table of
  (bundle id, name, default path) checked with `QFileInfo` under
  `/Applications` and `/Applications/Utilities` — no plist parsing.
  Reading bundle ids out of `Info.plist` with
  `QSettings(path, QSettings::NativeFormat)` exists (**Qt fact**, §10-6)
  and is the alternative. The exact third-party bundle ids are vendor
  facts the run confirms before shipping the table (plan.md §N H-8).

## §5 Where the settings live in the menus today

- Theme: the View menu holds the Theme submenu (`MainWindow.cpp:615`)
  — three modes then a separator then seven schemes
  (`:449-490`); the same menu hangs under each pane's theme button
  (`m_themeMenu` built at `:128`, handed to the panes at `:203`). The
  group's `triggered` writes `Settings::setThemeMode`/`setScheme` and
  calls `Theme::apply` (`:478-490`).
- Text size: View menu's Bigger/Smaller/Normal (`:619-621`), the Ctrl+Alt
  keys of §2, Ctrl+wheel over the window (`:1025-1035`), all through
  `zoomText` (`:690-695`) → `Settings::setTextScale` + `Theme::applyTextScale`.
- Hidden files, folder sizes, folder tree: three checkable View entries
  (`:607-609`); the first two act on the active pane without being
  stored (§1), the third is stored (`PaneWidget.cpp:1193-1203`).
- Updater: Help menu's checkable *Check for updates at startup*
  (`:628`, made `:440-445`) and *Check for updates…* (`:627`).
- The remembered-at-quit set: tabs, names, layout (`:1088-1103`).

## §6 Search precedents

- `CommandLine`'s completer is `Qt::MatchContains`,
  `Qt::CaseInsensitive` (`src/app/CommandLine.cpp:67-72`) — the app's
  own "matches somewhere in the name, case does not matter".
- The quick search matches plain substrings with `*`/`?` wildcards when
  typed (`src/panels/FileView.cpp:562-571`).
- `SPEC-PALETTE-001` (planned, `2e3bac5`) fixes the matching rule for
  commands: every typed word a case-insensitive substring of the text,
  no fuzzy — following the owner's `SPEC-CLIP-001` decision. The dialog
  search adopts the same rule over row labels and a few extra search
  words per row (plan.md §D), so one notion of "finds what I type"
  holds across palette and dialog.

## §7 Dialog precedents and the tests

- **No `exec()` in anything the tests drive** — the house rule
  (`SPEC-PALETTE-001` plan §C/§D; the `QDialog::exec` of
  `SelectGroupDialog` is script-driven instead, `MainWindow.cpp:701`).
  The settings dialog is therefore shown with `show()` (non-modal,
  plan.md §C), like every widget the suite drives.
- `QTest::keyClick` reaches a plain widget's `keyPressEvent` offscreen —
  proven by the command line tests (`tests/commandline.cpp`
  `escapeAsksForTheFileList`, and the slots at `:23-29`), which drive
  `CommandLine::keyPressEvent` (`CommandLine.cpp:83-99`) directly. A
  custom capture widget (plan.md §E) rests on that same ground; the
  palette's popup probe is the neighbouring precedent for an M0 probe
  when a Qt behaviour is unproven.
- Reading a shortcut back: `compareWaitsForItsKey`
  (`tests/mainwindow.cpp:492-499`) compares
  `actions().compare->shortcuts().first()` against a `QKeySequence`;
  `tabsHaveTheirKeys` (`:410-432`) triggers through
  `keySequence(window, action->shortcut())` (`:418-421`) — the shape the
  "runs from the new key" proof reuses.
- `pressSequence` (`tests/mainwindow.cpp:51-55`) presses a portable
  spelling the way the platform turned it into; `pressIn` (`:72-76`)
  presses on the focused widget.
- The fixture (`Fixture`, `:94-153`) builds a window over two temporary
  folders with `ScriptedDialogs` (`tests/helpers.h:90-132`);
  `initTestCase` points the store at a temp folder (`:241-245`); `init()`
  clears it and applies the light theme before every slot
  (`:247-251`) — **the developer's real settings are never touched**;
  the same two lines go into `tests/shell.cpp`, which has none today.
- Menu walks offscreen: `theThemeOptionsAreInTheMenu`
  (`:584-612`) reads the View menu from `menuBar()->actions()`; the
  fill-on-show pattern is
  `QMetaObject::invokeMethod(menu, "aboutToShow")` (`:655`, `:1427`).
- 17 programs, one binary per file under `build/bin`, offscreen by
  CMake (`CMakeLists.txt:147-155`), 60 s timeout (`:144`).
- Icons: 40 SVGs in `resources/resources.qrc` (counted today); **no
  settings/sliders icon ships** (grepped for settings, sliders, cog,
  keyboard: only `icons/terminal.svg` matches). `make()` always sets an
  icon (`MainWindow.cpp:225`), so the Settings action needs one added —
  the Lucide `settings`, the precedent being TABS-001's two added icons.

## §8 Branches and plans that move these lines

- **`SPEC-THUMB-001`** (`WT-thumb-images`, run complete, unmerged): adds
  `Actions::thumbnails` and `Actions::tiles` (Ctrl+1) to the `Actions`
  struct and the View menu (branch diff on `src/app/MainWindow.h`
  read today), adds `files/thumbnailEdge` to `Settings`
  (branch diff on `src/app/Settings.{h,cpp}`), and rewrites big parts of
  `PaneWidget`/`FileView`. It lands **before** PALETTE-001, which lands
  before this SPEC; the 46th row of §2 becomes 47 (Tiles) — the editor
  reads it from the menus with no change here.
- **`SPEC-PALETTE-001`** (planned, committed `2e3bac5`, **this SPEC's
  `depends_on`**): its `MainWindow::gatherCommands()` walks the menus —
  menu bar recursive, the three fill-on-show submenus by signal, the
  pane's context menu, dedupe on (text, shortcuts joined) — and yields
  `CommandPalette::Command { QAction *action; QString text; QString keys; }`
  with the mnemonic `&` stripped (its plan §B). The shortcut page
  consumes exactly this list, filtered to rows with keys; the settings
  dialog's search reuses its matching rule's shape. M0 re-reads the
  merged API before M1 builds on it.
- **`SPEC-CLIPHIST-001`** (planned, `2f03902`): `Ctrl+Shift+V` and its
  own window's switches; its spec §G puts "a settings dialog page for
  the history" out of its scope as "SETTINGS-001 territory" — this SPEC
  does **not** take the history's switches in (spec.md §F; the same
  courtesy in return: its switches stay in its window).
- **`SPEC-SORT-001`** (planned, `6e03442`): two checkable View entries
  with two stored keys of its own, acting on the active pane; its §G
  leaves the hidden-files wiring repair unclaimed. Its entries join the
  dialog's mirrors only if it wants a row (§9's registration rule).
- **`SPEC-PANELS-001`** (planned, `fdff40e`): stores its layout keys
  (`layout/…` neighbours); no dialog row is planned for them here.
- **`SPEC-UNDO-001`** (a fresh draft folder in this checkout, not yet
  committed): `QKeySequence::Undo` /
  `Redo` — two more commands the editor lists the day they land, no
  change here.
- **`SPEC-TABS-001`** (`WT-tab-menus`, running) and **`SPEC-COLS-001`**
  (`WT-cols-columns`, running): `src/panels` work; TABS's reopen command
  (`Ctrl+Shift+W`) would join the editor through the menus; neither
  touches `Settings` in a way this SPEC reads.

## §9 How a later SPEC registers with this one

- A new **command** (the palette's rule, unchanged): reachable from a
  menu → listed on the shortcut page automatically; with a key → it
  needs an **id** so its override can be stored — the id is one
  parameter of the `make()` call that creates it (plan.md §E). One line
  at the command's birth, nothing edited in the dialog.
- A new **setting row**: one entry in the dialog's row table
  (label, search words, page, the getter it mirrors and the setter it
  writes — plan.md §B). The brief allows exactly this: "state plainly
  that each later SPEC adds one row."

## §10 Qt facts the run confirms at M0 before any edit

1. Changing an action's shortcuts at runtime (`QAction::setShortcuts`)
   updates the menus' displayed key and re-arms the shortcut machinery —
   on Windows/Linux in the Qt-rendered menus; on macOS the native menu
   bar's key equivalent follows (**Qt fact**; the native bar itself is
   checked once by hand, recorded in `progress.md` §E.3, as the palette
   did). The tests read the action, so they hold either way.
2. A `WidgetWithChildrenShortcut` action whose sequence is replaced:
   the new key triggers in the file lists (the actions stay added to
   them, `MainWindow.cpp:265-270`), the old key stops, and a text field
   keeps the key for itself. The proof test drives exactly this
   (AC-006).
3. `QKeySequence` round-trips through its portable string
   (`toString()` / `QKeySequence(QString)`) for the store; default is
   `PortableText` (the key row's output proves it by construction).
4. Two actions holding the same key make the activation ambiguous
   (**Qt fact**; Qt warns and the behaviour is not relied on) — which is
   why the editor refuses conflicts itself (REQ-SETTINGS-007) and never
   lets Qt arbitrate.
5. `QAction::PreferencesRole` moves a menu item into the application
   menu on macOS, and `QKeySequence::Preferences` is the standard
   settings key there (**Qt fact**, confirmed for the action's role and
   key; if the role misbehaves the item stays in File, which the tests
   read — the placement test reads the action, not its platform home).
6. `QSettings(path, QSettings::NativeFormat)` can read a macOS
   `Info.plist` — only the alternative terminal-detection needs it
   (§4); the recommended known-table needs nothing but `QFileInfo`.
7. `QAction::changed` fires on `setShortcuts` (**Qt fact**; the key row
   already leans on it for enabled/tooltip, `MainWindow.cpp:660` — the
   extended label refresh rides the same signal).

Not verified here (said honestly): nothing about how the macOS system
reacts to a third-party app grabbing Cmd+, (the standard says it is the
app's own Settings key; the hand check of §E.3 covers it); the exact
bundle ids of third-party terminals (§4, §8); how Qt renders
`Ctrl++,`/`Ctrl+-` in the editor's rows (the rows show
`shortcuts().first().toString()`, whatever that yields per platform —
the tests compare against the same expression, so the spelling is never
pinned by this SPEC).

## §11 Tests and the baseline

Baselines measured 2026-12-05, offscreen, the `build/bin` binaries built
at 15:29 from `main`'s `src` at `e900de2` (the tree is clean for
`src`/`tests`):

| Program | Totals | Slots |
|---|---|---|
| `test_mainwindow` | **52 passed, 0 failed, 0 skipped** | 50 test slots + QtTest's `initTestCase`/`cleanupTestCase` |
| `test_shell` | **5 passed, 0 failed, 0 skipped** | 3 slots (`tests/shell.cpp:14-17`) |
| `test_commandline` | 9 passed | 7 slots |
| `test_dialogs` | 10 passed | (untouched by this SPEC) |

The suite is 17 programs (`CMakeLists.txt:147-149`). SPEC-THUMB-001 adds
an 18th (`thumbnails`) and slots of its own when it merges; PALETTE-001
adds 9 to `test_mainwindow`. The run re-measures everything at M0; the
claims of plan.md §K are the **deltas** (+9 mainwindow, +2 shell), not
the absolutes.
