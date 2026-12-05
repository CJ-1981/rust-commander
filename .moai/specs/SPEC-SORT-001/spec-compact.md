# SPEC-SORT-001 — Compact (for the run phase)

Full text: `spec.md`, `plan.md`. Builds on the merged `SPEC-COLS-001`
(on `main`: its Created/Extension branches inside `lessThan`, its
`panes/<n>/` Settings pattern, its fileview slots in the baselines) and
runs only after **`SPEC-THUMB-001`** has merged (it rewrites
`FileView`, `Settings` and the test programs this SPEC edits);
re-read every cited line on the run's `main` first (plan.md §0,
§K H-1); M0 probes the two Qt facts before any edit (plan.md §C, §K
H-2/H-3).

## Requirements

- **REQ-SORT-001** — Natural name order: digit runs read as numbers (`file2` before `file10`); alphabetical: the locale's dictionary order — the same collation with digit runs read as characters (`file10` before `file2`; `Éclair` with the `E` names, not last; byte order is the owner's marked alternative); the choice decides the Name sort, the tie-break of every column, and the order a fresh listing arrives in; case stays irrelevant in both.
- **REQ-SORT-002** — Folders before files: every folder above every file, any column, both directions, as today; mixed in: folders and files ordered together by the sorted column alone, the direction turning them alike — an entry with no date for the sorted column excepted, first in both directions, as today; ties follow the name order under either setting.
- **REQ-SORT-003** — Two checkable View-menu entries acting on the pane used last, like the folder-tree switch: checkmark follows that pane, the list re-orders at once by the header-click ordering, and nothing re-sorts on its own afterwards.
- **REQ-SORT-004** — A choice is stored at once and every pane of a later window starts with it; nothing stored: natural order, folders first — today's order, to the row.
- **REQ-SORT-005** — A folder listed without error and holding no entries at all says so in the empty list; while loading, and on a failed listing, no such message.
- **REQ-SORT-006** — Entries hidden by the live filter or the hidden-file rule mean no empty-folder message: the source count decides, not the filtered count; the status line keeps its own telling.

## Acceptance criteria

Six, Given-When-Then in `acceptance.md` §D; plan.md §H maps each to
its slot and milestone.

| AC | Requirement | Test (program) |
|---|---|---|
| AC-001 | REQ-SORT-001 | `theNameOrderFollowsItsSetting` (filemodel) |
| AC-002 | REQ-SORT-002 | `foldersFirstAndMixedFollowTheirSetting` (filemodel) |
| AC-003 | REQ-SORT-003 | `theSortSwitchesAreViewMenuEntries` (mainwindow) |
| AC-004 | REQ-SORT-004 | `theSortChoicesAreStoredAndRestored` (mainwindow) |
| AC-005 | REQ-SORT-005 | `anEmptyFolderSaysSoInTheList` (fileview) |
| AC-006 | REQ-SORT-006 | `aFolderHidingItsRowsIsNotCalledEmpty` (fileview) |

Expected totals (the deltas are the claim; absolutes re-measured at
M0): `test_filemodel` +2 slots -> `Totals: 15 passed, 0 failed, 0
skipped` (re-measured 13 on 2026-12-05, 11 slots); `test_mainwindow` +2
-> 60 (re-measured 58 — 56 slots on the merged tree; the first draft's
52/50 predates the COLS-001/TABS-001 merges); `test_fileview` +2 -> 27
(re-measured 25 — 23 slots); `test_panewidget` 66 unchanged; suite 18
programs today, 19 after THUMB-001 lands.

## Files to modify

- `[MODIFY] src/panels/FileProxyModel.h` — two state members, four accessors
- `[MODIFY] src/panels/FileProxyModel.cpp` — the setters (one explicit re-sort each), `m_foldersFirst &&` on the folder rule
- `[MODIFY] src/panels/FileView.h` — `static QString emptyMessageFor(loading, error, listedEntries)`
- `[MODIFY] src/panels/FileView.cpp` — the paint branch after the base paint, the function body
- `[MODIFY] src/app/Settings.h` / `src/app/Settings.cpp` — `files/naturalOrder`, `files/foldersFirst`, written through at once
- `[MODIFY] src/app/MainWindow.h` / `src/app/MainWindow.cpp` — two iconless checkable actions, View-menu entries after `a.folderTree`, checkmarks in `refreshActions`
- `[MODIFY] src/panels/PaneWidget.cpp` — the constructor reads both stored values into the proxy
- `[MODIFY] tests/filemodel.cpp`, `tests/mainwindow.cpp`, `tests/fileview.cpp` — two slots each

Not modified: `FileModel.{h,cpp}`, `PaneWidget.h`, `Theme.cpp`,
`CMakeLists.txt`, resources, `README.md` (sync phase).

## Decisions taken on recommended defaults (owner may overrule)

- Scope: the folder-tree pattern — one stored pair for the app, per
  pane in session, entries act on the active pane; both panes of a
  later window come back with the stored choices
  (`plan.md` §B). Alternatives: per-pane keys, or an app-wide flip.
- Alphabetical means the locale's collation with numeric mode off —
  what the rest of the app and the platform draw, `Éclair` with the
  `E` names — not byte order (`plan.md` §C). Alternative: byte order
  (plain code points).
- Mechanics: collator numeric-mode flip + a flag gating the whole
  folder rule; one `sort(sortColumn(), sortOrder())` per change
  (`plan.md` §C).
- Menu: two iconless checkable entries after `a.folderTree`; no
  shortcuts (`plan.md` §D). Alternative: a Sort submenu, or added
  icons.
- Message: "This folder is empty", painted centred from
  `paintEvent`, silent while loading and on error; the source row
  count decides (`plan.md` §E). Alternative: other wording, or an
  error message too.

## Exclusions

- Case-sensitivity choice; remembering the sorted column/direction;
  per-column sort settings; a dialog or settings page; per-tab
  choices; both-panes-at-once.
- A message for errors; a quick-search empty state; buttons or icons
  on the message; styling beyond the palette.
- Fixing hidden-files' missing writer or storing folder sizes; the
  worker pre-sort; COLS-001's code (merged on `main`, what this plan
  reads) and THUMB-001's (must merge first).
