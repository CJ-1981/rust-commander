# SPEC-SEARCH-001 — Implementation Plan

Tier **M** (`spec-workflow.md`): ~6 files changed/added (`SpotlightSearch.{h,mm}`,
`PaneWidget.{h,cpp}`, `MainWindow.{h,cpp}`, `CMakeLists.txt`,
`tests/spotlightsearch.cpp`), ~350–550 LOC total including tests.
Development mode: `tdd` (RED -> GREEN -> REFACTOR).

## §0 Precondition

- **`SPEC-FLAT-001`** must be merged onto `main` before `SPEC-SEARCH-001`
  starts, as `SPEC-SEARCH-001` feeds its results into `PaneWidget`'s
  non-folder listing seam.

## §A Context

See `spec.md` §A–§B. `FileSearch` (`src/tools/FileSearch.{h,cpp}`) and
`SearchWindow` (`src/tools/SearchWindow.{h,cpp}`) handle folder-tree
searches in a separate dialog. `SPEC-SEARCH-001` adds a macOS-only
Spotlight query backend (`SpotlightSearch`) and wires "Spotlight Search..."
and "Recents" into `MainWindow` (Go / Tools menu) to populate the active
`PaneWidget` via `SPEC-FLAT-001`'s non-folder listing seam.

## §B Key Decisions

1. **Spotlight backend mechanism (`mdfind` subprocess vs. `MDQuery` CoreServices):**
   - **Recommended:** `MDQuery` (CoreServices `MDQueryCreate` / `MDQueryExecute`
     with `kMDQuerySynchronous` on a worker thread, or `mdfind -0` via
     `QProcess` streaming NUL-delimited paths). `QProcess` + `mdfind -0`
     avoids Objective-C++ (`.mm`) / CoreServices linking complexity,
     streams results incrementally via `readyReadStandardOutput`, and
     cancels cleanly via `kill()`. `MDQuery` is the alternative if
     in-process metadata attributes (`kMDItemLastUsedDate`, `kMDItemFSSize`)
     are needed without a `stat()` pass.
2. **Entry point in UI:**
   - **Recommended:** Go menu (and/or Tools menu) entries "Spotlight Search..."
     and "Recents" on macOS (`#ifdef Q_OS_MACOS`), prompting for the
     search term with a lightweight input dialog (or inline bar) and
     displaying results in the active `PaneWidget`.

## §C Milestones

- **M1 — `SpotlightSearch` backend (`src/tools/SpotlightSearch.{h,cpp}`):**
  - Implement name search and Recents query, streaming `FileEntry` (or
    `FileSearch::Match`) batches, supporting cancellation and result cap.
  - Unit tests in `tests/spotlightsearch.cpp` (AC-001, AC-002, AC-003).
- **M2 — `PaneWidget` & `MainWindow` integration:**
  - Wire `SpotlightSearch` results into `PaneWidget`'s non-folder listing
    seam (`SPEC-FLAT-001`).
  - Add macOS-only menu actions in `MainWindow` and `Esc`/navigation exit
    handling.
  - Integration tests in `tests/mainwindow.cpp` (AC-004, AC-005).
