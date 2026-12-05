# SPEC-COLS-001 — Implementation Plan

Tier S by the owner's decision (2026-12-05, against the roadmap's M;
the auditor may propose a tier-up — see §Q). Route A (main-direct,
late-branch: nothing created at plan time). Development mode: `tdd`
(`quality.yaml` `constitution.development_mode`), RED -> GREEN ->
REFACTOR, test by test.

Line numbers are those of `main` at `46cf3fd`, read on 2026-12-05
after SPEC-WORK-001 / SPEC-SESS-001 merged (`e0bd1f5`) and **before
SPEC-THUMB-001 merges** — see §0. They are re-read at the start of the
run, on the `main` the run finds, before each edit (H-1). The
research this plan rests on was read-only; every citation below was
re-read in the source on 2026-12-05, after that merge.

## §0 Precondition: which `main`, and the Stage C order

The roadmap groups this SPEC in Stage C (WORK-001, TABS-001, COLS-001,
SORT-001, PANELS-001, `.moai/plans/roadmap.md` Stage C table). Two of
its siblings change the same pane code:

- **`SPEC-THUMB-001`** (unmerged, run in its worktree) reworks
  `FileView`: a Details/Tiles look, `bindSelectionModel`,
  `fileIndexOf` / `viewIndexOfFile` / `entryOf`, selection by path,
  quick search through `viewIndexOfFile`. `updateColumns()` stays
  Details-only and `setFileModel` keeps the same hardcoded widths; it
  does **not** modify `FileModel.{h,cpp}`, and its spec puts "other
  column layouts" out of scope. **This SPEC's run starts only after
  THUMB-001 is merged**, and takes its chosen-set state into THUMB's
  version of `updateColumns` and `setFileModel`.
- **`SPEC-WORK-001` / `SPEC-SESS-001`** (merged, `e0bd1f5`) grew both
  programs (the workspace slots and the tab-name round-trip), and
  `SPEC-TABS-001` / `SPEC-THUMB-001` may land in the same window; the
  §I baselines below are measured on today's `main` and are
  re-measured at the start of the run.

## §A Context

See `spec.md` §A-§B and the owner's research. One new attribute per
record (creation time), two columns at the model's end, one display
choice living in the paint path, one menu on each pane's header, two
per-pane settings lists, one connection pair in the main window.
Nothing outside `src/panels`, `src/app` and the two test programs
changes; `PaneWidget` is not modified (the main window reaches each
pane's view directly, `PaneWidget.h:67`).

## §B Decision 1 (most likely to change): how a name is shown without its extension

The cut happens in the **paint path**, not in the model: the row
delegate already calls `initStyleOption` and then adjusts the text
options of every cell before drawing (`FileDelegate::paint`,
`FileView.cpp:82-91` — today it swaps the elide mode). When
hide-extensions is on for the pane and the cell is the Name column,
`opt.text` becomes the name without its extension. `Qt::DisplayRole`
keeps returning the full name (`FileModel.cpp:354-355`).

Why here:

- The two readers of the *displayed* name — quick search
  (`FileView.cpp:641`) and Select group (`MainWindow.cpp:701`) — keep
  matching the full name with **zero changes**; the live filter
  (`FileProxyModel.cpp:99-104`), the sort key (`FileModel.cpp:408-409`),
  rename (`PaneWidget.cpp:1120-1137`), copy names
  (`PaneWidget.cpp:1335-1347`) and multi-rename read paths or the
  record, and are untouched by construction. AC-003 and AC-004 pin it.
- One branch in one function that already post-processes `opt.text`;
  no new role, no consumer edit.

The rule for "what is an extension" is **one shared free function**
declared beside `humanSize` (`FileModel.h:28`), used by the Extension
column and by the delegate so the two cannot diverge: take the part of
the name after its last dot when that dot is not the first character
and at least one character follows it. `archive.tar.gz` -> `gz`;
`.gitignore` and `file.` -> none; folders -> none; the case is the
name's, **not** the lower-cased suffix the listing stores for icons
(`FileModel.cpp:151`) — the owner's decision.

The view holds the choice: `setHideExtensions(bool)` flips the
delegate's flag and repaints the viewport.

Rejected: `DisplayRole` returning the cut name (quick search and
Select group break, two call sites to change and re-pin); a new model
role for the "real" name that those two read instead (a new role plus
two call-site edits, and the painted text would still need the
delegate branch — strictly more code).

## §C Decision 2: how the order changes — Move left / Move right in the menu

The header stays **not movable by drag** (today's default). The menu
offers *Move left* / *Move right* for the column it was opened on;
each is one `moveSection` by one visual place, disabled for the Name
column and at the pane's edges. About 15 lines inside a menu that
exists anyway (§D).

What reordering does to the assumptions research §1b flagged, one by
one:

- **Selection ranges — safe, research corrected.** The ranges end at
  `siblingAtColumn(FileModel::ColumnCount - 1)` (`FileView.cpp:749`,
  `:778`, `:803`, `MainWindow.cpp:713`) or `index(to, ColumnCount - 1)`
  (`FileView.cpp:778`, `:803`): they span **logical** columns 0..last,
  which is every column there is. The visual order plays no part in a
  `QItemSelectionRange`. Nothing to fix.
- **`rowRect` — breaks at the right edge; fixed.** The left edge is
  `columnViewportPosition(0)` and stays right: Name is pinned first.
  The right edge uses `ColumnCount - 1` (`FileView.cpp:262-263`),
  which is no longer the visually last column once the user reorders.
  Fix: take the logical index of the visually last section from the
  header and use it for the right edge. Hidden sections keep their
  place at zero width, so today's narrow-pane arithmetic is unchanged.
- **Header-click sorting** works on logical columns; unaffected.
- **`updateColumns`** works on logical columns; its mechanism is
  unchanged, its behaviour extended (§F).

Rejected: `setSectionsMovable(true)` — one line to enable, but Name
becomes draggable and needs a snap-back (visible jump) or an event
filter; and the natural way to persist a dragged order is the header's
saved state, which also carries widths and hidden flags this SPEC
does not own.

## §D Decision 3: where the chooser lives — a context menu on the pane's header

`setContextMenuPolicy(Qt::CustomContextMenu)` +
`customContextMenuRequested` on the **horizontal header** of each
pane's `FileView`. The menu is built fresh on request: one builder
that creates the menu, wires its actions to the view's own slots and
returns it — the seam the tests use (they call the builder and trigger
actions; nothing ever runs `exec` offscreen, H-4). Items:

- one checkable item per column other than Name (toggling shows/hides);
- *Move left* / *Move right* (§C), disabled on Name and at the edges;
- a checkable *Hide extensions* item (§B).

Why the header and not a View-menu entry: the menu is per pane by
construction — each pane's header owns its own menu — while a
View-menu entry acts on the active pane and needs active-pane tracking
at the moment the menu is built, plus a second surface whose checks
must be kept in step with the header's. Total Commander's own column
choice sits in the header right-click. One entry point, as Tier S
wants: no View-menu item.

**Correction to the research:** `SearchWindow.cpp:409-411` is not a
header-menu precedent. It is a view-level `CustomContextMenu` on the
results table, and its menu is a row menu (Open / Open containing
folder / Copy path / Copy name, `SearchWindow.cpp:670-703`) that
returns early when nothing is selected. No column-header context menu
exists anywhere in `src/` (grepped: the only `CustomContextMenu` is
that one). The header menu here is the first; the SearchWindow case
only shows the house already uses `CustomContextMenu` where a
`contextMenuEvent` would collide — which is exactly the situation on
`FileView`, whose row context menu
(`FileView::contextMenuEvent` -> `PaneWidget::showContextMenu`,
`PaneWidget.cpp:1500-1505`) must keep working, and does: the header is
a child widget with its own policy.

## §E Decision 4: the settings and when they are written

Two keys per pane, beside `panes/<n>/tabs` (`Settings.cpp:124-132`;
SESS-001's `panes/<n>/tabNames` already sits beside it in the same
per-pane pattern):

- `panes/<0|1>/columns` — a list of stable column ids in display
  order: `"name"`, `"size"`, `"type"`, `"modified"`, `"created"`,
  `"extension"`. Strings, not enum numbers, so the enum can grow
  without corrupting stored files. The list is both the chosen set and
  the order; a column absent from it is hidden by choice. Missing key
  -> today's four in today's order. The reader normalises: unknown ids
  dropped, duplicates dropped, `name` forced first — a hand-edited
  file cannot hide the Name column.
- `panes/<0|1>/hideExtensions` — bool, default false.

Accessors: `columns(int pane)` / `setColumns(int pane, const
QStringList &)` and `extensionsHidden(int pane)` / `setExtensionsHidden(int
pane, bool)` — four one-line accessors in the shape of `tabPaths`.

**Written on change**, not at quit: every setting of this app except
the tabs, their names and the layout is written the moment it changes
(every setter in `Settings.cpp` writes through), and a column choice
is a deliberate configuration act, not "what happened to be open".
The tabs' at-quit pattern (`MainWindow::closeEvent`, `:1080-1081`)
was the alternative and is rejected: it would lose the choice on a
crash for no saving of code.

Wiring: `FileView` emits `columnsChanged()` for any of the three
choices; `MainWindow` connects it for each pane at construction
(alongside the existing pane connections in `addPane()`,
`MainWindow.cpp:200-207`; both panes are built at `:130-131`) with
the pane's index in the lambda, calling the two setters at once.
Restore: after the startup tabs are made (`MainWindow.cpp:160-179`;
since SESS-001 the same loops also put the stored tab names back),
each pane's view is given the stored layout — right beside the
layout restore at `:180-185`. `MainWindow.h` needs no member
(lambdas); `PaneWidget` needs none (`files()`, `PaneWidget.h:67`).

## §F Decision 5: how the chosen set meets the auto-hide chain

`updateColumns()` (`FileView.cpp:300-319`) keeps its greedy room
account (pane width minus frame, scrollbar room `FileView.cpp:38` and
`kMinNameWidth` `FileView.cpp:37`) and its chain, but walks the
**chosen** columns instead of the fixed four. Keep-priority: Name >
Size > Modified > Type > Created > Extension — each column this SPEC
adds gives way before an older one. A column that is not chosen is
hidden by choice and the chain never shows it.

Defaults keep today bit-for-bit: nothing stored means chosen = the
four, so `narrowPanesDropColumns` (`tests/fileview.cpp:668`) passes
unchanged, as AC-006 requires.

**Note for the owner:** the brief says the columns are hidden "right
to left", but today's chain hides Type before Modified — the test's
own comment reads "the type goes, then the date, then the size". This
plan keeps the existing chain, extended, not a new right-to-left rule;
if the owner wants a strict right-to-left rule instead, §F is the one
place to change.

## §G Decision 6: defaults, widths, and the model's growth

- **Widths are not persisted** (not in the brief; out of scope, spec
  §G). Defaults: today's four keep their values (`setFileModel`,
  `FileView.cpp:198-208` — Name stretch, Size 92, Type 196, Modified
  136); Created 136 (as Modified); Extension 72. The header's
  save/restore-state APIs are not used: they would carry widths and
  hidden flags this SPEC does not own.
- **The model grows by appending.** `FileEntry` gains `created` (a
  date-time), set in the listing loop next to `modified`
  (`FileModel.cpp:150`) from the item's birth time — the display
  precedent is `PropertiesWindow.cpp:112`. The column enum appends
  Created, Extension after Modified (`FileModel.h:42-48`): today's
  logical indexes stay stable, and the selection spans that end at
  `ColumnCount - 1` keep covering every column (§C).
- `headerData` (`FileModel.cpp:424-441`), the display switch
  (`FileModel.cpp:352-369`) and the sort-key switch
  (`FileModel.cpp:406-418`) gain the two branches. Created formats
  exactly as Modified does (`FileModel.cpp:366`), empty when invalid;
  Extension text from the shared rule of §B, folders empty.
- `lessThan` (`FileProxyModel.cpp:107-148`) gains two branches:
  Created mirrors the Modified branch (`:134-140` — invalid first,
  ties to the name collator `:144-146`); Extension compares
  case-insensitively as Type does (`:131-133`).
- The dataChanged contract (`FileModel.cpp:264-271`) is untouched:
  both columns are fixed when the folder is listed; nothing later
  emits for them (folder sizes still touch Size and the Name tooltip
  only, `FileModel.cpp:244-246`).

## §H File-by-file plan (file:line before the edit)

| File | Site | Change |
|---|---|---|
| `src/panels/FileModel.h` [MODIFY] | `FileEntry` `:15-25` | `QDateTime created;` beside `modified` (`:21`) |
| | free functions `:27-28` | declare the shared extension rule beside `humanSize` |
| | `enum Column` `:42-48` | append `CreatedColumn`, `ExtensionColumn` before `ColumnCount` |
| `src/panels/FileModel.cpp` [MODIFY] | listing loop `:141-166` | `entry.created = info.birthTime();` beside `:150`; the cancel check `:163-165` keeps bounding the pass |
| | new | the shared extension rule (one small function) |
| | `data()` display switch `:352-369` | `CreatedColumn` formatted as `ModifiedColumn` is (`:366`), empty when invalid; `ExtensionColumn` from the shared rule, folders empty |
| | `data()` SortRole `:406-418` | the two keys: `created`, extension text |
| | `headerData` `:424-441` | two titles |
| `src/panels/FileView.h` [MODIFY] | public | `setColumnsShown(const QStringList &)`, `columnsShown()`, `setHideExtensions(bool)`, `hideExtensions()` (the seam for tests and for restore); signal `columnsChanged()`; private: the menu builder and the chosen-set state |
| `src/panels/FileView.cpp` [MODIFY] | `FileDelegate::paint` `:82-91` | the trim branch of §B (after `initStyleOption`, Name column only) |
| | `setFileModel` `:198-208` | default layout (§G widths) after the resize calls; the header's `CustomContextMenu` policy + connect (§D) |
| | `rowRect` `:257-266` | right edge from the visually last section (§C) |
| | `updateColumns` `:300-319` | walk the chosen columns, keep-priority of §F |
| | new | the menu builder + its actions; the slots behind them; `columnsChanged()` emission |
| `src/app/Settings.h` [MODIFY] | beside the pane accessors | the four one-line declarations of §E |
| `src/app/Settings.cpp` [MODIFY] | beside `tabPaths` `:124-132` | the four bodies, written through at once |
| `src/app/MainWindow.cpp` [MODIFY] | constructor — startup tabs `:160-179` | connect each pane's `columnsChanged` with its index (§E); apply the stored layout after the startup tabs, beside the layout restore |
| `tests/fileview.cpp` [MODIFY] | slots `:166-182` | six new slots (§I) |
| `tests/mainwindow.cpp` [MODIFY] | slots `:170-233` | two new slots (§I) |

Not modified: `FileProxyModel.{h,cpp}` except `lessThan`'s two
branches (listed above, `FileProxyModel.cpp:107-148` — the file is in
the set), `PaneWidget.{h,cpp}`, `CMakeLists.txt` (no new sources, no
new test program), `Theme.cpp`, resources, `README.md` (sync phase).

## §I The tests (RED -> GREEN) and the expected totals

Eight new slots. Fixtures as today: `tests/fileview.cpp`'s fixture
(model + proxy + view over a temporary folder, helpers
`tests/helpers.h:22`, `:28`, `:53`) and `tests/mainwindow.cpp`'s
(two panes, `ScriptedDialogs`, `tests/helpers.h:90`). Menus are never
`exec`ed: the tests call the builder and trigger its actions (§D).
Sorting is driven through the proxy the view already shows.

| Milestone | AC | Slot (program) |
|---|---|---|
| M1 | AC-008 | `theNewColumnsSortThroughTheProxy` (fileview) |
| M1 | AC-001 | `theCreatedColumnShowsTheBirthTimes` (fileview) |
| M1 | AC-002 | `theExtensionColumnAnswersToTheName` (fileview) |
| M2 | AC-003 | `hiddenExtensionsKeepQuickSearchWorking` (fileview) |
| M2 | AC-005 | `theHeaderMenuChoosesHidesAndOrders` (fileview) |
| M2 | AC-006 | `chosenColumnsGiveWayAndComeBack` (fileview) |
| M3 | AC-004 | `selectGroupAndRenameKeepTheWholeName` (mainwindow) |
| M3 | AC-007 | `theColumnChoiceIsStoredAndRestored` (mainwindow) |

Baselines, re-counted from the source on 2026-12-05 (Qt's framework
counts `initTestCase` and `cleanupTestCase` beyond the slots, as
SPEC-OPS-001 found by measurement — `progress.md` of OPS-001, the
correction note):

- `test_fileview`: 16 slots (`tests/fileview.cpp:167-182`), no
  fixtures -> `Totals: 18 passed`. **After: 22 slots -> `Totals: 24
  passed, 0 failed, 0 skipped`.**
- `test_mainwindow`: 49 test slots (51 declarations at
  `tests/mainwindow.cpp:171-233`; `initTestCase` at `:171` and
  `init()` at `:172` are fixtures, `init()` is not counted) ->
  `Totals: 51 passed` — OPS-001's measured `38/0/0` predates the four
  review slots and the tests WORK-001/SESS-001 appended, so it is no
  cross-check. **After: 52 slots -> `Totals: 54 passed, 0 failed, 0
  skipped`** (51 slots -> 53 by this SPEC's eight AC slots; the
  fifty-second is the run-review regression slot
  `aHandEditedColumnListCannotPutNameSecond`, fixing F1/F4, see
  progress.md §E.2).
- Unchanged by this SPEC, re-measured at run start: `test_filemodel`
  11 slots -> 13; `test_panewidget` 47 declarations
  (`tests/panewidget.cpp:232-290`, `initTestCase` at `:232` the only
  fixture) = 46 test slots -> `Totals: 48` (TABS-001's measured 44
  predates the four slots SESS-001 appended).

RED per slot: written against the new API, the build fails on the
missing members; where the API exists first (the M1 columns), the
first run fails on the assertion the slot names. GREEN per §H.

## §J Milestones

| M | Does | Ends with |
|---|---|---|
| M0 | The probe, thrown away before the first commit: on the run's `main`, re-read every cited line of §H (THUMB-001 landed); one-line check that the dot rules of §B agree with what `QFileInfo` tells the Type fallback (`FileModel.cpp:153-161`); re-measure the §I baselines | §H line numbers and §I totals confirmed or corrected |
| M1 | Model: `created` in the listing, the two columns (enum, display, titles, sort keys, `lessThan`), the shared extension rule; the view's chosen-set state with defaults, `updateColumns` over the chosen set, the `rowRect` right edge | 3 fileview slots green |
| M2 | The paint-path trim, the header menu and its actions, `setHideExtensions` | 3 fileview slots green (6 total) |
| M3 | The four accessors, save-on-change wiring, restore at startup | 2 mainwindow slots green |
| M4 | The full suite, the counts of §I, the scope and frozen-code checks (§K) | `progress.md` §E |

M1 alone leaves the app exactly as today for anyone who never opens
the menu (defaults); M2 is the feature; M3 is the remembering.

## §K Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| fileview | `QT_QPA_PLATFORM=offscreen ./build/bin/test_fileview 2>&1 \| grep Totals` | `24 passed, 0 failed, 0 skipped` |
| mainwindow | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow 2>&1 \| grep Totals` | `54 passed, 0 failed, 0 skipped` |
| Neighbours | `test_filemodel`, `test_panewidget` | 13/0/0 and 48/0/0, re-measured at M0 |
| Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | `0 tests failed out of 17` |
| Scope | `git diff --name-only -- src tests CMakeLists.txt resources` | exactly the files of §N |
| Frozen code | `git diff --stat -- src/ops src/tools src/viewer resources` | empty |

## §L Hazards and their handling

- **H-1 The tree moves under the plan.** THUMB-001 rewrites
  `FileView` before this run starts, and TABS-001 may land in the same
  window; WORK-001/SESS-001 landed after the plan was drafted, and
  the citations of §H/§I were re-read against `main` at `46cf3fd`,
  which carries them. M0 re-reads every citation on the run's `main`
  and the chosen-set state is merged into THUMB's `updateColumns` /
  `setFileModel` (§0).
- **H-2 A storage without birth times cannot be produced here.** The
  temp folders of the tests sit on a filesystem that always answers;
  the empty cell (AC-001) and the sort-first rule for missing moments
  (AC-008, `FileProxyModel.cpp:134-140` shape) are verified by the
  shared code path with Modified plus a person's check on an
  exFAT/FAT volume, recorded in `progress.md` §E.3.
- **H-3 Birth time may cost a read.** It rides the listing that
  already stats every entry; on network volumes it can add a round
  trip per entry, bounded by the listing's cancel check
  (`FileModel.cpp:163-165`). Accepted; a deferred read is SORT-001
  territory, not this pane's.
- **H-4 Menus block tests.** A `QMenu::exec` never runs offscreen:
  the builder seam (§D) keeps the menu inspectable. The one real
  right-click look on macOS is a person's, recorded in
  `progress.md` §E.3.
- **H-5 The dot rules.** The extension rule reads the name, not
  `QFileInfo`; M0 confirms it agrees with the Type fallback's stored
  suffix where both look at the same file (`FileModel.cpp:153-161`).
- **H-6 Baselines drift.** Other SPECs add slots to these very
  programs (§0); the §I "after" figures shift by what landed. M0
  re-measures; the deltas (+6 fileview, +2 mainwindow) are what is
  claimed, not the absolutes.
- **H-7 `init()` of `test_mainwindow` runs before every slot** and
  resets settings; AC-007 writes settings inside its slots and cleans
  after itself, as `tabsAndDividerAreSavedOnClosing`
  (`tests/mainwindow.cpp:630-672`) already does.
- **H-8 Sort indicator.** Clicking the new headers sorts through the
  existing `setSortingEnabled` path (`FileView.cpp:206-207`); nothing
  new to handle, but AC-008 drives the proxy directly to stay off the
  header-click machinery offscreen.

## §M Residual risks (not fixed here)

- The sorted column and its direction stay unremembered (SORT-001).
- Widths stay unremembered (spec §G).
- The Extension column shows the name's last suffix only: `tar.gz`
  reads `gz`.
- A crash still loses nothing but the pre-change state, since the
  choice is written at once (§E).

## §N Files to modify

- `[MODIFY] src/panels/FileModel.h`
- `[MODIFY] src/panels/FileModel.cpp`
- `[MODIFY] src/panels/FileView.h`
- `[MODIFY] src/panels/FileView.cpp`
- `[MODIFY] src/panels/FileProxyModel.cpp` (the two `lessThan` branches only)
- `[MODIFY] src/app/Settings.h`
- `[MODIFY] src/app/Settings.cpp`
- `[MODIFY] src/app/MainWindow.cpp`
- `[MODIFY] tests/fileview.cpp`
- `[MODIFY] tests/mainwindow.cpp`
- Not modified: `PaneWidget.{h,cpp}`, `FileProxyModel.h`, `Theme.cpp`,
  `CMakeLists.txt`, resources, `README.md` (sync phase).

## §O MX tag plan

Depth: lightweight (one view, one model, four accessors).

- `// @MX:NOTE: [SPEC-COLS-001]` above the created read in the
  listing loop (`FileModel.cpp:150`): read once per listing, cancel
  checked; may cost a round trip per entry on network volumes (H-3).
- `// @MX:WARN: [SPEC-COLS-001]` above the trim branch in
  `FileDelegate::paint` (`FileView.cpp:82-91`) — `// @MX:REASON:`
  DisplayRole must stay the full name; quick search and Select group
  read it, so only what is painted may be cut.
- `// @MX:WARN: [SPEC-COLS-001]` above `updateColumns`
  (`FileView.cpp:300-319`) — `// @MX:REASON:` the give-away chain is
  pinned by `narrowPanesDropColumns`; chosen columns layer on top and
  a chosen-hidden column must never be shown by the width rule.
- `// @MX:ANCHOR: [SPEC-COLS-001]` on the shared extension rule
  (beside `humanSize`, `FileModel.h:27-28`) — `// @MX:REASON:` the one
  definition of "what is an extension"; the Extension column and the
  trimmed display must not diverge.

## §P Git environment

`git-strategy.yaml` has `branch_creation.auto_enabled: false`
(`.moai/config/sections/git-strategy.yaml:23`): late-branch, nothing
is created at plan time. The SPEC documents and the roadmap row are
committed on `main` at the end of this phase; the run pushes its
commits straight to `main` (Route A) after THUMB-001 has merged (§0).

## §Q Tier fit

The 8/8 budget is met by honest grouping (one requirement per column
pair or per choice; one criterion checks several related facts). The
**file guidance is not**: ten files change — seven product sources
plus two test programs (and `FileProxyModel.cpp` for two branches) —
against Tier S's "fewer than 5". The **lines are at the line, not
under it**: roughly 190-230 product lines and 180-220 test lines,
about 380-430 total, against S's "under 300". Nothing can be dropped
without dropping an owner decision (per-pane persistence, both
columns, hide-extensions, the chooser with order). Kept at Tier S as
the owner decided; the realistic totals are stated here for the
orchestrator to take back — a tier-up to M (16/16, 300-1000 LOC,
5-15 files) is the honest classification by the table, and the plan
as written fits M's file band without a single scope cut.

## §R Exclusions ("What NOT to build")

Listed in `spec.md` §G. Not here even if easy: dragging header
sections; width persistence; a View-menu entry; a chooser dialog;
per-tab columns; a kind column; remembering the sort order.
Anti-patterns: cutting the name anywhere but the paint path; a second
definition of "extension"; a width or hidden flag restored from the
header's saved state; a chosen set the width rule can override into
showing; a test that execs a menu.
