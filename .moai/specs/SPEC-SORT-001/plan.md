# SPEC-SORT-001 — Implementation Plan

Tier **M** by the table of `spec-workflow.md` (the roadmap's S
re-judged here): twelve files change (§M — nine product sources plus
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

Line numbers are those of `main` as it stands on 2026-12-05 after the
plan-audit revision — the tree that carries the merged `SPEC-COLS-001`
and `SPEC-TABS-001` (the plan was first written on `main` at `c38516d`,
before those merges, and its citations were re-pinned file by file
during the revision). **The tree is still moving** (`SPEC-THUMB-001`'s
merge is pending), so **the citations are re-read at the start of the
run** (§0); what rests on Qt documentation or memory is marked "Qt
fact" in `research.md` §6 and confirmed at M0 before any edit.

## §0 Precondition: which `main`, and the SPECs in flight

- **`SPEC-THUMB-001`** (running on `WT-thumb-images`, `depends_on`,
  16 commits ahead, `main` merged into its branch) rewrites `FileView`
  (Details/Tiles look; `paintEvent` gains a `m_dropColumn` form;
  `resizeEvent` branches per look) and adds View-menu actions
  (`a.thumbnails`, `a.tiles`) beside `a.folderSizes`. Its
  `FileProxyModel` is untouched; its `Settings` now **is** in its diff —
  a `files/thumbnailEdge` pair beside the folder-tree pair (`git diff
  main...WT-thumb-images` checked again in the revision; the plan's
  first draft recorded it untouched, true then, stale now) — so §F's
  accessors land beside one more sibling pair, nothing more. **The run
  starts only after THUMB-001 has merged**, and the message branch of
  §E is written into THUMB's `paintEvent` — after the base-class paint,
  beside the drop-row and rubber-band overlays.
- **`SPEC-COLS-001` is merged onto `main`** (`7e5cc5d`; `status:
  completed`). It stays in `depends_on` — it names what this plan
  builds on that is on `main` now: the Created and Extension branches
  inside `lessThan`'s column switch (`FileProxyModel.cpp:141-151`,
  wrapped untouched by the folder rule above and the collator tie-break
  below), the per-pane `panes/<n>/…` Settings pattern its accessors
  use, per-pane column restore in the `MainWindow` constructor, and
  six fileview slots (`theNewColumnsSortThroughTheProxy` …
  `chosenColumnsGiveWayAndComeBack`) whose fixtures this SPEC's fileview
  slots share and whose slots are in the §H baselines. M0 re-reads
  `lessThan` as merged and wraps the branches in place.
- **`SPEC-TABS-001` is merged onto `main`** (`status: implemented`):
  its `TabBar` and tab code are in the `PaneWidget` this plan edits
  (the constructor, the restore sites — all re-pinned to the merged
  file), and its tests are in the §H baselines.
- `SPEC-OPS-002` merged while this plan was first written (`5316d24`);
  its slot is in the measured baselines. `SPEC-PALETTE-001` /
  `SPEC-UNDO-001` / the committed draft plans: no file overlap with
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

**Recommended: the folder-tree pattern, exactly** (`PaneWidget.cpp:1581-1592`
and `:223`):

- One stored pair of booleans for the app — `files/naturalOrder`
  (default `true`), `files/foldersFirst` (default `true`) — written the
  moment a choice is made, read by **each pane at its construction**
  into its own proxy. During a session the two panes may differ, as the
  folder trees already may (`theFolderTreeSwitchShowsInBothPanes` pins
  that divergence today); at every start both panes come back with the
  stored choices — **both** panes, the one that made the choice and its
  twin (REQ-SORT-004's "every pane"; AC-004 tests exactly this).
- The View-menu entries act on the **active pane** and write the stored
  value, `setShowsFolderTree` being the template: toggle the pane's
  proxy, then `Settings::set…`. The checkmark follows the active pane in
  `refreshActions()` (`MainWindow.cpp:891-893` is the row to extend).
- **The wiring needs no `PaneWidget.h` change**: the actions reach the
  active pane's proxy through the public chain `pane()->files()->fileModel()`
  (`PaneWidget.h:84`, `FileView.h:42`), as `refreshActions` already
  reads hidden's state (`MainWindow.cpp:891`). `PaneWidget.cpp` changes
  only in the constructor, which reads the two stored values beside
  `m_folderTree(Settings::folderTree())` (`:223` is the line's group)
  and sets its proxy — the same shape as the folder tree's restore.

Why per pane in session and not one app-wide flip (the text-scale
pattern): the proxy state is per pane by construction (`PaneWidget`
builds one proxy per pane, `PaneWidget.cpp:218-219`), every View-menu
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

- **What "alphabetical" means** — decided here so the requirement's
  words and the mechanism agree: alphabetical is **the same collator
  with numeric mode off** — the locale's dictionary order, the order
  the rest of the app and the platform already give names in the places
  the app does not sort itself. It is **not** byte order (a plain
  code-point comparison): under byte order `Éclair` would sort after
  `zebra`, which no dictionary does. Case stays irrelevant in both
  modes, the collator's case-insensitivity untouched.
  `[NEEDS CLARIFICATION: alphabetical order]` — recommended as above;
  alternative for the owner: byte order (code points, the strict
  reading of "character by character" — deterministic everywhere, but
  unlike every other list the platform draws, and it puts accented
  names last).
- `setNaturalOrder(false)` flips `m_collator.setNumericMode(false)`;
  `setNaturalOrder(true)` back to `true`. Case sensitivity is not
  touched (case stays irrelevant in both modes, spec §F). The default
  member state is today's: numeric mode on. **Qt fact** that a runtime
  mode flip is honored by the next `compare` (`research.md` §6-1);
  fallback chosen in advance: if a platform caches the collator's
  initialisation, the setter rebuilds the collator with the wanted mode
  — same four lines either way, the probe decides.
- **Ties are deterministic** (the audit's m-4): rows the collator
  answers equal — names differing only by case (`ABC`/`abc`), or
  digit-runs equal under numeric mode (`01`/`1`) — fall through
  `lessThan` with `order == 0` and keep the listing's order: the worker
  pre-sort's (`FileModel.cpp:199-207`, itself deterministic — numeric,
  case-insensitive, folders first), kept stable by the proxy's stable
  sort, so no re-sort ever reshuffles a tie.
- **The invalid-date edge is inherited, not new** (m-3): the Modified
  (and, after COLS-001, Created) branch answers "dateless first"
  *before* the direction matters (`FileProxyModel.cpp:135-137`, and
  `:142-144`), so a dateless entry stands first in **both** directions
  — REQ-SORT-002's "the direction turning them alike" carries this
  exception, and the settings wrap the branch unchanged, as they wrap
  every other branch of the switch.
- `setFoldersFirst(false)` turns the folder rule of `lessThan`
  (`FileProxyModel.cpp:119-121`) into a no-op: the switch is already
  "compare by the column alone", and the tie-break
  (`:155-157`) is the collator. Implemented as a plain `if
  (m_foldersFirst && a->isDir != b->isDir)` around the existing rule —
  the line's shape survives, `SPEC-COLS-001`'s merged branches inside the
  switch are untouched, and the descending flip keeps working by the
  same argument the current comment makes (`:116-118`).
- Both setters end by re-issuing `sort(sortColumn(), sortOrder())` —
  the explicit call that provably re-sorts with `dynamicSortFilter`
  off (`sortsBySizeAndDate`, `tests/filemodel.cpp:45` and `:358-402`,
  drives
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
39 icons have no sort mark, `resources/icons/` listed in
`research.md`; the iconless precedent is the three text copies
`MainWindow.cpp:314-316` and the checkable iconless
`m_updaterAtStart` `:483-488` — checkable, checked from Settings,
toggled to Settings, exactly this SPEC's shape):

- `a.naturalOrder` — "Natural sort order", checkable;
- `a.foldersFirst` — "Folders before files", checkable;

added to the View menu directly after `a.folderTree`
(`MainWindow.cpp:651-653`), as a third pair in the same group, with the
handlers `[pane] { pane-act; Settings-write; }` of §B and their
checkmarks maintained in `refreshActions()` beside `:891-893`. Both
slots join `Actions` (`MainWindow.h:52-54` is where the three siblings
live). No shortcuts: the three sibling switches have none but hidden's
(Ctrl+Shift+H on macOS, Ctrl+H elsewhere), and a key is not this
brief's ask. `[NEEDS CLARIFICATION: menu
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
precedent, `FileView.cpp:864`) only when `!loading && error.isEmpty()
&& listedEntries == 0`; every other branch returns empty. `paintEvent`
(`FileView.cpp:465-495`) calls it after the base-class paint, beside the
drop-row and rubber-band overlays, with `m_model->isLoading()`,
`m_model->error()`, and the **source** row count (`qobject_cast<FileModel
*>(m_model->sourceModel())->rowCount()` — the folder itself, not the
filtered view), and paints the text centred in the viewport in the
palette's disabled colour when it is non-empty. No widget is kept
alive; the label-less paint is one `drawText` in an existing painter
pass. **One input the triple cannot name** (the audit's m-5): "no
folder ever listed" — before the first `setPath` a `FileModel` answers
(not loading, no error, zero rows), the triple of the message, so the
function alone cannot distinguish it from a listed empty folder; the
state cannot paint because the app never shows a pane's list before
`MainWindow` hands the pane its folder, and from that moment
`load()` has set `m_loading` synchronously (`FileModel.cpp:112-113`),
so no paint sees the triple without a folder behind it — the contract
above is written knowing that, and no extra guard is added for a state
the view cannot reach. `[NEEDS CLARIFICATION: wording and the silent
states]` —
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
that state (`PaneWidget.cpp:1949-1950`). The quick search never hides a
row (it walks the cursor, `FileView.cpp:839-868`), so it can never
produce the state; it is named here because the brief names it, and the
reason is: there is nothing to decide — a quick search running with an
empty folder cannot happen (the view refuses to open it with no rows,
`FileView.cpp:761-765`), and one running over rows leaves rows. An
unreadable folder answers with `error()` set (`FileModel.cpp:127-141`)
— not empty, not messaged. While a listing runs the previous folder's
rows stay up (`FileModel.cpp:115-116`); a genuinely empty predecessor
keeps the message off because `loading` is set.

Why paintEvent and not a `QLabel` child of the viewport (the quick
search's shape, `FileView.cpp:790-801`): the label must be positioned
on every resize, kept out of the tab/focus chain, hidden on every
listing event from three directions (started, finished, failed) — three
connections and a lifetime to get right, against one branch in a
function the view already paints every frame. The capture test for the
painted word reuses the pattern `SPEC-COLS-001` proved (a `QCommonStyle`
capture style over a carrier widget; **never** `QProxyStyle` — its
`progress.md` Deviation 1 records the crash).

## §F Decision 5: the Settings accessors and their keys

Four one-line statics in the `Settings` shape of the folder-tree pair
(`Settings.cpp:96-104`): `naturalOrder()` / `setNaturalOrder(bool)` on
the key `files/naturalOrder` (default true),
`foldersFirst()` / `setFoldersFirst(bool)` on `files/foldersFirst`
(default true), written straight through on every set, read at pane
construction (`PaneWidget.cpp` beside `m_folderTree(Settings::folderTree())`,
`:223`). Declared in `Settings.h` beside the sibling pairs (`:60-61`).
No write at startup, none at quit; a choice is a deliberate act (the
same argument `SPEC-COLS-001` plan §E makes). When `SPEC-THUMB-001`
merges first, its `files/thumbnailEdge` pair lands beside the same
region (§0) — M0 re-reads the file and places the four beside the
group, order irrelevant.

## §G File-by-file plan (file:line before the edit)

| File | Site | Change |
|---|---|---|
| `src/panels/FileProxyModel.h` [MODIFY] | members `:50-53` | `bool m_naturalOrder = true; bool m_foldersFirst = true;` beside the collator |
| | public, beside `showHidden` `:21-22` | the four accessors of §C |
| `src/panels/FileProxyModel.cpp` [MODIFY] | setters (new) | §C: collator mode flip, folder-rule flag, one `sort(sortColumn(), sortOrder())` per change |
| | `lessThan` `:107-159` | the folder rule `:119-121` gains `m_foldersFirst &&` — nothing else in the function moves; `SPEC-COLS-001`'s merged branches are inside the switch and untouched |
| `src/panels/FileView.h` [MODIFY] | public statics, beside `dropIsPossible` `:71` | `static QString emptyMessageFor(bool loading, const QString &error, int listedEntries);` |
| `src/panels/FileView.cpp` [MODIFY] | `paintEvent` `:465-495` | after the base paint: call `emptyMessageFor`, draw the text centred in the viewport, palette disabled colour, when non-empty (§E) |
| | new | the function body beside the other statics (`:159-173`, the `samePath` group; `dropIsPossible`'s body at `:410`) |
| `src/app/Settings.h` [MODIFY] | beside `folderTree` `:60-61` | the four declarations of §F |
| `src/app/Settings.cpp` [MODIFY] | beside the folder-tree pair `:96-104` | the four bodies, written through at once |
| `src/app/MainWindow.h` [MODIFY] | `Actions` `:52-54` | `QAction *naturalOrder = nullptr; QAction *foldersFirst = nullptr;` |
| `src/app/MainWindow.cpp` [MODIFY] | `createActions` — after `a.folderTree` `:419-422` | the two iconless checkable actions of §D, handlers per §B |
| | `createMenus` `:651-653` | the two entries after `a.folderTree` |
| | `refreshActions` `:891-893` | the two checkmarks read from the active pane's proxy |
| `src/panels/PaneWidget.cpp` [MODIFY] | constructor body, after `buildUi()` `:228` | set the proxy's two states from the stored values (the folder-tree restore's shape, whose member-init sits at `:223`; the setters re-sort, harmless before a source model is set) |
| `tests/filemodel.cpp` [MODIFY] | slots `:38-50` | two new slots (§H) |
| `tests/mainwindow.cpp` [MODIFY] | slots `:172-253` | two new slots (§H) |
| `tests/fileview.cpp` [MODIFY] | slots `:332-358` | two new slots (§H) |

Not modified: `FileModel.{h,cpp}` (the worker pre-sort stays as it is),
`FileProxyModel`'s filter path, `PaneWidget.h`, `MainWindow`'s button
row (the two switches get no toolbar buttons — the brief does not ask),
`Theme.cpp`, `CMakeLists.txt`, resources, `README.md` (sync phase).

## §H The tests (RED -> GREEN) and the expected totals

Six new slots. Fixtures as today: the `FileModel`+`FileProxyModel`
pair of `tests/filemodel.cpp` (`sortsBySizeAndDate` `:45` and
`:358-402` is the
shape; its folder set gains a `file2`/`file10` pair), the `Fixture` of
`tests/fileview.cpp` (`:51-111`), the `Fixture` + `ScriptedDialogs` +
`pressSequence` of `tests/mainwindow.cpp` (`:95-154`, `helpers.h`).
No `exec` anywhere (house rule). The painted message is asserted
through the capture pattern `SPEC-COLS-001` proved (`QCommonStyle`
capture style over a carrier widget — never `QProxyStyle`).

| M | AC | Slot (program) |
|---|---|---|
| M1 | AC-001 | `theNameOrderFollowsItsSetting` (filemodel) — natural (the default): `file2` before `file10`; `setNaturalOrder(false)`: `file10` before `file2`; back to natural: the first order again; `Éclair` before `zebra` in both modes (the locale's collation, not byte order — §C's marker); `ABC`/`abc` take one place in both modes and keep it across the re-sorts (collator-equal rows keep the listing's order, m-4); with equal sizes sorted by Size, the tie follows the same flip (the collator is every column's tie-break) |
| M1 | AC-002 | `foldersFirstAndMixedFollowTheirSetting` (filemodel) — default: folders first ascending and descending (today's pinned orders re-asserted); `setFoldersFirst(false)`: folders and files interleave by the sorted column, descending turning them alike; ties still fall back to the name order; the dateless entry (broken symlink, where the platform gives one — QSKIP where it insists on a date) stands first in Modified order in both directions, the inherited exception (m-3); a fresh listing arrives in the standing order without an explicit sort (**Qt fact** §6-2 confirmed here first, then pinned) |
| M2 | AC-003 | `theSortSwitchesAreViewMenuEntries` (mainwindow) — the entries are checkable and in the View menu; toggling acts on the active pane only (the other pane's proxy unchanged in session) and its list re-orders at once (`file2`/`file10` pair across the toggle); the checkmark follows the active pane after a pane switch; `Settings` holds the written values at once |
| M2 | AC-004 | `theSortChoicesAreStoredAndRestored` (mainwindow) — the left pane's two choices made; a fresh `MainWindow` starts **both** panes natural-off and folders-mixed (one stored pair is the app's — the §B default B-1 restored; REQ-SORT-004's "every pane"); a store without the keys reads as both defaults in both panes (`init()` clears the store first, `tests/mainwindow.cpp:261-264`; the slot cleans its keys after itself, the `tabsAndDividerAreSavedOnClosing` shape) |
| M3 | AC-005 | `anEmptyFolderSaysSoInTheList` (fileview) — a listed empty folder: `emptyMessageFor` says the message and the capture shows the word in the view; the pure function's other branches: loading → empty, an error text → empty (a missing folder listed through the real model pins the error path live); a non-empty folder → empty |
| M3 | AC-006 | `aFolderHidingItsRowsIsNotCalledEmpty` (fileview) — a folder of files where the filter text hides every row: the proxy is empty, `emptyMessageFor` still says nothing (source rows > 0), the capture shows no word; the same with a hidden-only folder (dot names on this platform, `setHiddenAttribute` on Windows) shown hidden-off; clearing the filter brings the rows and still no message |

Baselines, re-measured 2026-12-05 in the audit revision, offscreen
(the existing `build/bin` binaries of the `main` that carries the
merged COLS-001 and TABS-001; QtTest's `Totals` counts the slots plus
`initTestCase` and `cleanupTestCase`, so Totals = slots + 2):

- `test_filemodel`: 11 slots -> `Totals: 13 passed, 0 failed, 0
  skipped` (the file and its binary unchanged since the plan's first
  measurement). **After: 13 slots -> `Totals: 15 passed, 0 failed, 0
  skipped`.**
- `test_mainwindow`: 56 slots -> `Totals: 58 passed` (the plan's first
  draft measured 52/50 slots at `c38516d`; TABS-001's and COLS-001's
  merged slots moved it — the deltas are the claim, not the absolutes,
  H-1/H-6). **After: 58 slots -> `Totals: 60 passed, 0 failed, 0
  skipped`.**
- `test_fileview`: 23 slots -> `Totals: 25 passed` (was 16/18 at
  `c38516d`; COLS-001's merged slots are in the count).
  **After: 25 slots -> `Totals: 27 passed, 0 failed, 0 skipped`.**
- Unchanged by this SPEC, re-measured at M0: `test_panewidget` 64
  slots -> 66 (was 46/48 before TABS-001 merged); the suite is 18
  programs today and 19 once THUMB-001 lands its `thumbnails`.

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
| M0 | The probe, thrown away before the first commit: on the run's `main`, re-read every cited line of §G (COLS-001 landed; THUMB-001's merge is the precondition); the three Qt-fact probes of `research.md` §6 (collator mode flip honored; source reset re-sorts with `dynamicSortFilter(false)`; the alphabetical order of a digit-run set with an accented name printed in both modes); confirm the merged `lessThan` still has the folder rule above the switch; re-measure the §H baselines | §G line numbers and §H totals confirmed or corrected; the probe results written into `progress.md` |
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
| mainwindow | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow 2>&1 \| grep Totals` | `60 passed, 0 failed, 0 skipped` |
| fileview | `QT_QPA_PLATFORM=offscreen ./build/bin/test_fileview 2>&1 \| grep Totals` | `27 passed, 0 failed, 0 skipped` |
| Neighbours | `test_panewidget` | 66/0/0, re-measured at M0 |
| Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | `0 tests failed` out of the suite's program count (18 today; 19 after THUMB-001) |
| Scope | `git diff --name-only -- src tests CMakeLists.txt resources` | exactly the files of §N |
| Frozen code | `git diff --stat -- src/ops src/tools src/viewer resources` | empty |

## §K Hazards and their handling

- **H-1 The tree moves under the plan.** It already did twice: OPS-002
  merged mid-read during the first draft; COLS-001 and TABS-001 merged
  between the draft and the audit revision, and every §G citation was
  re-pinned on the merged tree. THUMB-001 still rewrites `FileView`
  and adds test slots before the run starts. M0 re-reads every §G
  citation on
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
  slot** (`:261-264`); AC-004's slot writes settings and cleans after
  itself, as `tabsAndDividerAreSavedOnClosing` already does.
- **H-6 Baselines drift.** OPS-002's merge moved `test_mainwindow` from
  the siblings' 51 to a measured 52 while the plan was first written;
  COLS-001 and TABS-001 then moved the absolutes again (58/25/66
  measured in the revision). M0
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
commits straight to `main` (Route A) after THUMB-001 has merged —
COLS-001 is on `main` already (§0 — THUMB rewrites the files this
SPEC edits, and the `depends_on` pre-flight will show it unfulfilled
until then).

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
