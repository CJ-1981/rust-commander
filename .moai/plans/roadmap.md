# Rust Commander — Roadmap

A gap analysis against [Ferry](https://www.indus3.org/ferry/features.html)
(macOS only, native), turned into a staged roadmap. Written on 2026-12-05
against `main` at `f3900bf`.

## How to read this file

- Every SPEC ID in stages B-G is a **proposal**. None of those SPECs exists;
  the folder and the documents are made by `/moai plan` when a session starts
  one. If a name is taken by then, pick the next free one.
- "Size" is an estimate (S / M / L) from the README and the SPECs, not from
  reading the code of every module. Re-estimate in the plan phase.
- The "Have" column of the gap table comes from the README and the SPECs.
  The source was not re-read for this file. A feature the README does not
  mention is listed as a gap even where a small version of it may exist.
  Check the code before planning a SPEC that would touch such an item.

## In progress

A session that starts the plan, run or sync of a SPEC adds a row here first,
and removes it when the SPEC is committed or given up. A SPEC with a row is
being worked on: do not plan or run it in another session. A row older than
a day with nothing committed is probably an abandoned session; ask the owner
before removing it.

The phase is `plan`, `run` or `sync`. The branch column is `-` while the
work sits in the main checkout.

| SPEC | Phase | Started | Branch | Session note |
|---|---|---|---|---|
| SPEC-HEX-001 | plan | 2026-12-05 | - | ZCode orchestrator session, plan written by one background agent in the main checkout; proposed as `HEX-001`. Plan audit 1: FAIL at 0.81 (2 blocking, 1 major, 8 minor). Its revision is finished: all findings are applied in the six files and `plan.md` is pinned to `main` at `19cf76c`; the revising agent's final pass over the citations did not run, so audit 2 is to check them. The dependency THUMB-001 is merged (`cf3ac7b`). Audit 2 (2026-12-12, delta-scoped, by the orchestrator and not an independent auditor; no score) found every finding of audit 1 applied. Do not run it until the owner has answered the `[NEEDS CLARIFICATION]` markers in `plan.md`; M0 re-reads the citations. |
| SPEC-BARS-001 | plan | 2026-12-05 | - | ZCode orchestrator session, plan written by one background agent in the main checkout; proposed as `BARS-001`. Plan audit 1: FAIL at 0.75 (1 blocking, 1 major, 5 minor); findings applied in `894821d`. Dependencies THUMB-001 and TABS-001 are merged. Audit 2 (2026-12-12, delta-scoped, by the orchestrator and not an independent auditor; no score) found every finding of audit 1 applied. Do not run it until the owner has answered the `[NEEDS CLARIFICATION]` markers in `plan.md`; M0 re-reads the citations. |
| SPEC-SETTINGS-001 | plan | 2026-12-05 | - | ZCode orchestrator session, plan written by one background agent in the main checkout; proposed as `SETTINGS-001`. Plan audit 1: FAIL at 0.84 (2 blocking, 1 major, 6 minor). Its revision is finished (`0192255`): the six files agree with the rewritten `plan.md`, which is pinned to `main` at `333f556`. Depends on `SPEC-PALETTE-001`, which is planned and not run. Audit 2 (2026-12-12, delta-scoped, by the orchestrator and not an independent auditor; no score) found every finding of audit 1 applied. Do not run it until the owner has answered the `[NEEDS CLARIFICATION]` markers in `plan.md`; M0 re-reads the citations. |
| SPEC-SORT-001 | plan | 2026-12-05 | - | ZCode orchestrator session, plan written by one background agent in the main checkout; proposed as `SORT-001`. Plan audit 1: FAIL at 0.94 (1 blocking, 1 major, 5 minor); findings applied in `62812f6`. Tier M, not the S of its brief. Dependencies THUMB-001 and COLS-001 are merged. Audit 2 (2026-12-12, delta-scoped, by the orchestrator and not an independent auditor; no score) found every finding of audit 1 applied. Do not run it until the owner has answered the `[NEEDS CLARIFICATION]` markers in `plan.md`; M0 re-reads the citations. |
| SPEC-PANELS-001 | plan | 2026-12-05 | - | ZCode orchestrator session, plan written by one background agent in the main checkout; proposed as `PANELS-001`. Plan audit 1: FAIL at 0.88 (1 blocking, 1 major, 5 minor); findings applied in `bba7263`. Dependencies THUMB-001, TABS-001 and COLS-001 are merged. Audit 2 (2026-12-12, delta-scoped, by the orchestrator and not an independent auditor; no score) found every finding of audit 1 applied. Do not run it until the owner has answered the `[NEEDS CLARIFICATION]` markers in `plan.md`; M0 re-reads the citations. |
| SPEC-EDIT-001 | plan | 2026-12-05 | - | ZCode orchestrator session, plan written by one background agent in the main checkout; proposed as `EDIT-001`. Plan audit 1: FAIL at 0.81 (1 blocking, 2 major, 6 minor); findings applied in `30d9140`. No dependency on another SPEC. Audit 2 (2026-12-12, delta-scoped, by the orchestrator and not an independent auditor; no score) found every finding of audit 1 applied. Do not run it until the owner has answered the `[NEEDS CLARIFICATION]` markers in `plan.md`; M0 re-reads the citations. |
| SPEC-DIRCMP-001 | plan | 2026-12-05 | - | ZCode orchestrator session, plan written by one background agent in the main checkout; proposed as `DIRCMP-001`. Plan audit 1: FAIL at 0.81 (1 blocking, 4 major, 7 minor); findings applied in `c280091`. The dependency THUMB-001 is merged (`cf3ac7b`). Audit 2 (2026-12-12, delta-scoped, by the orchestrator and not an independent auditor; no score) found every finding of audit 1 applied. Do not run it until the owner has answered the `[NEEDS CLARIFICATION]` markers in `plan.md`; M0 re-reads the citations. |
| SPEC-CLIPHIST-001 | plan | 2026-12-05 | - | ZCode orchestrator session, plan written by one background agent in the main checkout; proposed as `CLIPHIST-001`. Plan audit 1: FAIL at 0.85 (2 blocking, 3 major, 5 minor); findings applied in `4f1471a`. Tier L by its line count, not the M of its brief; no design document (as `SPEC-THUMB-001`). The dependency THUMB-001 is merged (`cf3ac7b`). Audit 2 (2026-12-12, delta-scoped, by the orchestrator and not an independent auditor; no score) found every finding of audit 1 applied. Do not run it until the owner has answered the `[NEEDS CLARIFICATION]` markers in `plan.md`; M0 re-reads the citations. |
| SPEC-PALETTE-001 | plan | 2026-12-05 | - | ZCode orchestrator session, plan written by one background agent in the main checkout; proposed as `PALETTE-001`. Plan audit 1: PASS at 0.95 (2 minor). Its citations are re-pinned to `main` at `dfb9c14`; the agent's self-review of them did not finish, so audit 2 is to check them. Audit 2 (2026-12-12, delta-scoped, by the orchestrator and not an independent auditor; no score) confirmed the re-pin. It waits for the owner's decisions on its five markers. |

## Open work (2026-12-12)

Merged into `main`: stages A and B, the PREVIEW part of D, all of F except
DIRCMP-001, BASKET-001, CLIPHIST-001 and SYNC-001, and SEARCH-001 of G; plus
`SPEC-RENAME-001`, `SPEC-COMPARE-001` and `SPEC-DND-001`, which were not in
the roadmap.

- **Written, audited once, waiting (9):** PALETTE-001, SORT-001, PANELS-001,
  SETTINGS-001, CLIPHIST-001, EDIT-001, HEX-001, DIRCMP-001, BARS-001. Each
  row above says its audit result and what is still owed. A delta-scoped
  second check on 2026-12-12, by the orchestrator and not an independent
  auditor, found every finding of the first audits applied; a full second
  audit by an independent auditor has not run. The citations of SORT-001, PANELS-001, CLIPHIST-001,
  EDIT-001, DIRCMP-001 and BARS-001 were last read on 2026-12-05 and are
  re-read at the start of each run (a note in each `progress.md`).
- **No SPEC yet (5):** BASKET-001 and SFTP-001, whose dependencies
  (FLAT-001, ARCH-002) are merged and can be planned now; SYNC-001, which
  still waits on DIRCMP-001 (CLASH-001 and UNDO-001 are merged); NET-001 and
  S3-001, which wait on SFTP-001.
- **Tiers came out larger than estimated:** SORT-001 (M for S), CLIPHIST-001
  and ARCH-001 (L for M), FLAT-001 (L for M). Treat the sizes in the briefs
  as a lower bound.
- **Six SPEC folders hold only `spec.md`, `plan.md` and `acceptance.md`:**
  RENAME-001, COMPARE-001, DND-001, PREVIEW-001, ARCH-002, SEARCH-001. They
  were written and run by another session, without `research.md`,
  `spec-compact.md` or `progress.md`.

## State when this was written

- `SPEC-CLIP-001` (copy, cut, paste for files) is committed (`f3900bf`).
- Three SPECs are written and audit-ready, none run yet:
  - `SPEC-PATH-001` (M) — Copy path and name, Copy name, Copy path.
  - `SPEC-VIEW-001` (M) — syntax highlighting in the viewer and the editor.
  - `SPEC-THUMB-001` (L) — thumbnails, a tile view, an image viewer.

### Before the first new SPEC is run

- `SPEC-THUMB-001`'s plan audit passed on iteration 3 (delta-scoped,
  0.94 against the 0.85 a Tier L SPEC needs). Iteration 1 scored 0.69,
  iteration 2 0.88 with NEEDS REVISION. The seven minor slips iteration
  3 found are applied and were checked against the files by the
  orchestrator, not by an auditor. The Qt behaviour it relies on is
  taken from documentation, not probed; milestone M0 confirms it first.
- The baselines in the three plans were each measured before `SPEC-CLIP-001`
  was committed, and each SPEC adds tests to programs the others change too.
  Re-read the counts at the start of each run.
- `SPEC-PATH-001`, `SPEC-VIEW-001`, `SPEC-THUMB-001` and three
  `.moai/state/routing-pending-*.json` files are not tracked by git.

## Gap analysis, by Ferry's sections

Of the roughly 240 features Ferry lists: about 50 are here (some partly),
6 are in the three pending SPECs, about 175 are gaps, and about 8 are
macOS-only by nature (close button, Dock menu, Quick Actions, Finder
comments, iCloud sync of connections, the license).

| Ferry section | Have | In a pending SPEC | Gap |
|---|---|---|---|
| Window and panels | Two panes, command line, function-key row, divider that snaps, swap, clickable path, restored layout | — | Sidebar, stacked or single-panel layout, layout presets, hide or customize tool bars, status line (counts, selection size, free space), recent folders, drop onto a path button |
| Tabs | Remembered, renamed, dragged into order; locked to a folder, kept open, a tab menu, close others, reopen a closed tab, files dropped on a tab, a drag held over a tab, a tab dragged to the other pane (`SPEC-TABS-001`) | — | (none open; a lock icon that can be clicked and a drag image for a tab were named in review) |
| Getting around | Back, forward, up with the same selection; typed path with completion; auto-refresh | — | Single-click open, move to the nearest existing folder when one disappears, cloud badges, Download Now and Free Up Space |
| Views and sorting | Six columns (name, size, type, date modified, created, extension), sort by column, a per-pane column chooser, names without their extension (`SPEC-COLS-001`), a tile view with thumbnails and tile zoom and an image viewer (`SPEC-THUMB-001`), flat view and find big files (`SPEC-FLAT-001`), live filter, folder sizes, nine colour schemes, text size | Natural or alphabetical order and folders first as settings, the empty-folder message (`SPEC-SORT-001`, planned) | Tags and other columns; column view; pin to top; fonts; custom theme |
| Previews | Text viewer with syntax colours (`SPEC-VIEW-001`); image viewer with fit and zoom (`SPEC-THUMB-001`); a live preview that follows the selection (`SPEC-PREVIEW-001`) | Hex viewer (`SPEC-HEX-001`, planned) | Quick Look, hover preview, folder preview, slideshow |
| Working with files | Copy, cut, paste, F5 and F6, copy path and name (`SPEC-PATH-001`), new folder and file, trash, delete for good, undo and redo (`SPEC-UNDO-001`), checksums, duplicates, multi-rename, compare, keyboard marking, Keep both and Rename on a clash, Merge or Replace when a folder meets a folder of the same name, compress and extract (`SPEC-ARCH-001`) | — | Duplicate, Move To and Copy To with recent folders, new folder with selection, paste text as a file, hide or unhide, permissions, Put Back, folder tree as text, Open With several files |
| Copying | Operations window with Stop, Pause, Pause all and Resume, the waiting jobs listed and each one cancellable, speed and time left, a window that can be closed while the work goes on, jobs queued one at a time | — | Speed graph, instant same-disk copies |
| Clipboard history | — | — | All of it |
| Organize Automatically | — | — | All of it |
| Batch Rename | Masks, counters, dates, find and replace with regex, case, preview; swap and cycle names, all-or-nothing on error, saved settings (`SPEC-RENAME-001`) | — | — |
| Compare files and folders | Text compare with intra-line marks, next and previous difference, ignore spaces; hide unchanged lines, image compare, byte compare (`SPEC-COMPARE-001`) | Folder compare (`SPEC-DIRCMP-001`, planned) | Sync Folders (`SYNC-001`) |
| Sync Folders | — | — | All of it |
| Drag and drop | Between panes, onto folders and tabs (`SPEC-TABS-001`), onto favorites, a copy-or-move label during the drag, spring-loaded folders (`SPEC-DND-001`), to and from Finder or Explorer | — | — |
| Archives | Compress and extract (`SPEC-ARCH-001`); browse ZIP, TAR, 7-Zip and RAR as folders, copy in and out (`SPEC-ARCH-002`) | — | Adding to or deleting inside an archive, new empty archives, disk images: check the out-of-scope list of `SPEC-ARCH-002` first |
| Servers and network | — | — | SFTP, FTP, WebDAV, S3, connection manager |
| Workspaces and sidebar places | Workspaces (`SPEC-WORK-001`), favorites in a Go menu and a hotlist | — | Favorites with shortcuts, drives with eject, tags |
| Search and Recents | Find Files with wildcards and regex; whole-machine search with Spotlight and Recents (`SPEC-SEARCH-001`, macOS only) | — | Search and Recents on Windows |
| Get Info | Properties window | — | Media details, app version, disk usage, copy as text |
| Markdown and text editor | Editor with encoding-preserving save; syntax colours for 14 language groups (`SPEC-VIEW-001`) | Line numbers, find and replace, reload on external change (`SPEC-EDIT-001`, planned) | Markdown styled view, CSV as a table, spell check, export PDF |
| Notes | — | — | All of it |
| Command line and terminal | Command line with completion and history, `cd` follows the panel, external terminal | — | Embedded terminal, choice of terminal app |
| Made to fit you | Themes, text size | Command palette (`SPEC-PALETTE-001`), settings dialog with shortcut editor (`SPEC-SETTINGS-001`), tool bar and context menu customization (`SPEC-BARS-001`), all planned | — |
| Native and private | Offline, no account, self-updater | — | Changelog in Help, accessibility, export settings in one file |

## Roadmap

| Stage | SPECs (proposed) | Why in this order |
|---|---|---|
| A. Run what is written | `SPEC-PATH-001`, then `SPEC-VIEW-001`, then `SPEC-THUMB-001` | PATH is smallest and finishes the clipboard work. VIEW and THUMB both change the F3/F4 path, so VIEW goes first and THUMB builds on it. |
| B. File operations | OPS-001, OPS-002, CLASH-001, UNDO-001 | The clearest gap for a file manager. The clash choices are a prerequisite for sync. |
| C. Navigation and layout | WORK-001, TABS-001, COLS-001, SORT-001, PANELS-001 | Workspaces is cheap. Columns and layout depend on what `QFileSystemModel` provides, which the plan has to establish. |
| D. Preview and viewer | HEX-001, EDIT-001, PREVIEW-001 | PREVIEW reuses the engine of THUMB-001, so it waits for it. |
| E. Customization | PALETTE-001, SETTINGS-001, BARS-001 | The palette lists the actions `MainWindow::createMenus()` already collects. |
| F. Power tools | FLAT-001, DIRCMP-001, BASKET-001, CLIPHIST-001, ARCH-001, SYNC-001, ARCH-002 | Each can stand alone, except sync. Archive browsing conflicts with keeping `QFileSystemModel`, so extract comes first. |
| G. Reach | SFTP-001, SEARCH-001, NET-001, S3-001 | Servers need a virtual folder layer that does not exist yet. |

Stages B to D can overlap: they touch different files, as long as no two
write-capable runs work in the same checkout at once.

### Not scheduled

Notes, image and video conversion, metadata editing, text from pictures,
the video downloader, layout presets, Organize Automatically, an embedded
terminal. Each is large and far from what the project is. Any of them can
be picked up later from the gap table.

## SPEC briefs

One brief per proposed SPEC, for the session that plans it. Each lists what
it should close, where it probably lands, what it depends on, and what has
to be decided or checked first.

### Stage B — File operations

#### OPS-001 — Pause and resume for file operations (S)

Planned, run and merged on 2026-12-05 as `SPEC-OPS-001` (Tier S),
`main` at `9f479c0`.

- **Closes:** Pause and Resume for the running job, and Pause all, which
  also starts the waiting jobs held.
- **Where:** `src/ops/OperationRunner.{h,cpp}` only. The progress window
  is made there (`showProgress`), not in `Dialogs`.
- **Depends on:** stage A.
- **Cut from the first brief (now OPS-002):** speed and time left, a
  visible list of the waiting jobs, cancelling one waiting job, a
  progress window that can be closed while the work goes on.
- **Known from planning:** the worker can be held between two progress
  reports without touching `FileOps`, and without the mutex of the
  overwrite question. `FileOps::trash` reports no progress, so a trash
  job cannot be paused and shows no window today.

#### OPS-002 — Operations window: the queue, speed and time left (M)

Planned on 2026-12-05 as `SPEC-OPS-002` (Tier M). Audit passed on
iteration 2 (0.94). Run and merged into `main` on 2026-12-05
(`WT-ops-window`); status implemented.

- **Closes:** speed and time left, a visible list of the waiting jobs,
  cancelling one waiting job without stopping the running one, a progress
  window that can be closed while the work goes on.
- **Where:** `src/ops/OperationRunner.{h,cpp}` (the queue and the window
  it makes), `src/app/MainWindow` (a Window menu item, a button while jobs
  exist), `FileOps::Progress::tick` (it gets bytes, not only units).
- **Depends on:** `SPEC-OPS-001` (the pause buttons move into the new
  window).
- **Check first:** `tick` mixes bytes with one unit per file and folder,
  so a bytes-per-second figure needs the raw bytes. Time left needs
  `tick` to keep timestamps. `Job` has no id, which a list with a cancel
  button per row needs. The test helpers that wait on
  `OperationRunner::finished` will change with a persistent window.
  Whether trash should report progress.

#### CLASH-001 — Keep both, Rename, and a Merge choice on a clash (S–M)

Planned, run and merged on 2026-12-05 as `SPEC-CLASH-001` (Tier M),
`main` at `afbe4ec`; a follow-up the same day (`66617ad`) hides Replace
all and Skip all when a single plain file is copied.

- **Closes:** Keep both (a number added to the new name), Rename, and an
  explicit Merge or Replace when a folder meets a folder of the same name.
- **Where:** the overwrite prompt in `src/app/Dialogs.{h,cpp}`, the copy and
  move paths in `src/ops/FileOps.cpp`.
- **Depends on:** stage A. Should be planned after OPS-002 so the two agree
  on where the prompt lives.
- **Today:** Replace, Skip, Replace all, Skip all, Cancel; a folder onto a
  folder of the same name merges.

#### UNDO-001 — Undo for trash, copy, move, rename, new folder (L)

Planned on 2026-12-05 as `SPEC-UNDO-001` (Tier L). Plan audit passed on
iteration 2 (0.87; iteration 1 failed at 0.68). Taken on for its run the
same day, in the worktree `rust-commander-spec-undo-001` on
`WT-undo-history`, merged into `main` the same day (`2c67140`). The
README's Undo section and the SPEC's record were completed on 2026-12-12
(`ab59b72`, `c240c26`); the status is completed. The code was not
reviewed by a second party before the merge: the known gaps are in the
SPEC's `progress.md` §E.3. The owner's decisions shaped it to: ten steps, in
memory for the session only; a replaced file goes to the Trash and comes
back on Undo; Undo of a copy moves the copied files to the Trash.

- **Closes:** undo of the last N operations (Ferry keeps 30 steps), redo.
- **Where:** a new journal beside `OperationRunner`; every operation has to
  record what it did, item by item.
- **Depends on:** OPS-001 and CLASH-001, since undo has to reverse what they
  produce (a replaced file restored, a "keep both" name removed).
- **Note:** `SPEC-CLIP-001` excluded undo from its own scope; this is the
  SPEC that takes it on.

### Stage C — Navigation and layout

#### WORK-001 — Workspaces (S)

- **Closes:** save the tabs of both panes, with their folders and names,
  under a name; bring a set back in one step; manage the list.
- **Where:** `src/app/Settings.{h,cpp}` (already stores the tabs per pane),
  a menu in `MainWindow`.
- **Depends on:** stage A (TABS-001 changes the tab state; plan WORK-001
  after TABS-001 if both are wanted, or keep it to folders and names only).

#### TABS-001 — Tab lock, keep open, drop on a tab, drag to the other pane (M)

- **Closes:** lock a tab to its folder, keep a tab open, drop files on a tab,
  hold a drag over a tab to switch to it, drag a tab to the other pane
  (copy with a modifier), close the other tabs, reopen a closed tab.
- **Where:** `src/panels/PaneWidget.{h,cpp}` (owns the tab bar and the tab
  state).
- **Depends on:** stage A (`SPEC-UI-001` and `SPEC-THUMB-001` both change
  `PaneWidget`).

Done. Planned on 2026-12-05 as `SPEC-TABS-001` (Tier M, the owner's
choice; plan audit PASS at 1.0 on iteration 3), run on `WT-tab-menus`
and **merged to `main` at `efb7a99`** the same day: plan audit 1.0,
run review, sync audit PASS (94/100), the owner's hand check on macOS.
It ran before `SPEC-THUMB-001` was merged, so THUMB takes the small
rebase (`addTab`, `closeTab`, `showFolder`, `FileView`'s drag code).
The plan added what the brief did not spell out: a context menu on the
tab, and a drag of a tab into the other pane, probed first because it
rested on Qt behaviour nobody had tried (`SPEC-TABS-001/progress.md`).
When `main` is next released, move this line to the gap table's "Have"
column — already done for the Tabs row.

#### COLS-001 — Column chooser (M)

Run on 2026-12-05 as `SPEC-COLS-001` (Tier S, the owner's choice
against the M estimate), plan audit PASS at 1.0, run review PASS at 89.
Merged into `main` on 2026-12-05 at `7e5cc5d`, after `SPEC-TABS-001` as
the owner ordered; status completed. The "Check
first" below was answered: the list is the custom `FileModel`, not
`QFileSystemModel`, and the existing Type column is the kind column,
so the SPEC adds Created and Extension only.

- **Closes:** columns for date created, kind and extension (with names
  shown without their extension, as Total Commander does); choosing and
  reordering the columns per pane.
- **Where:** `src/panels/FileModel.{h,cpp}`, `FileView.{h,cpp}`,
  `Settings.{h,cpp}`.
- **Depends on:** stage A (`SPEC-THUMB-001` changes `FileView`).
- **Check first:** which of the values `QFileSystemModel` already provides
  (date created yes; kind is the OS type description), so the SPEC asks only
  for what is missing.

#### SORT-001 — Sort order settings and the empty-folder message (S)

- **Closes:** natural sort or alphabetical, folders first or mixed in; a
  message in an empty folder.
- **Where:** `src/panels/FileProxyModel.{h,cpp}`, `FileView`, `Settings`.
- **Depends on:** nothing beyond stage A.

#### PANELS-001 — Single panel and stacked layout (M)

- **Closes:** one panel or two; two panels one under the other; drag a panel
  header to move it.
- **Where:** `src/app/MainWindow.{h,cpp}` (the panes and their divider live
  there), `Settings`.
- **Depends on:** PREVIEW-001 is the largest consumer of "where can a pane
  go"; plan PANELS-001 before it.

### Stage D — Preview and viewer

#### HEX-001 — Hex viewer (M)

- **Closes:** any file as hex, with the offset and the characters beside the
  bytes, of files of many gigabytes (only the rows on screen are read).
- **Where:** a new window or mode beside `src/viewer/ViewerWindow.{h,cpp}`;
  a branch in the F3 path in `PaneWidget`.
- **Depends on:** `SPEC-VIEW-001` and `SPEC-THUMB-001` (both change that
  F3 branch).

#### EDIT-001 — Editor: line numbers, find and replace, reload on change (M)

- **Closes:** line numbers, find and replace, a file changed in another app
  shows the new version (asking when there are unsaved changes).
- **Where:** `src/viewer/ViewerWindow.{h,cpp}`.
- **Depends on:** `SPEC-VIEW-001`.
- **Check first:** whether the editor has a find dialog today; the README
  does not say.

#### PREVIEW-001 — Preview in the other pane, or a preview pane (M–L)

- **Closes:** a live preview that follows the selection (images, text), on
  the other panel or as a third pane.
- **Where:** a new widget; the decoding and the caches of
  `src/ops/Thumbnails.{h,cpp}` (made by `SPEC-THUMB-001`).
- **Depends on:** `SPEC-THUMB-001`, which names a side-panel preview as out
  of its scope for exactly this reason. PANELS-001 for a third pane.

### Stage E — Customization

#### PALETTE-001 — Command palette (S–M)

- **Closes:** one shortcut opens every action the window has; type part of
  its name; Return runs the top hit.
- **Where:** a small widget over the list of actions that
  `MainWindow::createMenus()` already collects.
- **Depends on:** stage A.
- **Decide first:** plain substring matching (the default here, since
  `SPEC-CLIP-001` ruled out fuzzy matching) or fuzzy matching.

#### SETTINGS-001 — Settings dialog with search, shortcut editor, terminal
choice (M)

- **Closes:** find a setting by typing part of its name; change any
  shortcut; pick the terminal app.
- **Where:** `src/app/Settings.{h,cpp}` (a dialog over what it stores
  today), the shortcuts as they are created in `MainWindow`.
- **Depends on:** PALETTE-001, which is the first consumer of a list of
  every action with its shortcut.

#### BARS-001 — Tool bar and context menu customization (M)

- **Closes:** choose the buttons of the tool bars and their order; choose
  which items the context menu shows and in what order.
- **Where:** `PaneWidget` (tool bar, context menu), `MainWindow`
  (function-key row).
- **Depends on:** stage A (`SPEC-THUMB-001` adds a tool bar button;
  `SPEC-PATH-001` adds context menu items).

### Stage F — Power tools

#### FLAT-001 — Flat view and find big files (M)

- **Closes:** every file in a folder and its subfolders in one list, with a
  location column; every file over a chosen size, biggest first. The results
  work like files: select, copy, move, trash.
- **Where:** `src/tools/FileSearch.cpp` (the recursive walk exists), a way
  to show a list that is not a folder in a pane.
- **Depends on:** stage A.
- **Check first:** how a pane can show something other than a
  `QFileSystemModel` folder. This is the same question SEARCH-001 has.

#### DIRCMP-001 — Compare folders (M)

- **Closes:** what is missing or newer on either side of two folders gets
  selected in both panes; a summary window; compare by content.
- **Where:** a new tool in `src/tools/`, beside `LineDiff` and
  `Checksums`.
- **Depends on:** nothing beyond stage A.

#### BASKET-001 — File basket (M)

- **Closes:** collect files from different folders and work on them
  together; it lasts until the app quits.
- **Where:** a list in `MainWindow` or `PaneWidget`, plus the non-folder
  listing of FLAT-001.
- **Depends on:** FLAT-001, merged on 2026-12-06: satisfied. Can be planned now.

#### CLIPHIST-001 — Clipboard history (L)

- **Closes:** the last N things copied in any app (text, files, pictures);
  search, pause, remove, clear; kept in memory only; what apps mark as
  secret is never kept; an exclusion list of apps.
- **Where:** a new module in `src/ops/`, beside `Clipboard.{h,cpp}`.
- **Depends on:** stage A.
- **Decide first:** a clipboard listener runs the whole time the app is
  open, on both platforms. The privacy rules above should be requirements,
  not options.

#### ARCH-001 — Compress and extract (M)

- **Closes:** compress the selection to ZIP and TAR formats; extract here,
  to a new folder, to the other panel; stop when the disk is nearly full or
  an archive unpacks far beyond its size.
- **Where:** a new module in `src/ops/`, jobs through `OperationRunner`.
- **Depends on:** OPS-001 (long jobs with progress and cancel).
- **Decide first:** a library (libarchive, or Qt's own `qCompress` for ZIP
  only) and its licence.

#### SYNC-001 — Sync folders (L)

- **Closes:** update one way, mirror, two-way; a preview of every copy and
  removal before anything happens; removed and replaced files go to the
  Trash; saved pairs of folders.
- **Where:** a new tool in `src/tools/`, the operations of `src/ops/`.
- **Depends on:** CLASH-001, UNDO-001, DIRCMP-001 (the comparison is the
  Of the three, only DIRCMP-001 is still open (planned, not run).
  first half of a sync).

#### ARCH-002 — Browse archives as folders (L)

- **Closes:** open a ZIP, TAR, 7-Zip or RAR as a folder; copy in and out.
- **Where:** the same non-folder listing FLAT-001 needs, plus a library.
- **Depends on:** ARCH-001, FLAT-001.
- **Note:** the panes are built on `QFileSystemModel`, and `SPEC-UI-001`
  decided to keep it rather than write a custom tree model. This SPEC has
  to show how a virtual folder fits before it is scheduled.

### Stage G — Reach

#### SFTP-001 — SFTP folders in a panel (L)

- **Closes:** browse, copy, move, rename, delete on an SFTP server with the
  system's ssh keys, agent and config; a file is uploaded under a temporary
  name and takes its real one when complete.
- **Where:** a virtual folder layer over the panes, a new module in `src/ops/`.
- **Depends on:** ARCH-002 or FLAT-001, whichever first establishes how a
  pane shows something that is not a folder. Both are merged
  (`ea8c9b1`, `9d72aca`, 2026-12-06): satisfied. Can be planned now.
- **Decide first:** a library (libssh2 or libssh) and its licence, or the
  system `ssh`/`sftp` binary.

#### SEARCH-001 — Whole-machine search and Recents on macOS (M)

- **Closes:** search the Mac by name with Spotlight, the results worked like
  a folder; a list of recently opened files.
- **Where:** a new tool in `src/tools/`; the non-folder listing of FLAT-001.
- **Depends on:** FLAT-001.
- **Note:** macOS only. Windows would need a different source (the Windows
  index), which should be its own SPEC or left out.

#### NET-001 — FTP and WebDAV (L)

- **Closes:** FTP with TLS (asking before going on without it), WebDAV for
  Nextcloud, ownCloud, Synology and web hosts.
- **Depends on:** SFTP-001, which establishes the server layer.

#### S3-001 — S3 and S3-compatible storage (L)

- **Closes:** buckets and folders open in a panel.
- **Depends on:** NET-001.

## Crossing out

When a SPEC is planned, add its real ID and folder name here if they differ
from the proposal, so later sessions do not plan the same work twice. When
it is committed, move its line from the roadmap to the gap table's "Have"
column.

- `WORK-001` is planned, run and merged as `SPEC-WORK-001` (workspaces;
  `WT-work-spaces`, merged into `main` on 2026-12-05). Its plan left
  "tab names do not survive a restart" out, as a candidate for TABS-001.
  The owner asked for it after trying the workspaces; it is planned and
  run as `SPEC-SESS-001`, a follow-up on the same branch (`17b8d31`).
  TABS-001 does not need to take it on again.
- `TABS-001` is planned, run and merged as `SPEC-TABS-001` (`WT-tab-menus`,
  Tier M, merged into `main` on 2026-12-05).
- `COLS-001` is planned, run and merged as `SPEC-COLS-001`
  (`WT-cols-columns`, Tier S, merged into `main` at `7e5cc5d` on
  2026-12-05). Nothing was cut: it adds the Created and Extension columns,
  the per-pane column chooser (which columns, in which order) and names
  shown without their extension. The Type column stands for "kind". The
  list is the custom `FileModel`, not `QFileSystemModel`. (An earlier line
  here said choosing and reordering was still open: wrong, and so was the
  `f65e0a2` note that it was merged before anything was run.)
- `OPS-001` is planned and merged as `SPEC-OPS-001` (pause and resume only,
  Tier S, `completed`); the queue, speed and time left of its brief were
  split into `SPEC-OPS-002` (`WT-ops-window`, Tier M), which is now
  also merged into `main` (2026-12-05).
- `CLASH-001` is planned and merged as `SPEC-CLASH-001` (`completed`).
- `SESS-001` (tab names survive a restart) was not in the roadmap; it is
  planned and merged as `SPEC-SESS-001` on `WT-work-spaces`, status
  `implemented`, sync phase pending.
- `THUMB-001` is planned, run, synced and merged as `SPEC-THUMB-001`
  (`WT-thumb-images`, merged into `main` at `cf3ac7b` on 2026-12-05),
  status `completed` since 2026-12-12: the CI run on `main` showed the
  WebP, TIFF and SVG plugins in the bundles of both platforms. Its sync
  audit was never finished (cut off at a usage limit); see the Close
  section of its `progress.md`.
- `UNDO-001` is planned, run, synced and merged as `SPEC-UNDO-001`
  (`WT-undo-history`, merged into `main` at `2c67140` on 2026-12-05).
- `SPEC-RENAME-001` (batch rename swap/cycle, all-or-nothing rollback, saved settings), `SPEC-COMPARE-001` (hide unchanged lines, image compare, byte compare), `SPEC-DND-001` (drag onto favorites, drag action label, spring-loaded folders), and `SPEC-PREVIEW-001` (Quick Preview pane) are planned, run, and merged into `main` on 2026-12-06.
- `FLAT-001` is planned, run, and merged into `main` as `SPEC-FLAT-001` on 2026-12-06.
- `ARCH-001` is planned, run, and merged into `main` as `SPEC-ARCH-001` (`e048658`) on 2026-12-06.
- `ARCH-002` is planned, run, and merged into `main` as `SPEC-ARCH-002` on 2026-12-06.
- `SEARCH-001` is planned, run, and merged into `main` as `SPEC-SEARCH-001` on 2026-12-06.

