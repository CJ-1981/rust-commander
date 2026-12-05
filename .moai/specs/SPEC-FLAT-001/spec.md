---
id: SPEC-FLAT-001
title: "Flat view and Find big files"
version: "0.1.1"
status: planned
created: 2026-12-05
updated: 2026-12-05
author: MoAI (orchestrator)
priority: P2
phase: "v0.3.1 target"
module: "src/panels/FlatModel, src/panels/PaneWidget, src/tools/FileSearch"
lifecycle: spec-anchored
tags: "flat-view, branch-view, find-big-files, recursive-walk, filesearch, panewidget, non-folder-listing"
tier: L
depends_on: [SPEC-THUMB-001, SPEC-COLS-001]
---

# SPEC-FLAT-001 — Flat view and Find big files

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase), on the roadmap brief with recommended defaults in place of the interview; independent plan audit not yet run |
| 2026-12-05 | MoAI (orchestrator) | Revision after plan-audit iteration 1 (FAIL 0.94; report `.moai/reports/plan-audit/SPEC-FLAT-001-review-1.md`): findings applied in place; citations re-pinned to `main` at `9bdc7f4` (SPEC-COLS-001 and SPEC-TABS-001 merged, SPEC-THUMB-001 still on its branch) and the "before" test totals re-measured |

## §A Overview

A pane of the file manager shows one thing and one thing only: the
contents of the folder its tab names. To see the files of a whole tree
at once — or to find where the space has gone — the user has no way
in: the search tool opens a window whose rows open and copy as text,
but are not files the pane can work on.

This SPEC gives a pane two ways to show such a list, both entered from
the Go menu and from the pane's context menu (including the context
menu of an empty list):

- **Flat view.** Every file in the folder shown and in all its
  subfolders, in one list, each row saying where its file is. The list
  stops at 20,000 files and says so. Files inside app bundles and
  packages are not listed. It ends with `Esc`, or when the pane goes
  to another folder.
- **Find big files.** Every file in the folder and below that is at
  least a size the user chooses, biggest first, the same location
  column. The chosen size is remembered for the next time.

In both, **the results are files**: they select and mark as a folder's
list does, answer the quick search, the live filter and the show-hidden
switch, open with their applications, and take copy, move, trash,
rename, drag and the context menu. Deleting or moving a file whose own
folder is not the one shown works on the file's absolute path and
leaves the list truthful when the work is done.

The walk runs off the GUI thread; results arrive while it goes and it
can be stopped. The path bar, the tabs and the folder tree keep
showing the folder; a paste lands in the folder shown; the other pane
is untouched.

### Problem statement

As the user, I want a pane to show me every file under the folder it
stands in — or just the big ones, biggest first — as a list of files I
can work on exactly like a folder's list, so that finding and cleaning
up a tree happens in the pane, not in a window and not folder by
folder.

### Goals

- One decision, made and defended: how a pane shows a list that is not
  a folder — the seam the file basket, whole-machine search, archive
  browsing and server folders all wait on.
- Results that behave, row for row, like a folder's list: nothing in
  the pane's operations needs to know where a row's file lives.
- A walk that is bounded (cap, depth, no bundles, no link loops) and
  alive (off the GUI thread, progressive, stoppable).
- A pane that never turned either mode on behaves, to the pixel, as
  today.

## §B Background

- The pane's list is the custom `FileModel` over `FileEntry` records,
  not `QFileSystemModel` (`src/panels/FileModel.h:15-27`, `:54-73`);
  one `FileProxyModel` sits between it and the `FileView`
  (`PaneWidget.cpp:226`), doing the show-hidden and live filter
  (`FileProxyModel.cpp:89-105`) and the sort (`:107-159`), reaching its
  source through `qobject_cast<FileModel *>`
  (`FileProxyModel.cpp:19-21`).
- The pane's operations read **paths** from the view
  (`PaneWidget.cpp:469-477`) and hand them to `OperationRunner`
  (`:1528-1553`, `:1641-1657`, `:1773-1846`) or `Shell::open`
  (`:419-434`, `:1415-1435`); the one gate is
  `showsTheFoldersRows()` — the listing is that of the folder shown
  (`:464-467`); it reads the pane's folder model (`m_model`, ctor
  `:218`), not the proxy's source. Nothing in `FileOps` depends on a
  current folder (`src/ops/FileOps.h:92-103`).
- Every navigation ends in `loadTab()` (`:1246-1271`) — `showFolder`,
  `goBack`, `goForward`, `addTab`, `closeTab`, `setTabStates` all reach
  it (`:1242`, `:1283`, `:1299`, `:775`, `:937`, `:983`); `Esc` in the
  list is already a pane signal (`FileView.cpp:741-743`,
  `PaneWidget.cpp:435-441`); after any operation,
  `OperationRunner::finished` refreshes both panes
  (`MainWindow.cpp:177-180`).
- The walk exists: `FileSearch::search` is stoppable, capped,
  breadth-first, link-safe, and calls back on its worker
  (`src/tools/FileSearch.h:17-147`); the batch-arrival pattern exists
  in `SearchWindow` (`SearchWindow.cpp:39`, `:212-217`, `:529-545`).
  Nothing skips bundles (`FileSearch.cpp:389-425`); the app's package
  rule is `QFileInfo::isBundle()` (`PaneWidget.cpp:165-170`).
- The four places in `FileView` that assume the compile-time column
  count (`FileView.cpp:453`, `:960`, `:989`, `:1014` — still
  compile-time on `main` and on `WT-thumb-images`) and the give-way
  chain of `updateColumns` (`:508-530`, with the chosen-columns
  machinery of SPEC-COLS-001) are what a fifth column touches;
  SPEC-COLS-001 is merged (`7e5cc5d`) and its chain is what §0
  composes with; SPEC-TABS-001 (merged, `efb7a99`) moved the pane's
  funnel call sites and touched the same files; SPEC-THUMB-001
  reworks the view's look on its branch and merges before this run
  starts.
- Evidence with file:line: `research.md` (§1-§8); test baselines
  measured offscreen (`research.md` §6, re-measured at the revision).

## §C Requirements (GEARS)

Delta markers: `[ADD]` `src/panels/FlatModel.{h,cpp}`,
`tests/flatmodel.cpp`, `resources/icons/list-tree.svg`,
`resources/icons/arrow-down-wide-narrow.svg`; `[MODIFY]`
`src/panels/FileModel.{h,cpp}`, `FileProxyModel.cpp`, `FileView.{h,cpp}`,
`PaneWidget.{h,cpp}`, `src/app/MainWindow.{h,cpp}`, `Settings.{h,cpp}`,
`src/tools/FileSearch.{h,cpp}`, `resources/resources.qrc`,
`CMakeLists.txt`, and the test programs `filesearch`, `fileview`,
`panewidget`, `mainwindow`.

- **REQ-FLAT-001** — When the user opens the Go menu or the context
  menu of a pane's list, empty or not, the app shall offer *Flat view*
  and *Find big files* for the pane the menu belongs to; either shall
  be enterable whenever that pane shows a folder, and entering one
  while the other is shown shall leave only the new one.
- **REQ-FLAT-002** — While a pane shows the flat view of its folder,
  the pane's list shall hold every file in that folder and in its
  subfolders — files only, no folder rows — each with the name, size,
  type and modified date the list shows anywhere, and shall stop
  listing at 20,000 files, saying in the pane that it stopped there.
- **REQ-FLAT-003** — The walk behind the flat view shall not look
  inside app bundles and packages, and the files they contain shall
  not appear in the list; where the running platform knows no bundles,
  nothing shall be skipped.
- **REQ-FLAT-004** — The flat walk shall run off the GUI thread; its
  results shall arrive in the list while it goes, and the pane shall
  keep answering — keys, clicks, sorting — while the walk runs.
- **REQ-FLAT-005** — When the user presses `Esc` in a pane showing a
  flat list, or the pane goes to another folder by any road
  (navigation, tab change, history, a workspace apply), the pane shall
  leave the flat list at once, stop the walk, and show its folder's
  own listing again; `Ctrl+R` while a flat list is shown shall re-run
  the walk instead.
- **REQ-FLAT-006** — While a flat list is shown, the pane's list shall
  show an *In folder* column saying where each file is: the file's
  folder as a path relative to the folder shown, its whole path in the
  tooltip; sorting by that column shall follow the text regardless of
  case, and a folder's own list shall not show the column.
- **REQ-FLAT-007** — While a flat list is shown, the list shall select,
  mark and walk as a folder's list does — plain, Ctrl and Shift
  clicks, the sweep, the rubber band, `Insert` and `Space`, the arrows,
  `Home` and `End`, the quick search — and the live filter and the
  show-hidden switch shall narrow it as they narrow a folder's list.
- **REQ-FLAT-008** — While a flat list is shown, its rows shall take
  what files take: opening with their application (`Enter`, a
  double-click, the Open button) and view and edit, copy, cut and
  paste, copy to and move to the other pane, trash and delete for
  good, rename, drag to the other pane and to other applications, the
  context menu with the window's actions, Select group and
  properties — each behaving as it does on a folder's rows.
- **REQ-FLAT-009** — When a flat row's file is trashed, deleted or
  moved, the work shall be done on the file's absolute path wherever
  its folder lies; when the operation is over, the flat list shall be
  brought up to date — the files gone from it are gone from the list,
  and the cursor and the marks come back by path as far as the files
  are still listed.
- **REQ-FLAT-010** — When Find big files is entered for a pane, the
  pane's list shall hold every file in the folder and below whose size
  is at least the chosen size, biggest first, with the same *In
  folder* column and the same list and file behaviours as the flat
  view.
- **REQ-FLAT-011** — When Find big files is entered, the pane shall
  ask for the smallest size, offering the size remembered from the
  last time; the answer shall be read in plain bytes with `k`, `M` and
  `G` understood, a reading that cannot be understood shall be told
  and shall not enter the mode, and an accepted size shall be
  remembered for the next time and the next start.
- **REQ-FLAT-012** — Neither mode shall be stored: every pane starts
  showing a folder, as today; the two panes decide separately; and a
  pane whose modes were never used shall look and behave, to the
  pixel, as it does today.
- **REQ-FLAT-013** — When a flat list arrives it shall be ordered by
  name, as a folder's list is, and a big-files list biggest first; the
  header clicks shall re-order either list by any column, without the
  folders-first rule (there are no folders in it).
- **REQ-FLAT-014** — While a flat walk runs or a flat list stands, the
  pane's status line shall say what the list is: the count of files,
  that the walk is going, and how it ended — at the cap, stopped, or
  through.
- **REQ-FLAT-015** — While a flat list is shown, the pane's path bar,
  its tabs and its folder tree shall keep showing the pane's folder, a
  paste shall land in that folder, and the other pane shall show and
  work as always.

## §D Constraints

- No new dependency; the Qt floor stays 6.5 (`CMakeLists.txt:10`,
  `:17`); the walk rides `FileSearch`, which uses
  only `std::filesystem` and Qt Core.
- The list stays the custom model stack: `FileView` stays the pane's
  one view class; no second view, no `QListView` (the THUMB-001
  constraint, kept).
- The flat model is a `FileModel` subclass speaking the same contract;
  `FileProxyModel`'s shape is unchanged (its `lessThan` gains the
  location branch only). The interface-protocol variant is the
  recorded extension path for sources that are not files on disk
  (`plan.md` §B), not built here.
- The walk is bounded: the 20,000 cap through `FileSearch::maxResults`,
  its own depth cap and link rule (`FileSearch.cpp:22`, `:423-425`),
  the bundle skip (REQ-FLAT-003), and one walk thread per pane.
- Nothing is stored for the modes themselves; the only new stored
  value is the remembered big-file size.
- `main` moves under this plan: SPEC-COLS-001 and SPEC-TABS-001 are
  merged and their code is what the plan's citations name
  (`plan.md` §0); SPEC-THUMB-001 merges from `WT-thumb-images` before
  the run starts; SPEC-UNDO-001 is running on `WT-undo-history` and
  touches `PaneWidget`, `MainWindow` and `tests/panewidget.cpp`
  beside this SPEC. Every cited line is re-read at the start of the
  run (`plan.md` §0, §L H-1).
- Tier L budget: 15 requirements, 15 acceptance criteria; ceilings 25
  and 25.

## §E Non-Functional Requirements

- The GUI thread never walks: the walk runs on one thread of the
  flat model's own pool; the GUI thread only takes batches (the
  `SearchWindow` shape, at most every 100 ms) and repaints.
- One walk per pane at a time; entering again, leaving, navigating or
  closing the pane stops the walk at its next look at the stop flag
  (every folder, every 256 entries, `FileSearch.cpp:27`).
- Memory: the list holds `FileEntry` records only — 20,000 rows of a
  few hundred bytes; no pictures, no content reads. Files are never
  opened by the walk; size and date are the metadata the listing
  already carries.
- A folder of 500 files under ten subfolders is fully listed with no
  time promised; liveness is bounded in `acceptance.md` (a listing
  that arrives while the pane keeps answering), not in seconds.

## §F Acceptance Criteria (summary)

Detailed Given-When-Then scenarios: `acceptance.md`. Every REQ is
covered by at least one AC and every AC traces to REQs.

| AC | Requirement | Test | Status |
|---|---|---|---|
| AC-001 | REQ-FLAT-001 | `test_mainwindow` `theGoMenuAndTheContextMenuOfferFlatAndBigFiles` | pending |
| AC-002 | REQ-FLAT-002 | `test_flatmodel` `theFlatListHoldsEveryFileUnderTheFolder` | pending |
| AC-003 | REQ-FLAT-003 | `test_filesearch` `theWalkSkipsWhatBundlesHold`, `test_flatmodel` `bundlesAreNotLookedInto` | pending |
| AC-004 | REQ-FLAT-004 | `test_flatmodel` `resultsArriveWhileTheWalkGoes` | pending |
| AC-005 | REQ-FLAT-005, REQ-FLAT-009 | `test_panewidget` `escAndNavigationEndTheFlatList`, `aRefreshRewalksTheFlatList` | pending |
| AC-006 | REQ-FLAT-006 | `test_flatmodel` `theInFolderColumnSaysWhereEachFileIs`, `test_fileview` `aFiveColumnSourceMarksAndOutlinesWholeRows`, `test_fileview` `aFolderListNeverShowsTheLocationColumn` | pending |
| AC-007 | REQ-FLAT-007 | `test_panewidget` `theFlatListSelectsMarksFiltersAndQuickSearches` | pending |
| AC-008 | REQ-FLAT-008 | `test_panewidget` `theFlatResultsOpenCopyDragAndTakeTheMenu` | pending |
| AC-009 | REQ-FLAT-009 | `test_panewidget` `trashingAFlatRowUpdatesTheListAndKeepsTheMarks` | pending |
| AC-010 | REQ-FLAT-010, REQ-FLAT-013 | `test_panewidget` `bigFilesListsTheBiggestFirst` | pending |
| AC-011 | REQ-FLAT-011 | `test_mainwindow` `bigFilesAsksForTheSizeAndRemembersIt` | pending |
| AC-012 | REQ-FLAT-012, REQ-FLAT-015 | `test_panewidget` `aFreshPaneShowsAFolderAndThePanesDecideSeparately` | pending |
| AC-013 | REQ-FLAT-013 | `test_panewidget` `theFlatListSortsByNameWhileItFills` | pending |
| AC-014 | REQ-FLAT-014 | `test_panewidget` `theStatusLineTellsWhatTheFlatListIs` | pending |
| AC-015 | REQ-FLAT-015 | `test_panewidget` `theFolderFurnitureStaysWhileFlat` | pending |

A retired ID, should the run phase need one, keeps its number and is
marked retired; nothing is renumbered.

## §G Out of Scope

### Out of Scope — other ways to get a tree's files
- The search window's own results (SPEC-SEARCH-001 territory: whole-
  machine search, Spotlight, Recents): the window stays as it is; its
  rows do not become files here.
- A file basket (BASKET-001), a size map or a treemap of the tree,
  folder sizes in the flat list, folder rows in the flat list.
- Navigating INTO a folder row of a flat list (there are none), and
  how a pane would browse inside an archive or a server (ARCH-002,
  SFTP-001): this SPEC decides the seam, not their mechanics.

### Out of Scope — the walk
- Content search, name patterns, date ranges and regular expressions
  in the flat view: the search window has them; the flat view lists
  everything or the big files.
- Following links to folders, walking above the folder shown, a
  deeper-than-default depth, skipping hidden folders when hidden files
  are off (the walk includes hidden files; the show-hidden switch
  decides what is shown, as in a folder's list).
- Progress percentage, time left or a progress dialog: the status line
  tells.

### Out of Scope — the list's furniture
- A second location display: the tab title, the path bar, the tab
  tooltip and the folder tree keep the folder as they do today.
- New columns beyond *In folder*; choosing or reordering columns
  (SPEC-COLS-001's work); remembering the flat view's sorted column.
- Thumbnails or tiles OF the flat list beyond what the THUMB-001
  machinery already gives for free; the combination is not tested
  here.

### Out of Scope — settings and keys
- A settings page for the cap, the default size or the modes; a
  shortcut for Find big files; a per-folder or per-tab memory of the
  modes.
- Undo of what is deleted from a flat list (SPEC-UNDO-001 owns undo).

## §H References

- `research.md` — evidence with file:line, the tree's state, Qt facts
  to confirm, what the four dependent SPECs would reuse.
- `plan.md` — the model-stack decision, the flat model, the pane mode,
  the file-by-file plan, milestones, hazards.
- `acceptance.md` — scenarios and closure gates.
- `.moai/plans/roadmap.md` — the FLAT-001 brief and the briefs of
  BASKET-001, SEARCH-001, ARCH-002, SFTP-001, which wait on the seam
  this SPEC decides.
- `SPEC-THUMB-001` — the view's two looks and the path-based restore
  this SPEC builds beside (in its sync phase; read on
  `WT-thumb-images` until it merges); `SPEC-COLS-001` — the columns
  and the give-way chain this SPEC's fifth column joins (merged into
  `main`, `7e5cc5d`); `SPEC-TABS-001` (merged, `efb7a99`) — the pane
  funnel's current shape and the tab-menu files this SPEC overlaps.
