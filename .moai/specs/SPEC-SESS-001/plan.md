# SPEC-SESS-001 — Implementation Plan

Tier S (the brief's own sizing: one accessor pair in `Settings`, one
small pane setter, two call sites in `MainWindow`, three test files
touched, no new file and no new test program — about 40 source lines
and 90 test lines). Route A (main-direct, late-branch: nothing created
at plan time). Development mode: `tdd` (`quality.yaml`
`constitution.development_mode`), RED -> GREEN -> REFACTOR, requirement
by requirement.

Line numbers are those of this worktree (`rust-commander-spec-work-001`,
branch `WT-work-spaces`) as read on 2026-12-05 at commit `127ae9a` —
that is, after SPEC-WORK-001's run. **They are to be re-read at the
start of the run** (§0).

## §0 Precondition: one writer at a time

The plan and the run both sit in the worktree `WT-work-spaces`, which
carries SPEC-WORK-001's landed code (`127ae9a` is its review-fixes
commit). Before M1: the roadmap's "In progress" table has this SPEC's
row, `git status --porcelain` shows no `src/` or `tests/` entries
beyond this run's own, and every line number of §F is re-read. The
session's SPEC documents are committed on `main` by the orchestrator
per the take-on rule; the code runs here.

## §A Context

See `spec.md` §A-§B. The feature is one accessor pair in `Settings`,
one public setter in `PaneWidget` (plus a two-line delegation in
`renameTab`), a helper and two call sites in `MainWindow`, and seven
acceptance criteria over the two existing test programs. Nothing
outside `src/app/Settings.*`, `src/panels/PaneWidget.*`,
`src/app/MainWindow.cpp` and the two test files changes.

## §B Decision 1 (most likely to change): the key layout

Recommended: a **new key beside the old one** — `panes/<n>/tabNames`, a
plain `QStringList` in the same order as `panes/<n>/tabs`, index for
index, written at quit together with the paths. The paths key keeps its
name, its shape (a `QStringList`) and its meaning; the names key is
never written anywhere else.

Why a sibling key and not a reshape of `tabs`:

- In the INI format a `QStringList` value is **one escaped line per
  key** (`panes\0\tabs=/Users/me/a, /Users/me/a/sub`), while an array
  is **sub-keys under the key's own name**
  (`panes\0\tabs\1\path=...`). A key cannot be both at once: reshaping
  `tabs` into an array replaces the value with a group under the same
  name, and the older version's `value("panes/<n>/tabs")` then comes
  back invalid — `toStringList()` empty — so `startFolders`
  (`MainWindow.cpp:64-71`) falls back to the home folder and **the
  folders are lost**. That is exactly what the compatibility constraint
  forbids ("it is not acceptable that it loses the folders").
- The sibling key cannot collide: two different key names inside the
  same `panes/<n>` group are two independent INI entries. There is no
  shape to sniff and nothing to doubt empirically — "how does the
  reader tell the two shapes apart" is answered by there being only one
  shape for `tabs`, ever; a missing `tabNames` read through `QSettings`
  comes back as an empty list, which **is** the older version's file.
  The on-disk behaviour is nonetheless proven, not assumed: AC-007
  writes a name holding `,` and `=`, `sync()`s, and reads the key back
  with a fresh `QSettings` opened on the file; AC-002 proves the
  old-shape read.
- The alternative of reusing the name `tabs` as a `QSettings` *array*
  under `panes/<n>` (the workspaces shape) collides with the old value
  of the same name, on top of the first bullet.

Length mismatch rule (a hand-edited file, or any writer that touches
one key and not the other): the reader zips index for index — names
past the paths' end are ignored, paths past the names' end read as
unnamed. AC-003 pins both directions; AC-002 pins the missing-key read
of an old file.

The key is `tabNames`, not `tabTitles`: the user-facing word is "name"
(`renameTab` asks "Name the tab", `PaneWidget.cpp:790-792`; README:65
"a double-click on a tab gives it a name"), and a settings file is
read by humans. The pane's internal field stays `title`; the one
translation sits in `MainWindow` (§E), where the two converter helpers
of SPEC-WORK-001 already set the style.

## §C Decision 2: the `Settings` signature change

Additive — `tabPaths` / `setTabPaths` stay exactly as they are:

```cpp
// The names of each pane's tabs, in the same order as tabPaths();
// a store from before they were kept reads as all empty.
static QStringList tabNames(int pane);
static void setTabNames(int pane, const QStringList &names);
```

Declared after `setTabPaths` (`Settings.h:65`), implemented after
`setTabPaths` (`Settings.cpp:132`) in the same shape:
`values().value(QString("panes/%1/tabNames").arg(pane)).toStringList()`
and the matching `setValue`. No struct is introduced for the restart
state — the parallel-list shape makes the mismatch rule (§B) two
comparisons, and `Settings::WorkspaceTab` stays the workspace's type.

Who else calls `tabPaths` / `setTabPaths` (grep over `src/` and
`tests/` at `127ae9a`):

| Caller | Use | Change |
|---|---|---|
| `src/app/MainWindow.cpp:66` | `startFolders` reads paths | none |
| `src/app/MainWindow.cpp:1029-1030` | `closeEvent` writes paths | gains the names beside them (§E) |
| `src/main.cpp:22-23` | `--render --path` writes paths | none — it runs against its own redirected store (`main.cpp:70`); a paths-only file is the old shape, which the §B rule reads as unnamed |
| `tests/mainwindow.cpp:112-113` | the Fixture writes the old shape | none — which is what AC-002's test starts from |
| `tests/mainwindow.cpp:630-631, 651` | assertions | the modified test adds the names assertions |
| `tests/panewidget.cpp` (6 hits) | `PaneWidget::tabPaths()`, a different function | none |

No call site churns; the pair is purely additive.

## §D Decision 3: the restore mechanism

Two shapes were weighed; the requirement is that the restart keeps
landing on each pane's **last** tab, as today.

**Option A — restore through `setTabStates(states)`, then make the
last tab current.** Signals: `setTabStates` emits one explicit
`stateChanged()` (`PaneWidget.cpp:782`) plus the one `updateStatus()`
emits on its own (`:1513`, via `loadTab`) — then the pane must be
re-pointed to the last tab, and there is **no public API that selects
a tab by index**: `m_tabs` is private (`PaneWidget.h:241`), and the
public tab verbs are `addTab` / `closeTab` / `nextTab` /
`previousTab` / `setTabStates` — none takes an index to *show*. Option
A therefore needs a new `selectTab(int)`-style API or an index
parameter on `setTabStates`, which bends SPEC-WORK-001's pinned
contract that a `setTabStates` pane shows its **first** tab (its
AC-005 and AC-006). After the re-point, the unblocked `currentChanged`
lambda runs its own remember-and-reload-and-emit (`:347`): two folder
loads per pane, and a startup anatomy no test has ever seen.

**Option B (recommended) — keep the `addTab(path)` loop, set the names
on top.** Signals: per tab, `addTab` emits `stateChanged()` (its
explicit one, `:692`, plus `updateStatus`'s own) — the exact anatomy of
every start today; per named tab, the new `setTabTitle` emits one
`stateChanged()` (the `renameTab` pattern, `:798`). Loads: one per tab
per pane, as today. The last tab is current **by construction**:
`addTab`'s own `setCurrentIndex(index)` (`:687`) leaves the pane there,
and nothing corrects it afterwards. A restart with no names anywhere is
byte-for-byte today's behaviour, and the existing assertions of
`tabsAndDividerAreSavedOnClosing` (`tests/mainwindow.cpp:651-653`)
keep meaning what they meant.

Recommendation: **B.** The pinned requirement is held by construction
instead of correction; the new API is one setter instead of a
selection mechanism; `setTabStates` stays off the restore path, so the
workspace apply's first-tab rule keeps its one meaning; and the change
becomes visible only when a name actually exists. Decided, not open:
the owner fixed the last-tab behaviour in the brief of 2026-12-05.

## §E The two call sites

- `MainWindow::closeEvent` (`:1020-1033`): the two writes of
  `:1029-1030` stay; two more follow them —
  `Settings::setTabNames(0, tabNamesOf(m_left->tabStates()))` and the
  same for pane 1 — where `tabNamesOf` is a file-local helper beside
  the WORK-001 converters `workspaceTabsOf` / `tabStatesOf`
  (`:75-93`), building a `QStringList` of the states' titles. One
  `tabStates()` read per pane; still after the viewers agreed to close,
  still before the layout; a vetoed quit still writes nothing.
- The restore loop (`:148-153`): each pane's names are read once
  before its loop (`Settings::tabNames(0)` / `(1)`); inside, the loop
  keeps its running index and, while the index is under the names'
  size, calls `m_left->setTabTitle(i, names.at(i))` after the
  `addTab(path)`. `startFolders`'s home fallback (`:64-71`) is
  untouched; the §B clamp covers any file where paths and names
  disagree.
- `PaneWidget::setTabTitle(int index, const QString &title)` — public,
  declared in the Tabs block (`PaneWidget.h:111-116`), body beside
  `renameTab` (`:785-799`): the bounds-checked silent return
  (`renameTab`'s `:787-789`), then `m_tabList[index].title = title;`,
  `m_tabs->setTabText(index, tabTitle(index))` — `tabTitle`
  (`:654-663`) re-derives when the title is empty, so un-naming falls
  back to the folder's name — and `emit stateChanged()`. The tooltip
  is untouched: it stays the path, as renameTab's rename leaves it.
  The title is stored as given; the caller trims.
- `renameTab` (`:785-799`) delegates its tail: the ask and the
  `title->trimmed()` stay, and the store+display+emit of `:796-798`
  becomes `setTabTitle(index, title->trimmed())` — one store+display
  site, identical behaviour (trim, empty clears).

## §F File-by-file plan (file:line before the edit, as read at `127ae9a`)

| File | Today | After |
|---|---|---|
| `src/app/Settings.h` (78 lines) [MODIFY] | `tabPaths`/`setTabPaths` `:63-65` | `[NEW]` `tabNames` / `setTabNames` declarations after `:65`, with the §C comment |
| `src/app/Settings.cpp` (220 lines) [MODIFY] | `tabPaths` `:124-127`; `setTabPaths` `:129-132` | `[NEW]` the pair after `:132`; `[NEW]` `@MX:ANCHOR` above it (§M) |
| `src/app/MainWindow.h` (149 lines) | `closeEvent` `:95` | unchanged — no new member, no new method (the helper is file-local) |
| `src/app/MainWindow.cpp` (1033 lines) [MODIFY] | converters `:75-93`; restore loop `:148-153`; `closeEvent` `:1020-1033` (writes `:1029-1030`) | `[NEW]` `tabNamesOf` beside `:93`; `[MODIFY]` the loop (names zipped in) and `closeEvent` (two writes added) |
| `src/panels/PaneWidget.h` (261 lines) [MODIFY] | `tabPaths` `:52`; `TabState` `:54-57`; `tabStates` `:59`; Tabs block `:111-116`; `Tab` `:177-182`; `m_tabs` `:241` | `[NEW]` public `void setTabTitle(int index, const QString &title);` in the Tabs block |
| `src/panels/PaneWidget.cpp` (1514 lines) [MODIFY] | `tabTitle` `:654-663`; `addTab` `:665-693`; `renameTab` `:785-799` | `[NEW]` `setTabTitle` after `renameTab`; `[MODIFY]` `renameTab`'s tail delegates (`:796-798`); `[NEW]` `@MX:NOTE` above `setTabTitle` (§M) |
| `tests/mainwindow.cpp` (1570 lines) [MODIFY] | `nameTab` `:156-163`; fixture writes `:112-113`; `init` `:235-239`; `tabsAndDividerAreSavedOnClosing` `:620-654` | `[MODIFY]` `tabsAndDividerAreSavedOnClosing` (§G); `[NEW]` 2 test functions (§G); no other assertion changes |
| `tests/panewidget.cpp` (1408 lines) [MODIFY] | fixture `:72-98` | `[NEW]` 1 test function (§G) |
| `README.md` (278 lines) [MODIFY, sync phase] | `:65` tabs sentence ("...gives it a name... back at the next start"), `:120` remembered-between-starts | names survive the restart in both sentences. No keyboard-table row (nothing new to press) |
| `.moai/project/structure.md` [MODIFY, sync phase] | persistence table `:170-183` | a `panes/<n>/tabNames` row; the "not persisted" note `:184` unchanged in kind |

No `[NEW]` file. `main.cpp`, `CMakeLists.txt`, `resources/`,
everything under `src/ops/` are not touched.

## §G Test plan per requirement

Both programs run offscreen; the store is redirected with
`Settings::storeIn(<temp>)` in `initTestCase` and cleared by `init()`
(`tests/mainwindow.cpp:230-239`). A tab is named through the existing
`nameTab` helper (`:156-163`: `QTest::mouseDClick` on the pane's
`QTabBar`, scripted answer) — the route SPEC-WORK-001's run proved
offscreen.

**`tests/mainwindow.cpp` — 1 modified, +2 new (M2):**

1. `[MODIFIED]` `tabsAndDividerAreSavedOnClosing` (`:620-654`;
   AC-001, AC-004, AC-005): after `f.left()->addTab(f.b)` (as the test
   does today, `:624`), name the left pane's second tab "Sub"
   (`nameTab(f.left(), f.dialogs, 1, "Sub")`); after
   `f.window->close()`, assert `Settings::tabPaths(0)` (as today,
   `{f.a, f.b}`, `:630`) **and** `Settings::tabNames(0) == {"",
   "Sub"}`, `(1) == {""}`; the restart probe keeps its assertions
   (`tabPaths`, left `directory() == f.b`, `:651-653`) and gains: left
   tab texts "a" and "Sub" (AC-004: the unnamed tab shows the folder's
   name; AC-001's name is back) — the last-tab assertion is AC-005,
   already spelled at `:652`.
2. `[NEW]` `anOldSettingsFileRestoresUnnamedAndAMismatchZipsByIndex`
   (REQ-SESS-002, AC-002 + AC-003; one function, the store rewritten
   between the stages): after `init()` cleared the store —
   - missing-key stage (AC-002): write only
     `Settings::setTabPaths(0, {f.a, f.b})`, `setTabPaths(1, {f.b})`,
     no names key; a fresh `MainWindow` shows the left pane's two tabs
     with texts "a" and "b", the right pane's one with "b", every
     `tabStates().title` empty;
   - too-long stage (AC-003): `Settings::setTabNames(0, {"X", "Y",
     "Z"})` over the same paths; a fresh `MainWindow` shows "X" and
     "Y" with those titles stored, the third name dropped;
   - too-short stage (AC-003): `Settings::setTabNames(0, {"X"})`;
     a fresh `MainWindow` shows "X", the unnamed second tab back on
     its folder's name "b".
3. `[NEW]` `aTabNameRoundTripsThroughTheDiskFile` (REQ-SESS-003,
   AC-007): name the left pane's second tab `a, b = c` through
   `nameTab`; `f.window->close()`; `Settings::values().sync()`; then
   `QSettings onDisk(Settings::values().fileName(),
   QSettings::IniFormat)` — a fresh reader on the file, not the
   process's cached object — and
   `QCOMPARE(onDisk.value("panes/0/tabNames").toStringList(),
   QStringList({"", "a, b = c"}))`; finally a fresh `MainWindow`
   (the existing "next window" shape, `:648-650`) whose left pane's
   second tab text is exactly `a, b = c`. (`<QSettings>` is already
   visible through `Settings.h`.)

**`tests/panewidget.cpp` — +1 new (M1):**

4. `setTabTitleNamesAndUnnamesATab` (REQ-SESS-002, AC-006): the
   fixture pane with two tabs; `setTabTitle(1, "Cellar")` — the bar's
   second text is "Cellar" (the pane's `QTabBar` via `findChild`, as
   `nameTab` finds it) and `tabStates().at(1).title == "Cellar"`;
   `setTabTitle(1, "")` — the text falls back to the folder's name
   "b" and the stored title is empty; `setTabTitle(-1, "x")` and
   `setTabTitle(99, "x")` — nothing changes.

**Baselines and expected counts.** Measured on this worktree on
2026-12-05 at `127ae9a`, the build current (`cmake --build build` ->
"ninja: no work to do"): `test_mainwindow` `Totals: 45 passed, 0
failed` (43 test functions), `test_panewidget` `Totals: 44 passed, 0
failed` (42 test functions), full suite `17/17` in ~24 s. This SPEC
adds 2 and 1 functions, so after its run: **`test_mainwindow` 47
passed, `test_panewidget` 45 passed**, suite still **17 of 17** (no
new program, `CMakeLists.txt` untouched).

**Commands** (`build/CMakeCache.txt` carries
`CMAKE_PREFIX_PATH=/Users/chimin/Qt/6.10.3/macos`):

- Configure: `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$HOME/Qt/6.10.3/macos"`
- Build: `cmake --build build` (one target: `cmake --build build --target test_mainwindow`)
- One program: `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow` (CTest sets the platform; by hand it must be set)
- Suite: `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`

## §H Milestones (RED -> GREEN)

Rules for every milestone: write the tests first, build, record the
failure in `progress.md`, then the code. A compile error is accepted
as the first RED for a new API; an empty body is added second so a
failing assertion is recorded before the real body.

### M1 — `PaneWidget::setTabTitle` (AC-006)

1. §0 read: no other writer; the lines of §F re-read.
2. RED: `setTabTitleNamesAndUnnamesATab` in `tests/panewidget.cpp` ->
   `cmake --build build --target test_panewidget` exit 1, `no member
   named 'setTabTitle'`; then an empty body -> exit 1 on assertions.
3. GREEN: the setter per §E, and `renameTab`'s tail delegated.
4. Expected: `Totals: 45 passed, 0 failed`.

### M2 — `Settings` + `MainWindow` (AC-001, 002, 003, 004, 005, 007)

1. RED: the modified and two new tests of §G in
   `tests/mainwindow.cpp` -> exit 1, `no member named 'tabNames'` (and
   `tabNamesOf` unresolved); then empty `Settings` bodies -> exit 1 on
   assertions.
2. GREEN, in order: the `Settings` pair per §C (the tests compile
   against it), then `tabNamesOf`, the two `closeEvent` writes and the
   restore loop per §E.
3. Expected: `Totals: 47 passed, 0 failed`.

### M3 — Verification

The §I list, then a manual look on macOS: name a tab, quit, start —
the name is back and the pane still sits on its last tab; start once
on a settings file saved by the previous build — the tabs come back
unnamed, where they were.

## §I Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| Pane | `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget 2>&1 \| grep Totals` | `45 passed, 0 failed` |
| Window | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow 2>&1 \| grep Totals` | `47 passed, 0 failed` |
| Stability | the 5x loop over `test_mainwindow` (as `SPEC-WORK-001/plan.md` §I) | `exit: 0` five times |
| Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | `100% tests passed, 0 tests failed out of 17` |
| Scope | `git status --porcelain`, `git diff --stat` | exactly the §L files, no other |
| Frozen code | `shasum` of `src/ops/*`, `CMakeLists.txt`, `resources/` taken before M1, `shasum -c` after | `OK` |
| README | `git diff -- README.md` | empty during the run (sync phase updates it) |

## §J Hazards and their handling

- **H-1 The whole restart state is rewritten at quit.** `closeEvent`
  rewrites all four keys (two panes x paths+names) in one pass; no
  merge. That is today's shape one key wider. A crash still loses the
  session's tab changes (unchanged); a vetoed quit still writes
  nothing (`:1022-1028` runs first).
- **H-2 A name index that does not match its path.** A file with
  `tabNames` longer or shorter than `tabs` (hand-edited, or written by
  a tool that touches one key — `--render --path` writes paths only,
  `main.cpp:22-23`, though into its own store). Handling: the reader
  zips index for index — extra names ignored, missing names empty —
  and AC-003 pins both directions. No dialog, no warning: a
  settings file is the user's own to edit.
- **H-3 Two running instances share the settings file.** `QSettings`
  has no locking; the last whole-value write wins per key. Instance B
  quitting after instance A replaces A's tabs **and now its names**
  too — the exposure SPEC-WORK-001's plan already documented (its
  H-4), one key wider, not new in kind. Accepted and documented; not
  fixed here.
- **H-4 Characters the INI format escapes.** A comma or an equals sign
  in a name is escaped in the value and decoded on read; AC-007
  proves it **on disk** (`sync()` + fresh `QSettings`), which the
  review of SPEC-WORK-001 asked for there. A newline cannot occur:
  the naming dialog is a single-line `QLineEdit` (`askText`).
- **H-5 Signal chatter at start.** Each named tab adds one
  `stateChanged()` on the restore path (§D, option B's signals); every
  one reaches `refreshActions` (`MainWindow.cpp:175`, the connect in
  `addPane`) before the window is shown — the same order of work a start with N tabs
  already does through `addTab`. No visible effect; no test pins the
  start-time count (unlike the workspace apply, whose count AC-006 of
  WORK-001 pins — different requirement).
- **H-6 Line numbers shift.** `WT-work-spaces` is this SPEC's own
  worktree, but `main` moves under it and the branch will be merged;
  every §F number is re-read at the start of the run.

## §K Residual risks (not fixed here)

- The two-instance overwrite (H-3) stays possible; documented at the
  existing `@MX:NOTE` territory of `Settings`, not locked.
- The native-format store (macOS plist, Windows registry) is not
  exercised by the tests (`storeIn` forces INI); the escaping proof is
  format-level INI, as for every other key in the app.
- `README.md` and `.moai/project/structure.md` rows are updated in the
  sync phase (the SPEC-CLIP-001 / SPEC-WORK-001 convention).

## §L Files to modify

- `[MODIFY]` `src/app/Settings.h`, `src/app/Settings.cpp`
- `[MODIFY]` `src/panels/PaneWidget.h`, `src/panels/PaneWidget.cpp`
- `[MODIFY]` `src/app/MainWindow.cpp` (not `MainWindow.h`)
- `[MODIFY]` `tests/mainwindow.cpp` (1 modified + 2 new),
  `tests/panewidget.cpp` (+1)
- `[EXISTING]`, not touched by the run: `src/main.cpp`, `src/ops/*`,
  `src/panels/FileView.*`, `FileModel.*`, `FileProxyModel.*`,
  `PathBar.*`, `tests/helpers.h`, `CMakeLists.txt`, `resources/`,
  `README.md` (sync), `.moai/project/*` (sync)
- No `[NEW]` file.

## §M MX tag plan

Existing tags checked by grep at `127ae9a` — none becomes false:

- `Settings.cpp:164` `@MX:ANCHOR [SPEC-WORK-001]` (the
  `workspaces/items` SSOT) and `:189` `@MX:NOTE` (whole-array
  rewrite): this SPEC adds no workspace keys and rewrites no array;
  both stay true as written.
- `MainWindow.cpp:216`, `:221` (`SPEC-CLIP-001` NoRole /
  WidgetWithChildrenShortcut): untouched.
- `PaneWidget.cpp:86`, `:106`, `:200`, `:1198-1200` (`[AUTO]` warns
  and the tree-sync TODO), `:1328-1329` (`@MX:WARN`/`@MX:REASON` on
  the paste rules): untouched.
- `PaneWidget.cpp:738` `@MX:NOTE` (`setTabStates` one rebuild, one
  load): still true — this SPEC does not touch `setTabStates`.

New tags, two sites, both in code the run writes:

- `@MX:ANCHOR: [SPEC-SESS-001]` above the `tabNames` pair in
  `Settings.cpp`: the SSOT of the `panes/<n>/tabNames` layout — a
  `QStringList` beside `panes/<n>/tabs`, index for index; a missing
  key is the pre-SPEC file; the mismatch rule lives here. TABS-001
  grows the restart state on this layout the same way it grows
  `workspaces/items`.
- `@MX:NOTE: [SPEC-SESS-001]` above `PaneWidget::setTabTitle`: the
  non-asking setter — `renameTab` asks through the `Dialogs` seam,
  this one only sets, because the restart restore must stay silent;
  `renameTab` delegates its tail here so the store+display is one
  site.

No `@MX:WARN`: nothing here freezes the GUI, gates on a Qt version or
holds a stale index across a model reset; the contracts the tags
protect are pinned by AC-003 and AC-006.

## §N Git environment

`branch_creation.auto_enabled: false`: late-branch. The plan runs in
the worktree `WT-work-spaces` (branch of SPEC-WORK-001, at `127ae9a`),
which is where the restart-state gap was found; the run continues
here. The SPEC documents are committed on `main` per the take-on rule;
no branch is created at plan time.

## §O Exclusions ("What NOT to build")

- The rejected option: remembering the last opened workspace and
  applying it at start (owner's decision of 2026-12-05).
- The active tab index, the filter text, per-tab history, scroll
  position, the active pane in the restart state; any start-time
  question or dialog; any new naming UI.
- First-tab restore at start (that is the workspace apply's rule,
  WORK-001's AC-005/AC-006); any change to workspaces or to what they
  store; everything of TABS-001, PANELS-001, SETTINGS-001.
- A schema version key; a JSON file; reshaping `panes/<n>/tabs` into
  an array (§B); a select-tab-by-index API (§D).
- Anti-patterns: restoring through `setTabStates` loops; renaming tabs
  at start through the `Dialogs` seam; writing names anywhere but at
  quit; trimming or deriving names at read time (empty stays empty;
  the derivation is `tabTitle`'s, at display); building while another
  session writes the same files.
