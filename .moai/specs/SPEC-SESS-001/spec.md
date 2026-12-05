---
id: SPEC-SESS-001
title: "Tab names survive a restart"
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
tags: "tabs, settings, session, restore"
---

# SPEC-SESS-001 — Tab names survive a restart

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (manager-spec) | Initial draft (plan-phase) |
| 2026-12-05 | MoAI (manager-spec) | Audit 1 findings applied: AC-002 split into the missing-key and mismatch criteria (AC-002/AC-003, the zip rule pinned; later criteria renumbered to seven), AC-001/AC-005 corrected to the test's own fixture (`<tmp>/b`), the `addTab` parenthetical dropped from REQ-SESS-002, plan §M's tag list completed and its H-5 connect line corrected to `:175`. Plan audit 1 FAIL (0.875), blocking D1/D2 and minor D3/D4 all applied |
| 2026-12-05 | MoAI (orchestrator) | 0.2.0: plan audit 2 PASS (1.0); two leftover count and id references in `plan.md` corrected |

## §A Overview

A double-click gives a tab a name, and the name is the reason: "Project",
"Scratch", "Downloads" say what a tab is for better than the folder's own
name does. But the tabs saved at quit carry only their folder paths, so
after a restart every named tab comes back unnamed. The user names the
same tabs again after every restart.

This SPEC adds the tab names to what the app already saves at quit. Each
pane's restart state grows from a list of folder paths to a list of
folder paths plus, index for index, a list of the names the user gave
those tabs. A restart brings back exactly what was open, names included.
Nothing else joins the restart state: not the active tab, not the filter,
not the history, not the scroll position.

A workspace the user opened simply stays open until they move away from
it — the restart restores what is open, not the last chosen workspace.

### Problem statement

As the user, I want the tab names I gave to come back after a restart,
so that my named tabs stay named without renaming them every time.

### Goals

- The name of every tab saved at quit, beside the folder path the quit
  already saves.
- After a restart, a named tab shows its name again; an unnamed tab
  stays unnamed and shows its folder's name, as now.
- A settings file written before this SPEC still restores: the tabs
  come back with their paths, unnamed.
- The restart lands where it lands today: on each pane's last tab. No
  visible behaviour changes except that the names are back.

> The owner tried the workspaces of SPEC-WORK-001 and then expected the
> open tabs, names included, to come back after a restart. Two options
> were put to the owner on 2026-12-05; the owner chose this one
> explicitly: **save the tab names in the restart state**. The other —
> remember the last opened workspace and apply it at start — was
> rejected (§E).

## §B Background

- Tabs are saved only at quit: `MainWindow::closeEvent` writes
  `Settings::setTabPaths(0, m_left->tabPaths())` and
  `(1, m_right->tabPaths())` (`src/app/MainWindow.cpp:1029-1030`), after
  the viewer windows agreed to close (`:1022-1028`) and before the
  layout (`:1031`). A vetoed quit writes nothing.
- `Settings::tabPaths(int)` / `setTabPaths(int, const QStringList &)`
  (`src/app/Settings.cpp:124-132`, declarations
  `src/app/Settings.h:63-65`) store `panes/<n>/tabs` as a plain
  `QStringList` of folder paths. No names, no schema version — no key
  in `Settings` carries one.
- At start, `startFolders(int)` (`src/app/MainWindow.cpp:64-71`) reads
  `Settings::tabPaths(pane)` and falls back to the home folder when the
  list is empty; the constructor loops `addTab(path)` on each pane
  (`:148-153`). `PaneWidget::addTab` makes every new tab current as it
  adds it (`src/panels/PaneWidget.cpp:687`), so a restart lands on each
  pane's **last** tab. `tabsAndDividerAreSavedOnClosing` asserts
  exactly that (`tests/mainwindow.cpp:651-653`).
- Names live in `PaneWidget::Tab` (`src/panels/PaneWidget.h:177-182`):
  `title`, set by the double-click rename (`renameTab`,
  `src/panels/PaneWidget.cpp:785-799`, connected at `:350`). An empty
  title is displayed as the folder's name, or the volume's name at a
  root (`tabTitle`, `:654-663`). The name is derived at display, never
  recomputed into storage.
- SPEC-WORK-001 added the pane's whole-tab-state API:
  `PaneWidget::TabState {path, title}` (`src/panels/PaneWidget.h:54-59`),
  `tabStates()` (`:59`) and `setTabStates()` (`:116`; body
  `src/panels/PaneWidget.cpp:741-783` — one-step replace, first tab
  current, refuses an empty list). It is the workspace apply's tool;
  nothing on the restart path calls it today.
- Storage is `QSettings` (INI in tests via `Settings::storeIn`,
  native otherwise). In the INI format a `QStringList` value is one
  escaped line per key (`tabs=a, b`), while an array is sub-keys under
  the key's name (`tabs\1\path=...`) — a key cannot be both, so reshaping
  `panes/<n>/tabs` into an array would make the older version's
  `value("panes/<n>/tabs")` come back empty and the folders would be
  lost. The favorites and the workspaces are arrays with a whole-list
  rewrite (`src/app/Settings.cpp:134-162`, `:169-206`).
- The one other writer of the tab keys is `--render --path`
  (`src/main.cpp:22-23`), which runs against its own redirected store
  (`main.cpp:70`) and writes paths only; the reader's mismatch rule
  (§C, REQ-SESS-003) covers any such file.
- Tests name a tab the way the user does: the `nameTab` helper
  (`tests/mainwindow.cpp:156-163`) double-clicks the `QTabBar` and lets
  the scripted `Dialogs` answer. The fixture writes the pre-SPEC shape
  (`setTabPaths` only, `:112-113`), and `init()` clears the store
  before every test (`:235-239`).

## §C Requirements (GEARS)

Delta markers: `[MODIFY]` `Settings`, `PaneWidget`, `MainWindow`,
`tests/mainwindow.cpp`, `tests/panewidget.cpp`. No new file, no new test
program, no `CMakeLists.txt` change. The acceptance criteria are inline
here (Tier S: no `acceptance.md`).

### REQ-SESS-001 — The quit saves the names

- **When** the window closes, **the window shall** store, per pane and
  in tab-bar order, each tab's folder path **and** the name the user
  gave that tab — the name as stored on the tab, left empty when the
  user gave none. The paths keep the key and shape they have today
  (`panes/<n>/tabs`); the names go beside them, index for index.
- **Nothing else shall** join the restart state: not the active tab, not
  the filter text, not the per-tab history, not the scroll position.
- **While** a quit is vetoed (a viewer stays open), **the store shall**
  stay untouched, as today.

**AC-001** — `test_mainwindow` `tabsAndDividerAreSavedOnClosing`
(extended). Given the left pane on `<tmp>/a` with a second tab added on
`<tmp>/b` and named "Sub" through its double-click (scripted answer),
and the right pane on `<tmp>/b` with its one unnamed tab, when the
window closes, then the store holds the left pane's paths
`{<tmp>/a, <tmp>/b}` with names `{"", "Sub"}` beside them, and the
right pane's paths `{<tmp>/b}` with name `{""}` — the paths exactly the
assertion the test makes today, the names new beside them.

### REQ-SESS-002 — A start brings the names back, everything else as before

- **When** the app starts and the store holds paths and names, **each
  pane shall** show its tabs with the stored names as their texts.
- **While** a stored name is empty, **the pane shall** show the title
  derived from the tab's folder, as now — an empty name stays empty.
- **The restart shall** land on each pane's **last** tab, exactly as
  today — the last tab added is the one shown; the restore does not
  switch to SPEC-WORK-001's first-tab rule, which stays the workspace
  apply's.
- **Where** the settings come from a version before this SPEC (a
  `panes/<n>/tabs` string list with no names beside it), **the reader
  shall** restore the paths with every name empty. A names list that is
  longer than its paths list is ignored past the paths' end; a names
  list that is shorter leaves the remaining tabs unnamed.

**AC-002** — `test_mainwindow`
`anOldSettingsFileRestoresUnnamedAndAMismatchZipsByIndex` (the
missing-key stage). Given a store in the pre-SPEC shape —
`Settings::setTabPaths(0, {<tmp>/a, <tmp>/b})` and
`setTabPaths(1, {<tmp>/b})` written and no names key anywhere — when a
fresh `MainWindow` is built on it, then the left pane holds the two
tabs with texts "a" and "b", derived from the folders, the right pane
one tab with text "b", and every `tabStates()` title reads as empty.

**AC-003** — the same test function (the mismatch stages). Given the
same paths with a names list longer than them —
`Settings::setTabNames(0, {"X", "Y", "Z"})` — when a fresh `MainWindow`
is built, then the left pane's texts are "X" and "Y" with exactly those
titles stored and the third name is dropped; and given a names list
shorter than the paths — `{"X"}` — then the first tab shows "X" and the
unnamed second falls back to its folder's own name "b".

**AC-004** — `test_mainwindow` `tabsAndDividerAreSavedOnClosing`
(extended). Given the restart of AC-001's store, when the left pane's
tab texts are read, then the unnamed first tab shows "a" — the folder's
own name, not an empty text — and the second shows "Sub".

**AC-005** — `test_mainwindow` `tabsAndDividerAreSavedOnClosing`
(extended). Given the restart of AC-001's store, when the panes settle,
then the left pane's directory is `<tmp>/b` — its last tab, as the test
asserts today.

**AC-006** — `test_panewidget` `setTabTitleNamesAndUnnamesATab`. Given
a pane with two tabs, when `setTabTitle(1, "Cellar")` is called, then
the second tab's text is "Cellar" and its state carries that title; when
`setTabTitle(1, "")` is called, then the text falls back to the folder's
own name and the stored title is empty; when `setTabTitle` is called
with an index outside the bar, nothing changes.

### REQ-SESS-003 — What the store round-trips

- **The store shall** round-trip a name through the settings format's
  escaping: a name holding characters the INI format escapes, such as a
  comma or an equals sign, is written to disk and read back unchanged —
  proven against the file on disk with a `sync()` and a fresh
  `QSettings` over the same file, not against the process's cached
  object.
- **Where** a settings file written by this version is read by the
  version before it, **the older version shall** still restore the
  folders: it reads `panes/<n>/tabs`, which keeps its shape and
  meaning, and never looks at the names key. It loses the names, not
  the folders.

**AC-007** — `test_mainwindow` `aTabNameRoundTripsThroughTheDiskFile`.
Given the left pane's second tab named `a, b = c` and the window closed,
when the store is `sync()`-ed to disk and a fresh `QSettings` opened on
the same file reads `panes/0/tabNames`, then it is `{"", "a, b = c"}`;
and when a fresh `MainWindow` is built on that store, then the second
tab's text is exactly `a, b = c`.

### Acceptance summary

| AC | Requirement | Test | Status |
|---|---|---|---|
| AC-001 | REQ-SESS-001 | `test_mainwindow` `tabsAndDividerAreSavedOnClosing` (extended) | planned |
| AC-002 | REQ-SESS-002 | `test_mainwindow` `anOldSettingsFileRestoresUnnamedAndAMismatchZipsByIndex` (missing-key stage) | planned |
| AC-003 | REQ-SESS-002 | `test_mainwindow` `anOldSettingsFileRestoresUnnamedAndAMismatchZipsByIndex` (mismatch stages) | planned |
| AC-004 | REQ-SESS-002 | `test_mainwindow` `tabsAndDividerAreSavedOnClosing` (extended) | planned |
| AC-005 | REQ-SESS-002 | `test_mainwindow` `tabsAndDividerAreSavedOnClosing` (extended) | planned |
| AC-006 | REQ-SESS-002 | `test_panewidget` `setTabTitleNamesAndUnnamesATab` | planned |
| AC-007 | REQ-SESS-003 | `test_mainwindow` `aTabNameRoundTripsThroughTheDiskFile` | planned |

## §D Constraints

- `QSettings` is the only persistence. No JSON file, no second
  mechanism, no schema version key: a missing `tabNames` key reading as
  "no names" **is** the migration story, the way a missing `workspaces`
  key reads as an empty list (SPEC-WORK-001).
- `panes/<n>/tabs` keeps its key, its shape (a `QStringList`) and its
  meaning. The names live in a new key beside it — never inside it — so
  the older version keeps the folders whatever file it reads (§B; the
  layout is justified in `plan.md` §B, the decision most likely to
  change).
- No new source file, no new test program, no `CMakeLists.txt` change,
  no `resources/` change.
- The restore goes through the pane's existing `addTab`, plus a small
  title setter; `setTabStates` is not put on the restart path — its
  first-tab rule is the workspace apply's, pinned by SPEC-WORK-001's
  AC-005 and AC-006, and the restart keeps its own last-tab rule.
- Both test programs keep the `Settings::storeIn(<temp>)` +
  `init()`-clears-the-store pattern; a tab is named in a test through
  the existing `nameTab` helper, never by reaching into the pane's
  private `Tab`.
- Qt 6.5 minimum; nothing version-gated is used.

## §E Out of Scope ("What NOT to build")

### Out of Scope — the rejected alternative
- Remembering the last opened workspace and applying it at start. The
  owner was offered this alongside the chosen fix and rejected it on
  2026-12-05: the restart state brings back what was open, names
  included; a workspace the user opened simply stays open until they
  move away from it. No "restore last workspace" key, no start-time
  apply, no setting to switch between the two behaviours.

### Out of Scope — what the restart state stores
- The active tab index (the restart keeps landing on the last tab, as
  today); the filter text; the per-tab history; the scroll position; the
  active pane; the sort and view switches. The restart state is the two
  panes' folder paths and tab names, nothing else.

### Out of Scope — the workspaces and other SPECs' work
- Any change to what a workspace stores or how it is applied
  (SPEC-WORK-001 stays as it is; opening a workspace still shows the
  first tab). Everything of TABS-001 (tab lock, keep open, drop on a
  tab, reopen closed tab) — TABS-001 may grow the restart state later,
  but nothing of it is built here; no change to `FileView`, `FileModel`,
  `FileProxyModel`, `FileClipboard`, `OperationRunner`, `FileOps`, the
  function-key row, the menus or any shortcut.

### Out of Scope — naming UI
- Any new way to name a tab (the double-click stays the only one), any
  dialog or menu entry around restoring, and any question asked at
  start: the restore is silent, as it is today.

## §F References

- `plan.md` — the key layout decided first, the `Settings` signatures,
  the restore mechanism weighed (`setTabStates`-then-last vs
  `addTab`-plus-titles), the file inventory at `127ae9a`, the test plan,
  hazards, MX tags.
- `spec-compact.md` — the one-page shape of this SPEC.
- SPEC-WORK-001 (`spec.md`, `research.md`, `plan.md`) — the document
  model, the `workspaces/items` storage precedent, the `TabState` /
  `tabStates()` / `setTabStates()` evidence, and the known gap this SPEC
  closes (its §F "the session restore").
- `.moai/project/structure.md` §State Persistence — the key table the
  sync phase extends.
