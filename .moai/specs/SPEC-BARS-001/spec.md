---
id: SPEC-BARS-001
title: "Tool bar and context menu customization"
version: "0.1.0"
status: planned
created: 2026-12-05
updated: 2026-12-05
author: MoAI (orchestrator)
priority: P2
phase: "v0.3.1 target"
module: "src/panels/PaneWidget, src/app/MainWindow"
lifecycle: spec-anchored
tier: M
tags: "tool bar, context menu, customization, settings, function-key row, dialog"
depends_on: [SPEC-THUMB-001]
---

# SPEC-BARS-001 — Tool bar and context menu customization

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase), from the roadmap brief and this session's research; the interview could not be run in this session, so the brief's open points carry recommended defaults marked in `plan.md` |
| 2026-12-05 | MoAI (orchestrator) | Plan-audit iteration 1 findings applied in place (FAIL 0.75, `.moai/reports/plan-audit/SPEC-BARS-001-review-1.md`): the tool bar inventory re-counted on the merged `main` (B-1: 27 entries, the doubled separator kept), the empty-stored-choice rule decided and tested (M-1, AC-012), duplicates follow the `columns()` precedent (m-1), owner-reserved defaults cross-referenced from §C (m-2), REQ-BARS-005's channels scoped per entry (m-3), the empty-bar door named (m-4), the menu-count pin made durable (m-5); `SPEC-TABS-001` left `depends_on` — it has merged (`efb7a99`) |

## §A Overview

Each pane's tool bar shows the same 27 entries in the same order on
every start — the pane's Open and Terminal, the theme door, **five**
separators (two of them adjacent between the theme door and Folder
tree: one comes from `addThemeButton`, one from `setActions` — today's
bar really builds both, and the default keeps both) and the window's 19
buttons — and the file list's context menu shows the same 17 entries,
whether the pointer was over a row or over empty space. None of it can
be changed: a button someone never uses (`Directory hotlist`,
`Compare files`) stands where it stood on day one, and the context menu
lists every command every time.

This SPEC lets the user **choose which buttons each pane's tool bar
shows and in what order**, and **which entries the context menu shows
and in what order**. One small dialog, reached from a right-click on
the tool bar or from the context menu's own last entry, edits each of
the two lists: a shown list in order, a hidden list beside it, Up and
Down to move, a button to take the defaults back. The choice is shared
by both panes (the two tool bars are twins) and remembered between
starts.

What is switched off is not gone — every way a command works today
except the hidden view keeps working, and which ways those are differs
by entry: a window's 19 buttons keep their menu-bar entries, their
function-key-row places where the row carries them, and their
shortcuts; the pane's own Open and Terminal keep the context menu's
`ctx.open`/`ctx.terminal` (the very same actions) and the menu bar's
Open and Terminal, which act on the active pane; the theme door's
choices keep the View menu's Theme submenu (the door itself, a menu
button and not a command, has no other place on the pane). A hidden
context-menu command is still a command of its menu — the palette
`SPEC-PALETTE-001` plans to gather them all. The tool bar and the menu
are views; the commands live in the actions, and this SPEC touches only
the views (REQ-BARS-005 states the rule per entry).

The function-key row along the bottom gains a hide-and-show switch of
its own — as one group, its eight buttons not customized one by one.

### Problem statement

As the user, I want to leave out the buttons and the menu entries I
never use and to put the ones I use where my hand expects them, so that
the tool bar and the context menu are mine instead of the app's.

### Goals

- The tool bar shows exactly the chosen entries, in the chosen order,
  in both panes; the defaults come back with one click.
- The context menu shows exactly the chosen entries, in the chosen
  order, on a row and on empty space alike; the "Copy to clipboard"
  submenu moves and hides as one entry.
- A later version's new button or menu entry appears by itself for
  someone who has already customized, without hand-editing the stored
  list; a removed one disappears without an error.
- Hidden commands keep working every way that is not the hidden view;
  nothing about a command's enable state changes.
- The choices are remembered between starts; a store from before this
  SPEC shows exactly today's tool bar and menu.

## §B Background

- The tool bar is a `QToolBar` built in `PaneWidget::buildUi`
  (`src/panels/PaneWidget.cpp:317-325`); its 27 entries come from the
  pane's own two buttons (`:327-333`, re-placed by `setActions`
  `:564-565`), the theme button, which is a `QToolButton` with a menu
  and not an action (`addThemeButton`, `:536-552`, ending with its own
  separator at `:551`), a second separator added by `setActions`
  before the window buttons (`:567-569`) — the adjacent pair §A names —
  and one list of 19 buttons plus 3 gaps built in
  `MainWindow::createActions` (`src/app/MainWindow.cpp:559-582`) and
  handed to both panes (`:583-584`). `setActions`
  (`PaneWidget.cpp:554-578`) rebuilds the whole bar from these, making
  a pane-local mirror action for every window action (`ownAction`,
  `:592-609`); the mirrors are deleted and re-made on every rebuild
  (`:556-561`). Full inventory with stable ids: `research.md` §2 —
  22 buttons and 5 separators.
- The context menu is assembled fresh at every show by
  `showContextMenu` (`PaneWidget.cpp:1919-1924`) from the public
  `fillContextMenu` (`:650-658`): the pane's Open, the window's list
  (`setMenuActions`, `:633-636`, filled from
  `MainWindow.cpp:549-555`), a separator, the pane's Terminal. The
  "Copy to clipboard" submenu is a context-menu-only `QMenu`
  (`MainWindow.cpp:326-329`) whose three entries have no keys
  (`:312-322`). The file list and its empty space share the one menu —
  `FileView::contextMenuEvent` emits the request whatever the pointer
  is over (`src/panels/FileView.cpp:645-656`). Full inventory:
  `research.md` §3 — 17 entries and 1 separator.
- The function-key row is one widget holding the eight buttons, the
  command line and the version label (`createKeyRow`,
  `MainWindow.cpp:680-712`, added to the layout at `:163-164`); hiding
  the widget hides the command line with it. A test pins its eight
  buttons (`tests/mainwindow.cpp:1338-1366`).
- Nothing of a button or a menu entry is stored today. The house's
  list shape is a plain `QStringList` (`panes/<n>/tabNames`,
  `Settings.cpp:141-149`), read as the default when the key is missing;
  the closest stored-id-list precedent, `Settings::columns()`
  (`Settings.cpp:151-170`), also dedupes (`:161`) — the shape and the
  resolve edges this SPEC follows (`research.md` §4).
- The palette SPEC gathers its commands from the menu bar and from
  `fillContextMenu` (`SPEC-PALETTE-001/research.md` §2, its
  REQ-PALETTE-002): the complete filler is a contract this SPEC keeps.
- Evidence with line numbers: `research.md`, pinned to today's `main`
  (post TABS-001 `efb7a99`, post COLS-001 `7e5cc5d`); THUMB-001's lines
  are read on `WT-thumb-images` and marked so. The lines are re-read at
  the start of the run (plan.md §0).

## §C Requirements (GEARS)

Owner-reserved defaults: five `[NEEDS CLARIFICATION]` markers in
`plan.md` carry decisions the owner may overrule, and the requirements
below state the recommended default of each as the requirement — the
plan §C markers hold REQ-BARS-001's one choice for both panes and
REQ-BARS-006's one menu for rows and empty space; the plan §D markers
hold REQ-BARS-002's never-seen placement and the doors of REQ-BARS-003
and REQ-BARS-008; the plan §F marker holds REQ-BARS-010's key row in
this SPEC. A reader of `spec.md` alone finds this note here; the
alternatives stand beside the markers.

Delta markers: `[CREATE]` `src/app/CustomizeDialog.{h,cpp}`;
`[MODIFY]` `src/panels/PaneWidget.{h,cpp}`,
`src/app/MainWindow.{h,cpp}`, `src/app/Settings.{h,cpp}`,
`CMakeLists.txt`, `tests/panewidget.cpp`, `tests/mainwindow.cpp`. No
new test program, no new dependency, no new icon.

Acceptance summary (Given-When-Then in `acceptance.md` §D — twelve
criteria over 17 tests; none run yet):

| AC | REQ | test program · tests | status |
|---|---|---|---|
| AC-001 | 001 | mainwindow · theDefaultsMatchTheInventory | planned |
| AC-002 | 002 | panewidget · theToolBarFollowsTheStoredChoice, mainwindow · theRealToolBarFollowsTheStoredChoice | planned |
| AC-003 | 002 | panewidget · anUnknownStoredIdIsIgnoredWithoutAnError, aNeverSeenEntryJoinsAfterItsDefaultNeighbour | planned |
| AC-004 | 003 | panewidget · theToolBarMenuOffersCustomize, mainwindow · theCustomizeDialogEditsTheChoiceAndStoresIt | planned |
| AC-005 | 004 | mainwindow · restoreDefaultsBringsTheDefaultSetBack | planned |
| AC-006 | 005 | mainwindow · aHiddenButtonStillWorksFromTheMenuAndItsKey | planned |
| AC-007 | 006 | panewidget · theShownMenuFollowsTheStoredChoice, mainwindow · theRealContextMenuFollowsTheStoredChoice | planned |
| AC-008 | 007 | panewidget · theCompleteMenuIgnoresTheStoredChoice, mainwindow · aHiddenMenuCommandStillWorksAndTheCompleteMenuIsWhole | planned |
| AC-009 | 008 | panewidget · theShownMenuEndsWithItsCustomizeEntry | planned |
| AC-010 | 009 | mainwindow · theChoicesSurviveARestartAndAnOldStoreReadsAsDefaults | planned |
| AC-011 | 010 | mainwindow · theFunctionKeyRowCanBeHiddenAndIsRemembered | planned |
| AC-012 | 002 | mainwindow · anEmptyStoredChoiceKeepsEverythingHidden | planned |

### REQ-BARS-001 — The two inventories

The system **shall** hold one default inventory of the pane tool bar —
27 entries under stable untranslated ids, in the order and with the
actions of `research.md` §2 (`pane.open`, `pane.terminal`, `pane.theme`,
`sep.theme`, `sep.tools`, `win.folderTree`, `win.hotlist`, `win.compare`,
`win.biggerText`, `win.smallerText`, `sep.navigation`, `win.back`,
`win.forward`, `win.up`, `win.home`, `win.refresh`, `sep.work`,
`win.paste`, `win.newFolder`, `win.newFile`, `win.rename`, `win.copy`,
`win.move`, `win.trash`, `sep.views`, `win.hidden`, `win.folderSizes`;
`sep.theme` and `sep.tools` are the two adjacent separators today's bar
really builds — the inventory is the bar as the code builds it, and the
inventory of the run's merged `main` carries `win.thumbnails` as a 28th
entry at the end, `research.md` §2) —
and one default inventory of the file list's context menu — 18 entries
under the ids of `research.md` §3 (`ctx.open`, `ctx.view`, `ctx.edit`,
`ctx.rename`, `ctx.copy`, `ctx.move`, `ctx.trash`, `ctx.erase`,
`ctx.newFolder`, `ctx.newFile`, `ctx.cut`, `ctx.copyToClipboard`,
`ctx.paste`, `ctx.copyText`, `ctx.selectAll`, `ctx.properties`,
`ctx.sep`, `ctx.terminal`). **While** nothing is stored, the system
**shall** build both from exactly these inventories, and **shall** build
both panes' tool bars from the one toolbar inventory, alike. The ids
are constants of these inventories: an id never depends on the text,
icon, order or address of what it names, and one command placed in both
inventories carries one id per placement (`win.copy` on the bar,
`ctx.copy` in the menu) — the window's `a.open`, though it shares the
pane's Open text, is in no inventory and carries none.

### REQ-BARS-002 — The tool bar follows the stored choice

**While** a stored toolbar choice exists, each pane's tool bar
**shall** show exactly the entries the choice names, in the choice's
order, and no others; both panes **shall** show the same.

**When** the stored choice is present but empty, the system **shall**
show no entry at all — an empty choice means "hide every entry" and
stays so across starts; **only** a store without the key reads as the
defaults (REQ-BARS-009).

**When** the stored choice names an id that is in no inventory, the
system **shall** ignore it and build the rest without an error.

**When** the stored choice names an inventory id more than once, the
system **shall** keep the first occurrence and drop the rest (the
`columns()` precedent, `Settings.cpp:161`).

**When** an inventory entry is missing from the stored choice — a
button a later version adds — the system **shall** place it after the
last shown entry that precedes it in the default inventory (the end of
its default place), or first when nothing before it is shown, keeping
the default order among the entries placed this way; nothing else
shall move.

### REQ-BARS-003 — The customize dialog and its doors

**When** the user right-clicks a pane's tool bar, the system **shall**
offer a menu with "Customize tool bar…", and **when** it is chosen, the
system **shall** show a small dialog that holds the toolbar inventory:
the shown entries as one ordered list, the hidden entries beside it,
Up and Down to move a shown entry, a way to hide and to give back an
entry, a "Restore defaults" button, and OK and Cancel.

**When** OK is pressed, the system **shall** apply the edited choice to
both panes at once and store it; **when** Cancel is pressed, the system
**shall** change nothing.

### REQ-BARS-004 — The defaults come back

**When** the user presses "Restore defaults", the system **shall**
empty the stored toolbar choice and the stored menu choice, and both
panes' tool bars and the context menu **shall** be built from the
default inventories again.

### REQ-BARS-005 — A hidden entry's command still works every way it works today

**While** a toolbar entry is hidden by the choice, its command
**shall** keep working every way it works today apart from the hidden
button — **shall** keep following the active pane's state (enabled,
disabled, checked) exactly as when shown — and, per kind of entry:

- a **window-action entry** (`win.*`): from its menu-bar menu, from the
  function-key row where the row carries it (eight of the nineteen do),
  and by its shortcut;
- **`pane.open` and `pane.terminal`**: from the context menu's `ctx.open`
  / `ctx.terminal` (the same pane actions) and from the menu bar's Open
  and Terminal, which act on the active pane; they carry no shortcut;
- **`pane.theme`**: the theme choices stay under the View menu's Theme
  submenu; the door itself is a menu button, not a command, and hiding
  it removes the pane's only theme door until the button is given back
  (accepted — `plan.md` §J H-3).

### REQ-BARS-006 — The context menu follows the stored choice

**While** a stored menu choice exists, the menu the file list shows —
on a row and on its empty space alike — **shall** hold exactly the
entries the choice names, in the choice's order.

**While** the "Copy to clipboard" submenu is shown, the system
**shall** move it and hide it as one entry, and its three entries
**shall** stay the three text copies, unchanged.

The unknown-id, the duplicate and the never-seen rules of REQ-BARS-002
**shall** apply to the menu's stored choice as they do to the tool
bar's.

### REQ-BARS-007 — The complete filler is kept

**While** any choice is stored, `fillContextMenu` **shall** still fill
a menu with the whole default menu inventory in the default order (18
entries as this version defines it; the SPEC that later grows the
inventory re-pins the number — `acceptance.md` §D.5) — it is what
`SPEC-PALETTE-001` gathers its commands through — and every hidden
context-menu command **shall** keep running from the menu bar and by
its shortcut.

### REQ-BARS-008 — The menu's own door

**When** the resolved context menu is shown, the system **shall** end
it with a separator and a "Customize context menu…" entry, after every
chosen entry, and **when** it is chosen, the system **shall** show the
dialog of REQ-BARS-003 for the menu's inventory. This entry is chrome:
it is named by no inventory, stored in no choice, and it **shall** be
absent from the complete filler.

### REQ-BARS-009 — The choices are remembered

**While** a choice has been stored, the system **shall** find the
toolbar and the menu choices in the store at every start and build
from them.

**While** the store carries no choice — the file of a version before
this SPEC — the system **shall** build both from the default
inventories without asking or warning.

### REQ-BARS-010 — The function-key row can be hidden

**Where** a View-menu entry "Function-key row" is ticked, the system
**shall** show the row's eight function-key buttons, and **while** it
is unticked, the system **shall** hide those eight buttons and keep the
command line and the version label where they are; the choice
**shall** be remembered between starts. The row's buttons are **not**
customized one by one.

## §D Constraints

- Qt 6.5+, C++20, no new library. No new icon: the dialog's buttons are
  text buttons, and the two customize entries need none.
- One stored choice for both panes' tool bars and one for the context
  menu, in the house's plain-list shape (`research.md` §4); the ids are
  the inventories'.
- The commands live where they live today: the window's `QAction`s in
  `MainWindow`, the pane's two own actions in `PaneWidget`. This SPEC
  changes views and adds storage — it does not move a command, add one,
  or change an enable rule.
- `fillContextMenu` keeps its signature and its completeness
  (REQ-BARS-007); the resolved menu is built beside it, not instead of
  it.
- Tests stay in the two existing programs and run offscreen; the
  resolved filler is read through local `QMenu`s as the house does
  (`tests/mainwindow.cpp:1322-1334`); both programs redirect the store
  into a `QTemporaryDir` before anything runs, so no test reads the
  developer's real settings (`research.md` §6).
- The run starts from a `main` that carries `SPEC-THUMB-001`
  (`depends_on`; plan.md §0). `SPEC-TABS-001` is already merged
  (`efb7a99`); it was dropped from `depends_on` at the revision because
  a merged SPEC gates nothing — its file-level overlap is resolved on
  today's `main`, and its merge is recorded in plan §0.

## §E Non-Functional Requirements

- One resolve rule decides both areas — toolbar and menu — and is one
  function, so a change of the never-seen rule cannot be made twice
  differently.
- Rebuilding a tool bar or a menu changes nothing about the pane's
  active state, the focus or the status line; the buttons keep their
  no-focus policy (`PaneWidget.cpp:588`).
- The dialog is built once per window and reused; opening it shows the
  choice as it is stored at that moment.
- An old settings file (no choice keys) shows exactly today's tool bar
  and menu; nothing asks, nothing warns. A present-but-empty choice
  keeps every entry hidden across starts (REQ-BARS-002).

## §F Out of Scope (What NOT to build)

### Out of Scope — the function-key row's buttons

- Customizing the eight buttons one by one, reordering them, or adding
  other commands to the row: the row is hidden or shown as one group
  (REQ-BARS-010), nothing more.

### Out of Scope — the tab bar and the window chrome

- The tab bar, its "×" buttons and the new-tab button: the tab menu and
  the tab behaviour are `SPEC-TABS-001`'s.
- The menu bar itself: hiding or reordering entries of the File, Edit,
  Go, View or Help menus is not in the brief. Shortcut editing is
  `SPEC-SETTINGS-001`'s.

### Out of Scope — hiding whole bars

- A switch that hides a pane's whole tool bar: the same effect, made
  persistently, is reached by an empty stored choice (REQ-BARS-002:
  present but empty means every entry hidden, across starts too), and
  the gap-table item "hide or customize tool bars" is closed by the
  customize half here.

### Out of Scope — the submenu's contents

- Customizing the three entries inside "Copy to clipboard": the submenu
  moves and hides as one entry (REQ-BARS-006); groups inside a menu are
  not exploded into the dialog.

### Out of Scope — the palette and the command list

- The command palette itself, and any editing of what it lists: this
  SPEC only keeps `fillContextMenu` whole (REQ-BARS-007) so
  `SPEC-PALETTE-001` can gather. A hidden command's presence in the
  palette is that SPEC's rule, not this one's.

### Out of Scope — shapes of editing

- Drag-to-reorder in the dialog (the house has no drag-to-reorder list;
  the dialog moves entries with buttons).
- Per-pane tool bar choices (one choice for both panes; the
  alternative is recorded in `plan.md` §C).
- Importing, exporting or copying a layout of bars between machines.

## §G References

- Brief: `.moai/plans/roadmap.md` § "BARS-001"; the stage E note that
  the palette lists what `createMenus()` already collects.
- `research.md` (this folder) — the two inventories with stable ids and
  file:line, the storage shapes and the resolve edges (duplicates,
  empty vs missing), the neighbours, the Qt facts to confirm at M0.
- `plan.md`, `acceptance.md`, `spec-compact.md` (this folder).
- `SPEC-PALETTE-001` — the gatherer this SPEC keeps whole
  (REQ-BARS-007); `SPEC-THUMB-001` — the entry that makes the bar 28
  wide once merged (`win.thumbnails`, 27 entries on `main` today);
  `SPEC-TABS-001` — merged (`efb7a99`); its tab menu is the one this
  SPEC does not touch; `SPEC-SETTINGS-001` — shortcuts and a settings
  page stay there.
