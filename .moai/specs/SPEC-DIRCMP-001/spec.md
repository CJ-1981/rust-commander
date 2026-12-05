---
id: SPEC-DIRCMP-001
title: "Compare folders: what differs gets marked in both panes"
version: "0.1.0"
status: planned
created: 2026-12-05
updated: 2026-12-05
author: MoAI (orchestrator)
priority: P2
phase: "v0.5.0 target"
module: "src/tools/FolderCompare, src/tools/FolderCompareWindow, src/app/MainWindow, src/panels/PaneWidget"
lifecycle: spec-anchored
tags: "compare, folders, differences, marks, content-compare, worker-thread, stop, summary"
tier: M
depends_on: [SPEC-THUMB-001]
---

# SPEC-DIRCMP-001 — Compare folders: what differs gets marked in both panes

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase), on the roadmap's brief and a read-only research pass over `main` at `46cf3fd`; the owner's interview was not run — the open decisions are recorded as recommended defaults in `plan.md` and `progress.md` |
| 2026-12-05 | MoAI (orchestrator) | Plan-audit iteration 1 applied in place (B-1, M-1..M-4, m-1..m-7): the verdict rules made total (a file and a folder of one name do not pair), THUMB-001's footprint corrected to the measured branch facts, UNDO-001's co-edit surface stated, `transfer` and the other citations re-pinned to `main` at `9bdc7f4`, baselines re-measured (18 programs), the Stop clause quantified |

## §A Overview

The file manager can compare two *files* line by line (the Compare
files window), but it cannot answer the question one asks between two
folders: which files are here and not there, which are newer on one
side, which are not the same? The answer today is reading two listings
side by side by eye. The roadmap counts folder compare among the
gaps (`.moai/plans/roadmap.md`, "Compare files and folders" row), and
a later sync (`SYNC-001`) is built on exactly this comparison.

This SPEC adds a **Compare folders** tool:

- it takes the folders shown in the two panes — left pane to the left,
  right pane to the right — and compares their entries by **name**,
  **size** and **date**, with a tolerance of **2 seconds** on dates,
  because some storages (USB drives among them) keep modification
  times in 2-second steps and two copies of one file must not read as
  different for that;
- it says, for every entry: only on the left, only on the right,
  identical, newer on the left, newer on the right, of a different
  size — and, on request, **compares the content of files of the same
  size byte by byte**, which takes longer but settles equal sizes with
  equal dates and catches same-size files whose bytes differ;
- a folder that stands on both sides is reported as such and is
  **not** looked into: comparing inside folders is a sync's work, and
  the roadmap gives that to a later `SYNC-001`;
- one button **marks the result in the panes**: every entry that is
  missing, newer or different gets marked in whichever pane holds it,
  so F5 copies the marked files of the active pane straight into the
  other pane's folder;
- a line at the bottom **summarises** what was found;
- the comparison runs **off the GUI thread** and can be **stopped**;
  what was found by then stays.

### Problem statement

As the user, I want to see at a glance which files differ between the
two folders my panes show, to have those files marked in both panes so
that F5 brings the other side up to date, and to settle equal-sized
files by their content when the dates alone cannot — without leaving
the window or freezing it while a big folder is compared.

### Goals

- The comparison answers only about the two folders' own entries —
  one listing per side, nothing recursive.
- The marks land in the panes the user already has: no new surface to
  work on, F5 and F6 do what they always did with what is now marked.
- The window stays alive and honest while it works: progress, Stop,
  partial results, no frozen GUI.
- A person who only wants "what differs" gets it in one keyless menu
  item and one click.

## §B Background

- There is no folder compare in the app (grepped `FolderCompare`,
  `compareFolders`, "Compare folders": nothing in `src/`, `tests/`,
  `README.md`). The tools that exist give every shape this one needs:
  namespace engines over `Options`/`Result`/`std::atomic<bool> stop`
  (`src/tools/FileSearch.h:15-147`, `src/tools/DuplicateFinder.h:15-110`),
  and windows that drive them on a worker thread
  (`DuplicatesWindow::startScan`, `src/tools/DuplicatesWindow.cpp:1146-1185`).
- The engines list with `std::filesystem::directory_iterator` and read
  attributes with `QFileInfo` (`DuplicateFinder.cpp:20`, `:292-295`;
  `FileSearch.cpp:390-402`); they report every 64 entries
  (`kEntriesPerReport`, `DuplicateFinder.cpp:28`) and read in 1 MiB
  chunks (`kChunkSize`, `:27`). `DuplicatesWindow` stops by a shared
  atomic, reports to the GUI thread by a queued
  `QMetaObject::invokeMethod`, and its destructor **waits** for the
  watcher (`DuplicatesWindow.cpp:1162-1178`, `:943-956`).
- Nothing compares two files byte by byte: `DuplicateFinder` hashes
  (SHA-256, head first, `DuplicateFinder.cpp:228-253`), `Checksums`
  hashes against an expected value (`Checksums.cpp:320-341`),
  `CompareWindow` compares text lines and refuses binaries
  (`CompareWindow.cpp:51-54`, `:383-402`). The byte loop is new, and
  small.
- A pane has **no** "mark these paths" API. The house shape for
  marking rows after a listing is `PaneWidget::restoreSelection`
  (`src/panels/PaneWidget.cpp:1350-1412`): `FileProxyModel::
  indexForPath(path)` per path (`src/panels/FileProxyModel.cpp:82-87`),
  full-row ranges, one `ClearAndSelect`, cursor with `NoUpdate`,
  `scrollTo`. `MainWindow::selectGroup` builds the same
  (`MainWindow.cpp:741-777`). `SPEC-THUMB-001` (in sync on
  `WT-thumb-images`, about to merge) is rewriting `restoreSelection`
  onto three new path APIs of `FileView` — `setMarkedPaths`,
  `setCurrentPath`, `scrollToPath` (read on the branch) — and it
  **does** touch `MainWindow.{h,cpp}`
  (+6/+86 lines: the Thumbnails/Tiles actions go inside the tools
  block, the menus gain rows) and `Settings.{h,cpp}` (+5/+10); the one
  area of this plan's surface it leaves alone is `src/tools/`
  (evidence: `research.md` §8). This SPEC's pane seam is one method
  beside `restoreSelection`, written on those APIs;
  `depends_on: [SPEC-THUMB-001]`.
- F5/F6 copy the **active** pane's marked paths into the other pane's
  folder (`a.copy` -> `copyToOtherPane` at `MainWindow.cpp:287`, `a.move`
  at `:292`; through `transfer`, `:850-866` — the rule `:852`; pinned
  by `tests/mainwindow.cpp:332`). Marks in both panes are all
  the readiness a copy needs; nothing in the copy path changes.
- Tools hang off `make(&a.x, icon, tr(…), keys, lambda)` in the tools
  block (`MainWindow.cpp:348-373`) and the File menu (`:607-610`);
  `DuplicatesWindow::open(startFolder, …)` is the factory precedent
  that pre-fills from a pane. `arrow-left-right.svg` ships in
  `resources/icons/` — no new icon.
- Name equality is the house's path-case rule: case-insensitive on
  Windows, case-sensitive elsewhere (`FileView.cpp:42-46`, `:159-161`).
- The test ground: one program per tool
  (`tests/compare.cpp` — engine tests then window tests, `:61-387`),
  the mainwindow `Fixture` with a left folder holding `one.txt`,
  `two.txt`, `sub/` and a right folder holding `note.txt`
  (`tests/mainwindow.cpp:95-154`), `setModified` for dates
  (`tests/helpers.h:33-39`). Baselines measured 2026-12-05 at `main`
  `9bdc7f4`: `test_compare` 14, `test_mainwindow` 58, `test_panewidget`
  66, suite 18 programs (`research.md` §6); THUMB-001's merge adds
  +7/+3 slots and one program before this run, so the run's claim is
  before + delta.

### The verdict rules in one table (total, no gaps)

| Pairing (left x right) | Compare by content off | Compare by content on |
|---|---|---|
| file x file, sizes differ | different size (`SizeDiffers`); no byte read | the same |
| file x file, sizes equal, within 2 s | identical (`Identical`) | equal bytes `Identical`, differing bytes `ContentDiffers` |
| file x file, sizes equal, further apart than 2 s | newer left / newer right (the later side) | equal bytes `Identical`, differing bytes `ContentDiffers` |
| folder x folder | on both sides (`BothFolders`); not looked into | the same |
| file here, folder of that name there | no pair: the file only-here (`OnlyLeft`), the folder only-there (`OnlyRight`) | the same |
| folder here, file of that name there | no pair: the folder `OnlyLeft`, the file `OnlyRight` | the same |
| a name on one side only | only on that side (`OnlyLeft` / `OnlyRight`); a folder so left alone marks and copies whole | the same |

Edge facts: a **symlink** counts as what it points at (a link to a
folder is folder-kind and is never descended into — no cycle; a link
to a file is file-kind and is read like one); **zero-length files**
pair as equal-size files — by dates with content off, `Identical`
with content on (zero chunks read); **hidden entries** are listed by
the disk walk and compared like any entry, whatever the panes show;
**2000 ms exactly** is inside the tolerance (identical), 2001 ms is
outside (newer).

## §C Requirements (GEARS)

Delta markers: `[ADD]` `src/tools/FolderCompare.{h,cpp}`,
`src/tools/FolderCompareWindow.{h,cpp}`, `tests/foldercompare.cpp`;
`[MODIFY]` `src/app/MainWindow.{h,cpp}`,
`src/panels/PaneWidget.{h,cpp}`, `CMakeLists.txt`,
`tests/mainwindow.cpp`, `tests/panewidget.cpp`.

Acceptance summary (Given-When-Then in `acceptance.md` §D — eight
criteria over fourteen tests; none run yet):

| AC | REQ | test program · tests | status |
|---|---|---|---|
| AC-001 | 001 | foldercompare · theWindowComparesTheFoldersInItsTwoFields; mainwindow · compareFoldersOpensWithBothPaneFolders | planned |
| AC-002 | 002 | foldercompare · pairsEntriesByNameAndKind | planned |
| AC-003 | 003 | foldercompare · entriesOnOneSideAreReportedSo, verdictsFollowSizeAndDate, theDateToleranceIsTwoSeconds | planned |
| AC-004 | 004 | foldercompare · contentCompareMakesEqualBytesIdentical, contentCompareFindsDifferentBytesWithoutReadingOtherSizes | planned |
| AC-005 | 005 | foldercompare · aStoppedCompareKeepsWhatItFound; mainwindow · theWindowStaysUsableWhileComparing | planned |
| AC-006 | 006 | foldercompare · theSummaryCountsTheVerdicts | planned |
| AC-007 | 007 | mainwindow · applyingTheCompareMarksBothPanes, theMarkedFilesCopyToTheOtherPaneWithF5 | planned |
| AC-008 | 008 | panewidget · selectPathsMarksTheNamedPathsAndSetsTheCursor | planned |

- **REQ-DIRCMP-001** — When the user chooses Compare folders, the
  window shall open with the active pane's folder in the left field and
  the other pane's folder in the right field (a field left empty when
  its pane shows no folder), both fields editable, and **when** the
  user presses Compare, the window shall compare the entries of what
  the two fields hold — again on every press.
- **REQ-DIRCMP-002** — The comparison shall pair the entries of the
  left folder with those of the right by name: a file with a file, a
  folder with a folder, names taken as equal when the platform spells
  paths so (case-insensitive where paths are case-insensitive,
  case-sensitive where they are not); every entry with no namesake of
  its own kind on the other side shall carry only its own side.
- **REQ-DIRCMP-003** — For each pair of files the comparison shall
  find: **identical**, when the sizes are equal and the modification
  times lie within 2 seconds of each other; **newer on the left** or
  **newer on the right**, when the sizes are equal and the times lie
  further apart; **of a different size**, when the sizes differ.
  **Where** an entry is a folder on both sides, the comparison shall
  stop there: it shall be reported as **on both sides** and what is
  inside it shall not be compared.
- **REQ-DIRCMP-004** — **While** compare by content is switched on,
  the comparison shall read each pair of files of the same size byte
  by byte in chunks, stopping at the first byte that differs: equal
  bytes shall make the pair **identical** whatever the dates say, and
  bytes that differ shall make it **different in content**; files of
  different sizes shall not be read. **While** it is switched off, no
  file content shall be read.
- **REQ-DIRCMP-005** — The comparison shall run off the GUI thread,
  and the window shall stay usable while it runs, showing how far it
  is; **when** the user presses Stop, the comparison shall end
  without reading past the chunk of file content it is in at that
  moment (the folder walk stops between entries, a content read
  between chunks) and keep every entry it had found by then; **when**
  the window is closed while a comparison runs, the comparison shall
  be ended and the window shall not be destroyed while the worker
  still reports to it.
- **REQ-DIRCMP-006** — The window shall list every entry it compared
  with its verdict and, for each side that has it, its size and its
  modification time, differences before identical entries and by name
  within that; the line at the bottom shall say how many of each kind
  were found, and **when** nothing differs it shall say the folders
  match.
- **REQ-DIRCMP-007** — **When** the user asks the window to mark the
  result, each pane shall mark the entries of its own folder whose
  verdict is **only on this side**, **newer on this side**, **of a
  different size** or **different in content** — so that what is
  missing or newer on either side stands marked in both panes, ready
  for F5 — and shall leave the identical entries and the folders that
  stand on both sides unmarked; the pane's cursor shall come to rest
  on the first mark, and the window shall stay open.
- **REQ-DIRCMP-008** — A pane shall let code mark a given list of its
  entries by path: every named entry that is listed in the pane gets
  the mark, the marks that were there give way, an entry the pane does
  not list is passed over, and the cursor comes to the first mark —
  the same return a pane makes to itself after a listing.

## §D Constraints

- Qt 6.5+, C++20, no new dependency and no new icon
  (`CMakeLists.txt:12`, `:17`, `resources/icons/` has
  `arrow-left-right.svg`). `Qt6::Concurrent` is already linked
  (`CMakeLists.txt:89`).
- The comparison reads the file system itself — one `std::filesystem`
  listing per side — not the panes' models: what is compared is what
  is on the disk, hidden entries included, whatever the panes show and
  however their filters are set.
- One level only: the contents of a folder that stands on both sides
  are never compared (REQ-DIRCMP-003); that ground belongs to
  `SYNC-001`.
- The comparison writes nothing to either folder and marks nothing on
  its own: marks happen only when the user asks (REQ-DIRCMP-007).
- F5/F6, the copy path, `FileOps` and `OperationRunner` are not
  touched: the marks are their existing input
  (`MainWindow.cpp:850-866`).
- The run starts from a `main` that carries `SPEC-THUMB-001` (the
  pane seam is written on its `FileView` APIs) — `plan.md` §0.
- All tests run offscreen (`CMakeLists.txt:156`); one new test
  program (`tests/foldercompare.cpp`), the CTest timeout stays 60 s
  (`:146`) — no test waits on a long comparison.

## §E Non-Functional Requirements

- One listing per side, every paired file read at most once, in 1 MiB
  chunks; the stop flag is checked on the walk and between the chunks,
  so a Stop ends the work promptly whatever its size.
- No polling and no timers of the window's own: the worker reports
  about every 64 entries through the queued connection, as the
  duplicate scan does (`DuplicateFinder.cpp:28`).
- The result holds one record per entry (name, verdict, sizes, times)
  and no file content; a folder of a hundred thousand entries stays a
  list of a hundred thousand small records.
- The GUI thread never blocks on a file: the fields, the list and the
  buttons answer while the comparison runs.

## §F Acceptance Criteria (summary)

Detailed Given-When-Then scenarios: `acceptance.md` §D. Expected
totals are written as "before + N new" against the baselines measured
on 2026-12-05 at `main` `9bdc7f4` (`acceptance.md` head;
`research.md` §6): `test_compare` 14, `test_mainwindow` 58,
`test_panewidget` 66, suite 18 programs — THUMB-001's merge shifts
them (+7/+3 slots, one program) before this run, so the deltas are
the claim.

- **AC-001** (REQ-DIRCMP-001) — The window compares what its two
  fields hold and says what it found; opened from the window's menu
  item it comes prefilled with both panes' folders. Tests:
  `theWindowComparesTheFoldersInItsTwoFields` (foldercompare),
  `compareFoldersOpensWithBothPaneFolders` (mainwindow).
- **AC-002** (REQ-DIRCMP-002) — Entries pair by name and kind — a
  file whose name the other side carries as a folder does not pair;
  a folder on both sides is its own verdict and its interior is not
  listed. Test: `pairsEntriesByNameAndKind` (foldercompare).
- **AC-003** (REQ-DIRCMP-003) — Only-on-one-side, newer-on-a-side,
  different-size and identical follow from sizes and dates; the
  tolerance holds at exactly 2 seconds. Tests:
  `entriesOnOneSideAreReportedSo`, `verdictsFollowSizeAndDate`,
  `theDateToleranceIsTwoSeconds` (foldercompare).
- **AC-004** (REQ-DIRCMP-004) — With content on, equal bytes are
  identical and differing bytes differ, whatever the dates; files of
  different sizes are not read; with content off, nothing is read.
  Tests: `contentCompareMakesEqualBytesIdentical`,
  `contentCompareFindsDifferentBytesWithoutReadingOtherSizes`
  (foldercompare).
- **AC-005** (REQ-DIRCMP-005) — A stopped comparison keeps what it
  found and says it was stopped; the window stays usable while a
  comparison runs. Tests: `aStoppedCompareKeepsWhatItFound`
  (foldercompare), `theWindowStaysUsableWhileComparing` (mainwindow).
- **AC-006** (REQ-DIRCMP-006) — The list shows each entry with its
  verdict and both sides' size and date, differences first; the
  summary line counts each kind, and says the folders match when
  nothing differs. Test: `theSummaryCountsTheVerdicts` (foldercompare).
- **AC-007** (REQ-DIRCMP-007) — Marking puts the differing entries of
  each side on its pane's marks — identical entries and folders on
  both sides unmarked — and the marked files then copy to the other
  pane with F5. Tests: `applyingTheCompareMarksBothPanes`,
  `theMarkedFilesCopyToTheOtherPaneWithF5` (mainwindow).
- **AC-008** (REQ-DIRCMP-008) — A pane marks a given list of paths,
  the old marks give way, unknown paths are passed over, the cursor
  comes to the first mark. Test:
  `selectPathsMarksTheNamedPathsAndSetsTheCursor` (panewidget).

| AC | Requirement | Test |
|---|---|---|
| AC-001 | REQ-DIRCMP-001 | `theWindowComparesTheFoldersInItsTwoFields` (foldercompare), `compareFoldersOpensWithBothPaneFolders` (mainwindow) |
| AC-002 | REQ-DIRCMP-002 | `pairsEntriesByNameAndKind` (foldercompare) |
| AC-003 | REQ-DIRCMP-003 | `entriesOnOneSideAreReportedSo`, `verdictsFollowSizeAndDate`, `theDateToleranceIsTwoSeconds` (foldercompare) |
| AC-004 | REQ-DIRCMP-004 | `contentCompareMakesEqualBytesIdentical`, `contentCompareFindsDifferentBytesWithoutReadingOtherSizes` (foldercompare) |
| AC-005 | REQ-DIRCMP-005 | `aStoppedCompareKeepsWhatItFound` (foldercompare), `theWindowStaysUsableWhileComparing` (mainwindow) |
| AC-006 | REQ-DIRCMP-006 | `theSummaryCountsTheVerdicts` (foldercompare) |
| AC-007 | REQ-DIRCMP-007 | `applyingTheCompareMarksBothPanes`, `theMarkedFilesCopyToTheOtherPaneWithF5` (mainwindow) |
| AC-008 | REQ-DIRCMP-008 | `selectPathsMarksTheNamedPathsAndSetsTheCursor` (panewidget) |

## §G Out of Scope

### Out of Scope — inside folders, and sync
- Comparing the contents of folders that stand on both sides;
  recursing to any depth; hiding the pairs that match.
- Copying, deleting or updating anything from the compare window — no
  sync preview, no "copy to other side" button, no mirror. `SYNC-001`
  builds the actions on this comparison's engine.

### Out of Scope — the file compare
- A byte compare of two chosen files in the Compare files window;
  an image compare; hiding unchanged lines there (the roadmap's
  "byte compare, image compare" cells stay open for their own SPEC).
- Opening a file pair from the folder list into Compare files
  (a double-click nicety for a later revision).

### Out of Scope — options and their remembering
- A size threshold, a name-pattern filter, a date tolerance the user
  can change: 2 seconds is fixed, as the brief says.
- Remembering the compare-by-content choice between starts: the
  checkbox starts switched off, every time.
- A choice to include or exclude hidden entries: what is on the disk
  is compared, hidden entries included.

### Out of Scope — windows, panes and keys
- Navigating the panes difference by difference from the window;
  marking in one pane only; the result list acting as files (drag,
  open, copy from the list) — the panes' marks are the only interface.
- A shortcut key of its own and a button in the panes' tool-bar row:
  the File menu item is the entry; whether the tool also gets a key
  is the one open question of this plan (`plan.md` §F, recommended:
  no key).
- Settings keys of any kind; a second window remembering the last two
  folders.

## §H References

- `research.md` — evidence with `file:line`, the engine/window shapes,
  the worker pattern, the THUMB-001 and UNDO-001 overlap notes, the
  measured baselines.
- `plan.md` — decisions, file-by-file plan, tests, milestones,
  hazards.
- `acceptance.md` — the scenarios, quality gate, definition of done.
- `spec-compact.md` — the same SPEC, short.
- `.moai/plans/roadmap.md` — the DIRCMP-001 brief (Stage F) and the
  SYNC-001 dependency note.
- `SPEC-THUMB-001` — the `FileView` path-selection APIs this SPEC's
  pane seam is written on; the run waits for it.
- `SPEC-UNDO-001` (in run) — co-edits `PaneWidget.{h,cpp}` and
  `tests/panewidget.cpp` with this SPEC, in different regions and
  methods; `MainWindow.cpp` apart (its Edit menu and undo wiring vs
  this SPEC's tools block and File-menu row); no compile dependency,
  so not in `depends_on` — the merges are sequenced one writer at a
  time, and M0 re-reads what has landed (`research.md` §8,
  `plan.md` §0).
- `DuplicatesWindow` / `DuplicateFinder` — the worker-thread, stop and
  summary shapes this SPEC follows; `CompareWindow` / `LineDiff` — the
  window-with-accessors test shape.
