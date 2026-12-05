# SPEC-WORK-001 (compact)

Full text: `spec.md`, `plan.md`, `research.md`, `interview.md`.

## Requirements

- REQ-WORK-001 — When Save tabs as workspace… runs, the window shall ask for a name through the `Dialogs` seam and, on a non-empty trimmed answer, store a workspace holding each pane's tabs in bar order as folder path + tab name (empty stays empty), written at once, not at quit. A cancelled, empty or whitespace answer stores nothing. A name that exists asks to overwrite: Yes replaces it at its place in the list, No/Cancel stores nothing.
- REQ-WORK-002 — The Go menu shall hold a Workspaces submenu after Favorites, cleared and refilled on every `aboutToShow`: Save tabs as workspace… first; while the store is empty a disabled "(nothing yet)" and nothing else; otherwise a separator, one action per workspace (name as text, the two panes' first folders as tooltip) and a "Remove workspace" submenu with the same names.
- REQ-WORK-003 — When a workspace entry is triggered, the window shall replace the tabs of both panes with the stored tabs in stored order, in one step, without asking; each pane shows its first stored tab; a stored name is shown as the tab text, an empty one is re-derived from the folder; a replace that would empty a pane is refused; one `loadTab()` per pane, not per tab, and no more `stateChanged()` than one navigation produces (AC-006 pins the count).
- REQ-WORK-004 — When a stored folder does not exist at apply time, the pane shall still make the tab and show it as the session restore does today: empty listing, status line "Nothing here", no dialog, nothing asked.
- REQ-WORK-005 — When a Remove workspace entry is triggered, the store is rewritten without it, in order, at once; an empty store (freshly, or after the last removal, or from an older version without the key) reads as an empty list and shows the empty menu shape; folder paths the settings format escapes (comma, equals sign) round-trip unchanged.

## Acceptance criteria

All tests offscreen; the store redirected with `Settings::storeIn(<temp>)` in `initTestCase` and cleared per test. A tab is named in a test by a synthesized double-click on the `QTabBar` with a scripted answer (fallback in `plan.md` H-5).

- AC-001 (REQ-001) `test_mainwindow` `savingAWorkspaceStoresBothPanesTabsUnderItsName`: left `{a, ""}, {a/sub, "Sub"}`, right `{b, ""}` under "Project"; the store holds it while the window is still open.
- AC-002 (REQ-001) `test_mainwindow` `savingAsksToOverwriteAnExistingNameAndRefusesAnEmptyOne`: Yes replaces in place (still before "Other"), No keeps, `""`/`"   "`/nullopt store nothing, `textsAsked` counts.
- AC-003 (REQ-001) `test_panewidget` `tabStatesReadPathsAndTitles`: `[{home/a, ""}, {home/a/b, "Cellar"}]` in bar order.
- AC-004 (REQ-002, 005) `test_mainwindow` `theWorkspacesMenuOffersSaveTheEntriesAndARemoveSubmenu`: fresh store (older version, no key) -> Save… + disabled "(nothing yet)", no submenu; two saved -> Save…, separator, two entries with tooltips, "Remove workspace" submenu; after Favorites in the Go menu.
- AC-005 (REQ-003) `test_mainwindow` `applyingAWorkspaceReplacesBothPanesInOneStep`: left exactly the two stored tabs ("a", "Sub"), right exactly one, each pane on its first tab, filter "txt" kept, nothing asked or told.
- AC-006 (REQ-003) `test_panewidget` `setTabStatesReplacesTheWholeTabSet`: three states in order, first current, a vanished path still becomes a tab; one state onto two tabs -> one; empty list refused; the `stateChanged` count of one apply pinned.
- AC-007 (REQ-004) `test_mainwindow` `aWorkspaceWhoseFoldersVanishedStillOpensLikeARestart`: tab kept with the stored path, status contains "Nothing here", dialogs quiet.
- AC-008 (REQ-005) `test_mainwindow` `removingAWorkspaceRewritesTheListAndEmptiesTheMenu`: middle removed -> first/third in order; last removed -> "(nothing yet)", no Remove submenu.
- AC-009 (REQ-005) `test_mainwindow` `aWorkspaceRoundTripsFoldersWhoseNamesTheSettingsEscapes`: folders `a, b` and `x=y` survive save and apply unchanged.

## Files to modify

- [MODIFY] `src/app/Settings.{h,cpp}` — `WorkspaceTab`/`Workspace` structs, `workspaces()` / `setWorkspaces()` mirroring `bookmarks()`/`setBookmarks()`; key layout `workspaces/items/<i>/{name, left/count, left/<j>/path, left/<j>/title, right/...}` (whole-array rewrite, no schema version).
- [MODIFY] `src/panels/PaneWidget.{h,cpp}` — public `struct TabState {path, title}`; `QVector<TabState> tabStates() const;` and `void setTabStates(const QVector<TabState> &);` (rebuild behind a `QSignalBlocker`, first tab current, one loadTab, empty list refused).
- [MODIFY] `src/app/MainWindow.{h,cpp}` — `Actions::saveWorkspace` (icon "folder-plus", no shortcut), `m_workspaces` submenu after Favorites (menu action icon "folder-input"), `fillWorkspaces`/`saveWorkspace`/`applyWorkspace`/`removeWorkspace`, `workspacesMenu()` accessor. `refreshActions()` and `closeEvent` untouched.
- [MODIFY] `tests/panewidget.cpp` (+2), `tests/mainwindow.cpp` (+7, no existing assertion changes).
- Sync phase: `README.md` (`:65`, `:116`, `:120`), `.moai/project/structure.md` (persistence table row).
- Not modified: `src/ops/*`, `FileView.*`, `FileModel.*`, `FileProxyModel.*`, `tests/helpers.h`, `CMakeLists.txt`, `resources/`.

Expected counts after the run: `test_mainwindow` 38 -> 45 (+7), `test_panewidget` 41 -> 43 (+2), suite 17/17 (49/46 instead if SPEC-PATH-001's branch lands first).

## Exclusions (What NOT to Build)

- Rename and reorder of workspaces; a manager dialog; editing a workspace in place.
- Shortcuts for save or apply; a tool bar or key-row button; entries outside the Workspaces submenu.
- Storing the active tab, the active pane, the divider or the filter text in a workspace; per-tab history; one-pane workspaces.
- Making tab names survive a restart (known gap before this SPEC; candidate for TABS-001); everything of TABS-001, PANELS-001, SETTINGS-001.
- No change to `FileClipboard`, `OperationRunner`, `FileOps`, `FileView`, `FileModel`, the function-key row; no second persistence mechanism (no JSON file); no schema version key.
