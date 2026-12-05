# SPEC-WORK-001 — Run-phase quality review (sync-auditor, iteration 1)

- SPEC: SPEC-WORK-001 "Workspaces" (0.2.0, Tier S, tdd)
- Reviewed: commit `29e0572` on branch `WT-work-spaces` (worktree
  `rust-commander-spec-work-001`), 8 files, 704 insertions, 0 deletions
- Reviewed against: `spec.md` (REQ-WORK-001..005, AC-001..009), `plan.md`
  (§B-§E decisions, §J hazards, §M MX plan), `spec-compact.md`,
  `progress.md` run record
- Date: 2026-12-05

## Evaluation Report

SPEC: SPEC-WORK-001 (run phase)
Overall Verdict: PASS

### Dimension Scores

| Dimension | Score | Verdict | Evidence |
|-----------|-------|---------|----------|
| Functionality (40%) | 95/100 | PASS | Mechanical: `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow` → `Totals: 45 passed, 0 failed, 0 skipped, 0 blacklisted, 2426ms` (re-run twice, stable: 2602ms, 2655ms); `./build/bin/test_panewidget` → `Totals: 43 passed, 0 failed, 0 skipped, 0 blacklisted, 4498ms`; `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` → `100% tests passed, 0 tests failed out of 17`. Totals match plan §G (45/43/17-of-17). Per-AC read-through below: all nine assert their criterion, two with noted strength gaps (F3, F4, F5). |
| Security (25%) | 98/100 | PASS | Mechanical probe: `grep -nE "system\(\|popen\|exec[lv]\|QProcess\|eval\|sprintf\|strcpy\|atoi\("` over `Settings.cpp`, `MainWindow.cpp`, `PaneWidget.cpp` → only the pre-existing `QProcess::startDetached` at `MainWindow.cpp:706` (introduced by `83846be`, untouched by `29e0572`). No new external input, no shell/SQL/exec surface, no secrets. See Security notes below. |
| Craft (20%) | 85/100 | PASS | Mechanical: `cmake --build build` over the five touched translation units → the only warning is `tests/mainwindow.cpp:514:48: warning: multi-character character constant [-Wmultichar]`, which exists verbatim in the parent commit at line 493 (`git show 29e0572^:tests/mainwindow.cpp | grep -n "tooltips.join"` → `493:`) and is not touched or moved by the diff (`git show 29e0572 -- tests/mainwindow.cpp | grep -c "tooltips.join"` → `0`). No dead code, no debug output, no commented-out code in the diff; `tr()` complete; the three §M MX tags present and true. Coverage tooling is not configured for this CMake/Ninja/Release tree — reported as a Gap, not a PASS; qualitatively every new function is driven by at least one test (workspaces/setWorkspaces/readWorkspaceTabs/writeWorkspaceTabs via AC-001/002/008/009, tabStates/setTabStates via AC-003/005/006/007, fillWorkspaces/saveWorkspace/applyWorkspace/removeWorkspace via AC-004/005/007/008/009). |
| Consistency (15%) | 95/100 | PASS | Mechanical: `git diff --stat main...WT-work-spaces` → exactly the eight §L files (`Settings.{h,cpp}`, `MainWindow.{h,cpp}`, `PaneWidget.{h,cpp}`, `tests/mainwindow.cpp`, `tests/panewidget.cpp`), `704 insertions(+)`; `git log --oneline main..WT-work-spaces` → only `29e0572`; `git diff --name-only main...WT-work-spaces | grep -c "\.moai/"` → `0` (no SPEC documents committed on the branch — correct per the SPEC-on-main rule). `refreshActions` and `closeEvent` untouched (`git show 29e0572 | grep -E "refreshActions\|closeEvent"` → no matches). All plan decisions verified in code (details below). |

Weighted: 0.40·95 + 0.25·98 + 0.20·85 + 0.15·95 = **93.75 ≈ 94/100**.
Must-pass firewall: Functionality and Security both PASS — no forcing.

### Per-AC read-through (Functionality)

Each test was read against its criterion, not just run.

- **AC-001** `savingAWorkspaceStoresBothPanesTabsUnderItsName`
  (`tests/mainwindow.cpp:1259`): really asserts the criterion — the full
  store content (name, both panes, paths and titles, bar order) is
  compared against `f.a`/`f.a + "/sub"`/`f.b`, and the name "Sub" only
  exists if the double-click rename actually reached `renameTab` and the
  save actually captured it. The "already holds it while open" claim is
  read-back through QSettings (in-memory) — see F5; it still
  discriminates save-now from save-at-quit (an at-quit write would leave
  the read-back empty).
- **AC-002** `savingAsksToOverwriteAnExistingNameAndRefusesAnEmptyOne`
  (`tests/mainwindow.cpp:1291`): real. `questions.size()==1` after the
  Yes-save proves the overwrite question was asked exactly once and only
  at the match; the replaced entry is asserted in place (index 0, before
  "Other") with the *changed* tab set; the No-branch adds a tab first, so
  a wrongly-stored No would change `left.size()` and fail; the three
  refused names each bump `textsAsked` and the final field-by-field
  compare against a snapshot pins "list unchanged".
- **AC-003** `tabStatesReadPathsAndTitles` (`tests/panewidget.cpp:1329`):
  real — asserts both entries (path and title, empty title stays empty)
  in bar order; the title only exists if the scripted double-click
  rename was consumed.
- **AC-004** `theWorkspacesMenuOffersSaveTheEntriesAndARemoveSubmenu`
  (`tests/mainwindow.cpp:1347`): real — empty shape (2 actions, disabled
  "(nothing yet)", no submenu on any action), then the full shape
  (save + separator + two entries + Remove submenu of 2 in order,
  tooltips carrying both first folders, "Remove workspace" title), and
  the submenu's position asserted as Favorites+1 inside the Go menu.
  Both entry tooltips are necessarily identical here (both workspaces
  saved over the same panes), so a swap between entries would not be
  caught — marginal, not filed.
- **AC-005** `applyingAWorkspaceReplacesBothPanesInOneStep`
  (`tests/mainwindow.cpp:1414`): real — panes are genuinely rearranged
  and re-tabbed after the save (left moved to `b` + filter "txt", right
  grown to three tabs), then the stored lists, first-tab-current (bar
  index *and* `directory()`), the surviving filter, and quiet dialogs
  are asserted. Replacement is proven by the size-2/size-1 results
  against panes holding different sets.
- **AC-006** `setTabStatesReplacesTheWholeTabSet`
  (`tests/panewidget.cpp:1359`): real — three states in order (vanished
  path included as a tab), first current, titled tab's text, the
  `QSignalSpy` count of one apply pinned at 3 (all three emissions are
  synchronous inside `setTabStates`: `selectionModel()->clear()` →
  `updateStatus` → emit, `loadTab`'s own `updateStatus` → emit, the
  explicit emit — deterministic, asserted before any event-loop spin);
  down to one state; empty refused. The empty-list call lands on a
  one-tab pane, not the AC's "two tabs" — see F4.
- **AC-007** `aWorkspaceWhoseFoldersVanishedStillOpensLikeARestart`
  (`tests/mainwindow.cpp:1479`): real — a dedicated folder is removed
  after saving, the applied tab keeps the stored path, `QTRY_VERIFY`
  (bounded poll, not a sleep) on the status label containing "Nothing
  here", dialogs quiet.
- **AC-008** `removingAWorkspaceRewritesTheListAndEmptiesTheMenu`
  (`tests/mainwindow.cpp:1513`): real — middle of three removed,
  order of the rest asserted, then the last two removed one by one, and
  the empty shape re-asserted after a fresh `aboutToShow`. The blind
  index-1 trigger is safe: any wrong order would remove a different
  entry and fail the name assertions.
- **AC-009**
  `aWorkspaceRoundTripsFoldersWhoseNamesTheSettingsEscapes`
  (`tests/mainwindow.cpp:1546`): asserts the app-level round-trip of
  `a, b` and `x=y` through real save/apply with panes moved in between —
  but through the in-process QSettings cache only; the INI escaping the
  AC names is never forced — see F3.

No tautologies found: every scripted answer is consumed by an assertion
that would fail without it; no assertion checks a value nothing changed;
no timing sleeps — waits are `qWaitFor`/`QTRY_VERIFY` bounded polls.
Temp-dir hygiene is clean: each test builds its own `Fixture`
(own `QTemporaryDir`), `init()` clears the settings store per test.

### Correctness beyond the tests

**`PaneWidget::setTabStates`** (`src/panels/PaneWidget.cpp:741-776`):

- Replaced-tab state: `m_tabList` is wholly replaced; each new `Tab`
  resets `history = {path}`, `position = 0`; `m_selectNext`,
  `m_lastCursorRow`, `m_reloading` are reset exactly as `addTab`
  (`:683-692`) and `closeTab` (`:726-734`) do. `loadTab` (`:838-861`)
  re-points the path bar, the file watcher, and clears the view
  selection when the folder changed.
- The one piece of old state that survives: the per-folder selection
  cache `m_remembered` (`PaneWidget.h:255`) is not touched, and the
  suppressed `currentChanged` lambda would have called
  `rememberSelection()` (`:342`) anyway (kept marks) — so a folder that
  had marked rows before the apply re-marks them when its listing
  arrives (`restoreSelection`, `:209`/`:963`). F2.
- `QSignalBlocker` on `m_tabs` covers the whole rebuild:
  `currentChanged` (`:338`, the load-and-reset trigger) is suppressed
  and its effects replicated manually (correctly — except the
  `rememberSelection` call, F2); `tabMoved`/`tabCloseRequested`/
  `tabBarDoubleClicked` are irrelevant during a programmatic rebuild.
  Blocked emissions are dropped, not queued, so no deferred storm.
- Close buttons: `closeButton()` (`:697-715`) is per-tab, parented to
  the tab bar; QTabBar deletes tab buttons when `removeTab` removes
  their tab, and the button's own destruction disconnects its lambda
  (sender-side). The lambda finds its tab by scanning at click time, so
  no index capture goes stale. No dangling, no double parent.
- Containers: `m_tabList` is `QList<Tab>` (`PaneWidget.h:249`); the new
  local is `QList<Tab>` — consistent. The public API returns
  `QVector<TabState>`, matching the `QVector<Struct>` norm of the
  Settings API (Qt 6 alias, no friction).
- A corrupt store can hand `setTabStates` an empty path (see F6);
  `addTab` maps empty to home (`:670-672`), `setTabStates` does not.
  Only reachable by hand-editing the INI.

**`Settings::workspaces()` / `setWorkspaces()`**
(`src/app/Settings.cpp:167-214`):

- Faithful copy of the bookmarks pair (`:138-165`): `beginReadArray` /
  `remove("items")` + `beginWriteArray` whole-list rewrite, group/array
  scoping balanced, the inner `count` key cannot collide with
  QSettings' own array `size` key.
- Missing `workspaces` key → `beginReadArray` returns 0 → empty list
  (REQ-WORK-005's migration story). A count key larger than the entries
  written yields default-constructed trailing tabs (F6). A `reserve` on
  the file-derived count is new relative to the bookmarks pair (F7).
- Nothing beyond `name`/`path`/`title` is written — confirmed by
  reading `writeWorkspaceTabs` and `setWorkspaces`.

**`MainWindow`** (`src/app/MainWindow.cpp:841-928`):

- `fillWorkspaces` (`:846`): `m_workspaces->clear()` then rebuild — the
  shared `saveWorkspace` action survives (parented to the window;
  `QMenu::clear()` deletes only actions parented to the menu), the
  per-entry actions are menu-owned and deleted on the next clear with
  their connections (sender destruction disconnects). The Remove
  submenu, however, is never deleted — F1.
- `saveWorkspace` (`:869`): trim rule matches REQ-WORK-001 (empty /
  blank / cancelled → nothing stored, nothing further asked); the
  trimmed name is stored, matching the `renameTab` precedent
  (`PaneWidget.cpp:789` stores `title->trimmed()`); overwrite asks only
  at the matching entry, replaces at its place, writes once; No and
  Cancel write nothing. Names are UI-unique (the only writer appends or
  replaces-in-place), so `applyWorkspace`'s first-match lookup and
  `removeWorkspace`'s remove-all-matching are both safe.
- `applyWorkspace` (`:908`): reads the store fresh, applies left then
  right, no questions — the store going missing between fill and click
  degrades to a silent no-op, consistent with the app's early-return
  style.
- `removeWorkspace` (`:921`): read-filter-write, order kept, written
  once.
- No use-after-free, no dangling pointer, no lambda capturing a local
  by reference found anywhere in the new code (all captures are `this`
  plus by-value strings).

### Security notes

Path traversal is not in play: the paths come from the user's own local
QSettings store, and a stored path can only cause a local listing the
user could navigate to by hand; there is no privilege boundary being
crossed and no new external input (the only new strings a user types is
a workspace name, shown back as menu text and a tooltip — Qt plain
text, no rich-text interpretation). No injection surface: no shell, no
SQL, no `system`/`exec` in the new code (probe evidence in the table).
The theoretical reserve-on-corrupt-count issue is self-harm on a local
file, shared with the bookmarks' own exposure (F7). **Security: PASS.**

### Consistency vs plan.md (decision-by-decision)

| Plan decision | In the code | OK |
|---|---|---|
| §B shape: Workspaces submenu after Favorites, aboutToShow refill, Save… first, "(nothing yet)" disabled, separator + entries + Remove workspace submenu, tooltip = two first folders one per line, save only in the submenu | `MainWindow.cpp:534-537`, `:846-889` | yes |
| §B icons: "folder-plus" (save), "folder-input" (submenu action) | `:373`, `:535` | yes |
| §C storage shape `workspaces/items/<i>/{name, left/count, left/<j>/path, left/<j>/title, right/...}`, inner counted scalar keys, `count` not `size`, whole-list rewrite, no schema version | `Settings.cpp:5-37`, `:164-214` | yes |
| §C signatures `QVector<Workspace>` pair beside the bookmarks pair | `Settings.h:71-74` | yes |
| §D `TabState {path, title}`, `tabStates()` / `setTabStates()` beside `tabPaths()` | `PaneWidget.h:53-61`, `:114-117` | yes |
| §D rebuild anatomy: cleanPath, history={path}, position=0, bar rebuilt behind QSignalBlocker, removeTab from back, per-state bar tab with tooltip + `closeButton()`, `setCurrentIndex(0)` (first stored tab), `m_lastCursorRow=-1`, `m_reloading=false`, `m_selectNext` cleared, one `loadTab()`, one explicit `stateChanged()` | `PaneWidget.cpp:741-776` — every step present | yes |
| §D empty list refused silently | `:744-746` | yes |
| §E askText with no suggested text; trim rule; overwrite via `ask` Yes/No/Cancel, Yes replaces in place; applying asks nothing; filter left alone; nothing written at quit | `MainWindow.cpp:869-919`; `refreshActions`/`closeEvent` untouched | yes |
| §F placements (action beside addFavorite, menu after Favorites, four handlers after removeFavorite, accessor beside favoritesMenu) | as planned | yes |
| §M MX tags: NOTE above `setWorkspaces`, NOTE above `setTabStates`, ANCHOR at the key layout | `Settings.cpp:164` (ANCHOR), `:189` (NOTE), `PaneWidget.cpp:738` (NOTE) — content checked true against the code | yes |
| §G counts: 45 / 43 / 17 of 17 | measured exactly | yes |

Divergences, all recorded in `progress.md` (run record, "Divergences
from the plan") and judged:

1. `stateChanged` count pinned at 3, not the plan §G sketch of 2 — the
   plan itself instructs "the count observed at M1 is pinned"; recorded.
   Harmless.
2. `QTest::mouseDClick` (Qt 6's name) where plan §G/H-5 wrote
   `QTest::mouseDoubleClick` (does not exist in Qt 6). Harmless
   completion of the plan's own hazard route.
3. The two conversion helpers `workspaceTabsOf`/`tabStatesOf`
   (`MainWindow.cpp:77-93`, anonymous namespace) — plan §C/§D named both
   structs but not the translation. Harmless; consistent style.
4. AC-002's "list unchanged" asserted field-by-field instead of
   `operator==` — the plan's structs have no `operator==`, and
   `Settings::Bookmark` has none either; consistent with the codebase.
   Harmless.

Unrecorded micro-deviations (found by this audit, both harmless):

5. `reserve()` calls added to `workspaces()` / `readWorkspaceTabs()` /
   the conversion helpers where plan §C said "copied line-for-line from
   the favorites pair" (bookmarks has no reserve). Harmless
   micro-optimization; noted again under F7.
6. The §M ANCHOR sits above `workspaces()` and says "the key layout
   written here", while the writing happens in `setWorkspaces()` below.
   The SSOT marker is at the right place for readers of either
   function; wording nit only.

Scope: exactly the eight §L files in one commit; nothing under `.moai/`
committed on the branch; the frozen set (`src/ops/*`, `tests/clipboard.cpp`,
`CMakeLists.txt`, `resources/`) untouched. README and
`.moai/project/structure.md` are knowingly deferred to the sync phase —
noted, not counted as a defect.

### Findings (structured defect-list)

- F1 [warning] [optional] `src/app/MainWindow.cpp:873` — the "Remove
  workspace" submenu is never deleted across refills. `QMenu::clear()`
  (Qt 6.10, qmenu.cpp) deletes only actions whose parent is the menu;
  the QMenu created by `addMenu(QString)` is a QObject child of
  `m_workspaces`, so one hidden submenu accumulates per `aboutToShow`
  with a non-empty list, until window teardown. Verified against Qt
  6.10's `QMenu::clear()` source. The same defect pre-exists in
  `fillFavorites` (`MainWindow.cpp:814`, `m_favorites->addMenu(tr("Remove"))`);
  this commit copies the pattern. Small per instance, bounded by menu
  opens, freed at destruction — optional, but it is a real leak now
  present twice. Required fix: keep the submenu in a member
  (`QMenu *m_removeWorkspaces`) and `deleteLater()` the previous one at
  the top of `fillWorkspaces` (and the identical fix in `fillFavorites`,
  so the two implementations do not split), or accept and document the
  inherited pattern.
- F2 [warning] [optional] `src/panels/PaneWidget.cpp:741-776` —
  `setTabStates` leaves the per-folder selection cache `m_remembered`
  (`PaneWidget.h:255`) untouched, so a folder that had marked rows
  before the apply re-marks them when its tab's listing arrives
  (`restoreSelection`, `:209`/`:963`). The suppressed `currentChanged`
  lambda calls `rememberSelection()` (`:342`) — kept marks — so the
  pane's pre-apply life survives a wholesale tab replacement, while
  `navigateTo`'s stated philosophy is "leaving the folder drops its
  marks" (`:818-820`). User-visible, not covered by any AC (AC-005 sets
  no marks before applying), not required against by the SPEC — hence
  optional. Required fix if undesired: call `rememberSelection(false)`
  for the outgoing folder at the start of `setTabStates` (mirrors
  `showFolder`), or drop the replaced folders' entries from
  `m_remembered`; otherwise record the kept-marks behavior as intended.
- F3 [suggestion] [optional] `tests/mainwindow.cpp:1546-1560` — AC-009
  is titled "the settings format escapes" but the test re-reads through
  the same in-process QSettings cache; without a `sync()` the INI
  serialization of the comma and the equals sign is never exercised,
  and the test would pass even if the on-disk format mangled the
  values. Required fix: `Settings::values().sync()` after the save,
  before re-reading — one line pins the real format round-trip.
- F4 [suggestion] [optional] `tests/panewidget.cpp:1359-1383` vs
  `spec.md` AC-006 — the criterion's third clause says the empty list
  is called on a pane keeping "its two tabs"; the test calls it on a
  pane left with one tab (after the one-state step). The refusal
  behaviour itself is genuinely asserted; the two-tab variant of the
  scenario is never run. Required fix: re-set two tabs before the empty
  call, or correct AC-006's wording in the sync phase.
- F5 [suggestion] [optional] `tests/mainwindow.cpp:1283-1289` (also
  AC-002/004/007/008/009) — "the store already holds it while the
  window is still open" is proven at the QSettings level only; the
  flush to disk is lazy, so a disk-level failure (e.g. a sync/flush
  bug) would not fail these tests. The favorites pair the SPEC models
  has exactly the same contract. Required fix if disk proof is wanted:
  `Settings::values().sync()` plus a read of the INI file in AC-001;
  otherwise accept the QSettings-level contract.
- F6 [suggestion] [optional] `src/app/Settings.cpp:8-30` +
  `src/panels/PaneWidget.cpp:749-756` — a count key larger than the
  entries written (hand-edited store) yields trailing tabs with empty
  paths, and `setTabStates` builds a tab in a state no other code path
  produces (`addTab` maps empty to home at `:670-672`; `setTabStates`
  does not). Unreachable through the app; the bookmarks carry the same
  trust-the-store stance. Required fix if wanted: skip empty-path
  entries in `readWorkspaceTabs`, or give `setTabStates` addTab's
  empty-path fallback.
- F7 [suggestion] [optional] `src/app/Settings.cpp:16`, `:175` —
  `reserve(count)` on a count read from the user-editable INI; a
  corrupted huge count attempts a huge allocation (bookmarks, without
  reserve, merely loops). Local file, self-harm only, no privilege
  boundary. Required fix if wanted: clamp the count before reserve, or
  drop the reserves to match the bookmarks pair exactly.

No critical findings. No finding violates a stated requirement or a
passing AC; the must-pass dimensions are clean.

### Recommendations

- Sync phase: correct AC-006's "two tabs" wording (or note the
  one-tab variant as the pinned scenario) so the document matches the
  test it names; consider the one-line `sync()` in AC-009 while the
  file is open (F3, F4).
- The F1 fix is worth doing in both `fillFavorites` and
  `fillWorkspaces` in one stroke, or in neither — splitting them would
  break the deliberate symmetry the code comments lean on.
- Record F2 (kept marks across an apply) as intended or fix it in a
  follow-up; TABS-001, which grows the stored tab state, is the natural
  vehicle if it is ever revisited.
- README rows and the `.moai/project/structure.md` persistence row
  (`workspaces/items`) are due in the sync phase per plan §F/§K.
