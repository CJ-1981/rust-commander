---
id: SPEC-WORK-001
title: "Workspaces"
version: "0.2.0"
status: implemented
created: 2026-12-05
updated: 2026-12-05
author: CJ-1981
priority: P2
phase: "v0.3.1 target"
module: "src/app"
lifecycle: spec-anchored
tier: S
tags: "tabs, workspaces, settings, ui"
---

# SPEC-WORK-001 — Workspaces

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (manager-spec) | Initial draft (plan-phase) |
| 2026-12-05 | MoAI (orchestrator) | 0.2.0: the owner's decisions recorded (first stored tab; the six defaults confirmed by the run order); REQ-WORK-003's emission clause corrected; `tier: S` added. Plan audit 2 PASS (1.0) |

## §A Overview

Rust Commander remembers the folders of the tabs at the next start, but
it cannot keep a *set* of tabs under a name. A user who moves between
three places — a project here, a scratch folder there, the home folder —
opens the same tabs again by hand, twice per pane, every time.

This SPEC adds workspaces. **Save tabs as workspace…** stores the tabs
of both panes, each as its folder and its name, under a name the user
types. The Go menu gains a **Workspaces** submenu listing the saved
workspaces; choosing one brings both panes back in one step, and a
**Remove workspace** submenu takes a workspace off the list. Nothing
else about a pane is stored: not the active tab, not the active pane,
not the divider position, not the filter text.

The list is managed the way the favorites are managed today: entries in
the menu, a Remove submenu, no rename, no reorder, no dialog beyond the
one that asks for the name.

### Problem statement

As the user, I want to save the tabs of both panes under a name and
bring the whole set back in one step, so that I can move between the
folder sets of my different jobs without reopening tabs by hand.

### Goals

- The tabs of both panes — folder and name each — stored under a name,
  written as soon as they are saved, not at quit.
- One entry in the Go menu's Workspaces submenu per saved workspace;
  choosing it replaces the tabs of both panes without a question.
- A workspace saved under a name that exists asks whether to overwrite
  it; an empty name saves nothing.
- Managed in the menu itself, favorites-style: no rename, no reorder,
  no manager dialog, no shortcut.

> Every decision in this SPEC was first put to the owner and not
> answered (`interview.md`), and was then confirmed as recommended when
> the owner ordered the run on 2026-12-05. One was answered explicitly:
> after a workspace is opened, each pane shows its first stored tab.

## §B Background

- The pane owns its tab state: `PaneWidget::Tab {path, title, history,
  position}` (`src/panels/PaneWidget.h:167-172`) in `m_tabList`
  (`:239`). From outside, only `tabPaths()` is readable
  (`src/panels/PaneWidget.cpp:422-429`) — paths only, no names. No
  function replaces a pane's tab set: `addTab` (`:653-681`) appends one
  tab and makes it current, and the last tab cannot be closed
  (`closeTab`, `:705-724`), so a replace cannot be composed from the
  existing API.
- Titles: `tabTitle(int)` (`:642-651`) shows the stored `title`, else
  the folder's name (else the volume's name at a root). A workspace
  stores the title as it is — empty stays empty and is derived again at
  apply — so a tab saved unnamed keeps following its folder.
- Storage: `QSettings`, and nothing else. The model is the favorites
  array: `Settings::Bookmark` (`src/app/Settings.h:16-19`),
  `bookmarks()` / `setBookmarks()` (`src/app/Settings.cpp:101-129`) —
  read `bookmarks/items` entry by entry, write the whole array
  (`remove` then `beginWriteArray`). The tabs themselves are saved only
  at quit (`MainWindow::closeEvent`, `src/app/MainWindow.cpp:898-911`,
  tab save `:907-908`); everything user-made is written when it changes
  (favorites `:349`, theme `:408-413`, history `:660`). A workspace
  follows the second kind.
- Management precedent: the Favorites submenu is cleared and refilled
  on every `aboutToShow` (`fillFavorites`, `MainWindow.cpp:780-800`) —
  the add action first, a disabled "(nothing yet)" when the list is
  empty (`:786`), otherwise a separator, a Remove submenu and one
  action per entry (`:790-799`); removal is a read-filter-write
  (`removeFavorite`, `:802-811`). Volumes refill the same way
  (`:768-778`).
- Applying asks nothing: hotlist entries navigate without a question,
  and the test asserts exactly that (`tests/mainwindow.cpp:748-771`).
- A vanished folder on restore is a quiet tab: `addTab` does not test
  existence, the listing fails, and the status line says "Nothing
  here" (`PaneWidget.cpp:1406-1407`); no dialog — the refusal with a
  message lives in `navigateTo` (`:742-762`), which is not on the
  restore path. A workspace apply inherits exactly this behaviour.
- The naming seam: `Dialogs::askText` / `ask`
  (`src/app/Dialogs.h:24-27`), answered from a script in tests
  (`tests/helpers.h:90-125`, and the pane tests' own copy at
  `tests/panewidget.cpp:40-68`).
- Full evidence: `research.md`. Its line numbers were read at HEAD
  `575939e`; the counts of every file it cites were re-verified
  unchanged at HEAD `f34a23a` on 2026-12-05.

## §C Requirements (GEARS)

Delta markers: `[MODIFY]` `Settings`, `PaneWidget`, `MainWindow`,
`tests/panewidget.cpp`, `tests/mainwindow.cpp`; `README.md` in the sync
phase. No new file, no new test program, no new icon, no new dependency.
The acceptance criteria are inline here (Tier S: no `acceptance.md`).

### REQ-WORK-001 — Saving a workspace

- **When** Save tabs as workspace… is triggered, **the window shall**
  ask for a name through the `Dialogs` seam and, **when** the answer is
  a text that is not empty after trimming, **the window shall** store a
  workspace under that name holding, for each pane separately, every
  tab in bar order as its folder path and its tab name — the name as
  stored on the tab, left empty when the user gave none — and **shall**
  write the store at once, not at quit.
- **When** the answer to the name is cancelled, empty or all
  whitespace, **the window shall** store nothing and leave the stored
  list unchanged.
- **When** the name given matches a stored workspace's name, **the
  window shall** ask whether to overwrite before writing; on Yes
  **it shall** replace that workspace at its place in the list, and on
  No or Cancel **it shall** store nothing.
- **While** a pane has any number of tabs, one or many, **the saved
  workspace shall** carry exactly those tabs.

**AC-001** — `test_mainwindow`
`savingAWorkspaceStoresBothPanesTabsUnderItsName`.
Given the left pane on `<tmp>/a` with a second tab added on
`<tmp>/a/sub` and named "Sub" through its double-click (scripted
answer), and the right pane on `<tmp>/b` with its one tab, when the
save action is triggered and the scripted name is "Project", then
`Settings::workspaces()` holds exactly one entry named "Project", its
left list `[{<tmp>/a, ""}, {<tmp>/a/sub, "Sub"}]` and its right list
`[{<tmp>/b, ""}]` — and the store already holds it while the window is
still open (nothing was closed).

**AC-002** — `test_mainwindow`
`savingAsksToOverwriteAnExistingNameAndRefusesAnEmptyOne`.
Given "Project" stored and "Other" stored after it: when save is
triggered under "Project" with changed tabs and the overwrite question
answered Yes, then one entry "Project" carries the new tab lists and
still stands before "Other"; answered No, "Project" is unchanged; and
with the name "", `"   "` or cancelled, each ask is counted
(`textsAsked`) and the list is unchanged.

**AC-003** — `test_panewidget` `tabStatesReadPathsAndTitles`.
Given a pane with the tabs `<tmp>/home/a` and `<tmp>/home/a/b`, the
second named "Cellar" through its double-click, when `tabStates()` is
read, then it is `[{<tmp>/home/a, ""}, {<tmp>/home/a/b, "Cellar"}]` in
bar order.

### REQ-WORK-002 — The Workspaces menu

- **The Go menu shall** hold a **Workspaces** submenu after Favorites,
  and **the submenu shall** be cleared and refilled on every
  `aboutToShow`.
- **While** no workspace is stored, **the submenu shall** hold Save
  tabs as workspace… and a disabled "(nothing yet)" entry and nothing
  else.
- **While** workspaces are stored, **the submenu shall** hold Save tabs
  as workspace…, a separator, one action per workspace in list order
  with the name as its text and the two panes' first folders as its
  tooltip, and a **Remove workspace** submenu listing the same names in
  the same order.

**AC-004** — `test_mainwindow`
`theWorkspacesMenuOffersSaveTheEntriesAndARemoveSubmenu`.
Given a cleared store — an older version's settings without a
`workspaces` key — when the submenu's `aboutToShow` fires, then its
actions are Save tabs as workspace… and a disabled "(nothing yet)", and
it holds no submenu. Given two workspaces saved, when it fires again,
then the actions are Save…, a separator, the two entries in list order
(each tooltip carrying both first folders) and a Remove workspace
submenu with the same two names in order; and the Go menu holds the
submenu after Favorites.

### REQ-WORK-003 — Applying a workspace

- **When** an entry of the Workspaces submenu is triggered, **the
  window shall** replace the tabs of the left pane and of the right
  pane with that workspace's tabs, each pane in the stored order, in
  one step and without asking anything.
- **When** the replace is done, **each pane shall** show its first
  stored tab.
- **While** a stored tab has a name, **the pane shall** show that name
  as the tab's text; **while** a stored tab's name is empty, **the
  pane shall** show the title derived from its folder at apply time.
- **While** a replace would leave a pane without any tab, **the pane
  shall** refuse it and keep its tabs (a pane always shows a folder).
- **The pane shall** load the new folder once: one `loadTab()` per pane
  per apply, not one per tab. The pane says so as one navigation says so
  today, no more: the explicit `stateChanged()` of the apply plus the
  ones `updateStatus()` emits on its own (`PaneWidget.cpp:808`, `:1454`),
  and AC-006 pins that count.

**AC-005** — `test_mainwindow`
`applyingAWorkspaceReplacesBothPanesInOneStep`.
Given workspace "Project" (left: `<tmp>/a` and `<tmp>/a/sub` named
"Sub"; right: `<tmp>/b` alone) and, saved since then, the left pane
moved to `<tmp>/b` with two tabs and "txt" in its filter and the right
pane on `<tmp>/a` with three tabs: when the "Project" entry is
triggered, then the left pane has exactly the two stored tabs with
texts "a" and "Sub", the right pane exactly one, each pane shows its
first stored tab, the filter still shows "txt", and the scripted
dialogs were asked nothing and told nothing.

**AC-006** — `test_panewidget` `setTabStatesReplacesTheWholeTabSet`.
Given a pane with two tabs: when `setTabStates` is called with three
states, then the pane holds exactly those three in order and shows the
first, and one state pointing at a folder that does not exist still
becomes a tab; when called with one state onto the two-tab pane, then
exactly one tab remains; when called with an empty list, then the pane
keeps its two tabs.

### REQ-WORK-004 — A folder that is gone

- **When** a stored folder does not exist at apply time, **the pane
  shall** still make the tab for it and show it the way the session
  restore shows a vanished folder today: the listing comes back empty,
  the status line says "Nothing here", and no dialog appears and
  nothing is asked.

**AC-007** — `test_mainwindow`
`aWorkspaceWhoseFoldersVanishedStillOpensLikeARestart`.
Given a workspace over folders under the test's temporary directory and
one of them removed from disk after saving: when the entry is
triggered, then the pane holds the tab with the stored path, its status
label contains "Nothing here", and the scripted dialogs were asked
nothing and told nothing.

### REQ-WORK-005 — Removing, and what the store round-trips

- **When** an entry of the Remove workspace submenu is triggered, **the
  window shall** rewrite the store without that workspace, keeping the
  order of the rest, and write at once.
- **While** the store holds no workspace — freshly, or after the last
  one was removed — **the submenu shall** show the empty shape of
  REQ-WORK-002.
- **Where** the settings come from an older version without a
  `workspaces` key, **the reader shall** return an empty list and **the
  menu shall** show the empty shape.
- **The store shall** round-trip the folder paths the settings format
  escapes: a workspace over folders whose names hold a comma and an
  equals sign is applied back with the same paths.

**AC-008** — `test_mainwindow`
`removingAWorkspaceRewritesTheListAndEmptiesTheMenu`.
Given three workspaces saved: when the middle one's Remove entry is
triggered, then the list holds first and third in order; when the last
remaining one is removed, then the list is empty and a fresh
`aboutToShow` shows "(nothing yet)" with no Remove submenu.

**AC-009** — `test_mainwindow`
`aWorkspaceRoundTripsFoldersWhoseNamesTheSettingsEscapes`.
Given the folders `<tmp>/a, b` and `<tmp>/x=y`, one open in each pane:
when saved as "Odd" and applied after both panes moved to other
folders, then both panes carry the original paths unchanged.

### Acceptance summary

| AC | Requirement | Test | Status |
|---|---|---|---|
| AC-001 | REQ-WORK-001 | `test_mainwindow` `savingAWorkspaceStoresBothPanesTabsUnderItsName` | planned |
| AC-002 | REQ-WORK-001 | `test_mainwindow` `savingAsksToOverwriteAnExistingNameAndRefusesAnEmptyOne` | planned |
| AC-003 | REQ-WORK-001 | `test_panewidget` `tabStatesReadPathsAndTitles` | planned |
| AC-004 | REQ-WORK-002, REQ-WORK-005 | `test_mainwindow` `theWorkspacesMenuOffersSaveTheEntriesAndARemoveSubmenu` | planned |
| AC-005 | REQ-WORK-003 | `test_mainwindow` `applyingAWorkspaceReplacesBothPanesInOneStep` | planned |
| AC-006 | REQ-WORK-003 | `test_panewidget` `setTabStatesReplacesTheWholeTabSet` | planned |
| AC-007 | REQ-WORK-004 | `test_mainwindow` `aWorkspaceWhoseFoldersVanishedStillOpensLikeARestart` | planned |
| AC-008 | REQ-WORK-005 | `test_mainwindow` `removingAWorkspaceRewritesTheListAndEmptiesTheMenu` | planned |
| AC-009 | REQ-WORK-005 | `test_mainwindow` `aWorkspaceRoundTripsFoldersWhoseNamesTheSettingsEscapes` | planned |

## §D Constraints

- `QSettings` is the only persistence. No JSON file, no second
  mechanism (research §2; its Recommendation C is rejected there).
- No schema version key: none exists anywhere in `Settings`, and a
  missing `workspaces` key reading as an empty list *is* the migration
  story (research §2, `Settings.cpp` readers take defaults).
- No new source file, no new test program, no `CMakeLists.txt` change,
  no `resources/` change: the two icons the menu uses exist already
  ("folder-input", "folder-plus" — the set `Icons` loads today).
- Both questions go through the `Dialogs` seam; `GuiDialogs` is not
  changed; tests answer from `ScriptedDialogs`.
- `Settings::storeIn` keeps its "call before anything else here is
  used" ordering; the tests call it in `initTestCase` before any use
  (`tests/mainwindow.cpp:208-212`, `tests/panewidget.cpp:264-269`).
- Qt 6.5 minimum; nothing version-gated is used (sub-keys inside a
  `QSettings` array entry are old, documented behaviour).
- Tier S: five requirement groups; artifact set `spec.md` + `plan.md`
  (+ `spec-compact.md`, `progress.md`); acceptance criteria inline in
  §C, no `acceptance.md`.

## §E Non-Functional Requirements

- Everything runs on the GUI thread in one call: a save reads two panes
  and writes the store once; an apply sets two panes and writes
  nothing; a remove rewrites the store once.
- The menu refill reads the store on `aboutToShow` only and caches
  nothing (the favorites menu does the same, `MainWindow.cpp:780-800`);
  the list is small by nature.
- No shortcut is added and no existing key is touched;
  `refreshActions()` is not extended (saving is always possible: a pane
  always has a tab).

## §F Out of Scope ("What NOT to build")

### Out of Scope — managing the list
- Renaming a workspace; reordering workspaces; a manager dialog;
  editing a workspace in place (a changed tab set is saved again under
  the name, through the overwrite flow).

### Out of Scope — what a workspace stores
- The active tab of a pane; the active pane; the divider position; the
  filter text; per-tab history; the sort and view switches. A workspace
  is the two tab lists, nothing else.

### Out of Scope — shortcuts and surfaces
- A shortcut for saving or applying (the list is unbounded; `Ctrl+1` is
  claimed by SPEC-THUMB-001's plan; the app has no shortcut-conflict
  check). No tool bar button, no key-row button, no entry outside the
  Workspaces submenu.

### Out of Scope — one-pane workspaces
- Saving or applying the tabs of one pane only; a workspace is always
  both panes.

### Out of Scope — the session restore
- Making tab names survive a restart: the session restore keeps storing
  folder paths only (`panes/<n>/tabs`, `Settings.cpp:91-99`) and stays
  as it is. That a named tab comes back unnamed after a restart is a
  known gap **before** this SPEC; closing it is a candidate for
  TABS-001, which will grow the stored tab state anyway.

### Out of Scope — other SPECs' work
- Everything of TABS-001 (tab lock, keep open, drop on a tab, reopen
  closed), PANELS-001 (layout sets) and SETTINGS-001 (editable
  shortcuts); no change to `FileView`, `FileModel`, `FileProxyModel`,
  `FileClipboard`, `OperationRunner`, `FileOps`; no change to the
  function-key row.

## §G References

- `research.md` — evidence with file:line, the baselines, and the
  candidates weighed (its Recommendation A is the shape this SPEC
  takes).
- `plan.md` — decisions, signatures, file inventory, test plan,
  hazards, MX tags.
- `interview.md` — the questions and the defaults taken; every decision
  in this SPEC is one of those defaults, confirmed by the owner when the
  run was ordered on 2026-12-05 (§A).
- `SPEC-PATH-001` — the document model this SPEC matches; its plan §0
  (one writer at a time) is reused.
- The roadmap brief: `.moai/plans/roadmap.md:179-187` (WORK-001, S).
