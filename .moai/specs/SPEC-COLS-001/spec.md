---
id: SPEC-COLS-001
title: "Column chooser: Created and Extension columns, names without extensions"
version: "1.0.0"
status: completed
created: 2026-12-05
updated: 2026-12-05
author: MoAI (orchestrator)
priority: P2
phase: "v0.3.1 target"
module: "src/panels/FileModel, src/panels/FileView, src/app/Settings"
lifecycle: spec-anchored
tags: "columns, created, extension, hide-extensions, header, chooser, settings, per-pane"
tier: S
depends_on: [SPEC-THUMB-001]
---

# SPEC-COLS-001 — Column chooser: Created and Extension columns, names without extensions

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase), on the owner's research and binding decisions; awaiting the plan audit and the owner's review |
| 2026-12-05 | MoAI (orchestrator) | Plan audit iteration 1 PASS at 1.0 (Tier S threshold 0.75): two optional notes applied (the pronoun subject of REQ-COLS-003 and REQ-COLS-006, two citation line numbers); owner approved the plan and kept Tier S |
| 2026-12-05 | MoAI (orchestrator) | Run-gate plan audit iteration 2 FAIL on one blocking defect (the stale `test_mainwindow` count) plus citation drift from the SPEC-WORK-001 / SPEC-SESS-001 merge: §B citations re-read against `main` at `46cf3fd` and corrected, no requirement wording changed; the frontmatter status wrongly flipped to implemented by the roadmap-hygiene commit restored to draft (nothing of this SPEC is on `main`) |
| 2026-12-05 | MoAI (orchestrator) | Sync review record: `main` (with SPEC-TABS-001) merged into the branch (`f8fafd7`; three keep-both conflicts in `Settings.{h,cpp}` and `structure.md` resolved by hand, suite 18 of 18), branch merged into `main` at `7e5cc5d`; status completed (1.0.0) |
| 2026-12-05 | MoAI (manager-develop) | Run phase taken on: draft → in-progress; the run works in the worktree `rust-commander-spec-cols-001` (branch `WT-cols-columns`, at `89d5be4`), the SPEC documents stay here on `main` |
| 2026-12-05 | MoAI (manager-docs) | Sync phase: in-progress → implemented; README and the project documents in the worktree brought up to date with the column chooser, sync evidence in progress.md §E.4; the roadmap row is the orchestrator's |

## §A Overview

A pane of the file manager shows four columns: Name, Size, Type and
Modified. Nothing about them can be chosen: no column for the date a
file was created, none for its extension, no way to hide a column, no
way to change their order, and the choice would not be remembered if
there were one. Other managers of this family show more and remember
it; Total Commander, in particular, shows names without their
extensions while every operation still uses the full name.

This SPEC adds, for each pane separately:

- a **Created** column (the moment the item came into being, as the
  storage tells it);
- an **Extension** column (the suffix after the last dot of the name,
  spelled exactly as the name spells it);
- a **hide-extensions** choice, so names are shown without their
  extension while the full name keeps working everywhere it is used;
- a **column chooser**: which columns are shown and in which order,
  offered on the pane's header and remembered for the next start. The
  Name column can be hidden by nobody and always stays first.

The Type column stays what it is: it is the "kind" column; no second
kind column is added. The auto-hide of columns in a narrow pane stays
exactly as it works today — chosen columns give way when the pane is
too narrow and come back when it widens.

The roadmap sized this brief as M; the owner set Tier S on 2026-12-05
and cut nothing from the brief above. Whether the whole brief fits the
Tier S file guidance is stated in `plan.md` §Q ("Tier fit").

### Problem statement

As the user, I want to see when a file was created and what its
extension is, to show names without their extensions as Total
Commander does, and to choose which columns my panes show and in which
order — with the choice remembered — so that each pane shows what I
work with, not what the app picked for me.

### Goals

- Two new columns, chosen per pane, that read and sort like the
  existing ones (folders first, name as the tiebreak).
- Names without extensions are a display choice only: nothing that
  uses a name — opening, renaming, copying, marking by pattern, the
  live filter, sorting, the quick search — sees a difference.
- A chooser in one place per pane (the header), remembered at once.
- A user who never opens the chooser sees today's panes, to the pixel
  and the behaviour, including the narrow-pane give-away of columns.

## §B Background

- The file list is not the system's own file model. It is a custom
  table over per-entry records (`src/panels/FileModel.h:15-25`), filled
  by one listing pass on a worker thread (`FileModel.cpp:141-166`).
  Each record already carries a lower-cased suffix and a modification
  time (`FileModel.cpp:150-151`); no creation time is read anywhere in
  the list today (the properties window reads it for one file,
  `src/tools/PropertiesWindow.cpp:112`).
- The four columns and their titles come from the model
  (`FileModel.h:42-48`, `FileModel.cpp:424-441`); the widths are set
  once when a pane's list is built (`src/panels/FileView.cpp:198-208`).
  Nothing about the header is saved or restored.
- The auto-hide is computed: when the pane is narrower than the
  columns need, Type gives way first, then Modified, then Size, and
  the Name column keeps a minimum room (`FileView.cpp:300-319`,
  `kMinNameWidth` `FileView.cpp:37`). The order is pinned by
  `narrowPanesDropColumns` (`tests/fileview.cpp:668`), whose own
  comment reads "the type goes, then the date, then the size" — so the
  brief's "hidden right to left" and today's behaviour already differ;
  this SPEC keeps today's behaviour and extends it.
- Sorting goes through a proxy that compares records directly
  (`src/panels/FileProxyModel.cpp:107-148`): folders first, sizes by
  number, types and modification times by their values, ties by name.
  A time without a value sorts first — the shape the new Created
  column follows.
- Names reach the screen through one paint path; the text of a cell
  can be exchanged for display without changing what the model hands
  out (`FileView.cpp:82-91`, where the delegate already adjusts every
  cell's text options before painting).
- Two places read the *displayed* name: the quick search
  (`FileView.cpp:641`) and Select group / Unselect group
  (`src/app/MainWindow.cpp:701`). They must keep matching the full
  name when the extension is hidden; that is why the display change
  stays in the paint path (plan.md §B).
- Settings are one INI file with per-pane keys already: the tabs of a
  pane live under `panes/<n>/tabs`
  (`src/app/Settings.cpp:124-132`), written when the window closes
  (`MainWindow.cpp:1080-1081`). Everything else is written the moment it
  changes.
- The file list has no context menu on its header today, and neither
  has any other table in the app. The one view-level context menu of
  the tools (SearchWindow) is a menu over rows, not over the header.

## §C Requirements (GEARS)

Delta markers: `[MODIFY]` `src/panels/FileModel.{h,cpp}`,
`src/panels/FileView.{h,cpp}`, `src/app/Settings.{h,cpp}`,
`src/app/MainWindow.cpp`, `tests/fileview.cpp`, `tests/mainwindow.cpp`.

- **REQ-COLS-001** — When a folder is listed, the file list shall be
  able to show a Created column holding the moment each item came into
  being, read in the same listing pass as the other attributes; when
  the storage keeps no such moment for an item, that item's cell shall
  be empty.
- **REQ-COLS-002** — The file list shall be able to show an Extension
  column holding, for each file, the part of its name after the last
  dot of that name, spelled exactly as the name spells it; a folder,
  and a name whose extension is empty (a dot at the start or at the
  end), shall show an empty cell.
- **REQ-COLS-003** — While a pane is set to hide extensions, the pane shall
  show each file's name without its extension and without the dot,
  names without an extension unchanged, and the hidden part shall
  still take part in everything the name is used for: opening,
  renaming, copying, marking by pattern, the live filter, sorting and
  the quick search.
- **REQ-COLS-004** — When the user opens the column menu on a pane's
  header, the pane shall let the user show or hide every column other
  than the Name column and shall offer the hide-extensions choice in
  the same menu; the Name column shall have no way to be hidden.
- **REQ-COLS-005** — The pane shall let the user change the order of
  the shown columns from the same header menu, one place at a time;
  the Name column shall always be the first column and shall not be
  moved.
- **REQ-COLS-006** — When a pane is too narrow for the chosen columns,
  the pane shall hide optional columns — the columns this SPEC adds before
  the older ones — and shall show them again when the pane widens; the
  Name column shall always keep room to be read.
- **REQ-COLS-007** — When the user changes the shown columns, their
  order or the hide-extensions choice of a pane, the change shall be
  stored for that pane at once and restored on the next start; where
  nothing is stored, the pane shall start with the Name, Size, Type
  and Modified columns in that order, extensions shown, as it does
  today.
- **REQ-COLS-008** — When the user sorts by the Created or the
  Extension column, the pane shall order the rows by that column — by
  moment, with entries that have no moment first, and by extension
  regardless of case — keeping folders first and falling back to
  today's name order when the column ties.

## §D Constraints

- No new dependency and no new test program; the Qt floor stays 6.5
  (`CMakeLists.txt:17`).
- The list stays the custom table over its own records; the creation
  time is read in the listing that already walks the folder, not in a
  second pass.
- Showing a name without its extension is a display concern only:
  what the model hands out stays the full name for every reader.
- Each pane decides for itself; the two panes never share a choice.
- With nothing stored, a pane looks and behaves as today: same
  columns, same order, same widths, same give-away order in narrow
  panes (pinned by the existing narrow-panes test).
- The listing never announces later changes for the new columns (they
  are fixed when the folder is listed), keeping the dataChanged
  contract of `FileModel.cpp:264-271` intact.
- Tier S budget: 8 requirements, 8 acceptance criteria, met by
  grouping. The file count exceeds the Tier S guidance; see
  `plan.md` §Q.

## §E Non-Functional Requirements

- One listing pass per folder, as today; no second walk for creation
  times; the listing's cancel check keeps bounding it.
- No new thread and no new timer; the column menu is built when it is
  asked for and thrown away after.
- Narrowing and widening a pane does not flicker columns (the width
  rule of today, decided by the pane's own width, is kept).

## §F Acceptance Criteria

All are checked offscreen in the two test programs the SPEC touches.
Trace: every AC names its requirements and its test.

- **AC-001** (REQ-COLS-001) — Given a listed folder holding files and
  folders, when the Created column is chosen, then every row shows the
  item's creation time in the same shape as the Modified column, and
  each cell equals the same shaping of that item's stored creation
  time; given an item whose storage keeps no creation time, then its
  cell is empty. Test: `theCreatedColumnShowsTheBirthTimes`.
- **AC-002** (REQ-COLS-002) — Given files named `Photo.JPG`,
  `archive.tar.gz`, `.gitignore` and `README`, and a folder, when the
  Extension column is chosen, then the cells read `JPG`, `gz`, empty
  and empty, and the folder's cell is empty. Test:
  `theExtensionColumnAnswersToTheName`.
- **AC-003** (REQ-COLS-003) — Given a pane holding `report.txt` and
  `.gitignore` with hide-extensions on for that pane, then the rows
  read `report` and `.gitignore`; when a quick search of `txt` is
  typed, it still lands on `report.txt`; when the choice is taken off,
  the row reads `report.txt` again. Test:
  `hiddenExtensionsKeepQuickSearchWorking`.
- **AC-004** (REQ-COLS-003) — Given hide-extensions on, when Select
  group is asked for the pattern `*.txt` over files, then `report.txt`
  is marked, and Unselect group clears it again; when Rename is asked,
  the field offers `report.txt`. Test:
  `selectGroupAndRenameKeepTheWholeName`.
- **AC-005** (REQ-COLS-004, REQ-COLS-005) — Given the column menu
  opened on a pane's header, then it lists the columns with a check on
  the shown ones, no way to hide the Name column, a way to move a
  column one place left or right, and the hide-extensions choice;
  when a column is unchecked, it disappears; when a column is moved,
  its order changes by one place and the Name column stays first.
  Test: `theHeaderMenuChoosesHidesAndOrders`.
- **AC-006** (REQ-COLS-006) — Given Created and Extension chosen in a
  wide pane, then all chosen columns show; when the pane narrows step
  by step, then Extension hides first, then Created, then today's
  order (Type, Modified, Size), the Name column always visible; when
  the pane widens again, they all return. Test:
  `chosenColumnsGiveWayAndComeBack`.
- **AC-007** (REQ-COLS-007) — Given pane one shows Created and hides
  extensions while pane two is as it came, when those choices are
  made, then the stored record of pane one holds them at once and
  pane two's record is untouched; when a fresh window is built, pane
  one comes back that way and pane two as today; given no stored
  record, a pane starts as today. Test:
  `theColumnChoiceIsStoredAndRestored`.
- **AC-008** (REQ-COLS-008) — Given a folder whose files differ in
  creation time and extension, when sorted by Created, then folders
  come first in name order and files follow by moment, oldest first,
  descending flipping the files; rows equal in the sorted column fall
  back to name order; when sorted by Extension, files spelled `jpg`
  and `JPG` sit together. Test: `theNewColumnsSortThroughTheProxy`.

| AC | Requirement | Test |
|---|---|---|
| AC-001 | REQ-COLS-001 | `theCreatedColumnShowsTheBirthTimes` (fileview) |
| AC-002 | REQ-COLS-002 | `theExtensionColumnAnswersToTheName` (fileview) |
| AC-003 | REQ-COLS-003 | `hiddenExtensionsKeepQuickSearchWorking` (fileview) |
| AC-004 | REQ-COLS-003 | `selectGroupAndRenameKeepTheWholeName` (mainwindow) |
| AC-005 | REQ-COLS-004, REQ-COLS-005 | `theHeaderMenuChoosesHidesAndOrders` (fileview) |
| AC-006 | REQ-COLS-006 | `chosenColumnsGiveWayAndComeBack` (fileview) |
| AC-007 | REQ-COLS-007 | `theColumnChoiceIsStoredAndRestored` (mainwindow) |
| AC-008 | REQ-COLS-008 | `theNewColumnsSortThroughTheProxy` (fileview) |

The branch of AC-001 and AC-008 that needs a storage without creation
times cannot be produced on the machine the tests run on; how it is
covered is said in `plan.md` §L (hazards).

## §G Out of Scope

### Out of Scope — what the chooser does not offer
- Dragging header sections with the mouse to reorder columns.
- Resizing columns by numbers, or remembering column widths: widths
  stay as they are today (fixed defaults, Name taking the rest).
- A column chooser in a dialog of its own; a second entry in the
  View menu.
- Choosing columns per tab: the choice is per pane, as the brief says.
- A separate "kind" column: the Type column is the kind column, by the
  owner's decision.

### Out of Scope — sorting and the empty folder
- Remembering the sorted column and its direction across a restart;
  a natural-versus-alphabetical choice; a message in an empty folder
  (the brief of SORT-001).

### Out of Scope — display of names elsewhere
- Hiding extensions in the folder tree, the search results, the
  duplicates window, the viewer titles or any other list; the choice
  belongs to a pane's file list.
- Lower-casing or otherwise normalising the shown extension: the
  column spells it as the name does.

### Out of Scope — related code
- Thumbnails and the tile view (SPEC-THUMB-001); a settings page for
  columns; undo of a column change; scripting or command-line control
  of columns.

## §H References

- `plan.md` — the decisions, the file-by-file plan, the tests, the
  hazards, the Tier-fit note.
- The owner's research, 2026-12-05 (orchestrator's copy:
  `cols001-research.md`), and the owner's binding decisions of the
  same day (Tier S; Type stays the kind column; auto-hide stays;
  planned against `main`; per pane, not per tab).
- `.moai/plans/roadmap.md` — the COLS-001 brief and the Stage C
  grouping.
- `SPEC-THUMB-001` — reworks this same view; this SPEC is planned
  against `main` after it merges, and its out-of-scope note names
  "other column layouts", so the two do not collide.
- `SPEC-TABS-001` §E — the per-pane settings pattern this SPEC follows.
