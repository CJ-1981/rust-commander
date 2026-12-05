# SPEC-SORT-001 — Implementation Plan

Tier **M** by the table of `spec-workflow.md` (the roadmap's S
re-judged here): eleven files change (§N — nine product sources plus
three test programs, `PaneWidget.h` explicitly not), the rough size is
about 130-170 product lines and 220-260 test lines — the files are over
S's "fewer than 5" by more than double, and the total crosses S's
"under 300" once the tests are counted; M's bands (5-15 files,
300-1000 LOC) hold without strain. Requirements 6 and acceptance
criteria 6 against M's ceiling of 16/16 — the brief is two settings and
one message, and nothing is added to fill the budget. Route A
(main-direct, late-branch: nothing created at plan time). Development
mode: `tdd` (`quality.yaml` `constitution.development_mode`), RED ->
GREEN -> REFACTOR, requirement by requirement.

Line numbers are those of `main` at `c38516d`, read on 2026-12-05.
**This session saw the tree move under itself** — `SPEC-OPS-002` merged
(`5316d24`) while the research read — so the `src/panels` citations were
verified identical across the move and the `MainWindow` /
`tests/mainwindow.cpp` citations were read on the merged tree. **They
are re-read at the start of the run** (§0); every citation was read in
the source this session; what rests on Qt documentation or memory is
marked "Qt fact" in `research.md` §6 and confirmed at M0 before any
edit.

## §0 Precondition: which `main`, and the SPECs in flight

- **`SPEC-THUMB-001`** (running on `WT-thumb-images`, `depends_on`)
  rewrites `FileView` (Details/Tiles look; `paintEvent` gains a
  `m_dropColumn` form; `resizeEvent` branches per look) and adds
  View-menu actions beside `a.folderSizes`. Its `FileProxyModel` is
  untouched and its `Settings` untouched (its diff checked,
  `research.md` §5). **The run starts only after THUMB-001 has merged**,
  and the message branch of §E is written into THUMB's `paintEvent` —
  after the base-class paint, beside the drop-row and rubber-band
  overlays.
- **`SPEC-COLS-001`** (running on `WT-cols-columns`, `depends_on`)
  adds two `lessThan` branches inside the column switch (Created,
  Extension — its diff read this session, +11 lines), four Settings
  accessors beside `tabNames`, per-pane column restore in the
  `MainWindow` constructor, and six fileview slots in the same fixture
  this SPEC's fileview slots use. **The run starts only after COLS-001
  has merged too**; M0 re-reads `lessThan` with its branches in place
  and wraps them (the folder rule above the switch, the collator
  tie-break below, both untouched in their own lines).
- **`SPEC-TABS-001`** (running on `WT-tab-menus`): `PaneWidget` tab
  code this plan does not edit; its tests join `tests/mainwindow.cpp`
  and their slots count into the baselines — the deltas are the claim,
  not the absolutes (H-1).
- `SPEC-OPS-002` merged while this plan was written (`5316d24`); its
  slot is in the measured baselines. `SPEC-PALETTE-001` /
  `SPEC-UNDO-001` / three committed draft plans: no file overlap with
  this SPEC.
- Before M0: the roadmap's "In progress" row for this SPEC exists
  (added before this session started); `git status --porcelain` shows
  no `src/` or `tests/` entry of this SPEC's; the §H baselines are
  re-measured on the run's `main`.

## §A Context

See `spec.md` §A-§B and `research.md`. Two boolean states on the proxy
with two setters that re-sort, one painted message with one decision
function, four one-line Settings accessors, two iconless checkable
actions in the View menu with their restore. Nothing under `src/ops`,
`src/tools`, `src/viewer` changes; `FileModel` changes nowhere — the
worker pre-sort stays natural and folders-first (it is the quiet order
the proxy overrules, spec §F).

## §B Decision 1 (most likely to change): whose choice the settings are, and where they are wired

**Recommended: the folder-tree pattern, exactly** (`PaneWidget.cpp:1193-1205`
and `:179`):

- One stored pair of booleans for the app — `files/naturalOrder`
  (default `true`), `files/foldersFirst` (default `true`) — written the
  moment a choice is made, read by **each pane at its construction**
  into its own proxy. During a session the two panes may differ, as the
  folder trees already may (`theFolderTreeSwitchShowsInBothPanes` pins
  that divergence today); at every start both panes come back with the
  stored choices.
- The View-menu entries act on the **active pane** and write the stored
  value, `setShowsFolderTree` being the template: toggle the pane's
  proxy, then `Settings::set…`. The checkmark follows the active pane in
  `refreshActions()` (`MainWindow.cpp:847-849` is the row to extend).
- **The wiring needs no `PaneWidget.h` change**: the actions reach the
  active pane's proxy through the public chain `pane()->files()->fileModel()`
  (`PaneWidget.h:67`, `FileView.h:42`), as `refreshActions` already
  reads hidden's state (`MainWindow.cpp:847`). `PaneWidget.cpp` changes
  only in the constructor, which reads the two stored values beside
  `m_folderTree(Settings::folderTree())` (`:179` is the line's group)
  and sets its proxy — the same shape as the folder tree's restore.

Why per pane in session and not one app-wide flip (the text-scale
pattern): the proxy state is per pane by construction (`PaneWidget`
builds one proxy per pane, `PaneWidget.cpp:174-175`), every View-menu
switch in this app works on the active pane, and making the entry flip
both panes would be a fourth wiring pattern where the folder tree's
already exists and is tested. Why one stored pair and not per-pane
keys (`panes/<n>/…`, as `SPEC-COLS-001` stores columns): a sort order is
a reading habit, not a folder's property like a column layout; two keys
per pane would write four booleans for two choices, and no comparable
setting today stores per pane. `[NEEDS CLARIFICATION: scope of the
choice]` — alternative for the owner: per-pane stored keys
`panes/<n>/naturalOrder` / `panes/<n>/foldersFirst` beside
`panes/<n>/columns` (the `SPEC-COLS-001` §E pattern), or one app-wide
flip applied to both panes at once (the text-scale pattern, no
divergence). The tests read the state through the proxies and the
Settings keys by name, so either change costs the wiring tests their
key literals, nothing more.

## §C Decision 2: how the proxy takes the settings

Two members and two setters on `FileProxyModel`:

```cpp
bool naturalOrder() const;  void setNaturalOrder(bool natural);
bool foldersFirst() const;  void setFoldersFirst(bool foldersFirst);
```

- `setNaturalOrder(false)` flips `m_collator.setNumericMode(false)`;
  `setNaturalOrder(true)` back to `true`. Case sensitivity is not
  touched (case stays irrelevant in both modes, spec §F). The default
  member state is today's: numeric mode on. **Qt fact** that a runtime
  mode flip is honored by the next `compare` (`research.md` §6-1);
  fallback chosen in advance: if a platform caches the collator's
  initialisation, the setter rebuilds the collator with the wanted mode
  — same four lines either way, the probe decides.
- `setFoldersFirst(false)` turns the folder rule of `lessThan`
  (`FileProxyModel.cpp:119-121`) into a no-op: the switch is already
  "compare by the column alone", and the tie-break
  (`:144-146`) is the collator. Implemented as a plain `if
  (m_foldersFirst && a->isDir != b->isDir)` around the existing rule —
  the line's shape survives, `SPEC-COLS-001`'s branches inside the
  switch are untouched, and the descending flip keeps working by the
  same argument the current comment makes (`:116-118`).
- Both setters end by re-issuing `sort(sortColumn(), sortOrder())` —
  the explicit call that provably re-sorts with `dynamicSortFilter`
  off (`sortsBySizeAndDate`, `tests/filemodel.cpp:201-245`, drives
  exactly this). One re-sort per change, on the user's act, and nothing
  else new sorts: `dynamicSortFilter` stays `false`, and the proxy's
  constructor sets the defaults as it does today (`:16`).
- The message-related state is not the proxy's business; the view reads
  what the proxy already forwards (`isLoading()`, `error()`,
  `FileProxyModel.cpp:70-80`) plus the source row count through
  `sourceModel()`.

Rejected: a `QSortFilterProxyModel::sortRole`-based trick (no role
encodes "natural vs alphabetical" — the comparison is the collator's);
two proxies swapped per mode (state duplication, and the view holds one
proxy); invalidating the whole proxy (`invalidate()`) instead of
re-issuing `sort()` — the filter would be rebuilt for nothing and the
standing sort would need finding again.

## §D Decision 3: the switches in the View menu

Two actions made without `make()` because no fitting icon ships (the
37 icons have no sort mark, `resources/icons/` listed in
`research.md`; the iconless precedent is the three text copies
`MainWindow.cpp:271-279` and the checkable iconless
`m_updaterAtStart` `:438-445` — checkable, checked from Settings,
toggled to Settings, exactly this SPEC's shape):

- `a.naturalOrder` — "Natural sort order", checkable;
- `a.foldersFirst` — "Folders before files", checkable;

added to the View menu directly after `a.folderTree`
(`MainWindow.cpp:607-609`), as a third pair in the same group, with the
handlers `[pane] { pane-act; Settings-write; }` of §B and their
checkmarks maintained in `refreshActions()` beside `:847-849`. Both
slots join `Actions` (`MainWindow.h:52-54` is where the three siblings
live). No shortcuts: the three sibling switches have none but hidden's
Ctrl+H, and a key is not this brief's ask. `[NEEDS CLARIFICATION: menu
shape]` — recommended as above; alternative: a "Sort" submenu under
View holding the two items (room for later sort choices), or Lucide
icons added for the two entries (`arrow-down-0-1` exists upstream;
costs two SVGs, two `.qrc` lines and a repaint audit — not worth it
for Tier M).

## §E Decision 4: the empty-folder message — when, and drawn where

**The condition** is one pure function so the RED tests can pin every
branch without pixels:

```cpp
// In FileView.h, public static:
static QString emptyMessageFor(bool loading, const QString &error,
                               int listedEntries);
```

It returns the message text (`tr`'d, the quick search's inline-`tr`
precedent, `FileView.cpp:653`) only when `!loading && error.isEmpty()
&& listedEntries == 0`; every other branch returns empty. `paintEvent`
(`FileView.cpp:268-298`) calls it after the base-class paint, beside the
drop-row and rubber-band overlays, with `m_model->isLoading()`,
`m_model->error()`, and the **source** row count (`qobject_cast<FileModel
*>(m_model->sourceModel())->rowCount()` — the folder itself, not the
filtered view), and paints the text centred in the viewport in the
palette's disabled colour when it is non-empty. No widget is kept
alive; the label-less paint is one `drawText` in an existing painter
pass. `[NEEDS CLARIFICATION: wording and the silent states]` —
recommended text: "This folder is empty"; recommended silent states as
above (loading and error show nothing new — the status line keeps
saying "Loading…"/"Nothing here"). Alternative: a different wording, or
a second message for the error case ("This folder can't be read") —
which would be the first face `error()` ever gets and is deliberately
out of scope (spec §F) unless the owner wants it here.

**Why the source count decides, and the filter cannot lie**: the live
filter and the hidden-file rule live in `filterAcceptsRow`
(`FileProxyModel.cpp:89-105`) — rows they hide are rows of a non-empty
folder, and the status line already tells "%1 of %2 shown" for exactly
that state (`PaneWidget.cpp:1530-1532`). The quick search never hides a
row (it walks the cursor, `FileView.cpp:628-651`), so it can never
produce the state; it is named here because the brief names it, and the
reason is: there is nothing to decide — a quick search running with an
empty folder cannot happen (the view refuses to open it with no rows,
`FileView.cpp:550-555`), and one running over rows leaves rows. An
unreadable folder answers with `error()` set (`FileModel.cpp:127-134`)
— not empty, not messaged. While a listing runs the previous folder's
rows stay up (`FileModel.cpp:90-92`); a genuinely empty predecessor
keeps the message off because `loading` is set.

Why paintEvent and not a `QLabel` child of the viewport (the quick
search's shape, `FileView.cpp:580-590`): the label must be positioned
on every resize, kept out of the tab/focus chain, hidden on every
listing event from three directions (started, finished, failed) — three
connections and a lifetime to get right, against one branch in a
function the view already paints every frame. The capture test for the
painted word reuses the pattern `SPEC-COLS-001` proved (a `QCommonStyle`
capture style over a carrier widget; **never** `QProxyStyle` — its
`progress.md` Deviation 1 records the crash).

## §F Decision 5: the Settings accessors and their keys

Four one-line statics in the `Settings` shape of the folder-tree pair
(`Settings.cpp:94-102`): `naturalOrder()` / `setNaturalOrder(bool)` on
the key `files/naturalOrder` (default true),
`foldersFirst()` / `setFoldersFirst(bool)` on `files/foldersFirst`
(default true), written straight through on every set, read at pane
construction (`PaneWidget.cpp` beside `m_folderTree(Settings::folderTree())`,
`:179`). Declared in `Settings.h` beside the sibling pairs (`:54-55`).
No write at startup, none at quit; a choice is a deliberate act (the
same argument `SPEC-COLS-001` plan §E makes).

## §G File-by-file plan (file:line before the edit)

| File | Site | Change |
|---|---|---|
| `src/panels/FileProxyModel.h` [MODIFY] | members `:50-53` | `bool m_naturalOrder = true; bool m_foldersFirst = true;` beside the collator |
| | public, beside `showHidden` `:21-22` | the four accessors of §C |
| `src/panels/FileProxyModel.cpp` [MODIFY] | setters (new) | §C: collator mode flip, folder-rule flag, one `sort(sortColumn(), sortOrder())` per change |
| | `lessThan` `:107-148` | the folder rule `:119-121` gains `m_foldersFirst &&` — nothing else in the function moves; `SPEC-COLS-001`'s branches are inside the switch and untouched |
| `src/panels/FileView.h` [MODIFY] | public statics, beside `dropIsPossible` `:59` | `static QString emptyMessageFor(bool loading, const QString &error, int listedEntries);` |
| `src/panels/FileView.cpp` [MODIFY] | `paintEvent` `:268-298` | after the base paint: call `emptyMessageFor`, draw the text centred in the viewport, palette disabled colour, when non-empty (§E) |
| | new | the function body beside the other statics (`:143-158`) |
| `src/app/Settings.h` [MODIFY] | beside `folderTree` `:54-55` | the four declarations of §F |
| `src/app/Settings.cpp` [MODIFY] | beside the folder-tree pair `:94-102` | the four bodies, written through at once |
| `src/app/MainWindow.h` [MODIFY] | `Actions` `:52-54` | `QAction *naturalOrder = nullptr; QAction *foldersFirst = nullptr;` |
| `src/app/MainWindow.cpp` [MODIFY] | `createActions` — after `a.folderTree` `:379-381` | the two iconless checkable actions of §D, handlers per §B |
| | `createMenus` `:607-609` | the two entries after `a.folderTree` |
| | `refreshActions` `:847-849` | the two checkmarks read from the active pane's proxy |
| `src/panels/PaneWidget.cpp` [MODIFY] | constructor body, after `buildUi()` `:183` | set the proxy's two states from the stored values (the folder-tree restore's shape, whose member-init sits at `:179`; the setters re-sort, harmless before a source model is set) |
| `tests/filemodel.cpp` [MODIFY] | slots `:38-51` | two new slots (§H) |
| `tests/mainwindow.cpp` [MODIFY] | slots `:171-235` | two new slots (§H) |
| `tests/fileview.cpp` [MODIFY] | slots `:167-182` | two new slots (§H) |

Not modified: `FileModel.{h,cpp}` (the worker pre-sort stays as it is),
`FileProxyModel`'s filter path, `PaneWidget.h`, `MainWindow`'s button
row (the two switches get no toolbar buttons — the brief does not ask),
`Theme.cpp`, `CMakeLists.txt`, resources, `README.md` (sync phase).

## §H The tests (RED -> GREEN) and the expected totals

Six new slots. Fixtures as today: the `FileModel`+`FileProxyModel`
pair of `tests/filemodel.cpp` (`sortsBySizeAndDate` `:201-245` is the
shape; its folder set gains a `file2`/`file10` pair), the `Fixture` of
`tests/fileview.cpp` (`:42-104`), the `Fixture` + `ScriptedDialogs` +
`pressSequence` of `tests/mainwindow.cpp` (`:94-153`, `helpers.h`).
No `exec` anywhere (house rule). The painted message is asserted
through the capture pattern `SPEC-COLS-001` proved (`QCommonStyle`
capture style over a carrier widget — never `QProxyStyle`).

| M | AC | Slot (program) |
|---|---|---|
| M1 | AC-001 | `theNameOrderFollowsItsSetting` (filemodel) — natural (the default): `file2` before `file10`; `setNaturalOrder(false)`: `file10` before `file2`; back to natural: the first order again; with equal sizes sorted by Size, the tie follows the same flip (the collator is every column's tie-break) |
| M1 | AC-002 | `foldersFirstAndMixedFollowTheirSetting` (filemodel) — default: folders first ascending and descending (today's pinned orders re-asserted); `setFoldersFirst(false)`: folders and files interleave by the sorted column, descending turning them alike; ties still fall back to the name order; a fresh listing arrives in the standing order without an explicit sort (**Qt fact** §6-2 confirmed here first, then pinned) |
| M2 | AC-003 | `theSortSwitchesAreViewMenuEntries` (mainwindow) — the entries are checkable and in the View menu; toggling acts on the active pane only (the other pane's proxy unchanged in session) and its list re-orders at once (`file2`/`file10` pair across the toggle); the checkmark follows the active pane after a pane switch; `Settings` holds the written values at once |
| M2 | AC-004 | `theSortChoicesAreStoredAndRestored` (mainwindow) — pane one natural-off, folders-mixed, pane two untouched; a fresh `MainWindow` starts pane one that way and pane two at the defaults; a store without the keys reads as both defaults (`init()` clears the store first, `tests/mainwindow.cpp:245-249`; the slot cleans its keys after itself, the `tabsAndDividerAreSavedOnClosing` shape) |
| M3 | AC-005 | `anEmptyFolderSaysSoInTheList` (fileview) — a listed empty folder: `emptyMessageFor` says the message and the capture shows the word in the view; the pure function's other branches: loading → empty, an error text → empty (a missing folder listed through the real model pins the error path live); a non-empty folder → empty |
| M3 | AC-006 | `aFolderHidingItsRowsIsNotCalledEmpty` (fileview) — a folder of files where the filter text hides every row: the proxy is empty, `emptyMessageFor` still says nothing (source rows > 0), the capture shows no word; the same with a hidden-only folder (dot names on this platform, `setHiddenAttribute` on Windows) shown hidden-off; clearing the filter brings the rows and still no message |

Baselines, measured 2026-12-05 offscreen (binaries of `build/bin`,
built 15:29 from the merged tree of `c38516d`; QtTest's `Totals` counts
the slots plus `initTestCase` and `cleanupTestCase`):

- `test_filemodel`: 11 slots -> `Totals: 13 passed, 0 failed, 0
  skipped`. **After: 13 slots -> `Totals: 15 passed, 0 failed, 0
  skipped`.**
- `test_mainwindow`: 50 slots (`-functions` reports 50; OPS-002's
  merged slot included) -> `Totals: 52 passed`. **After: 52 slots ->
  `Totals: 54 passed, 0 failed, 0 skipped`.** (The sibling plans still
  cite 51 totals — that was the pre-merge count.)
- `test_fileview`: 16 slots -> `Totals: 18 passed`. **After: 18 slots
  -> `Totals: 20 passed, 0 failed, 0 skipped`.**
- Unchanged by this SPEC, re-measured at M0: `test_panewidget` 46 slots
  -> 48; the suite is 18 programs today and 19 once THUMB-001 lands
  its `thumbnails`.

RED per slot: written against the new API; M1's slots fail on their
assertions against a compiling proxy (the setters exist, do nothing
wrong — actually the first RED fails on the missing members; the plan
follows the house: build fails on `no member named 'naturalOrder'` /
`'foldersFirst'` in `FileProxyModel`, `no member named 'emptyMessageFor'`
in `FileView`, `no member named 'naturalOrder'` in `Settings`). GREEN
per §G.

## §I Milestones

| M | Does | Ends with |
|---|---|---|
| M0 | The probe, thrown away before the first commit: on the run's `main`, re-read every cited line of §G (THUMB-001 and COLS-001 landed); the three Qt-fact probes of `research.md` §6 (collator mode flip honored; source reset re-sorts with `dynamicSortFilter(false)`; the alphabetical order of a digit-run set printed in both modes); confirm the merged `lessThan` still has the folder rule above the switch; re-measure the §H baselines | §G line numbers and §H totals confirmed or corrected; the probe results written into `progress.md` |
| M1 | The proxy: the two states, the setters, the `lessThan` flag; the four Settings accessors; the panes read the stored values at construction (defaults = today) | 2 filemodel slots green |
| M2 | The two View-menu entries, the handlers, the checkmarks in `refreshActions` | 2 mainwindow slots green |
| M3 | The message: `emptyMessageFor` and the paint branch; the full suite, the counts of §H, the scope and frozen-code checks (§J) | 2 fileview slots green; `progress.md` §E |

M1 alone leaves the app exactly as today for anyone who never opens
the View menu (defaults, restore reads defaults); M2 is the feature;
M3 is the message and the audit.

## §J Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| filemodel | `QT_QPA_PLATFORM=offscreen ./build/bin/test_filemodel 2>&1 \| grep Totals` | `15 passed, 0 failed, 0 skipped` |
| mainwindow | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow 2>&1 \| grep Totals` | `54 passed, 0 failed, 0 skipped` |
| fileview | `QT_QPA_PLATFORM=offscreen ./build/bin/test_fileview 2>&1 \| grep Totals` | `20 passed, 0 failed, 0 skipped` |
| Neighbours | `test_panewidget` | 48/0/0, re-measured at M0 |
| Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | `0 tests failed` out of the suite's program count (18 today; 19 after THUMB-001) |
| Scope | `git diff --name-only -- src tests CMakeLists.txt resources` | exactly the files of §N |
| Frozen code | `git diff --stat -- src/ops src/tools src/viewer resources` | empty |

## §K Hazards and their handling

- **H-1 The tree moves under the plan.** It already did once during
  this plan-phase (OPS-002 merged mid-read; recorded in
  `research.md`'s header). THUMB-001 rewrites `FileView`, COLS-001
  edits `lessThan`, `Settings`, `MainWindow` and both test programs;
  TABS-001 may add mainwindow slots. M0 re-reads every §G citation on
  the run's `main`; the deltas (+2/+2/+2 slots) are the claim, not the
  absolutes.
- **H-2 The collator may cache its initialisation.** If the mode flip
  is not honored on a platform (Qt fact §6-1), the setter rebuilds the
  collator (§C's fallback, chosen in advance); the probe decides
  before any product edit.
- **H-3 The reset re-sort may not hold.** If a source reset did **not**
  re-apply the standing sort (Qt fact §6-2), the pane's restore in
  `PaneWidget.cpp` would set a state the next listing ignores. The
  probe lists a folder without an explicit sort and reads the order;
  if it fails, the pane's restore also re-issues `sort()` after the
  first `waitListed`-able listing — one more line in `PaneWidget.cpp`,
  inside the same §G envelope, recorded in `progress.md`.
- **H-4 The mixed rule and folder sizes.** With folders mixed in, a
  folder whose size lands later (computed one by one) changes its sort
  key — but `dynamicSortFilter` is false, so the row does not move
  until the next explicit re-sort: the same behaviour files' sizes have
  today (their keys are fixed, the display changes). Nothing to fix;
  AC-002 pins the no-move rule by sorting after sizes have landed.
- **H-5 `init()` of `test_mainwindow` clears the store before every
  slot** (`:245-249`); AC-004's slot writes settings and cleans after
  itself, as `tabsAndDividerAreSavedOnClosing` already does.
- **H-6 Baselines drift.** OPS-002's merge moved `test_mainwindow` from
  the siblings' 51 to a measured 52 while this plan was written; M0
  re-measures all four, and the plan's arithmetic (slots + 2 = Totals)
  is stated so the run can recompute, not just compare.
- **H-7 The capture test.** The message capture follows COLS-001's
  proven pattern (`QCommonStyle` subclass owning nothing, a text-only
  twin if icons interfere); its progress §E.2 Deviation 1 is the
  warning read before writing it.

## §L Residual risks (not fixed here)

- The sorted column and its direction stay unremembered across a
  restart (spec §F).
- The two panes may diverge in session until the next start brings both
  to the stored choices — the folder tree's existing behaviour, kept.
- An unreadable folder still has no face: the status line's
  "Nothing here" is the only word for an error today (spec §F; the
  message stays silent on error by design).

## §M Files to modify

- `[MODIFY] src/panels/FileProxyModel.h`
- `[MODIFY] src/panels/FileProxyModel.cpp`
- `[MODIFY] src/panels/FileView.h`
- `[MODIFY] src/panels/FileView.cpp`
- `[MODIFY] src/app/Settings.h`
- `[MODIFY] src/app/Settings.cpp`
- `[MODIFY] src/app/MainWindow.h`
- `[MODIFY] src/app/MainWindow.cpp`
- `[MODIFY] src/panels/PaneWidget.cpp` (the constructor's restore only)
- `[MODIFY] tests/filemodel.cpp`
- `[MODIFY] tests/mainwindow.cpp`
- `[MODIFY] tests/fileview.cpp`
- Not modified: `FileModel.{h,cpp}`, `FileProxyModel`'s filter path,
  `PaneWidget.h`, `Theme.cpp`, `CMakeLists.txt`, resources,
  `README.md` (sync phase).

## §N MX tag plan

Depth: lightweight (two setters, one flag, one paint branch, four
accessors).

- `// @MX:NOTE: [SPEC-SORT-001]` above the setters in
  `FileProxyModel.cpp` — `// @MX:REASON:` the single `sort()`
  re-issue per change is the only re-sort these settings add; with
  `dynamicSortFilter` false, nothing else may sort (THUMB-001's
  invariant lives on this line).
- `// @MX:WARN: [SPEC-SORT-001]` above the folder rule in `lessThan`
  (`FileProxyModel.cpp:119-121`) — `// @MX:REASON:` the rule flips
  with the sort order on purpose so folders stay first in a descending
  sort; `m_foldersFirst &&` must gate the whole rule, not one branch,
  or mixed mode would still gather folders on top when descending.
- `// @MX:ANCHOR: [SPEC-SORT-001]` on `emptyMessageFor` (beside the
  other `FileView` statics) — `// @MX:REASON:` the one definition of
  "the folder itself is empty": source rows, not proxy rows; loading
  and error stay silent. The filter must never be able to make this
  return a message.

## §O Git environment

`git-strategy.yaml` has `branch_creation.auto_enabled: false`
(`.moai/config/sections/git-strategy.yaml`): late-branch, nothing is
created at plan time. The SPEC documents and the roadmap row are
committed on `main` at the end of this phase; the run pushes its
commits straight to `main` (Route A) after THUMB-001 **and** COLS-001
have merged (§0 — both edit the files this SPEC edits, and the
`depends_on` pre-flight will show both unfulfilled until then).

## §P Tier fit

Requirements 6 and criteria 6 sit far under M's 16/16 ceilings without
grouping strain: one requirement per behaviour the brief names (name
order, folder place, the switches, the remembering, the message, the
message's honesty). The file count (twelve, §M) and the size (about
130-170 product and 220-260 test lines) are inside M's bands; Tier S's
are not (fewer than 5 files — twelve is triple; under 300 LOC — the
total crosses it). The roadmap said S; **M is the honest classification
by the table**, taken without an owner round-trip because nothing has
to be cut to fit it (the same re-judgement `SPEC-PALETTE-001` made from
S–M, and the opposite of `SPEC-COLS-001`, where the owner cut the brief
to fit S). The plan-auditor may disagree downward; the ceilings leave
room either way.

## §Q Exclusions ("What NOT to build")

Listed in `spec.md` §F. Not here even if easy: a case-sensitivity
choice; remembering the sorted column; per-column sort settings; a
sort dialog or settings page; per-tab choices; applying to both panes
at once; a message for errors; a message with buttons; a quick-search
empty state; icons for the two entries; a Sort submenu; fixing the
hidden-files setting's missing writer; folder sizes as a stored key;
changes to the worker pre-sort. Anti-patterns: a re-sort anywhere
except the setters and the header-click path; the message reading the
proxy's filtered count; a `QLabel` kept alive for the message; a
per-write `QSettings` sync; gating the folder rule per branch instead
of whole.
