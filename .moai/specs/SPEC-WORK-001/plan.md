# SPEC-WORK-001 — Implementation Plan

Tier S (the roadmap's own sizing, `.moai/plans/roadmap.md:179`: three
source pairs — `Settings`, `MainWindow`, `PaneWidget` — plus two test
files, README rows in the sync phase). By the inventory of §F: about
230 source lines and 280 test lines, six source files counted as the
three header+impl pairs the brief itself names, no new file. It stays
inside the brief; it does not grow to Tier M. Route A (main-direct,
late-branch: nothing created at plan time). Development mode: `tdd`
(`quality.yaml` `constitution.development_mode`), RED -> GREEN ->
REFACTOR, requirement by requirement.

Line numbers are those of the working tree as read on 2026-12-05 at
HEAD `f34a23a` (research.md read the same tree at `575939e`; only
`.moai/` documents moved in between, and every file count of research
§10 was re-verified unchanged). **They are to be re-read at the start
of the run** — see §0.

## §0 Precondition: one writer at a time

The checkout is shared and the tree is moving. As this plan was written
(2026-12-05, HEAD `f34a23a`):

- `SPEC-VIEW-001` is running in the worktree `WT-view-highlight`
  (roadmap "In progress" table).
- `SPEC-PATH-001`'s run is finished in `WT-path-copies`
  (`SPEC-PATH-001/progress.md` §E.3), but its code is **not on `main`
  yet**: `src/panels/PaneWidget.h` at `f34a23a` has no `copyPaths`
  (checked). Its changes touch exactly this SPEC's files.
- `SPEC-OPS-001` and `SPEC-CLASH-001` are being planned right now in
  this checkout (their SPEC folders exist untracked; both name
  `MainWindow` among their sites).

The run phase of this SPEC must not happen in a checkout where another
run is writing, and must not start while any session writes `src/` or
`tests/` in this one. Before M1: read the roadmap's "In progress"
table, `git status --porcelain` shows no `src/` or `tests/` entries,
and every line number of §F is re-read. When SPEC-PATH-001's branch has
landed (its mark: `copyPaths` in `PaneWidget.h`), re-read again and
re-measure the baselines of §G — its run left `test_mainwindow` at 42
and `test_panewidget` at 44 in its own tree, so the "after" figures of
this SPEC shift accordingly (§G states both cases).

## §A Context

See `spec.md` §A-§B and `research.md`. The feature is one accessor pair
in `Settings`, two functions in `PaneWidget`, one action and one
submenu with three handlers in `MainWindow`, two test files, and README
rows in the sync phase. Nothing under `src/ops`, `FileView`, `FileModel`
or `FileProxyModel` changes.

## §B Decision 1 (most likely to change): the shape in the Go menu

Recommended: a **Workspaces submenu inside the Go menu**, placed after
Favorites, cleared and refilled on `aboutToShow` — "Save tabs as
workspace…" first; when the list is empty a disabled "(nothing yet)";
otherwise a separator, one entry per saved workspace, and a "Remove
workspace" submenu listing the same entries. No new top-level menu, no
manager dialog.

Reasons:

- It is the favorites anatomy (`MainWindow.cpp:780-800`), which the two
  strongest existing tests already know how to drive
  (`tests/mainwindow.cpp:559-597`, `:748-771`).
- A submenu keeps the menu bar untouched: the Edit-menu test compares
  the menu bar's first three titles (`tests/mainwindow.cpp:1012`,
  `mid(0, 3)`), and a new top-level menu would move them. That is the
  whole reason the top-level "Workspaces" menu alternative was
  rejected.
- A manager dialog has no precedent in the app (research §5); the
  favorites live without rename and reorder, and so do workspaces.

Decided inside the shape (confirmed by the owner on 2026-12-05, before
the run): item text "Save tabs as workspace…"; the empty state is
"(nothing yet)", the favorites' own wording (`:786`); the submenu text
is "Remove workspace"; an entry's tooltip carries the two panes' first
folders, one per line (favorites put the one path in the tooltip,
`:795`; a workspace has two); the save entry lives only in the
submenu — no duplicate in the File menu.

## §C Decision 2: the storage shape

Recommended: `workspaces/items`, a `QSettings` array with **one entry
per workspace**:

```
workspaces/items/<i>/name          = "Project"
workspaces/items/<i>/left/count    = 2
workspaces/items/<i>/left/1/path   = /Users/me/a
workspaces/items/<i>/left/1/title  =
workspaces/items/<i>/left/2/path   = /Users/me/a/sub
workspaces/items/<i>/left/2/title  = Sub
workspaces/items/<i>/right/count   = 1
workspaces/items/<i>/right/1/path  = /Users/me/b
workspaces/items/<i>/right/1/title =
```

The inner lists are counted scalar keys (`left/<j>/path`), not a nested
`beginReadArray` — `QSettings` arrays do not nest, but arbitrary
sub-keys inside an array entry are ordinary documented behaviour. The
inner count key is named `count`, not `size`, so it cannot collide with
`QSettings`' own array-size key in the INI.

C++ side, copied line-for-line from the favorites pair
(`Settings.cpp:101-129`):

```cpp
struct WorkspaceTab {
    QString path;
    QString title;  // empty: the folder's name
};

struct Workspace {
    QString name;
    QVector<WorkspaceTab> left;
    QVector<WorkspaceTab> right;
};

static QVector<Workspace> workspaces();
static void setWorkspaces(const QVector<Workspace> &workspaces);
```

Read: `beginReadArray("items")`, per entry `value("name")` and the two
counted lists (a small file-local helper in `Settings.cpp`). Write:
`remove("items")`, `beginWriteArray`, per entry the same keys — the
whole list rewritten every time, exactly `setBookmarks`'s contract
(`:120`). Stored in list order; an overwrite replaces in place; no
schema version (none exists anywhere; a missing key reads as the
default — that is the migration story, research §2).

Alternative named: the flat per-tab shape `{name, path, title, pane}`
(one array entry per tab, the form the interview sketched). Rejected:
`workspaces()` would then have to group entries by name on every read
and keep that grouping stable across an overwrite-in-place — bookkeeping
the per-workspace entry avoids. Both shapes round-trip and grow for
TABS-001 the same way (missing sub-keys read as defaults).

Confirmed by the owner on 2026-12-05, before the run.

## §D Decision 3: the two `PaneWidget` functions

`Tab` is private (`PaneWidget.h:167-172`), so the reader cannot return
the pane's own struct; a new public one carries exactly what a
workspace stores. Proposed signatures, declared beside `tabPaths()`
(`PaneWidget.h:52`) and the tab API (`:104-106`):

```cpp
struct TabState {
    QString path;   // the folder the tab shows
    QString title;  // the name the user gave the tab; empty: the folder's name
};

// The folder and the name of every tab, left to right.
QVector<TabState> tabStates() const;

// Replaces the whole tab set in one step: the bar is rebuilt, the new
// first tab is shown, and the folder is loaded once in all.
void setTabStates(const QVector<TabState> &tabs);
```

`QVector<Struct>` is the container norm (research §8).

- `tabStates()` walks `m_tabList` as `tabPaths()` does
  (`PaneWidget.cpp:422-429`), returning `path` and `title` per entry.
  `title` as stored — empty stays empty, so the apply re-derives it
  (research §9's "fixed names vs derived names"; a tab saved unnamed
  keeps following its folder).
- `setTabStates()`: an empty list is refused silently and the pane
  keeps its tabs (the last-tab rule's form, `closeTab` `:707-708`);
  otherwise every path is `QDir::cleanPath`-ed (`addTab` `:657`), each
  `Tab` is built with `history = {path}`, `position = 0`, the
  `m_tabList` is replaced, and the bar is rebuilt behind a
  `QSignalBlocker` (`addTab` `:671`): `removeTab` from the back, then
  one bar tab per state with tooltip and `closeButton()` (`:685-703`).
  Then `setCurrentIndex(0)` — **the first stored tab is current after
  an apply**, deliberately not `addTab`'s ends-on-the-last (`:675`) —
  then `m_lastCursorRow = -1`, `m_reloading = false`, `m_selectNext`
  cleared (the blocked bar rebuild skips the `currentChanged` lambda
  that would clear it, `:343`; a stale row to scroll to must not
  survive, `:897-908`), one `loadTab()`, one explicit
  `emit stateChanged()` (`:677-680`). `loadTab()` itself reaches
  `updateStatus()` (`:808`), which emits `stateChanged()` again
  (`:1454`); that is one navigation's own anatomy, and AC-006 pins the
  count it observes.

Decided by the owner on 2026-12-05, before the run: the first stored
tab. The alternative — the last tab, where a restart lands today
(`tests/mainwindow.cpp:626-632`, `tabsAndDividerAreSavedOnClosing`) —
was not taken; it keeps that one consistency but has no user meaning for
a named set, and the session restore itself is out of scope
(`spec.md` §F). AC-005 and AC-006 pin the first tab.

Why not composed from the existing API: each `addTab` reloads and emits
(`:679-680`) and makes its tab current, and the last tab cannot be
closed (`:707-708`) — a 2+2-tab apply composed of `addTab`/`closeTab`
would reload four folders, emit eight times or more, and end on the
wrong tabs. The one-step shape is research §4's.

## §E Decision 4: what is asked, and what applying leaves alone

- The name is asked through `m_dialogs->askText` (the `renameTab`
  pattern, `PaneWidget.cpp:731-733`; `MainWindow` holds
  `Dialogs *m_dialogs`, `MainWindow.h:121`), with no suggested text: a
  workspace spans two panes, and neither folder's name is "the" name
  (`addFavorite`'s folder-name default, `MainWindow.cpp:337`, does not
  transfer).
- Empty, all-whitespace or cancelled answer = cancel: nothing stored,
  nothing further asked (the refusal REQ-WORK-001 names; silent, as the
  app's impossible-state early returns are, research §8).
- The overwrite question goes through `m_dialogs->ask` (Yes / No /
  Cancel, `Dialogs.h:27`); Yes replaces the entry **at its place in the
  list** — the order is the user's save order and is not reshuffled by
  a re-save; No and Cancel write nothing.
- Applying asks nothing — the hotlist precedent, asserted in
  `tests/mainwindow.cpp:748-771`.
- The filter text of each pane is left as it is on apply (the
  interview's default; `loadTab` never touches `m_filter` today,
  research §1). AC-005 pins it, so a later change is a seen change.
- Nothing is written at quit by this SPEC: the tabs keep their
  save-at-quit (`MainWindow.cpp:907-908`); workspaces are written when
  saved or removed, so they survive both a vetoed quit and a crash.

## §F File-by-file plan (file:line before the edit, as read at `f34a23a`)

| File | Today | After |
|---|---|---|
| `src/app/Settings.h` (61 lines) [MODIFY] | `Bookmark` `:16-19`; accessor pair `:54-55` | `[NEW]` `WorkspaceTab` and `Workspace` structs beside `Bookmark`; `[NEW]` `workspaces()` / `setWorkspaces()` declarations after `:55` |
| `src/app/Settings.cpp` (143 lines) [MODIFY] | `bookmarks` `:101-114`; `setBookmarks` `:116-129` | `[NEW]` after `:129`: a file-local tab-list reader helper, then `workspaces()` and `setWorkspaces()` in the bookmarks pair's shape |
| `src/panels/PaneWidget.h` (251 lines) [MODIFY] | `tabPaths` `:52`; `addTab`/`closeTab` `:105-106`; `Tab` `:167-172` | `[NEW]` public `TabState` struct and `tabStates()` / `setTabStates()` declarations beside `:52` |
| `src/panels/PaneWidget.cpp` (1455 lines) [MODIFY] | `tabPaths` `:422-429`; `addTab` `:653-681`; `closeButton` `:685-703`; `closeTab` ends `:724` | `[NEW]` `tabStates()` after `:429`; `[NEW]` `setTabStates()` after `closeTab`, using `closeButton()` |
| `src/app/MainWindow.h` (142 lines) [MODIFY] | `Actions` `:25-70` (`addFavorite` `:58`); accessors `:87-88`; methods `:113-115`; menus `:126-127` | `[NEW]` `QAction *saveWorkspace` beside `addFavorite`; `workspacesMenu()` beside `favoritesMenu()` `:88`; `fillWorkspaces` / `saveWorkspace` / `applyWorkspace` / `removeWorkspace` declarations after `:115`; `QMenu *m_workspaces` beside `m_favorites` `:127` |
| `src/app/MainWindow.cpp` (911 lines) [MODIFY] | hotlist/addFavorite `:330-350`; Go menu `:497-509`; `fillFavorites` `:780-800`; `removeFavorite` `:802-811` | `[NEW]` `make(&a.saveWorkspace, "folder-plus", tr("Save tabs as workspace…"), {}, handler)` after `:350`; `[NEW]` in `createMenus()` after `:508`: `m_workspaces = go->addMenu(tr("&Workspaces"))`, `Icons::setIcon(m_workspaces->menuAction(), "folder-input")`, the `aboutToShow` connect to `fillWorkspaces`; `[NEW]` `fillWorkspaces()`, `saveWorkspace()`, `applyWorkspace()`, `removeWorkspace()` after `:811` |
| `tests/panewidget.cpp` (1307 lines) [MODIFY] | fixture `:72-98`; local `ScriptedDialogs` `:40-68` (`textAnswer`) | `[NEW]` 2 test functions (§G) |
| `tests/mainwindow.cpp` (1217 lines) [MODIFY] | fixture `:92-153`; `initTestCase` `:208-212`; favorites test `:559-597`; hotlist test `:748-771` | `[NEW]` 7 test functions (§G); no existing assertion changes |
| `README.md` (278 lines) [MODIFY, sync phase] | `:65`, `:116`, `:120` | the tabs sentence extended; a Workspaces bullet beside the favorites bullet; workspaces in the "remembered between starts" sentence. No keyboard-table row (no shortcut); `:256` unchanged (no new program) |
| `.moai/project/structure.md` [MODIFY, sync phase] | persistence table `:170-183` | a `workspaces/items` row; the MainWindow and Settings rows (`:107`, `:109`) unchanged in role |

No `[NEW]` file and no `[EXISTING]`-only rewrite: every change goes
into the files above. `refreshActions()` (`MainWindow.cpp:730-756`) is
not touched — saving is always possible. `closeEvent` (`:898-911`) is
not touched — workspaces are written when saved or removed.

## §G Test plan per requirement

Both programs run offscreen. `tests/mainwindow.cpp` uses the shared
`ScriptedDialogs` (`tests/helpers.h:90-125`: fields `text`, `answer`,
`questions`, `told`, `textsAsked`); `tests/panewidget.cpp` uses its own
local copy (`:40-68`, field `textAnswer`). A tab is named in a test by
a synthesized double-click on the pane's `QTabBar`
(`findChild<QTabBar *>()`, `QTest::mouseDoubleClick` at
`tabRect(i).center()`) with the scripted answer — see hazard H-5.

**`tests/panewidget.cpp` — +2 functions (M1):**

1. `tabStatesReadPathsAndTitles` (REQ-WORK-001, AC-003): fixture pane
   on `<tmp>/home/a`; `addTab(home/a/b)`; double-click the second tab,
   scripted answer "Cellar"; assert `tabStates()` is
   `[{home/a, ""}, {home/a/b, "Cellar"}]` in bar order.
2. `setTabStatesReplacesTheWholeTabSet` (REQ-WORK-003, AC-006): from
   two tabs, set three states (one at `home/other`, one at a vanished
   path under the temp dir, one titled) — exactly three tabs in order,
   `currentIndex() == 0`, `directory()` is the first path, the titled
   tab shows its text; then one state onto the two-tab pane — exactly
   one tab; then an empty list — the pane keeps its tabs. A
   `QSignalSpy` on `stateChanged` records the count of one apply; the
   count observed at M1 (the anatomy's own: the explicit emit plus the
   one inside `updateStatus`) is pinned in the test, so a per-tab
   regression shows as a multiple (H-1).

**`tests/mainwindow.cpp` — +7 functions (M2):**

1. `savingAWorkspaceStoresBothPanesTabsUnderItsName` (REQ-WORK-001,
   AC-001): name the left pane's second tab by double-click; trigger
   `actions().saveWorkspace` with `dialogs.text = "Project"`; assert
   the full `Settings::workspaces()` content and that the store already
   holds it while the window is open.
2. `savingAsksToOverwriteAnExistingNameAndRefusesAnEmptyOne`
   (REQ-WORK-001, AC-002): save "Project", save "Other"; re-save
   "Project" with `dialogs.answer = Answer::Yes` — replaced in place,
   still first; with `Answer::No` — unchanged; names `""`, `"   "` and
   `nullopt` — `textsAsked` counts up, list unchanged.
3. `theWorkspacesMenuOffersSaveTheEntriesAndARemoveSubmenu`
   (REQ-WORK-002 + the missing-key half of REQ-WORK-005, AC-004):
   fresh store (`init()` clears it — the older-version case),
   `QMetaObject::invokeMethod(menu, "aboutToShow")` as the favorites
   test does (`:572`): actions are Save… + disabled "(nothing yet)", no
   submenu; save two workspaces; refill: Save…, separator, two entries
   with both first folders in each tooltip, "Remove workspace"
   submenu with the same names; the Go menu holds the submenu after
   Favorites.
4. `applyingAWorkspaceReplacesBothPanesInOneStep` (REQ-WORK-003,
   AC-005): as the AC spells — both panes rearranged and re-tabbed
   after the save, filter set, entry triggered, both `tabStates()`
   equal to the stored lists, each pane on its first tab, filter kept,
   `questions` and `told` empty.
5. `aWorkspaceWhoseFoldersVanishedStillOpensLikeARestart`
   (REQ-WORK-004, AC-007): save over fixture folders, remove one with
   `QDir("").rmdir` (a dedicated empty folder, nothing listed inside),
   apply; tab present with the stored path, settle, status label
   contains "Nothing here", dialogs quiet.
6. `removingAWorkspaceRewritesTheListAndEmptiesTheMenu` (REQ-WORK-005,
   AC-008): three saved; trigger the middle entry of the Remove
   workspace submenu; list is first/third in order; remove the last
   remaining; refill shows the empty shape.
7. `aWorkspaceRoundTripsFoldersWhoseNamesTheSettingsEscapes`
   (REQ-WORK-005, AC-009): `makeFolder("<tmp>/a, b")`,
   `makeFolder("<tmp>/x=y")`, one per pane; save "Odd"; move both
   panes elsewhere (`addTab`); apply; both panes' `tabStates()` carry
   the original paths.

**Baselines and expected counts.** Measured at HEAD `575939e`
(research §6): `test_mainwindow` `Totals: 38 passed` (36 functions),
`test_panewidget` `Totals: 41 passed` (39 functions), full suite 17/17.
This SPEC adds 7 and 2 functions, so after its run: **45 and 43**,
suite still **17 of 17** (no new program, `CMakeLists.txt` untouched).
If SPEC-PATH-001's branch lands first (+4 and +3; its plan expects 42
and 44), the expected totals are **49 and 46**. Either way the run
measures its own before-counts first and states the delta it achieved.

**Commands** (research §6; `build/CMakeCache.txt` confirms
`CMAKE_PREFIX_PATH=/Users/chimin/Qt/6.10.3/macos`):

- Configure: `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$HOME/Qt/6.10.3/macos"`
- Build: `cmake --build build` (one target: `cmake --build build --target test_panewidget`)
- One program: `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow` (CTest sets the platform; by hand it must be set)
- Suite: `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`

## §H Milestones (RED -> GREEN)

Rules for every milestone: write the tests first, build, record the
failure in `progress.md`, then the code. A compile error is accepted as
the first RED for a new API; for the core behaviours (AC-001, AC-005)
empty declarations are added second so a failing assertion is recorded
before the bodies are written.

### M1 — `PaneWidget` (REQ-WORK-001 reader, REQ-WORK-003 replacer; AC-003, AC-006)

1. §0 read: no other writer; the lines of §F re-read.
2. RED: the two tests of §G in `tests/panewidget.cpp`.
   `cmake --build build --target test_panewidget` -> exit 1,
   `no member named 'tabStates'`.
3. RED 2: empty bodies (`tabStates() const { return {}; }`,
   `setTabStates(...) {}`) -> exit 1, the assertions fail.
4. GREEN: `PaneWidget` per §D, including the `TabState` struct.
5. Expected: `Totals: 43 passed, 0 failed` (46 if PATH-001 has landed).

### M2 — `Settings` + `MainWindow` (AC-001, 002, 004, 005, 007, 008, 009)

1. RED: the seven tests of §G in `tests/mainwindow.cpp` -> exit 1,
   `no member named 'saveWorkspace'` (and `workspaces` in `Settings`).
2. GREEN, in order: the `Settings` pair per §C (the tests compile
   against it), then the action, the submenu and the four handlers per
   §F.
3. Expected: `Totals: 45 passed, 0 failed` (49 if PATH-001 has landed).

### M3 — Verification

The §I list, then a manual look on macOS: the Go menu shows Workspaces
after Favorites; a save, an apply and a remove by hand; a workspace
over a folder renamed after saving shows its tab as "Nothing here".

## §I Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| Pane | `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget 2>&1 \| grep Totals` | `43 passed, 0 failed` (46 after PATH-001 lands) |
| Window | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow 2>&1 \| grep Totals` | `45 passed, 0 failed` (49 after PATH-001 lands) |
| Stability | the 5x loop over `test_mainwindow` (as `SPEC-PATH-001/plan.md` §F M3-3) | `exit: 0` five times |
| Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | `100% tests passed, 0 tests failed out of 17` |
| Scope | `git status --porcelain`, `git diff --stat` | exactly the §L files, no other |
| Frozen code | `shasum` of `src/ops/*`, `tests/clipboard.cpp`, `CMakeLists.txt`, `resources/` taken before M1, `shasum -c` after | `OK` |
| README | `git diff -- README.md` | empty during the run (sync phase updates it) |

## §J Hazards and their handling

- **H-1 Per-tab reload and emission during a replace.** Each `addTab`
  loads once and emits (`PaneWidget.cpp:679-680`), and `stateChanged`
  reaches `refreshActions` (`MainWindow.cpp:153`); a composed apply of
  2+2 tabs would reload four folders and emit eight times or more.
  Handling: `setTabStates` is one rebuild, one `loadTab()`, one
  explicit `stateChanged()` (§D); the `QSignalSpy` count pinned at M1
  (§G) turns a regression into a failing assertion.
- **H-2 The last tab cannot be closed** (`:707-708`): a replace
  composed from `closeTab` would refuse to go down to one tab.
  Handling: `setTabStates` rebuilds `m_tabList` and the bar; AC-006
  applies a one-state list onto a two-tab pane.
- **H-3 The `QSettings` array is rewritten as a whole.** No merge,
  `remove("items")` then write — `setBookmarks`'s contract
  (`Settings.cpp:120`). Handling: accepted; stated in the MX note.
- **H-4 Two running instances share the settings file.** `QSettings`
  has no locking; each process caches and syncs lazily, last writer
  wins per key (research §9). Tabs are exposed once at quit; a
  workspace list written immediately is more exposed: instance B, which
  read the list before instance A saved, drops A's workspace when B
  saves one later. Handling: accepted and documented (no locking
  exists to reuse); not fixed here.
- **H-5 Naming a tab in a test needs a synthesized double-click.**
  `renameTab` is private (`PaneWidget.h:207`), reached only by
  `tabBarDoubleClicked` (connected at `PaneWidget.cpp:350`), and no
  existing test drives it. `QTest::mouseDoubleClick` on the `QTabBar`
  is untried in this suite. Handling: tried first at M1's RED; if the
  double-click does not reach the slot offscreen, the fallback drives
  titles only through `setTabStates` -> `tabStates` (the storage
  round-trip) and the save-side capture is verified in M3's manual
  look; the audit record says which route was taken.
- **H-6 Which tab is current after an apply.** `addTab` ends on the
  last (`:675`); this SPEC pins the first (§D, the owner's decision of
  2026-12-05). The restart test keeps asserting the
  *restart* behaviour — unchanged, because the session restore still
  loops `addTab` (`MainWindow.cpp:126-131`).
- **H-7 The `aboutToShow` refill cost.** `fillWorkspaces` re-reads the
  store on every open, as `fillFavorites` does (`:780-800`). The list
  is small; no cache. Accepted.
- **H-8 Exotic folder names.** The INI format escapes commas and equals
  signs in values (research §9); the bookmarks never hit this (two
  scalars per entry). AC-009 proves the round-trip for both characters.
  The Windows registry format was not exercised (research §Not
  verified).
- **H-9 Line numbers shift.** They will have moved by the run: two
  SPECs in flight touch these files (§0). Re-read before every edit.
- **H-10 The same files as SPEC-PATH-001.** `PaneWidget.{h,cpp}`,
  `MainWindow.{h,cpp}` and both test programs are exactly its set; its
  branch is not on `main` yet. The owner decided on 2026-12-05 that
  this SPEC's run branches from `main`, not from PATH-001's branch, so
  the two are written apart and whichever lands second has to be
  merged with care: the two features do not overlap textually beyond
  proximity (copy paths vs workspaces), and the baselines of §G are
  those of `main` (38 and 41 before, 45 and 43 after).

## §K Residual risks (not fixed here)

- The two-instance overwrite (H-4) stays possible; it is documented,
  not locked.
- Applying while a copy runs is functionally safe (research §4: jobs
  carry fixed paths; the refresh on `finished` reloads whatever the
  pane shows then) and stays undisabled — the app never disables
  navigation during jobs today.
- `README.md` and `.moai/project/structure.md` rows are updated in the
  sync phase (the `SPEC-CLIP-001` convention, research §7).

## §L Files to modify

- `[MODIFY]` `src/app/Settings.h`, `src/app/Settings.cpp`
- `[MODIFY]` `src/panels/PaneWidget.h`, `src/panels/PaneWidget.cpp`
- `[MODIFY]` `src/app/MainWindow.h`, `src/app/MainWindow.cpp`
- `[MODIFY]` `tests/panewidget.cpp` (+2), `tests/mainwindow.cpp` (+7)
- `[EXISTING]`, not touched by the run: `src/ops/*`,
  `src/panels/FileView.*`, `FileModel.*`, `FileProxyModel.*`,
  `PathBar.*`, `tests/helpers.h`, `CMakeLists.txt`, `resources/`,
  `README.md` (sync), `.moai/project/*` (sync)
- No `[NEW]` file.

## §M MX tag plan

Minimal: three sites, all in code the run writes.

- `@MX:NOTE: [SPEC-WORK-001]` above `Settings::setWorkspaces`: the
  whole array is rewritten on every save (the bookmarks contract); two
  app instances share the store and the last whole-list write wins, so
  a workspace saved in the other instance can be lost by a save here.
- `@MX:NOTE: [SPEC-WORK-001]` above `PaneWidget::setTabStates`: one
  rebuild, one `loadTab()`, one explicit `stateChanged()` on purpose —
  composing
  the replace from `addTab` would reload and emit per tab and leave the
  pane on its last tab; the bar's signals are blocked during the
  rebuild, as `addTab`'s are.
- `@MX:ANCHOR: [SPEC-WORK-001]` at the `workspaces/items` key layout in
  `Settings::workspaces()`: the SSOT of the storage shape; TABS-001
  grows the same entries (per-tab history and friends) and must read
  this shape first — missing sub-keys read as defaults, so old entries
  stay valid.

No `@MX:WARN`: nothing here freezes the GUI, gates on a Qt version or
holds a stale index across a model reset (the three `@MX:WARN` patterns
research §8 lists); the contracts the notes protect are pinned by tests
(AC-005, AC-006).

## §N Git environment

`git-strategy.yaml` has `branch_creation.auto_enabled: false`:
late-branch, nothing is created at plan time. The plan runs in the main
checkout; the run chooses worktree or main per the worktree rule and
the one-writer precondition of §0 holds wherever it runs.

## §O Exclusions ("What NOT to build")

- Rename and reorder of workspaces; a manager dialog; a shortcut for
  saving or applying; a tool bar or key-row button.
- Storing a workspace's active tab, active pane, divider position or
  filter text; per-tab history; workspaces for one pane only.
- Changing the session restore so tab names survive a restart (known
  gap, candidate for TABS-001); everything of TABS-001, PANELS-001 and
  SETTINGS-001.
- Anti-patterns: composing `setTabStates` from `addTab`/`closeTab`
  loops; a question before applying; clearing the filter on apply;
  saving workspaces at quit; caching the menu between `aboutToShow`;
  a JSON file beside `QSettings`; a new top-level menu; building while
  another session writes the same files.
