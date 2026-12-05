# Task Decomposition
SPEC: SPEC-SESS-001

From `plan.md` §H (M1 PaneWidget setter, M2 Settings + MainWindow, M3
verification). TDD: the tests of `plan.md` §G are written first per
milestone, the failure recorded, then the code.

| Task ID | Description | Requirement | Dependencies | Planned Files | Status |
|---------|-------------|-------------|--------------|---------------|--------|
| T-001 | M1 PaneWidget: RED `setTabTitleNamesAndUnnamesATab` in `tests/panewidget.cpp` (compile error `no member named 'setTabTitle'`, then empty body fails assertions), GREEN: public `setTabTitle(int, const QString &)` per plan §E (bounds-checked silent, `tabTitle` re-derives when empty, one `stateChanged()`), `renameTab`'s tail delegated; `@MX:NOTE` above the setter | REQ-SESS-002 (AC-006) | - | src/panels/PaneWidget.h, src/panels/PaneWidget.cpp, tests/panewidget.cpp | done |
| T-002 | M2 Settings + MainWindow: RED (extended `tabsAndDividerAreSavedOnClosing`, `anOldSettingsFileRestoresUnnamedAndAMismatchZipsByIndex` (missing-key + too-long + too-short stages), `aTabNameRoundTripsThroughTheDiskFile` — `no member named 'tabNames'`, then empty bodies fail), GREEN: additive `tabNames`/`setTabNames` in `Settings` per plan §C with the `@MX:ANCHOR`, `tabNamesOf` helper, two `closeEvent` writes, restore loop zips names over `addTab` (last tab by construction) | REQ-SESS-001..003 (AC-001..005, AC-007) | T-001 | src/app/Settings.h, src/app/Settings.cpp, src/app/MainWindow.cpp, tests/mainwindow.cpp | done |
| T-003 | M3 gate: clean build, `test_mainwindow` 47/0, `test_panewidget` 45/0, suite 17/17, 5x stability loop over `test_mainwindow` (exit 0 five times), frozen files unchanged (`src/ops/*`, `CMakeLists.txt`, `resources/`), exactly the plan §L files in `git status`; manual look: named tab survives quit+start on the last tab, a pre-SPEC settings file restores unnamed | - | T-001, T-002 | - | done |
