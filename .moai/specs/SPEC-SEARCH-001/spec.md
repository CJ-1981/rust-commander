---
id: SPEC-SEARCH-001
title: "Whole-machine search and Recents on macOS"
version: "0.1.0"
status: planned
created: 2026-12-05
updated: 2026-12-05
author: MoAI (orchestrator)
priority: P2
phase: "v0.3.1 target"
module: "src/tools/SpotlightSearch, src/panels/PaneWidget, src/app/MainWindow"
lifecycle: spec-anchored
tags: "spotlight, search, macos, recents, mdfind, mdquery, non-folder-listing, panewidget"
tier: M
depends_on: [SPEC-FLAT-001]
---

# SPEC-SEARCH-001 — Whole-machine search and Recents on macOS

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase), grounded in `src/tools/FileSearch.{h,cpp}`, `src/tools/SearchWindow.{h,cpp}`, `src/app/MainWindow.cpp`, and `SPEC-FLAT-001`'s non-folder listing seam |

## §A Overview

Today's file search (`src/tools/FileSearch.{h,cpp}` and
`src/tools/SearchWindow.{h,cpp}`) walks a chosen folder tree on a worker
thread and shows matches in a separate dialog whose rows open or copy as
text, not as files in a pane. There is no way to search the whole Mac by
name using Spotlight, nor is there a way to view recently opened files
in a pane.

This SPEC adds two macOS-only capabilities, both presenting their
results inside a `PaneWidget` via the non-folder listing seam
established by `SPEC-FLAT-001`:

- **Whole-machine Spotlight search:** search the Mac by name (or
  Spotlight query) using the macOS Spotlight index, streaming results
  into the active pane so the user can select, filter, sort, preview,
  open, copy, move, trash, or rename them like any folder's rows.
- **Recents:** list recently opened/used files on macOS (via Spotlight's
  recent-use metadata), ordered most-recent first, in the active pane.

Both are macOS-only; non-macOS builds do not compile the Spotlight
backend and do not expose the Spotlight/Recents actions.

### Problem statement

As a macOS user, I want to search my entire Mac by name via Spotlight
and open a list of recently used files directly in a pane, so that I
can act on the results with all normal file operations without waiting
for a full disk walk or leaving the dual-pane workflow.

### Goals

- Fast, non-blocking whole-machine search on macOS backed by Spotlight
  (`NSMetadataQuery` / `MDQuery` or `mdfind`), bounded and cancellable.
- A **Recents** view on macOS showing recently used files, ordered by
  last-used date descending.
- Results rendered in `PaneWidget` using `SPEC-FLAT-001`'s non-folder
  listing seam, supporting standard file operations (open, copy, move,
  trash, rename, context menu, quick search, live filter).
- Clean platform isolation: macOS-only implementation (`Q_OS_MACOS`),
  with zero impact on existing folder-tree `FileSearch` / `SearchWindow`.

## §B Background

- `src/tools/FileSearch.{h,cpp}` provides `FileSearch::Query`,
  `FileSearch::Match`, `FileSearch::Summary`, and `FileSearch::search()`
  for recursive folder-tree searches with optional content matching.
- `src/tools/SearchWindow.{h,cpp}` provides the standalone search dialog
  opened from `MainWindow.cpp:395` (`SearchWindow::open(pane()->directory(), ...)`).
  It remains unchanged for folder-tree and content searches.
- `SPEC-FLAT-001` introduces the non-folder listing seam in `PaneWidget`
  (a `FlatModel` / non-folder `FileModel` mode where `showsTheFoldersRows()`
  is false, paths are absolute, `Esc` or navigation exits the mode, and
  standard file operations work on the listed paths).
- On macOS, Spotlight indexes filenames and `kMDItemLastUsedDate`
  system-wide, enabling sub-second whole-machine name queries and
  Recents queries without walking `/`.

## §C Requirements (GEARS)

Delta markers: `[NEW]` `src/tools/SpotlightSearch.{h,mm}` (or `.cpp`
wrapping `mdfind` / `MDQuery`), `[MODIFY]` `src/panels/PaneWidget.{h,cpp}`,
`src/app/MainWindow.{h,cpp}`, `CMakeLists.txt`, `[NEW]`
`tests/spotlightsearch.cpp`.

Acceptance summary (Given-When-Then in `acceptance.md` §D):

| AC | REQ | test program · test | status |
|---|---|---|---|
| AC-001 | 001 | spotlightsearch · wholeMachineNameSearchFindsIndexedFile | planned |
| AC-002 | 002 | spotlightsearch · searchCanBeStoppedAndRespectsLimit | planned |
| AC-003 | 003 | spotlightsearch · recentsListsRecentlyUsedFilesNewestFirst | planned |
| AC-004 | 004 | mainwindow · spotlightAndRecentsActionsPopulateActivePane | planned |
| AC-005 | 005 | mainwindow · escapingOrNavigatingExitsSpotlightView | planned |

- **REQ-SEARCH-001** — On macOS, when the user triggers Whole-Machine
  Search and enters a name query, the application shall query the macOS
  Spotlight index for matching files and folders across indexed volumes
  and stream the resulting entries into the active pane's non-folder
  listing.
- **REQ-SEARCH-002** — While a Spotlight search is running, the user
  shall be able to cancel it (e.g. `Esc` or starting a new search), and
  the search shall enforce a configurable result cap (defaulting to a
  safe upper bound such as 10,000 entries) so the UI remains responsive.
- **REQ-SEARCH-003** — On macOS, when the user triggers Recents, the
  application shall query Spotlight for recently used files
  (`kMDItemLastUsedDate` present) and populate the active pane's
  non-folder listing ordered by last-used date descending, capped to a
  reasonable recent window/count.
- **REQ-SEARCH-004** — While Spotlight search results or Recents are
  shown in a pane, the pane shall support standard file operations
  (open, copy, move, trash, rename, context menu, live filter, quick
  search) via `SPEC-FLAT-001`'s non-folder listing seam, without
  altering the other pane.
- **REQ-SEARCH-005** — When the user presses `Esc` in the Spotlight/Recents
  pane or navigates to a folder, the pane shall exit the non-folder
  listing and return to its normal folder view.
- **REQ-SEARCH-006** — On non-macOS platforms, the Spotlight backend
  shall not be compiled and Spotlight/Recents menu actions shall be
  hidden or omitted.

## §D Constraints

- Qt 6.5+, C++20, macOS-only (`Q_OS_MACOS` / `APPLE` in CMake).
- Depends on `SPEC-FLAT-001` being merged first for the non-folder
  listing seam in `PaneWidget`.
- Existing `FileSearch` and `SearchWindow` remain untouched.
