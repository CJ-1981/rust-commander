# SPEC-DIRCMP-001 — Compact (for the run phase)

Compare folders. Tier M, `depends_on: [SPEC-THUMB-001]` — the run
starts only after THUMB-001 has merged (the pane seam is written on
its `FileView::setMarkedPaths`/`setCurrentPath`/`scrollToPath` APIs).
Re-read every cited line on the run's `main` first (plan.md §0, H-1).
Full form: `spec.md`, `plan.md`, `acceptance.md`.

## Requirements

- **REQ-DIRCMP-001** — Compare folders opens with the active pane's
  folder on the left and the other pane's on the right; both fields
  editable; Compare runs and re-runs what they hold.
- **REQ-DIRCMP-002** — entries pair by name and kind (file with file,
  folder with folder), names equal as the platform spells paths; no
  namesake of one's own kind, own side — a file whose name the other
  side carries as a folder does not pair: it reads only-here, the
  folder only-there.
- **REQ-DIRCMP-003** — paired files: identical (equal size, mtimes
  within 2 s), newer left/right (equal size, further apart), of a
  different size (sizes differ, nothing read); a folder on both sides
  is reported and **not** looked into.
- **REQ-DIRCMP-004** — with compare-by-content on, same-size files
  are read byte by byte in chunks to the first difference: equal
  bytes identical whatever the dates, differing bytes
  `ContentDiffers`; different sizes are never read; off, no content
  is read.
- **REQ-DIRCMP-005** — the comparison runs off the GUI thread, the
  window stays usable and shows progress; Stop ends it without
  reading past the chunk in flight (the walk stops between entries,
  a content read between chunks) and keeps what was found; closing
  the window ends it, and the destructor waits for the worker.
- **REQ-DIRCMP-006** — the list shows every entry with verdict and
  each side's size and date, differences first, then by name; the
  bottom line counts each kind; nothing differing reads "the folders
  match".
- **REQ-DIRCMP-007** — Mark in panes: each pane marks the entries
  whose verdict is only-this-side, newer-this-side, different-size or
  different-content — ready for F5; identical entries and folders on
  both sides stay unmarked; cursor to the first mark; the window
  stays open.
- **REQ-DIRCMP-008** — `PaneWidget::selectPaths(paths)` marks the
  named listed entries, the old marks give way, unknown names are
  passed over, cursor to the first mark.

## Acceptance criteria

AC-001 the window compares its two fields; opened from the menu it is
prefilled with both panes' folders (001) · AC-002 pairing by name and
kind — a file-vs-folder namesake does not pair — and the shared
folder not descended (002) · AC-003 one-side, newer, size-differ,
identical verdicts; tolerance exact at 2 s, the same instant written
twice reads identical (003) · AC-004 content compare: equal bytes
identical, differing bytes `ContentDiffers`, other sizes never read;
off reads nothing (004) · AC-005 stopped keeps what was found; the
window stays usable and closable mid-compare (005) · AC-006 the list
and the summary (006) · AC-007 marks in both panes, then F5 copies
them over (007) · AC-008 the `selectPaths` seam (008).
Given-When-Then in `acceptance.md` §D; plan.md §I maps each to its
slot and milestone.

Expected totals (deltas are the claim; absolutes re-measured at M0):
`test_foldercompare` new, 9 slots -> `Totals: 11 passed, 0 failed, 0
skipped`; `test_mainwindow` +4 slots (from the measured 58; THUMB's
+7 slots land first); `test_panewidget` +1 (from 66; THUMB's +3 land
first); `test_compare` 14 unchanged; suite `0 tests failed` with one
more program than M0 measures (18 programs today, 19 at THUMB's
merge, 20 with this one). QtTest's `Totals` counts
`initTestCase`/`cleanupTestCase`. Baselines re-measured 2026-12-05 at
`main` `9bdc7f4`, suite `18/18`.

## Files to modify

- `[ADD] src/tools/FolderCompare.{h,cpp}` — the engine: pairing, the
  verdict rules, the byte loop, `summaryText`, `pathsToMark`
- `[ADD] src/tools/FolderCompareWindow.{h,cpp}` — the window: fields,
  checkbox, Compare/Stop/Mark in panes, the table, the status line,
  the `QtConcurrent` worker with the shared stop flag (the
  `DuplicatesWindow` pattern)
- `[ADD] tests/foldercompare.cpp`
- `[MODIFY] src/app/MainWindow.{h,cpp}` — `a.compareFolders`, the
  File-menu row after `a.compare`
- `[MODIFY] src/panels/PaneWidget.{h,cpp}` — `selectPaths`
- `[MODIFY] CMakeLists.txt` — the two tool pairs in `app_core`,
  `foldercompare` in `APP_TESTS`
- `[MODIFY] tests/mainwindow.cpp` (+4 slots),
  `tests/panewidget.cpp` (+1 slot)

Not modified: `Settings`, `FileView`, `FileModel`, `FileProxyModel`,
`Theme`, resources, anything under `src/ops`, `README.md` (sync
phase). No new dependency, no new icon (`arrow-left-right.svg` is
shipped), no settings keys.

## Exclusions

- No recursion into folders that stand on both sides; no copy, sync
  or mirror from the window (`SYNC-001`).
- No byte compare of two chosen files, no image compare, no
  hide-unchanged-lines (their own roadmap cells).
- No size threshold, name filter, or user-set tolerance (2 s fixed);
  compare-by-content not remembered between starts; hidden entries
  always compared.
- No navigation of the panes from the list; the list is not a file
  list; no tool-bar button; no shortcut key (recommended, owner may
  name one); no settings keys.
