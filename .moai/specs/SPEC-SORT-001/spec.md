---
id: SPEC-SORT-001
title: "Sort order settings and the empty-folder message"
version: "0.1.0"
status: planned
created: 2026-12-05
updated: 2026-12-05
author: MoAI (orchestrator)
priority: P2
phase: "v0.3.1 target"
module: "src/panels/FileProxyModel, src/panels/FileView, src/app/Settings"
lifecycle: spec-anchored
tags: "sort, natural order, alphabetical, folders first, mixed, settings, view menu, empty folder, message"
tier: M
depends_on: [SPEC-THUMB-001, SPEC-COLS-001]
---

# SPEC-SORT-001 — Sort order settings and the empty-folder message

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase), from the roadmap brief and this session's research; the interview could not be run in this session, so the brief's open questions carry recommended defaults marked in `plan.md` |
| 2026-12-05 | MoAI (orchestrator) | Plan-audit revision (iteration 1, findings applied in place): AC-004 rewritten to the stored-pair default (B-1); every `sortsBySizeAndDate` citation re-pinned (M-1); "alphabetical" defined as the locale collation with a marker for the owner (m-1); the invalid-date exception written into REQ-SORT-002 (m-3); tie order and the no-folder input written down (m-4, m-5); citations and baselines re-pinned to the `main` that carries `SPEC-COLS-001` and `SPEC-TABS-001` |

## §A Overview

The list of a pane sorts one way and only one way: names in natural
order (`file2` before `file10`), folders always above files, whatever
the column and the direction. Neither can be changed: a reader who
prefers the dictionary's order — `file10` before `file2`, as most
alphabetical lists give it — and a reader who wants folders mixed into
their place by size or by date have no way to say so, and the choice
would not be remembered if there were one. And when a folder holds
nothing, the pane says so only in small print at the bottom
("Nothing here" in the status line); the list itself sits there blank,
with no word in it.

This SPEC adds:

- a **name order** setting: natural (digits read as numbers, as today)
  or alphabetical (the platform's dictionary order — the same name
  comparison with every run of digits read as characters, so `file10`
  comes before `file2`; byte order is the rejected alternative, kept
  for the owner at the `plan.md` §C marker);
- a **folder place** setting: folders before files (as today), or mixed
  in with them, ordered by the sorted column like everything else;
- both as checkable entries of the View menu, working the way the
  folder-tree switch works, remembered at once for the next start;
- a **message in the list** when the shown folder has been listed and
  holds nothing at all — and only then: not when the live filter or the
  hidden-file rule keeps a non-empty folder's rows out of view.

The sorting that exists is not redefined: the same columns sort the
same way, the same tie-break falls back to the name order, folders keep
standing first in a descending sort, and nothing sorts on its own — the
only re-sorts are still the user's (a header click, now also a sort
switch). `SPEC-COLS-001`'s Created and Extension columns, merged onto
`main`, sort under these settings like every other column.

### Problem statement

As the user, I want to choose whether names sort naturally or
alphabetically, and whether folders gather above the files or stand in
with them, to have the choice remembered, and to see a plain word in
the list when a folder is empty, so that the list reads the way I think
and an empty folder does not look like a mistake.

### Goals

- Two settings, one checkable entry each in the View menu, acting on
  the pane that was used last, remembered the moment they change.
- With nothing stored, and with both settings at their defaults, the
  list orders exactly as it orders today, to the row.
- The setting's re-sort is the same re-sort a header click runs: once,
  on the user's act, never on data arriving afterwards.
- An empty folder says so in the list; a folder whose rows are hidden
  by the filter or by the hidden-file rule does not lie that it is
  empty.

## §B Background

- The order of a pane is decided by its `FileProxyModel`
  (`src/panels/FileProxyModel.cpp:107-159`): a folder rule above every
  column (`:119-121`) keeps folders first, flipping with the direction so
  a descending sort does not sink them; a per-column switch compares by
  that column's value; ties fall back to a `QCollator` member set once,
  in the constructor, to numeric mode and case-insensitivity
  (`:8-9`) — natural order, and the only order there is
  (`FileProxyModel.h:12-14`). The collator is the tie-break of every
  column, not only the Name column (`:155-157`).
- The proxy sorts when it is told: `setDynamicSortFilter(false)`
  (`FileProxyModel.cpp:15`) keeps data arriving later — above all the
  folder sizes, measured one by one (`FileModel.cpp:273-274`) — from
  moving the rows under the cursor. Header clicks and the initial order
  go through explicit `sort()` calls (`FileView.cpp:229-230`,
  `FileProxyModel.cpp:16`); an explicit `sort()` re-sorts the whole list
  with `dynamicSortFilter` off, which `tests/filemodel.cpp`
  `sortsBySizeAndDate` already drives and pins (`tests/filemodel.cpp:45`,
  `:358-402`).
- The listing itself ends in a source reset (`FileModel.cpp:133-140`),
  after a worker-thread pre-sort in natural order
  (`FileModel.cpp:199-207`) that only keeps the rows quiet until the
  view's criteria order them.
- The empty folder is told only in the status line: "Nothing here" when
  no rows show and nothing is loading, "Loading…" while it runs
  (`src/panels/PaneWidget.cpp:1939-1940`), and "%1 of %2 shown" when a
  filter narrows a non-empty folder (`:1949-1950`). The list area paints
  nothing of the kind (`FileView::paintEvent`,
  `src/panels/FileView.cpp:465-495`).
- The quick search hides nothing — it walks the cursor and shows a small
  label (`FileView.cpp:784-868`) — so an empty-looking list can only
  come from the live filter or the hidden-file rule (both in
  `filterAcceptsRow`, `FileProxyModel.cpp:89-105`), both of which are
  the view hiding rows of a folder that is not empty.
- A folder that cannot be read (gone, no permission) lists with an
  error (`FileModel.cpp:127-141`) that today **nothing displays** — the
  proxy carries `error()` (`FileProxyModel.cpp:76-80`) and no reader
  exists (grepped). An unreadable folder is not an empty folder, and the
  new message stays silent for it.
- The View menu is where the comparable settings live: "Show hidden
  files", "Show folder sizes", "Folder tree" — three checkable entries
  (`MainWindow.cpp:413-422`, added at `:651-653`) acting through the
  active pane, their checkmarks following it in `refreshActions()`
  (`:891-893`). The folder-tree switch is the one that is remembered
  the way a setting is in this app: written the moment it changes
  (`PaneWidget.cpp:1584`), read into each pane at construction
  (`:223`), while the two panes may still differ during a session
  (`tests/mainwindow.cpp:1094` `theFolderTreeSwitchShowsInBothPanes` pins the
  divergence). Hidden files and folder sizes are not remembered (the
  accessors exist for hidden files, `Settings.cpp:66-74`, but nothing
  writes them; folder sizes are a plain member, `PaneWidget.cpp:1621-1628`);
  text size is remembered globally (`MainWindow.cpp:734-738`, applied at
  `:237`).
- Settings accessors are one-line static pairs written straight through
  (`Settings.cpp:96-104`), and the app's keys sit under `files/` for
  exactly this kind of choice (`files/showHidden` `:66-74`,
  `files/folderTree` `:96-104`).

## §C Requirements (GEARS)

Delta markers: `[MODIFY]` `src/panels/FileProxyModel.{h,cpp}`,
`src/panels/FileView.{h,cpp}`, `src/app/Settings.{h,cpp}`,
`src/app/MainWindow.{h,cpp}`, `src/panels/PaneWidget.cpp`,
`tests/filemodel.cpp`, `tests/mainwindow.cpp`, `tests/fileview.cpp`. No
new file, no new test program, no new dependency; the Qt floor stays 6.5
(`CMakeLists.txt:17`).

Acceptance summary (Given-When-Then in `acceptance.md` §D — six
criteria over six tests; none run yet):

| AC | REQ | test program · test | status |
|---|---|---|---|
| AC-001 | 001 | filemodel · theNameOrderFollowsItsSetting | planned |
| AC-002 | 002 | filemodel · foldersFirstAndMixedFollowTheirSetting | planned |
| AC-003 | 003 | mainwindow · theSortSwitchesAreViewMenuEntries | planned |
| AC-004 | 004 | mainwindow · theSortChoicesAreStoredAndRestored | planned |
| AC-005 | 005 | fileview · anEmptyFolderSaysSoInTheList | planned |
| AC-006 | 006 | fileview · aFolderHidingItsRowsIsNotCalledEmpty | planned |

- **REQ-SORT-001** — While the name order of a pane is set to natural,
  the pane shall order names with every run of digits read as a number,
  so that `file2` comes before `file10`; while the name order is set to
  alphabetical, the pane shall order names the way the pane's own
  collation orders them with every run of digits read as characters —
  the locale's dictionary order, so that `file10` comes before `file2`
  and an accented name such as `Éclair` stands with the `E` names, not
  last; and whichever is set shall decide
  every order the name decides — the Name column's sort, the tie-break
  under every other column's sort, and the order a freshly listed folder
  arrives in — while how names of different case compare stays as it is
  today (case does not matter, in either setting).
- **REQ-SORT-002** — While a pane is set to keep folders before files,
  the pane shall order every folder above every file, whatever column is
  sorted and whichever direction, descending included, as it does today;
  while the pane is set to mix folders in, the pane shall order folders
  and files together by the sorted column alone, the direction turning
  them alike — an entry whose date for the sorted column is missing
  excepted, standing first in either direction, as it does today (the
  inherited branch, not these settings'); and rows that tie in the
  sorted column shall follow the
  name order of REQ-SORT-001 under either setting.
- **REQ-SORT-003** — While the window is open, it shall offer each of
  the two choices as a checkable entry of the View menu that acts on
  the pane used last, the way the folder-tree switch does: the
  checkmark follows that pane, and when the entry is used the pane's
  list is ordered again at once by the same ordering a click on a
  column header runs — while nothing orders the rows on its own
  afterwards: a size arriving, a thumbnail, a change in the folder
  moves no row because of these settings.
- **REQ-SORT-004** — When a pane's choice of name order or folder place
  is made, the choice shall be stored at once and a window built later
  shall start every pane with the stored choices; where nothing is
  stored, every pane shall start with natural name order and folders
  before files, ordered exactly as the panes order their rows today.
- **REQ-SORT-005** — When a pane's folder has been listed without error
  and holds no entries at all — the folder itself being empty, not only
  its view — the pane shall show a message in the empty list saying so;
  while the folder is being listed, and when its listing failed, the
  pane shall show no such message.
- **REQ-SORT-006** — While the folder a pane lists holds entries that
  the live filter or the hidden-file rule keeps out of the list, the
  pane shall not show the empty-folder message, whatever the list's
  emptiness looks like; the status line keeps telling what the view
  shows, as it does today.

## §D Constraints

- Qt 6.5+, C++20, no new library, no new test program, no new file;
  the only iconless-actions rule applies (no resource changes).
- The settings follow the folder-tree precedent: a checkable View-menu
  entry acting on the active pane, a `Settings` pair written through at
  once, each pane reading the stored value at construction; the two
  panes may differ during a session, as the folder tree's may.
- With both settings at their defaults and nothing stored, every row of
  every folder is ordered as `main` orders it today: the existing order
  tests pass unchanged (`tests/filemodel.cpp` `sortsBySizeAndDate`,
  `tests/fileview.cpp` `narrowPanesDropColumns`).
- The only re-sorts are the user's: a header click or a sort switch.
  `setDynamicSortFilter(false)` stays, and no new code path re-sorts on
  data arriving — the invariant `SPEC-THUMB-001` relies on
  (`GridProxyModel.h:9`: "the file proxy below decides both") holds.
- The message is drawn in the list area; the status line keeps every
  word it says today ("Nothing here", "Loading…", "%1 of %2 shown").
- The run starts from a `main` that carries `SPEC-COLS-001` (merged)
  and, before the first edit, `SPEC-THUMB-001` (its merge is the run's
  remaining precondition; `depends_on`; plan.md §0).

## §E Non-Functional Requirements

- A settings change re-sorts the rows the pane already holds: no
  re-listing, no re-reading of the folder, no worker thread started.
- The message is one painted line decided per paint from state the view
  already holds: no timer, no watcher, no extra widget kept alive.
- Storing a choice writes two booleans to the settings file, nothing
  more; no write happens at startup or at quit for them.

## §F Out of Scope (What NOT to build)

### Out of Scope — sorting beyond the brief
- A case-sensitivity choice: names of different case keep comparing
  without regard to case in both settings, as the collator is set today
  (`FileProxyModel.cpp:9`).
- Remembering the sorted column and its direction across a restart; a
  sort choice per column (the settings are about the name order and the
  folder place, not "sort sizes naturally").
- A sort-settings dialog or a settings page; per-tab sort choices (the
  choice is a pane's, as the folder tree's is).
- Sorting the folder tree, the search results, or any other list: the
  settings decide a pane's file list only.

### Out of Scope — the message beyond the brief
- A message for a failed listing (the error that today nothing shows):
  the empty message stays silent on error, and giving errors a face is
  its own work.
- A message while the quick search finds nothing: the quick search
  hides no rows and already says "nothing like this" in its own label
  (`FileView.cpp:864`).
- A "this folder is empty" button (create something, paste, go up): the
  message says, it does not offer.
- Styling the message beyond the theme's own palette: no new style
  block, no icon.

### Out of Scope — persistence and wiring
- Repairing the half-wired hidden-files setting (`Settings::setShowHidden`
  has no caller) or giving folder sizes a stored key: the comparable
  settings keep today's wiring; this SPEC follows the folder-tree
  precedent for its own two keys and touches nothing else's.
- Applying the choices to both panes at once (the text-scale pattern):
  the entries act on the active pane, as every View-menu switch does.

### Out of Scope — related code
- Thumbnails and the tile view (`SPEC-THUMB-001`); the Created and
  Extension columns and the header column menu (`SPEC-COLS-001`):
  COLS-001 is merged onto `main` and its code is what this plan reads;
  THUMB-001 runs on `WT-thumb-images`, and this SPEC runs after its
  merge, taking its code as it lands.
- The listing pre-sort in the worker thread (`FileModel.cpp:199-207`):
  it stays natural and folders-first; it is the quiet order the proxy
  overrules, not a setting of its own.

## §G References

- Brief: `.moai/plans/roadmap.md` § "SORT-001 — Sort order settings and
  the empty-folder message (S)"; the gap table's "Views and sorting"
  row, which lists natural sort, folders-first and the empty-folder
  message as the gaps this SPEC closes.
- `research.md` (this folder) — the sorting path, the empty state, the
  settings precedents, the test baselines, the branches in flight, the
  Qt facts to confirm at M0.
- `plan.md`, `acceptance.md`, `spec-compact.md` (this folder).
- `SPEC-COLS-001` — the Created/Extension sort branches these settings
  wrap, and the paint-capture test pattern the message's assertion
  reuses; `SPEC-THUMB-001` — the no-re-sort invariant these settings
  keep, and the merge the run waits for.
