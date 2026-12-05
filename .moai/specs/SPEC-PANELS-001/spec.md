---
id: SPEC-PANELS-001
title: "Single panel and stacked layout"
version: "0.1.0"
status: planned
created: 2026-12-05
updated: 2026-12-05
author: MoAI (orchestrator)
priority: P2
phase: "v0.3.1 target"
module: "src/app"
lifecycle: spec-anchored
tier: M
tags: "layout, splitter, single panel, stacked, divider, settings, ui"
depends_on: [SPEC-THUMB-001, SPEC-TABS-001, SPEC-COLS-001]
---

# SPEC-PANELS-001 — Single panel and stacked layout

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase), from the roadmap brief and this session's research; the interview could not be run in this session, so the brief's open questions carry recommended defaults marked in `plan.md` |
| 2026-12-05 | MoAI (orchestrator) | Plan audit iteration 1 applied (FAIL, 0.88; `.moai/reports/plan-audit/SPEC-PANELS-001-review-1.md`): the one rule that the active pane is always a shown pane, written against every path (Tab, single-panel swap, the start), two tests added (Tab with one panel; the hide-flip-show-flip-back divider sequence) and nine criteria over fifteen tests; the divider captures pinned to both-panes-shown and the show-half to the orientation in force; every citation re-pinned to `main` `6717231` (TABS-001 and COLS-001 merged under the draft) and the test baselines re-measured (58/66, suite 18) |

## §A Overview

The window shows two panes side by side, always both, always
horizontal. On a narrow window — or a tall one — two lists fight for
the width; a user who wants one folder full-size has no way to get it;
and on a wide screen there is no way to use the height instead. The
divider can be dragged and equalised, and that is the whole of the
window's layout.

This SPEC adds the two missing layouts, with two commands in the View
menu beside **Swap panes**:

- **Second pane** (checkable, `Ctrl+Shift+U`): with it unticked, the
  pane that is *not* being worked in hides and the worked-in pane takes
  the whole splitter. Nothing of the hidden pane is lost — its tabs,
  its folder and its marks stay exactly as they were, and Copy (F5) and
  Move (F6) still fill it. Ticking it again brings the pane back where
  it was, with the divider the two panes had before.
- **One under the other** (checkable): lays the two panes out
  vertically instead of side by side. The divider drags as before, and
  the double-click gives both panes equal room in either layout.

Both choices, and the divider of the layout in use, are remembered
between starts. A start lands where the last one left off: same
layout, same orientation, same divider, and in a single panel the same
pane hidden, the shown pane active. Every command that acts on panes —
Copy and Move to the other panel, Swap, the function-key row, every
shortcut, the active-pane rule — works unchanged in every layout; in a
single panel Swap brings the pane that was hidden in, in the other's
place, and that pane is the one worked in from then on; Tab with the
other pane hidden stays where it is. One rule holds everywhere: the
pane being worked in is always a shown pane. A saved workspace stays
what `SPEC-WORK-001` made it: a set of tabs; applying one changes no
layout.

The pane count stays two file panes. What this SPEC leaves behind is a
splitter whose panes are addressed by name, never by position — the
door `PREVIEW-001` (roadmap-proposed; no `.moai/specs/` folder yet)
walks through when it sits a preview pane left,
right, between, above or below the panels (research.md §7).

### Problem statement

As the user, I want to work in one panel when it suits me and get the
second back in one step, to lay the two panels one under the other when
the window is tall, and to find the same layout again at the next
start, so that the window fits how I work instead of always being two
equal halves side by side.

### Goals

- One command hides the inactive pane and brings it back with the
  divider it had; the pane being worked in never loses its place.
- A second command lays the panes one under the other and back; the
  divider behaves the same in both orientations, double-click
  included.
- Layout, orientation, divider and the hidden pane all survive a
  restart; a settings file from before this SPEC starts exactly as it
  does today.
- No pane command changes meaning with the layout; a workspace changes
  no layout.
- Nothing else moves: no pane is rebuilt, no tab state is touched, no
  new container is introduced, and the splitter stays the one place a
  pane can be put.

> **Owner's decisions.** No interview was run (this session cannot
> reach the owner); every open choice of the brief carries a
> recommended default, recorded in `plan.md` §B with its alternative
> and put to the owner for the first time at the plan review: what
> Swap does in a single panel (§B-1), the Second pane key (§B-2), no
> key for One under the other (§B-3), that workspaces store no layout
> (§B-4), and leaving the brief's header-drag item out of this SPEC
> (§B-5). The requirements below are written on the recommendations,
> decisive either way.

## §B Background

- The two panes live in one `QSplitter` made horizontal at
  construction (`src/app/MainWindow.cpp:145-147`), filled by the
  central layout above the function-key row (`:155-165`); the panes are
  added by `addPane()` (`:242-256`), which also wires
  `activated`/`stateChanged`/`transferRequested` to the window.
- The divider's double-click is the window's event filter on
  `handle(1)` (`:169`, `:1049-1064`): `setSizes({1, 1})` and the
  following release swallowed. Dragging is the splitter's own; nothing
  in the app moves the divider but `setSizes`.
- Swap is `m_splitter->addWidget(m_splitter->widget(0))` (`:439-442`)
  — by splitter index, not by pane. Pinned by
  `panesCanBeSwappedAndTheDividerReset`
  (`tests/mainwindow.cpp:448-470`), which also pins the equalising
  double-click in the horizontal layout.
- The active pane is `m_active` (`src/app/MainWindow.h:134`), set by
  `setActivePane` (`MainWindow.cpp:826-842`) from the pane's own
  `activated` signal (`src/panels/PaneWidget.cpp:707-716`) — never from
  geometry. Tab (`switchPane`, `:844-848`) toggles `m_left`/`m_right`
  by member — with no look at visibility, which is the hole this
  SPEC's rule closes (§C, REQ-PANELS-006).
- Copy and Move to the other panel: the pane emits
  `transferRequested` (`PaneWidget.cpp:1659-1678`,
  `PaneWidget.h:236`) and the window resolves the other pane by member
  in `transfer` (`MainWindow.cpp:850-866`) — the target's
  `directory()` is used with no visibility check, so a hidden pane is
  already a lawful target.
- Persistence is `QSettings` only. `Settings::saveLayout` writes
  `layout/window` and `layout/divider` (`src/app/Settings.cpp:291-296`)
  once, at quit (`MainWindow.cpp:1147`); `restoreLayout` reads both
  (`Settings.cpp:298-303`), and the constructor restores the divider
  after the tabs are added (`:210-215`), then sets the focus and the
  active pane on the left (`:234-235`). Every setting written when it
  changes has its precedent (favorites, theme, history, and
  `SPEC-COLS-001`'s per-pane columns, merged); a missing key
  reading as the default is the migration story of every store before
  this one (`Settings.cpp:136-138`).
- Workspaces (`SPEC-WORK-001`) are `{name, left, right}` tab lists
  (`src/app/Settings.h:35-40`), applied by replacing both panes' tab
  sets (`MainWindow.cpp:1023-1034`). `SPEC-TABS-001` (merged) grew the
  same entries with the locked/kept ticks only; no layout anywhere in
  the shape.
- `PaneWidget` knows nothing of its neighbours: a plain `QWidget`
  (`src/panels/PaneWidget.h:41-43`) whose parent happens to be the
  splitter; it already lives with a hidden child of its own (the folder
  tree, `src/panels/PaneWidget.cpp:350-380`). **This SPEC changes no
  line of `PaneWidget`** — hiding is done by the window, on the pane
  widget.
- Shortcuts in use are inventoried in `research.md` §9;
  `Ctrl+Shift+U`, `Ctrl+Shift+B`, F9, F11 and F12 are free and
  verified. The two new commands are made without `make`, as
  `a.operations` is (`MainWindow.cpp:544-547`) — menu commands with no
  icon.
- Evidence with line numbers: `research.md`, read at `main` `6717231`
  (re-pinned from `5316d24` after TABS-001 and COLS-001 merged; THUMB-001's
  lines are read on `WT-thumb-images`). The Qt behaviour the layout
  rests on is listed as six **Qt facts** (`research.md` §10) and probed
  at M0 before any edit.

## §C Requirements (GEARS)

Delta markers: `[MODIFY]` `src/app/Settings.{h,cpp}`,
`src/app/MainWindow.{h,cpp}`, `tests/mainwindow.cpp`; `README.md` in
the sync phase. No new file, no new test program, no new icon, no new
dependency, no change to `PaneWidget.{h,cpp}` or to `CMakeLists.txt`.

Acceptance summary (Given-When-Then in `acceptance.md` §D — nine
criteria over fifteen tests; none run yet):

| AC | REQ | test program · tests | status |
|---|---|---|---|
| AC-001 | 001 | mainwindow · theSecondPaneHidesAndTheActivePaneStays, theSecondPaneHasItsKey | planned |
| AC-002 | 002 | mainwindow · bringingTheSecondPaneBackRestoresTheDividerItHad | planned |
| AC-003 | 001, 006 | mainwindow · theHiddenPaneKeepsItsTabsAndStillReceivesTheCopies | planned |
| AC-004 | 003 | mainwindow · theSinglePaneChoiceIsRememberedBetweenStarts, anOldStoreStartsSideBySideWithBothPanes | planned |
| AC-005 | 004, 005 | mainwindow · stackedPutsOneUnderTheOtherAndBackKeepsThePanes, theDividerDoubleClickGivesEqualSizesStacked, hideFlipShowFlipBackKeepsBothDividers | planned |
| AC-006 | 003, 005 | mainwindow · theStackedChoiceAndItsDividerAreRememberedBetweenStarts, theStoreKeepsTheTwoPaneDividerWhileOnePaneIsHidden | planned |
| AC-007 | 006 | mainwindow · paneCommandsActTheSameStacked, swappingInASinglePanelBringsTheOtherPaneIn | planned |
| AC-008 | 007 | mainwindow · applyingAWorkspaceChangesNoLayout | planned |
| AC-009 | 006 | mainwindow · tabWithOnePanelShownStaysWhereItIs | planned |

- **REQ-PANELS-001** — **When** the Second pane command is triggered —
  by its key or its menu entry — **while** both panes are shown, **the
  window shall** hide the pane that is not the active one and **shall**
  keep the active pane working as it is: the same folder, the same
  tabs, the keyboard, and the active mark. **While** a pane is hidden,
  **the window shall** keep its tabs, its folder and its marks exactly
  as they were, and **shall** write the choice to the store at once,
  not at quit.
- **REQ-PANELS-002** — **When** the Second pane command is triggered
  **while** one pane is hidden, **the window shall** show it again
  where it was, **shall** give the pair back the divider of the layout
  then in force — the divider that layout had when the pane was
  hidden, if the layout did not change in between — and **shall**
  leave the pane that was being worked in the active one. **The
  window shall** write the choice to the store at once.
- **REQ-PANELS-003** — **The window shall** remember between starts
  which pane, if either, is hidden. **When** a start happens **while**
  the store says one pane is hidden, **the window shall** show the
  stored pair of panes with only that one hidden, its tabs and folder
  as saved, **shall** make the shown pane the active one with the
  keyboard, and **shall** still save both panes' tabs at quit as the
  restart has always done. **Where** the store comes from a version
  before this one — no key — **the window shall** start with both
  panes shown, as it does today.
- **REQ-PANELS-004** — **When** the One under the other command is
  triggered, **the window shall** lay the two panes out one under the
  other, keeping both panes' state, their folders, the active pane and
  every mark; **when** it is triggered again, **the window shall** lay
  them side by side again and **shall** give the side-by-side pair the
  divider that orientation had before. **The window shall** write the
  choice to the store at once.
- **REQ-PANELS-005** — **While** the panes are one under the other,
  **the divider shall** work as it does side by side: it can be
  dragged, and **when** it is double-clicked **the window shall** give
  both panes equal room, in either orientation. Each orientation
  **shall** keep its own divider position while the window runs, and
  the window **shall** capture a position only while both panes are
  shown, so that showing a hidden pane gives the pair the position of
  the layout then in force. **The window shall**
  remember between starts the divider of the layout it quit in.
  **While** one pane is hidden, **the window shall** keep the stored
  divider the two-pane one it was, so that the next start with both
  panes lands where two panes were last.
- **REQ-PANELS-006** — **While** any layout is in effect, **the window
  shall** act on panes the same way: Copy and Move to the other panel
  shall fill the other pane's folder even while that pane is hidden;
  the function-key row, the shortcuts and the active-pane rule shall
  work unchanged. **While** one pane is hidden, **the window shall**
  keep the active pane the shown one: Tab and Shift+Tab leave the
  active pane and the keyboard as they are, and **when** Swap panes is
  triggered, **the window shall** exchange the two panes — in a single
  panel the exchange brings the pane that was hidden in, in the
  other's place, as the active pane with the keyboard — so that Swap
  always swaps what the user sees and the pane being worked in is
  always a shown pane (`plan.md` §B-1, §C-6, §C-7 and §H-3 record the
  decisions, the rule and its alternative).
- **REQ-PANELS-007** — **While** a workspace is applied, **the window
  shall** change no layout: the orientation, the hidden pane and the
  divider stay as they are, and only the two panes' tabs are replaced,
  as `SPEC-WORK-001` applies them today. **A workspace shall** store no
  layout — not the orientation, not the hidden pane, not the divider
  (`plan.md` §B-4 records the decision and its alternative).

## §D Constraints

- Qt 6.5 minimum (`CMakeLists.txt:17`), C++20, no new library; the Qt
  floor stays where it is — nothing version-gated is used.
- `QSettings` is the only persistence; the two new keys sit beside
  `layout/divider` and a store without them reads as today
  (`research.md` §3).
- No new source file, no new test program, no `CMakeLists.txt` change,
  no `resources/` change: the two commands are made without `make`,
  like `a.operations` (`MainWindow.cpp:544-547`) — no icon.
- `PaneWidget.{h,cpp}` is not modified. The window hides the pane
  widget it already owns; the pane's own event filter, its inner
  splitter and its activation are untouched.
- The five Qt facts of `research.md` §10 are probed at M0 before any
  edit; the restore order of the constructor is written after the
  orientation probe, not before.
- The run starts from a `main` that carries `SPEC-TABS-001` and
  `SPEC-COLS-001` (both merged) and, once it lands, `SPEC-THUMB-001`
  — the one merge still waited for (`depends_on`; `plan.md` §0) — and
  re-reads every cited line first.
- Tests stay in the existing `tests/mainwindow.cpp` and run offscreen.

## §E Non-Functional Requirements

- Toggling either command is one call on the window's widgets and one
  settings write; nothing is rebuilt, no pane is re-created, no folder
  is listed twice.
- The stored divider is written once at quit, as today; the two layout
  choices are written when they change. No new write path, no timer, no
  cache.
- An old settings file behaves exactly as it did: both panes, side by
  side, the saved divider. No migration step exists or is needed.
- The two new commands take no key from a text field: both are
  `Ctrl+Shift` combinations or none, which no field binds.

## §F Out of Scope (What NOT to build)

### Out of Scope — dragging a pane's header

- Moving a pane by dragging its header, in any direction: the brief
  names it; it is left out of this SPEC (`plan.md` §B-5 records the
  decision). `SPEC-TABS-001` is building the pane's drag machinery —
  the `TabBar` drag-out — on the same edge right now; a header drag
  takes that machinery, not a second one.

### Out of Scope — more than two file panes

- A third file pane, tear-off panes, a pane in a second window,
  floating panes. The splitter stays open to a third *widget*
  (`research.md` §7 — what `PREVIEW-001` needs), but this SPEC adds
  none and changes nothing about the pane count.

### Out of Scope — layout presets and per-pane geometry

- Named layout presets; a layout per workspace (REQ-PANELS-007 is the
  opposite: a workspace changes no layout); remembering both
  orientations' dividers across a restart (only the layout quit in
  keeps its divider; the other starts equal); a minimum-size setting
  for a pane.

### Out of Scope — the panes' insides

- The folder-tree splitter inside a pane (its own `m_split`,
  `PaneWidget.cpp:350-380`); the tab bar; the widths of a pane's
  columns; the per-pane view switches (`SPEC-COLS-001`'s columns,
  `SPEC-THUMB-001`'s thumbnails). The layout of the window and the
  layout of a pane are different things.

### Out of Scope — shortcuts beyond the two commands

- Keys for layouts beyond the Second pane recommendation (`plan.md`
  §B-2, §B-3); a shortcut editor for them (`SETTINGS-001`); the
  function-key row gaining buttons for the new commands.

### Out of Scope — other SPECs' work

- Everything of `SPEC-TABS-001` (locks, keeps, drops and drags on
  tabs), `SPEC-THUMB-001` (thumbnails, the tile view, the image
  viewer), `SPEC-COLS-001` (columns), `SPEC-PREVIEW-001` (the preview
  pane itself); no change to `FileView`, `FileModel`, `FileProxyModel`,
  `PathBar`, the viewer, the operations, `main.cpp`, `Theme.cpp`,
  `resources/`, `CMakeLists.txt`.

## §G References

- Brief: `.moai/plans/roadmap.md:275-282` (PANELS-001, M); the
  consumer it plans for: `roadmap.md:304-311` (PREVIEW-001).
- `research.md` (this folder) — the layout, the divider, the active
  pane, the persistence, the coexistence with the branches (THUMB-001
  read on `WT-thumb-images`), the shortcut inventory, the Qt facts,
  read at `main` `6717231`.
- `plan.md`, `acceptance.md`, `spec-compact.md` (this folder).
- `SPEC-WORK-001` — the workspace contract this SPEC keeps (tabs only,
  no layout); `SPEC-OPS-002` — the no-icon menu-command precedent
  (`a.operations`) and the Window menu this SPEC does not join.
- The roadmap's "In progress" row for this SPEC exists
  (`roadmap.md:37`); nothing to add to "Crossing out" (`roadmap.md:445`
  — the proposed ID is the real one).
