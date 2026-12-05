# SPEC-SESS-001 (compact)

Full text: `spec.md`, `plan.md`.

## Requirements

- REQ-SESS-001 — When the window closes, it stores per pane, in tab order, each tab's folder path **and** the name the user gave it — empty stays empty — the paths in the key and shape they have today (`panes/<n>/tabs`), the names beside them (`panes/<n>/tabNames`), index for index. Nothing else joins the restart state: no active tab, no filter, no history, no scroll. A vetoed quit writes nothing.
- REQ-SESS-002 — A start shows each tab with its stored name; an empty name stays empty and shows the folder's name; the restart still lands on each pane's **last** tab, as today (`addTab`'s own doing — not the workspace apply's first-tab rule). A pre-SPEC store (paths without names) restores the paths with every name empty; a names list longer than its paths is ignored past the paths' end, a shorter one leaves the rest unnamed.
- REQ-SESS-003 — A name holding characters the INI format escapes (comma, equals sign) round-trips through the file on disk, proven with a `sync()` and a fresh `QSettings` over the same file. A file written by this version read by the older version loses the names, not the folders — `panes/<n>/tabs` keeps its shape forever.

## Acceptance criteria

All tests offscreen; the store redirected with `Settings::storeIn(<temp>)` and cleared per test; a tab named through the `nameTab` double-click helper.

- AC-001 (REQ-001) `test_mainwindow` `tabsAndDividerAreSavedOnClosing` (extended): after closing with the left pane's second tab (on `b`) named "Sub", `Settings::tabPaths(0)` = `{a, b}` and `Settings::tabNames(0)` = `{"", "Sub"}`, `(1)` = `{""}`.
- AC-002 (REQ-002) `test_mainwindow` `anOldSettingsFileRestoresUnnamedAndAMismatchZipsByIndex`, missing-key stage: a pre-SPEC store — `tabPaths(0)` = `{a, b}`, `(1)` = `{b}`, no names key — restores the tabs with folder-derived texts ("a", "b" / "b") and every stored title empty.
- AC-003 (REQ-002) the same function, mismatch stages (the zip rule): names `{"X","Y","Z"}` over paths `{a, b}` -> texts "X"/"Y", those titles stored, the third name dropped; names `{"X"}` -> "X", the unnamed second tab back on its folder's name "b".
- AC-004 (REQ-002) `tabsAndDividerAreSavedOnClosing` (extended): the unnamed first tab shows "a" — the folder's name, not an empty text — the second "Sub".
- AC-005 (REQ-002) `tabsAndDividerAreSavedOnClosing` (extended): the restarted left pane's directory is its last tab (`b`), as the test asserts today.
- AC-006 (REQ-002) `test_panewidget` `setTabTitleNamesAndUnnamesATab`: `setTabTitle(1, "Cellar")` names the tab (text and stored title); `setTabTitle(1, "")` falls back to the folder's name; out-of-range indices do nothing.
- AC-007 (REQ-003) `test_mainwindow` `aTabNameRoundTripsThroughTheDiskFile`: tab named `a, b = c`, window closed, `sync()`, a fresh `QSettings` on the file reads `panes/0/tabNames` = `{"", "a, b = c"}`; a fresh `MainWindow` shows the text exactly.

## Files to modify

- [MODIFY] `src/app/Settings.{h,cpp}` — additive `tabNames(pane)` / `setTabNames(pane, names)` beside `tabPaths`/`setTabPaths` (which stay; `@MX:ANCHOR` at the key layout).
- [MODIFY] `src/panels/PaneWidget.{h,cpp}` — public `setTabTitle(int index, const QString &title)` (bounds-checked, silent, emits `stateChanged` once); `renameTab`'s tail delegates to it; `@MX:NOTE` above the setter.
- [MODIFY] `src/app/MainWindow.cpp` — file-local `tabNamesOf` beside the WORK-001 converters; `closeEvent` writes the names beside the paths; the restore loop zips the names in over `addTab` (`setTabStates` stays off the restore path).
- [MODIFY] `tests/mainwindow.cpp` (1 modified + 2 new), `tests/panewidget.cpp` (+1).
- Sync phase: `README.md` (`:65`, `:120`), `.moai/project/structure.md` (persistence table row).
- Not modified: `MainWindow.h`, `src/main.cpp`, `src/ops/*`, `FileView.*`, `FileModel.*`, `FileProxyModel.*`, `tests/helpers.h`, `CMakeLists.txt`, `resources/`.

Expected counts after the run: `test_mainwindow` 45 -> 47 (+2 functions), `test_panewidget` 44 -> 45 (+1), suite 17/17 (measured at `127ae9a` on 2026-12-05).

## Exclusions (What NOT to Build)

- The rejected alternative: remembering the last opened workspace and applying it at start (owner's explicit choice of 2026-12-05 for save-names-in-the-restart-state instead).
- The active tab, the filter text, per-tab history, scroll position, the active pane in the restart state; any start-time question; any new naming UI.
- First-tab restore at start (WORK-001's apply rule); any change to workspaces; everything of TABS-001 (lock, keep open, drop on tab, reopen closed), PANELS-001, SETTINGS-001.
- A schema version key; a JSON file; reshaping `panes/<n>/tabs` into an array; a select-tab-by-index API; no change to `FileView`, `FileModel`, `FileProxyModel`, `FileClipboard`, `OperationRunner`, `FileOps`, the function-key row, the menus or shortcuts.
