---
id: SPEC-PALETTE-001
title: "Command palette"
version: "0.1.0"
status: planned
created: 2026-12-05
updated: 2026-12-12
author: MoAI (orchestrator)
priority: P2
phase: "v0.3.1 target"
module: "src/app/CommandPalette, src/app/MainWindow"
lifecycle: spec-anchored
tier: M
tags: "command palette, actions, shortcuts, filter, menu bar, context menu, keyboard"
---

# SPEC-PALETTE-001 — Command palette

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase), from the roadmap brief and this session's research; the interview could not be run in this session, so the brief's open questions carry recommended defaults marked in `plan.md` |
| 2026-12-12 | MoAI (orchestrator) | Revision after plan audit 1 (PASS, 0.95): the two minor findings applied (the `Actions` count, one whole-function range for `createActions()`), and every citation re-pinned on `main` at `1f887e8` — SPEC-COLS-001, SPEC-TABS-001 and SPEC-OPS-001/002 merged since the first read at `3daebc6`, and re-pinned again on 2026-12-12 on `main` at `333f556`, after THUMB-001, UNDO-001 and seven more SPECs merged; `depends_on` dropped because THUMB-001 is merged |

## §A Overview

The window has some eighty commands and only two ways to reach one:
remember its key, or walk the menus. A new user can neither find what
there is nor run a command whose name they half remember; an old hand
still has to leave the file list for the menu bar for everything the
function-key row does not hold. Every manager of this family that grew
a keyboard-first audience has a command palette; Ferry has one, and the
roadmap lists it as the first item of the customization stage.

This SPEC adds one: **a shortcut opens a small field over the window,
with the list of every command the window has** — every command of the
menu bar, of its submenus, and of the file list's context menu. Typing
part of a command's name narrows the list; each row shows the command's
key the way the function-key row shows it; Up and Down pick, Return
runs the chosen command and closes, Esc closes and gives the keyboard
back to the file list. Commands that cannot run right now are shown
greyed and are not run. Commands run from the palette stand first among
equal matches the next time it opens. The list is **gathered from the
menus themselves** at the moment the palette opens: no second list of
commands is maintained by hand, so a command a later SPEC adds to a
menu is in the palette the first time it is opened.

### Problem statement

As the user, I want one key to open a list of everything the window can
do, to find a command by typing part of its name, and to run it with
Return without taking my hands off the keyboard, so that the commands I
do not use often enough to remember are still one keystroke away.

### Goals

- One key opens the palette over the window; nothing about the panes
  moves while it is open; Esc or a run closes it and the file list of
  the active pane has the keyboard back.
- The list is the window's own commands, read out of its menus: menu
  bar and context menu, nothing maintained twice.
- Plain, predictable narrowing: what you type must appear in the
  command's name; the keys stand beside each row.
- A disabled command is visible but inert; a Return can never run
  something that would not run from the menu.
- While the palette is closed it takes no key from anyone: no keystroke
  of the file list or of a field reaches it.

## §B Background

- The commands are `QAction`s made in `createActions()`
  (the whole function, `src/app/MainWindow.cpp:361-768`) and placed in
  six menus by `createMenus()` (`MainWindow.cpp:770-888`: File, Edit,
  Go, View, Window, Help). The `Actions` struct holds 62 of them by
  pointer (`MainWindow.h:27-94`; 62 `QAction *` members counted at
  lines 28-93 on `main` at `333f556`); more live outside it: the three
  text sizes (`MainWindow.h:177-179`), quit (`:185`), the two updater
  items (`:180-181`) and the theme group's ten actions (`:172`). A
  hand-kept list would have to name all of these and would fall behind
  with every SPEC — the roadmap's brief points at `createMenus()`'s
  list as the source, and that is what the palette walks.
- Three submenus are filled only when shown: Volumes, Favorites and
  Workspaces, each with an `aboutToShow` connection that clears and
  refills (`MainWindow.cpp:1260-1270`, `:1272-1293`, `:1309-1340`). An empty
  favorites or workspaces list shows a disabled "(nothing yet)" filler
  (`:1278-1281`, `:1322-1325`), which is not a command. The tests fill
  these menus without showing them by invoking the signal
  (`QMetaObject::invokeMethod(menu, "aboutToShow")`,
  `tests/mainwindow.cpp:743`, `:1973`).
- The pane's context menu is the window's actions plus the pane's own
  Open and Terminal, assembled fresh on every show by the public
  `fillContextMenu` (`src/panels/PaneWidget.cpp:691-699`) from the list
  `MainWindow` hands each pane (`MainWindow.cpp:730-737`). Every
  context-menu command is therefore a command the palette can run on
  the active pane.
- `refreshActions()` (`MainWindow.cpp:1087-1139`) keeps every action's
  enabled state current from the active pane; `isEnabled()` is live
  data at the moment the palette opens and at the moment Return is
  pressed.
- The app shows a shortcut in exactly one way: the function-key row and
  the tooltips render `shortcuts().first().toString()`
  (`MainWindow.cpp:905`, `:371-373`) — plain text ("Ctrl+Shift+P"),
  never the platform glyphs. The palette rows use the same expression.
- The nearest precedents: the command line (`src/app/CommandLine.cpp`)
  — a field that takes Esc and hands the keyboard back to the file list
  (`:85-89`, `MainWindow.cpp:933-934`), matches with
  contains-and-case-insensitive (`:70-71`); the quick search — an
  overlay built over the list, matching plain substrings
  (`src/panels/FileView.cpp:1563-1572`, `:1574-1593`); the hotlist test —
  a popup menu opened and closed offscreen
  (`tests/mainwindow.cpp:1099-1122`), with `MainWindow`'s key
  forwarding standing down while a popup is active
  (`MainWindow.cpp:1463`, `:1483`).
- Shortcuts in use are inventoried in `research.md` §1; **Ctrl+P and
  Ctrl+Shift+P are free** (re-checked on `main` at `333f556` — the
  nearest neighbours are TABS-001's `Ctrl+Shift+W` reopen and
  THUMB-001's `Ctrl+1` / `Ctrl+Shift+1`). `SPEC-UNDO-001` (merged) took
  Ctrl+Z / Ctrl+Shift+Z for Undo / Redo and put both at the top of the
  Edit menu (`MainWindow.cpp:810-811`; REQ-UNDO-015): the palette reads
  the menus at open, so Undo and Redo are in the list with their keys,
  with no change here.
- `SPEC-THUMB-001` is merged: its two View-menu actions
  (`a.thumbnails` `Ctrl+Shift+1`, `a.tiles` `Ctrl+1`,
  `MainWindow.cpp:862-863`) sit before the tab block, in a different
  region from the palette's entry after the text sizes (`:875`). The
  same read-out-of-the-menus rule carries them, and every command the
  other merged SPECs added (Undo, Redo, the five archive commands, Flat
  view, Big files, Quick preview, Spotlight and Recents on macOS), with
  no palette change. Nothing is waited for any more; this SPEC has no
  `depends_on` (`research.md` §7).
- The citations of these documents are `main`'s at `333f556` (2026-12-12)
  and are re-read at the start of the run.

## §C Requirements (GEARS)

Delta markers: `[CREATE]` `src/app/CommandPalette.{h,cpp}`,
`resources/icons/command.svg`; `[MODIFY]` `src/app/MainWindow.{h,cpp}`,
`src/app/Theme.cpp`, `resources/resources.qrc`, `CMakeLists.txt`,
`tests/mainwindow.cpp`. No new test program, no new dependency; the Qt
floor stays 6.5 (`CMakeLists.txt:17`).

Acceptance summary (Given-When-Then in `acceptance.md` §D — eight
criteria over nine tests; none run yet):

| AC | REQ | test program · test | status |
|---|---|---|---|
| AC-001 | 001 | mainwindow · thePaletteOpensOverTheWindowWithItsKey | planned |
| AC-002 | 002 | mainwindow · thePaletteListsEveryCommandWithoutAHandList | planned |
| AC-003 | 003 | mainwindow · typingShowsTheCommandsThatCarryEveryWord | planned |
| AC-004 | 004 | mainwindow · theRowsShowTheShortcutAsTheKeyRowDoes | planned |
| AC-005 | 005 | mainwindow · upDownAndEscapeMoveAndClose, returnRunsTheChosenCommandAndClosesThePalette | planned |
| AC-006 | 006 | mainwindow · returnOnNothingAndOnADisabledRowDoesNothing | planned |
| AC-007 | 007 | mainwindow · commandsRunFromThePaletteComeFirstNextTime | planned |
| AC-008 | 008 | mainwindow · theClosedPaletteTakesNoKeystrokeAndFocusComesBack | planned |

- **REQ-PALETTE-001** — When the user presses the palette's shortcut or
  chooses the palette's menu entry, the window shall show the palette
  over itself — a field holding the keyboard, and the list of commands
  under it — without moving, resizing or restacking the panes; the list
  shall be gathered afresh at every opening; and when the palette
  closes, by Esc or by a run, the keyboard shall go back to the file
  list of the active pane, as the command line's Escape hands it back.
- **REQ-PALETTE-002** — While the palette is opened, the window shall
  fill it with every command it has, gathered by walking the menus
  themselves — every command of the menu bar's menus and of their
  submenus, at any depth, and every command of the active pane's
  context menu — with no list of commands kept anywhere by hand;
  separators and submenu titles shall not be listed; a command already
  gathered from the menu bar (the same text and the same shortcuts)
  shall not be listed twice for also being in the context menu, while
  two commands that share a text but not their shortcuts shall both be
  listed; and the entries of a submenu that is filled only when shown
  (Volumes, Favorites, Workspaces) shall be gathered the way the menu
  itself fills them, taking only the entries that are enabled, so no
  "(nothing yet)" filler is listed.
- **REQ-PALETTE-003** — While text is typed into the palette's field,
  the palette shall narrow the list to the commands whose text carries
  every word typed, each word as a substring and regardless of case;
  when no command carries every word, the palette shall show an empty
  list; and when the field is emptied, the whole list shall come back.
  (The matching rule is the plain one the app already uses elsewhere;
  `plan.md` §D records it for the owner with the alternative.)
- **REQ-PALETTE-004** — The palette shall show on every row the
  command's first shortcut, written the way the function-key row and
  the tool tips write it (`shortcuts().first().toString()`,
  `MainWindow.cpp:905`), and a command with no shortcut shall show a
  row without a key; two commands that share a text shall be told apart
  by the keys on their rows.
- **REQ-PALETTE-005** — While the palette is open, the field shall keep
  every key that edits the typed text; Up and Down shall move the
  choice through the rows shown, starting on the first; Return shall
  run the chosen command and close the palette; Esc shall close the
  palette and run nothing; and when Return is pressed with no row
  chosen — the list empty, or nothing picked — the palette shall run
  nothing and stay open.
- **REQ-PALETTE-006** — While the window has commands that cannot run
  now — and however many there are — the palette shall show them among
  the matches, greyed, and shall run none of them: Return on a greyed
  row shall do nothing, and only a command that is enabled at the
  moment Return is pressed shall run, whatever its row showed when the
  palette opened. (Shown disabled rather than hidden is the
  recommendation; `plan.md` §E records it for the owner.)
- **REQ-PALETTE-007** — While the window is open, a command run from
  the palette shall stand among the first rows of every later list it
  matches — before the commands it ties with, the most recently run
  first, and the ties after it in the order the menus hold; the
  recently-run order shall be kept in memory for this window's life and
  shall be written neither to disk nor to the settings. (In memory, not
  stored, is the recommendation; `plan.md` §F records it for the
  owner.)
- **REQ-PALETTE-008** — While the palette is closed, the window shall
  take no keystroke for it: the palette holds no shortcut but its own
  opening one, and every key a file list or a text field would have is
  the list's or the field's, as before this SPEC; and no key pressed
  while the palette is closed shall open it but its own shortcut.

## §D Constraints

- Qt 6.5+, C++20, no new library; one icon joins the 44 shipped
  (`resources/resources.qrc`).
- The palette is one widget over the window, owned by `MainWindow`; it
  reads the menus and the active pane's context menu and triggers their
  actions. It does not modify `PaneWidget`, `FileView`, `FileModel` or
  the operations.
- The gathering is the only registry: a command a later SPEC adds to a
  menu or to the context menu needs no change here; a command that sits
  in no menu and no context menu (none exists today) is not listed —
  the rule is said where the gathering is written and marked
  `@MX:ANCHOR` (plan.md §O).
- Nothing calls `exec()` in the palette's own code path: it is shown
  and closed, the way the tests can drive it offscreen.
- Tests stay in the existing `tests/mainwindow.cpp` and run offscreen.
- The run starts from a `main` that carries the merged SPECs above,
  THUMB-001 and UNDO-001 among them (plan.md §0).

## §E Non-Functional Requirements

- Opening the palette gathers the list in one walk of the menus: no
  polling, no timer, no thread, no caching that can go stale.
- The palette is built once per window and reused; only its list, field
  and position change per opening.
- The look comes from the theme's own tokens: one small block in the
  style sheet (`Theme.cpp:131-202`), so every scheme and the text size
  apply to it as to the rest.
- The list scrolls when it is longer than the palette; the palette
  never grows past the window.

## §F Out of Scope (What NOT to build)

### Out of Scope — matching and ordering

- Fuzzy matching, acronym matching, scoring or prefix highlighting:
  the owner's `SPEC-CLIP-001` decision ruled fuzzy out once; the
  recommended default here is the plain rule of REQ-PALETTE-003.
- Matching against anything but the command's text: not the tooltip,
  not the menu's name, not the keys.
- Sorting commands by anything but the recent-run order and the menus'
  own order; a "sort alphabetically" choice.

### Out of Scope — persistence and settings

- Remembering the recently-run order across a restart, or a stored
  "most used" count.
- A settings page for the palette; hiding commands from the list;
  reordering or renaming commands (`SETTINGS-001`, which also owns the
  shortcut editor and builds on the list this SPEC gathers).

### Out of Scope — commands elsewhere

- Commands of the tool windows (Search, Duplicates, Multi-rename,
  Compare, Checksums), of the viewer and editor, of a properties
  window: only the main window's menus and the file list's context
  menu are walked.
- A second palette for a single pane; opening the palette over a
  dialog or a tool window.
- A "recent files" or "recent folders" list inside the palette.

### Out of Scope — behaviour beyond the brief

- Running several commands, arguments after a command's name, or a
  free-text fallback ("no command found — run it as a shell line"): the
  command line (`Ctrl+K`) already exists for that.
- Pressing the palette's shortcut while the palette is open: whatever
  the platform does with it is left as it is (the popup holds the
  keyboard; no close-and-reopen rule is specified).
- Icons on the palette's rows; the command's icon is not shown.

## §G References

- Brief: `.moai/plans/roadmap.md` § "PALETTE-001"; the stage E note
  that the palette lists what `createMenus()` already collects, and
  SETTINGS-001's dependence on this list.
- `research.md` (this folder) — the menu and action inventory with
  file:line, the shortcut inventory, the precedents, the branch map,
  the Qt facts to confirm at M0.
- `plan.md`, `acceptance.md`, `spec-compact.md` (this folder).
- `SPEC-CLIP-001` — the owner's no-fuzzy decision this SPEC follows.
- `SPEC-UNDO-001` — the Undo/Redo actions and keys the palette carries
  without a change; `SPEC-THUMB-001` — the two View-menu actions the
  palette carries the same way (merged; no wait).
