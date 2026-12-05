# SPEC-FLAT-001 — Compact (for the run phase)

Full text: `spec.md`, `plan.md`, `acceptance.md`. Runs only after
SPEC-THUMB-001 has merged; re-read every cited line on the run's
`main` first (plan.md §0, §L H-1), and re-measure the §I baselines.

## Requirements

- **REQ-FLAT-001** — When the user opens the Go menu or the context menu of a pane's list, empty or not, the app shall offer *Flat view* and *Find big files* for the pane the menu belongs to; either shall be enterable whenever that pane shows a folder, and entering one while the other is shown shall leave only the new one.
- **REQ-FLAT-002** — While a pane shows the flat view of its folder, the pane's list shall hold every file in that folder and in its subfolders — files only, no folder rows — each with the name, size, type and modified date the list shows anywhere, and shall stop listing at 20,000 files, saying in the pane that it stopped there.
- **REQ-FLAT-003** — The walk behind the flat view shall not look inside app bundles and packages, and the files they contain shall not appear in the list; where the running platform knows no bundles, nothing shall be skipped.
- **REQ-FLAT-004** — The flat walk shall run off the GUI thread; its results shall arrive in the list while it goes, and the pane shall keep answering — keys, clicks, sorting — while the walk runs.
- **REQ-FLAT-005** — When the user presses `Esc` in a pane showing a flat list, or the pane goes to another folder by any road (navigation, tab change, history, a workspace apply), the pane shall leave the flat list at once, stop the walk, and show its folder's own listing again; `Ctrl+R` while a flat list is shown shall re-run the walk instead.
- **REQ-FLAT-006** — While a flat list is shown, the pane's list shall show an *In folder* column saying where each file is: the file's folder as a path relative to the folder shown, its whole path in the tooltip; sorting by that column shall follow the text regardless of case, and a folder's own list shall not show the column.
- **REQ-FLAT-007** — While a flat list is shown, the list shall select, mark and walk as a folder's list does — plain, Ctrl and Shift clicks, the sweep, the rubber band, `Insert` and `Space`, the arrows, `Home` and `End`, the quick search — and the live filter and the show-hidden switch shall narrow it as they narrow a folder's list.
- **REQ-FLAT-008** — While a flat list is shown, its rows shall take what files take: opening with their application (`Enter`, a double-click, the Open button) and view and edit, copy, cut and paste, copy to and move to the other pane, trash and delete for good, rename, drag to the other pane and to other applications, the context menu with the window's actions, Select group and properties — each behaving as it does on a folder's rows.
- **REQ-FLAT-009** — When a flat row's file is trashed, deleted or moved, the work shall be done on the file's absolute path wherever its folder lies; when the operation is over, the flat list shall be brought up to date — the files gone from it are gone from the list, and the cursor and the marks come back by path as far as the files are still listed.
- **REQ-FLAT-010** — When Find big files is entered for a pane, the pane's list shall hold every file in the folder and below whose size is at least the chosen size, biggest first, with the same *In folder* column and the same list and file behaviours as the flat view.
- **REQ-FLAT-011** — When Find big files is entered, the pane shall ask for the smallest size, offering the size remembered from the last time; the answer shall be read in plain bytes with `k`, `M` and `G` understood, a reading that cannot be understood shall be told and shall not enter the mode, and an accepted size shall be remembered for the next time and the next start.
- **REQ-FLAT-012** — Neither mode shall be stored: every pane starts showing a folder, as today; the two panes decide separately; and a pane whose modes were never used shall look and behave, to the pixel, as it does today.
- **REQ-FLAT-013** — When a flat list arrives it shall be ordered by name, as a folder's list is, and a big-files list biggest first; the header clicks shall re-order either list by any column, without the folders-first rule (there are no folders in it).
- **REQ-FLAT-014** — While a flat walk runs or a flat list stands, the pane's status line shall say what the list is: the count of files, that the walk is going, and how it ended — at the cap, stopped, or through.
- **REQ-FLAT-015** — While a flat list is shown, the pane's path bar, its tabs and its folder tree shall keep showing the pane's folder, a paste shall land in that folder, and the other pane shall show and work as always.

## Acceptance criteria

Fifteen, Given-When-Then in `acceptance.md` §D; plan.md §I maps each
to its slot and milestone.

| AC | Requirement | Test (program) |
|---|---|---|
| AC-001 | REQ-FLAT-001 | `theGoMenuAndTheContextMenuOfferFlatAndBigFiles` (mainwindow) |
| AC-002 | REQ-FLAT-002 | `theFlatListHoldsEveryFileUnderTheFolder` (flatmodel) |
| AC-003 | REQ-FLAT-003 | `theWalkSkipsWhatBundlesHold` (filesearch), `bundlesAreNotLookedInto` (flatmodel) |
| AC-004 | REQ-FLAT-004 | `resultsArriveWhileTheWalkGoes` (flatmodel) |
| AC-005 | REQ-FLAT-005, REQ-FLAT-009 | `escAndNavigationEndTheFlatList`, `aRefreshRewalksTheFlatList` (panewidget) |
| AC-006 | REQ-FLAT-006 | `theInFolderColumnSaysWhereEachFileIs` (flatmodel), `aFiveColumnSourceMarksAndOutlinesWholeRows` (fileview), `aFolderListNeverShowsTheLocationColumn` (fileview) |
| AC-007 | REQ-FLAT-007 | `theFlatListSelectsMarksFiltersAndQuickSearches` (panewidget) |
| AC-008 | REQ-FLAT-008 | `theFlatResultsOpenCopyDragAndTakeTheMenu` (panewidget) |
| AC-009 | REQ-FLAT-009 | `trashingAFlatRowUpdatesTheListAndKeepsTheMarks` (panewidget) |
| AC-010 | REQ-FLAT-010, REQ-FLAT-013 | `bigFilesListsTheBiggestFirst` (panewidget) |
| AC-011 | REQ-FLAT-011 | `bigFilesAsksForTheSizeAndRemembersIt` (mainwindow) |
| AC-012 | REQ-FLAT-012, REQ-FLAT-015 | `aFreshPaneShowsAFolderAndThePanesDecideSeparately` (panewidget) |
| AC-013 | REQ-FLAT-013 | `theFlatListSortsByNameWhileItFills` (panewidget) |
| AC-014 | REQ-FLAT-014 | `theStatusLineTellsWhatTheFlatListIs` (panewidget) |
| AC-015 | REQ-FLAT-015 | `theFolderFurnitureStaysWhileFlat` (panewidget) |

Expected totals (deltas are the claim; absolutes re-measured at M0):
`test_flatmodel` new, 6 slots -> `Totals: 8 passed, 0 failed, 0
skipped`; `test_filesearch` +1 -> 14; `test_fileview` +2 -> 27;
`test_panewidget` +11 -> 77; `test_mainwindow` +2 -> 60;
`test_filemodel` 13 unchanged. Suite: 19 programs, all green. Qt
counts `initTestCase`/`cleanupTestCase` beyond the slots (measured
baselines on `main` at `9bdc7f4`, re-measured at the revision:
filemodel 13, fileview 25, panewidget 66, mainwindow 58, filesearch
12).

## The decision, in one paragraph

The results are a `FileModel` subclass (`FlatModel`) swapped in as the
SOURCE of the pane's existing `FileProxyModel`; the view, the proxy's
filter and sort, and every pane operation are unchanged (they are
path-driven, and the gate `showsTheFoldersRows` stays true because the
swap never touches the pane's folder model — the flat model's listed
path feeds the proxy's `folder()`, i.e. drop targets, and the status).
The walk is
`FileSearch::search` on the model's own pool, batched to the GUI
thread, capped at 20,000, stoppable, skipping bundles
(`FileSearch::Query::skipBundles`, new). A fifth column
(`LocationColumn`, `FileEntry::location`, "In folder", relative with
an absolute tooltip) is appended to the shared enum — outside the
chosen-columns machinery —; the view's four
compile-time column-count sites become runtime reads, the column gives
way first in narrow panes **only while the pane is flat** (a view
flag; a folder's list keeps it hidden through every resize), and it is
default-hidden in a folder's
list. The pane keeps `FlatKind { None, AllFiles, BigFiles }`, entered
from the Go menu (`Ctrl+B`) and the context menu, ended by `Esc` and
by the `loadTab` funnel (the exit runs the folder's restore itself —
no `listingFinished` fires); Find big files asks through
`Dialogs::askText`
and remembers the size under `files/bigFilesMinBytes` (default
100 MiB); biggest first is the proxy sorted by Size descending.
M0 proves the seams first: the source swap under the real pane, the
insertion order under a standing sort, and the five-column source on
the real view.

## Files to modify

- `[ADD] src/panels/FlatModel.h`, `src/panels/FlatModel.cpp`,
  `tests/flatmodel.cpp`,
  `resources/icons/list-tree.svg`,
  `resources/icons/arrow-down-wide-narrow.svg`
- `[MODIFY] src/panels/FileModel.h`, `src/panels/FileProxyModel.cpp`,
  `src/panels/FileView.cpp`, `src/panels/PaneWidget.h`,
  `src/panels/PaneWidget.cpp`, `src/app/MainWindow.h`,
  `src/app/MainWindow.cpp`, `src/app/Settings.h`,
  `src/app/Settings.cpp`, `src/tools/FileSearch.h`,
  `src/tools/FileSearch.cpp`, `resources/resources.qrc`,
  `CMakeLists.txt`, `tests/filesearch.cpp`, `tests/fileview.cpp`,
  `tests/panewidget.cpp`, `tests/mainwindow.cpp`

Not modified: `FileProxyModel.h`, `FileView.h`, `FileModel.cpp`
(expected), `PathBar.{h,cpp}`, `src/ops/*`, `src/viewer/*`, `Theme`,
`Icons`, `main.cpp`, `README.md` (sync phase).

## Exclusions

- The search window and its results (SEARCH-001); a file basket
  (BASKET-001); archive or server browsing (ARCH-002, SFTP-001) —
  this SPEC decides their seam, not their mechanics.
- Content/pattern/date filtering in the flat mode; folder rows or
  folder sizes in the flat list; a progress dialog or a percentage.
- Navigating into a result row (none are folders); new columns beyond
  *In folder*; column choosing (COLS-001); remembering the flat
  view's sort or the modes; a Find-big-files shortcut.
- Thumbnails/tiles of a flat list beyond what THUMB-001's machinery
  gives for free; the combination is not tested here.
- Undo of deletions from a flat list (UNDO-001).
