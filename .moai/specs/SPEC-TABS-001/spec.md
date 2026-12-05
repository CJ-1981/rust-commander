---
id: SPEC-TABS-001
title: "Tab lock, keep open, drops and drags on tabs"
version: "1.0.0"
status: implemented
created: 2026-12-05
updated: 2026-12-05
author: CJ-1981
priority: P2
phase: "v0.3.1 target"
module: "src/panels"
lifecycle: spec-anchored
tier: M
tags: "tabs, panes, drag-drop, settings, ui"
---

# SPEC-TABS-001 — Tab lock, keep open, drops and drags on tabs

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase) |
| 2026-12-05 | MoAI (orchestrator) | 0.2.0: the owner approved the plan at the plan review — Tier M kept, a lock pins to one folder (§B of the plan), all seven requirements with the probe first; `acceptance.md` (sixteen criteria, the Tier M ceiling, over 21 tests) and `spec-compact.md` written; Tier M is the owner's decision (the list is 18 files, 19 with `README.md`, over the table's 15-file line; about 450 lines); plan audit 1: FAIL at 0.94 on three defects, see `progress.md` |
| 2026-12-05 | MoAI (orchestrator) | 1.0.0: implemented on `WT-tab-menus`, merged to `main` (`efb7a99`); all 16 criteria pass (66 / 55 / 19 on the merged tree), sync audit PASS (94/100), the owner's hand check on macOS |

## §A Overview

Rust Commander's tabs can be opened, renamed, dragged into order and
closed. Around them the app has a gap that shows every day: a tab that
should stay on one folder is navigated away from like any other; a tab
with a job to do closes with the rest; a wrong click on "×" loses a tab
for good; and to put files into another tab's folder, the user has to
switch to it first.

This SPEC closes that gap in the tabs of a pane, and nothing outside
them. A tab gets a **context menu** (it has none today) with:

- **Lock tab.** A locked tab stays on its folder. Any move to another
  folder — typed path, tree, favorites, Up, Home, a folder opened in the
  list — opens that folder in a **new tab right after** the locked one.
- **Keep tab open.** A kept tab has no "×" and ignores Close tab and
  Close other tabs. Only the menu's tick lets it go.
- **Close other tabs**, which respects the kept ones.
- **Reopen closed tab** (also `Ctrl+Shift+W`, in the File menu): the last
  tab the user closed comes back, with its name and its ticks.

Two drag behaviours join them, on the tab bar of either pane:

- **Files dropped on a tab** go into that tab's folder, by the same rule
  as a drop on the file list: Ctrl copies, Shift or Alt moves, a drag
  from this app asks, a drag from another program copies.
- **A drag held over a tab** switches to it after a moment.
- **A tab dragged from one pane's bar into the other pane** moves there;
  with Ctrl held it is copied and the first pane keeps it.

### Problem statement

As the user, I want to pin a tab to its folder and keep a tab from
closing, to put files into another tab without switching to it, and to
get a tab back that I closed by mistake, so that tabs fit how I work
instead of all behaving the same.

### Goals

- A tab carries two ticks the user sets: locked, kept open. They show on
  the tab and come back after a restart.
- One context menu on a tab holds every tab command.
- A drop on a tab lands in the tab's folder and follows the existing
  copy-or-move rule, written once.
- A closed tab can be reopened, last closed first, ten deep per pane.
- A tab moves to the other pane by dragging it there; Ctrl copies it.
- The last tab of a pane still cannot be closed, and nothing in this SPEC
  changes how tabs are added, renamed or reordered today.

> **Owner's decisions, plan review of 2026-12-05.** No interview was run
> (the brief was precise enough, clarity 8/10); the decisions were put
> to the owner in full at the plan review and all four were confirmed as
> recommended: Tier M (the file count said L), a locked tab is pinned to
> one folder, and all seven requirements stay, with the Qt probe (M0)
> before the drag work. The choices not asked about — the pin that
> replaces the "×", the closed list in memory, `Ctrl+Shift+W`, the
> menu's items — went with the approved plan.

## §B Background

- A tab is `PaneWidget::Tab {path, title, history, position}`
  (`src/panels/PaneWidget.h:175-180`); no flag exists. The bar is a plain
  `QTabBar` (`PaneWidget.h:242`), movable; the "×" on each tab is the
  pane's own `QToolButton` (`PaneWidget.cpp:687-705`). There is no
  context menu on a tab (`showContextMenu` is wired to the file view only,
  `:385`).
- `showFolder` is the one funnel that changes a tab's folder
  (`PaneWidget.cpp:766-786`); every road to another folder ends there,
  Back and Forward excepted (`:813-843`).
- `closeTab` refuses while fewer than two tabs exist (`:710`) and destroys
  the tab: nothing remembers a closed one.
- The copy-or-move rule for a drop is in `FileView::dropEvent`
  (`src/panels/FileView.cpp:920-954`, the decision at `:941-944`); the
  work is done in `PaneWidget::dropped` (`PaneWidget.cpp:1390-1428`). The
  tab bar takes no drop and there is no hover timer anywhere.
- The stored tabs are a list of folder paths under `panes/<n>/tabs`
  (`Settings.cpp:91-99`), written at quit. `SPEC-SESS-001` (a draft) grows
  that to paths plus names; this SPEC adds the two ticks in the same
  shape.
- No lock or pin icon ships with the app (37 Lucide icons,
  `resources/resources.qrc`).
- Evidence with line numbers: `research.md`, read at `cce646d`.

## §C Requirements (GEARS)

Delta markers: `[MODIFY]` `PaneWidget`, `FileView`, `Settings`,
`MainWindow`, `Theme`, `resources/resources.qrc`, `CMakeLists.txt`,
`tests/panewidget.cpp`, `tests/mainwindow.cpp`, `tests/fileview.cpp`;
`[CREATE]` `src/panels/TabBar.{h,cpp}`, `resources/icons/lock.svg`,
`resources/icons/pin.svg`. No new test program, no new dependency.

Acceptance summary (Given-When-Then in `acceptance.md` §D — sixteen
criteria over 21 tests; none run yet):

| AC | REQ | test program · tests | status |
|---|---|---|---|
| AC-001 | 002 | panewidget · aLockedTabOpensAnotherFolderInANewTab | planned |
| AC-002 | 002 | panewidget · lockingKeepsTheTabOnOneFolder | planned |
| AC-003 | 003 | panewidget · aKeptTabRefusesToClose | planned |
| AC-004 | 001, 002, 003 | panewidget · theTabMenuTogglesLockAndKeep, theTabMenuGreysWhatItCannot | planned |
| AC-005 | 004 | panewidget · closeOthersSparesTheKeptTabs | planned |
| AC-006 | 004 | panewidget · aClosedTabComesBackWithItsNameAndTicks, theClosedListHoldsTen, aWorkspaceApplyLeavesTheClosedList | planned |
| AC-007 | 004, 001 | mainwindow · reopenClosedTabHasItsKey | planned |
| AC-008 | 002, 003 | mainwindow · lockedAndKeptTabsSurviveARestart, anOldSettingsFileHasNoTicks | planned |
| AC-009 | 005 | fileview · theDropRuleIsOneFunction | planned |
| AC-010 | 005 | panewidget · aFileDropOnATabLandsInItsFolder | planned |
| AC-011 | 005 | panewidget · aTabDropFollowsTheModifiers | planned |
| AC-012 | 005 | panewidget · aFolderDroppedOnItsOwnTabDoesNothing | planned |
| AC-013 | 006 | panewidget · aDragHeldOverATabSwitchesToIt, aDragMovingToAnotherTabRestartsTheWait | planned |
| AC-014 | 007 | panewidget · aTabDroppedOnTheOtherPaneMovesThere | planned |
| AC-015 | 007 | panewidget · aTabDroppedWithCtrlIsCopied | planned |
| AC-016 | 007 | panewidget · theLastTabIsNotMovedToTheOtherPane | planned |


### REQ-TABS-001 — The context menu of a tab

**When** the user right-clicks a tab, the system **shall** show a menu
for that tab: New
tab, Rename…, Lock tab, Keep tab open, Reopen closed tab, Close tab,
Close other tabs. Lock tab and Keep tab open are ticked when the tab is
so; Reopen closed tab is disabled when nothing was closed in that pane;
Close tab and Close other tabs are disabled while the pane has one tab.

**Where** a command in this menu needs a dialog, the system **shall** use
the pane's `Dialogs` the way `renameTab` does today, so tests answer it
from a script.

### REQ-TABS-002 — Lock a tab

**When** a locked tab is asked to show another folder — by the path bar,
the tree, a folder opened in the list, Up, Home, favorites, volumes, the
command line — the system **shall** leave the
locked tab on its folder and show the other folder in a new, unlocked,
not-kept tab placed right after the locked one, which becomes the current
tab.

**While** a tab is locked, the system **shall** keep it on exactly one
folder: at the moment it is locked its history is cut down to the folder
shown, so Back and Forward have nothing to offer and do nothing.

**When** the user unlocks a tab, the system **shall** leave it on its
folder with its history as it was; only later moves are recorded again.

**Where** a tab is locked, the system **shall** show a lock icon on the
tab, before the "×", and **shall** still allow the tab to be renamed,
dragged into order and closed.

### REQ-TABS-003 — Keep a tab open

**Where** a tab is kept open, the system **shall** show a pin in place of
its "×", and **when** Close tab (`Ctrl+W`, the File menu) or Close other
tabs asks for it, the system **shall** not close it. The other tabs close
as asked.

**When** the user clicks the pin, the system **shall** untick Keep tab
open and show the "×" again.

**Where** a pane has one tab and it is kept open, the system **shall**
behave as today: the last tab stays.

### REQ-TABS-004 — Close other tabs and reopen a closed tab

**When** the user chooses Close other tabs, the system **shall** close
every other tab of the pane that is not kept open, leave the current tab
current, and put each closed tab on the pane's closed list.

**When** a tab is closed by the user — its "×", Close tab, Close other
tabs — the system **shall** put its folder, name and both ticks on the
pane's closed list, newest last, and **shall** drop the oldest beyond ten.

**When** the user chooses Reopen closed tab, the system **shall** add a
tab right after the current one, make it current, and give it back its
folder, name and ticks; **where** the folder no longer exists, the system
**shall** add it anyway, as the restart does today, without a dialog.

**Where** a pane's tab set is replaced by a workspace (`setTabStates`),
the system **shall** leave the closed list as it is.

### REQ-TABS-005 — Files dropped on a tab

**Where** a drag that carries files is held over a tab of either pane,
the system **shall** highlight that tab; **when** the files are dropped
on it, the system **shall** copy or move them into the tab's folder by the
rule the file list uses today: Ctrl copies, Shift or Alt moves, a drag
from this app without a modifier asks Copy here or Move here, a drag from
another program without a modifier copies.

**Where** the drop happens, the system **shall** not switch to that tab
and not change which pane is active.

**When** the drop would put a folder into itself or into something inside
it, the system **shall** refuse it as the file list refuses it today
(`FileView::dropIsPossible`): nothing moves, nothing is copied.

### REQ-TABS-006 — A drag held over a tab switches to it

**While** a drag that carries files is held over a tab of either pane,
the system **shall** make that tab current once the drag has rested on it
for 600 ms, and **shall** restart the wait when the drag moves to another
tab.

**When** the drag leaves the bar or is dropped, the system **shall** stop
waiting.

**Where** the switch happens, the system **shall** not change which pane
is active.

### REQ-TABS-007 — A tab dragged to the other pane

**When** the user presses a tab and drags the pointer out of its bar, the
system **shall** start a drag that carries the tab (and no file urls), so
that nothing but the other pane takes it.

**When** the tab is dropped on the other pane — its bar or its file list
— the system **shall** remove it from the first pane and insert it in the
other at the tab under the pointer, or at the end when the pointer is
below the bar; the tab **shall** keep its folder, name, history and ticks
and **shall** become current there.

**When** Ctrl is held at the drop, the system **shall** copy instead: a
new tab with the same folder, name and ticks in the other pane, the first
pane unchanged.

**Where** the drag ends anywhere else — its own pane, outside the window,
or cancelled — the system **shall** change nothing.

**Where** a pane has one tab, the system **shall** not move it; a copy is
still allowed.

## §D Constraints

- Qt 6.5+, C++20, no new library. The two icons are Lucide SVGs (ISC),
  like the 37 shipped.
- The copy-or-move rule is written once: `FileView::dropEvent` and the
  tab bar call the same helper.
- The run starts from a `main` that carries `SPEC-WORK-001` and
  `SPEC-SESS-001`, and waits for `SPEC-THUMB-001` (`plan.md` §0).
- Tests stay in the three existing programs and run offscreen.

## §E Non-Functional Requirements

- A drop on a tab does what the same drop on the file list does, as fast.
- The hover wait is one named constant, so tests can shorten it.
- A locked and a kept tab are told apart at a glance in every colour
  scheme: by the icon, not by colour alone.
- A restart with an old settings file shows no locked and no kept tab.

## §F Out of Scope (What NOT to build)

### Out of Scope — workspaces

- The ticks in a saved workspace: a workspace stores folder and name
  (`SPEC-WORK-001`), not locked or kept.

### Out of Scope — the restart

- The closed list after a restart: it lives in memory.
- Tab names at a restart: `SPEC-SESS-001`, which sets the stored shape
  the two ticks follow.

### Out of Scope — more drop targets

- Drops on the empty part of the bar or the "+" button (a new tab with
  that folder).
- Dropping files on a tab of the same pane as a move between tabs.
- Spring-loaded folders, and a copy-or-move label on the drag
  (`roadmap.md`, "Drag and drop").

### Out of Scope — windows and settings

- Dragging a tab out of the window into a new window; tearing a pane
  off.
- A setting for the hover time; a colour for a locked tab.

## §G References

- Brief: `.moai/plans/roadmap.md` § "TABS-001".
- `research.md` (this folder), read at `cce646d`.
- `SPEC-WORK-001/spec.md` §F, which hands the stored tab state to this
  SPEC; `SPEC-SESS-001/spec.md` (draft, in the `WT-work-spaces`
  worktree).
- `plan.md`, `acceptance.md`, `spec-compact.md` (this folder).
