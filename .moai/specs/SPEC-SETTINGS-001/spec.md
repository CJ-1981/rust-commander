---
id: SPEC-SETTINGS-001
title: "Settings dialog with search, shortcut editor and terminal choice"
version: "0.1.0"
status: planned
created: 2026-12-05
updated: 2026-12-05
author: MoAI (orchestrator)
priority: P2
phase: "v0.3.1 target"
module: "src/app/SettingsDialog, src/app/MainWindow, src/app/Settings, src/ops/Shell"
lifecycle: spec-anchored
tier: M
tags: "settings, dialog, search, shortcuts, shortcut editor, terminal, keybindings"
depends_on: [SPEC-PALETTE-001, SPEC-THUMB-001]
---

# SPEC-SETTINGS-001 — Settings dialog with search, shortcut editor and terminal choice

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase), from the roadmap brief and this session's research; the interview could not be run in this session, so the brief's open questions carry recommended defaults marked in `plan.md` |

## §A Overview

The app remembers a dozen things between starts and offers them in four
different places: the theme and the text size hang off the View menu's
submenu, the hidden-files and folder-tree switches are checkable entries
of the same menu, the updater's startup check sits in Help, and nothing
at all says where they live. To find one, a new user walks menus; to
change a key, there is no way at all — the 41 shortcuts are fixed in
code; and the terminal that *Open terminal here* starts is hardcoded to
macOS's Terminal, though the README promises Windows a choice. The
roadmap's customization stage orders this after the command palette,
whose gathered list of every action with its key is exactly the list a
shortcut editor needs.

This SPEC adds one door to all of it: **a settings dialog**, opened from
the File menu (the application menu on macOS) and with `Ctrl+,`. A
search field on top narrows the rows to what matches — a row on another
page opens that page. The pages hold the settings that exist today and
are spread over menus: the theme's mode and scheme, the size of the
text, the hidden-files, folder-sizes and folder-tree switches, and the
updater's startup check — every row acting through the same code the
menu command runs, so menus and dialog never disagree. A **terminal
page** offers the choice the README already speaks of: on macOS the
installed terminals of a known list (Terminal always; iTerm2 and the
table's others when their bundle sits on disk), on Windows Windows
Terminal when it is there and Command Prompt otherwise; the choice is
remembered and `Shell` starts it. And a **shortcut page** lists every
command that carries a key — gathered from the menus themselves, the
palette's list — with the key beside each name. Picking a command and
pressing a combination gives that key to the command's action, so the
menus, the tool tips and the function-key row all show the new key at
once and the command runs from it; a key another command already holds
is refused, with that command's name; the keys nobody may re-assign —
Tab, the file list's own keys, the system's on macOS — are refused as
new keys; one default comes back, and so do all of them; and every
change is remembered between starts.

### Problem statement

As the user, I want one place where the app's settings can be found by
typing part of their names, where every command's key can be changed to
what suits my hands, and where the terminal that opens beside my folders
is the one I actually use, so that the app fits me instead of me
memorizing it.

### Goals

- One menu entry and one key open the dialog over the window; the
  panes do not move; what a row changes takes effect at once, the same
  way the menu command it mirrors does it.
- Typing finds a setting by part of its name or by a word people use
  for it; the matches come from every page, and a match opens its page.
- Every command's key is on one page; changing one changes it
  everywhere the key is shown, because the action itself is changed;
  nothing else about the command changes.
- Conflicts and fixed keys are refused, with a reason that names a
  command; defaults come back with one click each way.
- The terminal choice is honest about what is installed and falls back
  cleanly when a chosen one is gone.
- A store without any change behaves exactly as today: no key moves,
  no default changes.

## §B Background

- The settings are `QSettings` through the static `Settings`
  (`src/app/Settings.cpp:47-51`); the store holds 13 key groups today,
  inventoried with readers and writers in `research.md` §1. Six are
  user-facing choices (`appearance/theme`, `appearance/textScale`,
  `appearance/scheme`, `files/folderTree`, `updates/checkOnStart`, and
  the never-written `files/showHidden`); the rest are session state
  (tabs, names, bookmarks, workspaces, layout, history). "Show folder
  sizes" has no key at all — a per-pane flag
  (`src/panels/PaneWidget.cpp:1233-1240`).
- The menu commands the dialog mirrors: the theme group writes
  `Settings::setThemeMode`/`setScheme` and calls `Theme::apply`
  (`src/app/MainWindow.cpp:478-490`); the text sizes go through
  `zoomText` (`:690-695`); the folder-tree switch persists through
  `PaneWidget::setShowsFolderTree` (`PaneWidget.cpp:1193-1203`); the
  updater's toggle writes `setUpdatesAtStart`
  (`MainWindow.cpp:440-445`). The hidden-files and folder-sizes
  switches act on the active pane without being stored
  (`:847-849` reads their ticks; `PaneWidget.cpp:1168-1186` toggles) —
  the dialog mirrors them the same way, per the View-menu convention
  `SPEC-SORT-001` records.
- 41 commands carry at least one key today; the full inventory —
  action, text, keys, shortcut context, menu — is `research.md` §2,
  read at `main` `b5fdc0b`. All are made in `createActions()`
  (`MainWindow.cpp:217-542`) through the `make` factory (`:222-235`),
  whose tooltip carries the first key (`:227-229`).
- What shows a key: the function-key row's labels
  (`shortcuts().first().toString() + "  " + text()`,
  `MainWindow.cpp:651`), the tooltips (`:227-229` and seven
  hand-written ones ending in the key, `:247`–`:302`), the pane tool
  bar's copied tooltips (`src/panels/PaneWidget.cpp:522`), and the
  menus, which re-render from the action (**Qt fact**,
  `research.md` §10-1). A change that lands on the action reaches the
  menus by itself; the key row's `follow` slot and `ownAction`'s copy
  need small extensions to keep up (`research.md` §3).
- `SPEC-PALETTE-001` (`depends_on`, planned in this checkout) gathers
  the window's commands by walking the menus — menu bar recursive, the
  three fill-on-show submenus by signal, the pane's context menu,
  deduped — into `Command { action, text, keys }` with the mnemonic
  ampersand stripped (its plan §B). The shortcut page is its second
  consumer: the same list, filtered to commands that have keys.
- The terminal: `Shell::terminalCommand` decides per platform —
  Windows Terminal when `wt.exe` is found, else Command Prompt
  (`src/ops/Shell.cpp:65-75`); on macOS always `open -a Terminal`
  (`:76-79`), hardcoded. The callers are the pane's Terminal button,
  context-menu entry and the window's `a.terminal`
  (`PaneWidget::openTerminalHere`, `PaneWidget.cpp:1049-1053`). The
  README already states the Windows behaviour as a feature
  (`README.md:124`).
- The keys nobody may re-assign, from the README's own words
  (`README.md:131`, `:133-159`, `:180`): Tab and Shift+Tab switch panes
  and are not actions (`MainWindow.cpp:1036-1052`); the file list
  consumes Space, Insert, Enter, Backspace, Esc, the arrows, PgUp/PgDn,
  Home/End and the letters of the quick search directly
  (`src/panels/FileView.cpp:458-535`); on macOS the system keeps
  `Ctrl+H` (hides the app — the README's own reason hidden files moved
  to `Ctrl+Shift+H`), `Ctrl+Tab` and `Ctrl+Space`. The clipboard keys'
  place in a text field is kept by the trio's
  `WidgetWithChildrenShortcut` context, which the code comment pins
  (`MainWindow.cpp:253-255`, `@MX:NOTE`).
- Dialogs in this codebase answer questions from a script in tests
  (`tests/helpers.h:90-132`); a settings dialog has no questions, and
  the house rule that nothing under test calls `exec()` holds: it is
  shown with `show()` (plan.md §C). `Ctrl+,` is free, as are the keys
  the tests need (`research.md` §2).
- `files/thumbnailEdge` (`SPEC-THUMB-001`, unmerged) and `SORT-001`'s
  two stored keys are neighbours in the store; their switches stay in
  their own places (spec.md §F).

## §C Requirements (GEARS)

Delta markers: `[CREATE]` `src/app/SettingsDialog.{h,cpp}`,
`resources/icons/settings.svg`; `[MODIFY]` `src/app/MainWindow.{h,cpp}`,
`src/app/Settings.{h,cpp}`, `src/ops/Shell.{h,cpp}`,
`src/panels/PaneWidget.cpp`, `resources/resources.qrc`,
`CMakeLists.txt`, `tests/mainwindow.cpp`, `tests/shell.cpp`. No new test
program, no new dependency; the Qt floor stays 6.5
(`CMakeLists.txt:17`).

Acceptance summary (Given-When-Then in `acceptance.md` §D — ten
criteria over eleven tests; none run yet):

| AC | REQ | test program · tests | status |
|---|---|---|---|
| AC-001 | 001 | mainwindow · settingsOpenFromMenuAndKeyAndLeaveThePanesAlone | planned |
| AC-002 | 002 | mainwindow · typingFindsARowOnAnotherPageAndSaysWhenNothingMatches | planned |
| AC-003 | 003 | mainwindow · aDialogRowDoesWhatTheMenuCommandDoes | planned |
| AC-004 | 004 | shell · theKnownTerminalsAreOfferedAndTheChoiceIsStored, theStoredChoiceIsUsedAndAnAbsentOneFallsBack | planned |
| AC-005 | 005 | mainwindow · theShortcutPageListsEveryMenuCommandWithoutAHandList | planned |
| AC-006 | 006 | mainwindow · aChangedKeyRunsTheCommandFromTheNewKeyAndShowsEverywhere | planned |
| AC-007 | 007 | mainwindow · aKeyAnotherCommandCarriesIsRefusedAndNamed | planned |
| AC-008 | 008 | mainwindow · theFixedKeysAreRefusedAndTheClipboardTrioKeepsItsContext | planned |
| AC-009 | 009 | mainwindow · oneDefaultComesBackAndResetAllBringsEveryOneBack | planned |
| AC-010 | 010 | mainwindow · aChangedKeySurvivesARestartAndAnOldStoreChangesNothing | planned |

- **REQ-SETTINGS-001** — When the user chooses *Settings…* in the File
  menu — moved into the application menu on macOS by its menu role — or
  presses the dialog's shortcut, the window shall open the settings
  dialog over itself, holding a search field and the settings pages,
  without moving, resizing or restacking the panes and without changing
  any setting; while the dialog is open the window shall keep working;
  a second request shall raise the dialog that is open instead of
  opening another; and when the dialog closes, by its close button, by
  Esc, or by the window, the keyboard shall go back where it was.
- **REQ-SETTINGS-002** — While text is typed into the dialog's search
  field, the dialog shall narrow the rows of every page to those whose
  name or search words carry every word typed, each word as a substring
  and regardless of case; when a matching row stands on a page that is
  not shown, the dialog shall open that page; when nothing matches, the
  dialog shall say so and hide the rows that do not; and when the field
  is emptied, the whole dialog shall come back. (The matching rule is
  the plain one the palette fixed; `plan.md` §D records it for the
  owner with the alternative.)
- **REQ-SETTINGS-003** — The dialog shall hold the settings that exist
  today and are spread over the menus — the theme's mode and colour
  scheme, the size of the text, the hidden-files switch, the
  folder-sizes switch, the folder-tree switch, and whether the updater
  checks at startup — each row showing the setting's value at the
  moment the dialog opened; and when a row is changed, the dialog shall
  apply it at once through the same code the menu command runs, so the
  effect and the remembering are the command's own, and the hidden-files
  and folder-sizes rows shall act on the pane that was used last, as
  every View-menu switch does.
- **REQ-SETTINGS-004** — The dialog shall offer the choice of the
  terminal app: on macOS, Terminal always and, beside it, every
  terminal of the app's known list whose bundle sits on disk, with the
  installed ones first; on Windows, Windows Terminal when it is
  installed and Command Prompt always. The choice shall be remembered;
  and while one is stored, `Shell` shall start that terminal for the
  folder shown, falling back to the platform's default — Terminal, or
  Command Prompt — when the stored one is no longer on disk.
- **REQ-SETTINGS-005** — While the shortcut page is shown, the dialog
  shall list every command that a menu of the window reaches and that
  carries a shortcut, gathered by walking the menus themselves with no
  list kept by hand — the palette's gather — each row carrying the
  command's name without its mnemonic ampersand and its key or keys
  written the way the function-key row writes them, in the menus' own
  order; the commands of the palette that have no key shall not be
  listed, and neither shall a command that carries a key but is in no
  menu — its key stays protected by REQ-SETTINGS-007.

- **REQ-SETTINGS-006** — When the user picks a command on the shortcut
  page and presses a key combination, the dialog shall give that
  combination to the command's action as its shortcut; the change shall
  stand at once in the menus, in the tool tips and in the function-key
  row; the command shall run from the new key and no longer from the
  old one; and nothing else about the command — its text, its icon, its
  enabled state, what it does — shall change. (The captured combination
  replaces the command's whole key list; `plan.md` §E records it for
  the owner with the alternative.)
- **REQ-SETTINGS-007** — When the combination pressed for one command
  is already carried by another command of the window, in a menu or
  not, the dialog shall refuse it, shall say which command holds it,
  and shall leave both commands as they were. Every shortcut of the
  window counts, whoever made it, and every key of a command that has
  several; two commands of this window shall not share a key whatever
  their shortcut contexts, because the file list lies inside each.

- **REQ-SETTINGS-008** — The dialog shall refuse, as a new key for any
  command, the keys that are not the window's to give: Tab and
  Shift+Tab, the keys the file list itself consumes, the keys the
  system keeps (on macOS those the README names, on Windows `Alt+F4`
  and `F10`), and a keyless combination — a letter or digit
  without a modifier — that the quick search would swallow; the fixed
  list is the one `plan.md` §G fixes from the README. The Cut, Copy and
  Paste commands shall keep their file-list-only shortcut context
  whatever key they carry, so those keys stay a text field's own.
- **REQ-SETTINGS-009** — When the user asks one command to put its
  default back, the dialog shall give that command back every key it is
  born with on this platform — the keys the code gives it, kept aside
  before any remembered key is applied, never the key the action holds
  at that moment; and Reset all shall do the same for every
  command at once, leaving the store without overrides.
- **REQ-SETTINGS-010** — The dialog shall remember every changed key
  between starts, stored per command and applied to the actions when
  the window is built, after each command's own keys have been kept
  aside as its defaults; and where the store holds no changed key for a
  command — a store from before this SPEC, or after Reset all — that
  command shall carry exactly the keys the code gives it, so an old
  store changes nothing.

## §D Constraints

- Qt 6.5+, C++20, no new library; one icon joins the 40 shipped
  (`resources/resources.qrc`).
- One dialog widget, owned by the window, reading the menus and the
  settings and writing through the existing setters and actions; it
  does not modify `FileView`, `FileModel`, the operations or the tools.
- The gather is still the only command registry: the shortcut page
  lists what the menus hold, and a command a later SPEC adds is listed
  the first time the page is built; its **storage id** is one parameter
  of the `make()` call that creates it (plan.md §E) — a later SPEC adds
  one line at the command's birth, and never edits this dialog. A new
  **setting row** is one entry in the dialog's row table (plan.md §B).
- Nothing calls `exec()` in the dialog's own code path: it is shown and
  closed, the way the tests drive it offscreen.
- Tests stay in the existing `tests/mainwindow.cpp` and
  `tests/shell.cpp` and run offscreen; both keep the developer's real
  settings untouched (`Settings::storeIn` of a temporary folder in
  `initTestCase` — `tests/shell.cpp` gains the isolation it does not
  have today).
- The run starts from a `main` that carries `SPEC-PALETTE-001` and
  `SPEC-THUMB-001` (`depends_on`; plan.md §0).

## §E Non-Functional Requirements

- Opening the dialog reads the settings and walks the menus once; no
  polling, no timer, no caching that can go stale; the shortcut page's
  rows are rebuilt when it is opened, not watched.
- A changed key is applied through `QAction::setShortcuts` only —
  never by intercepting keys — so every consumer of the action sees one
  truth; the conflict check is the editor's own, never Qt's ambiguity.
- The look comes from the theme's own tokens: one small block in the
  style sheet (`src/app/Theme.cpp:131-202`), so every scheme and the
  text size apply to it as to the rest.
- The dialog scrolls where its pages are longer than the dialog; it
  never grows past the window.

## §F Out of Scope (What NOT to build)

### Out of Scope — switches that live in their own places

- The clipboard history's switches (pause, exclusions): they stay in
  `SPEC-CLIPHIST-001`'s own window, whose spec puts a settings page out
  of its scope as SETTINGS-001 territory; the courtesy is returned.
- `SPEC-THUMB-001`'s thumbnails and tiles switch, its per-pane tile
  edge (`files/thumbnailEdge`), and `SPEC-SORT-001`'s two View-menu
  sort switches: per-pane, per-session switches keep their menus; if
  their SPECs later want rows here, each adds one row (§D).
- Per-pane state the app does not store at all — which tab is active,
  the filter text, the divider beyond what `layout/divider` already
  holds — is not given new keys here.

### Out of Scope — keys that are not actions

- Editing the file list's own keys (Space, Insert, Enter, Backspace,
  Esc, arrows, PgUp/PgDn, Home/End, the quick-search letters): they are
  `keyPressEvent` handling, not commands (`research.md` §3); they are
  not listed and cannot be taken.
- Editing the pane-switching Tab: an event filter, not an action
  (`MainWindow.cpp:1036-1052`).
- Giving one command several keys beyond what Reset restores, or
  chords, or per-pane shortcut schemes.

### Out of Scope — commands outside the main window

- The viewer's and editor's own keys (`Ctrl+S`, `src/viewer/ViewerWindow.cpp:133-136`),
  the tools' windows, the operations window: the page lists the main
  window's commands, as the palette walks the main window's menus.

### Out of Scope — settings this dialog does not hold

- Stored keys for hidden files and folder sizes (repairing the
  half-wired `Settings::setShowHidden`, giving folder sizes a key):
  `SPEC-SORT-001` leaves those repairs unclaimed and so does this SPEC;
  the rows mirror the live switches.
- A page for the command line's history (clearing it, its cap), for
  favorites, workspaces, tabs or the window layout: session data, not
  settings; the gap table's "export settings in one file" stays a gap.
- Tool-bar and context-menu customization (`BARS-001`), a custom theme
  editor, fonts beyond the text scale.

### Out of Scope — behaviour beyond the brief

- Profiles, per-folder settings, importing and exporting the store.
- Syncing settings between machines; a settings window per pane.
- Undo for setting changes (Reset is the way back).

## §G References

- Brief: `.moai/plans/roadmap.md` § "SETTINGS-001"; stage E's order
  (palette first, this SPEC second, tool bars third).
- `research.md` (this folder) — the settings inventory, the 41-key
  action inventory, the stale-surface map, the terminal decider, the
  branch map, the Qt facts to confirm at M0.
- `plan.md`, `acceptance.md`, `spec-compact.md` (this folder).
- `SPEC-PALETTE-001` — the gather this SPEC consumes (`depends_on`);
  `SPEC-THUMB-001` — the pane rewrite and the two View actions it adds
  before this run starts (`depends_on`).
- `SPEC-CLIPHIST-001`, `SPEC-SORT-001` — the switches that stay in
  their own places; `README.md` — the keyboard reference the fixed-key
  list is read from, and the terminal behaviour on Windows.
