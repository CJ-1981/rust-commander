## Task Decomposition
SPEC: SPEC-WORK-001

From `plan.md` §H (M1 PaneWidget, M2 Settings + MainWindow, M3
verification). TDD: the tests of `plan.md` §G are written first per
milestone, the failure recorded, then the code.

| Task ID | Description | Requirement | Dependencies | Planned Files | Status |
|---------|-------------|-------------|--------------|---------------|--------|
| T-001 | RED: `tabStatesReadPathsAndTitles`, `setTabStatesReplacesTheWholeTabSet` in `tests/panewidget.cpp`; build fails (`no member named 'tabStates'`), then empty bodies fail the assertions | REQ-WORK-001, REQ-WORK-003 | - | tests/panewidget.cpp | done |
| T-002 | GREEN: public `struct TabState`, `tabStates()`, `setTabStates()` in `PaneWidget` per plan §D (empty list refused, paths cleaned, first tab current, one `loadTab()`, one explicit `stateChanged()`); `@MX:NOTE` above `setTabStates` | REQ-WORK-001, REQ-WORK-003 | T-001 | src/panels/PaneWidget.h, src/panels/PaneWidget.cpp | done |
| T-003 | RED: the seven workspace tests of plan §G in `tests/mainwindow.cpp`; build fails (`no member named 'saveWorkspace'`, `no member named 'workspaces'`), then empty declarations fail the assertions (38 passed, 7 failed) | REQ-WORK-001..005 | T-002 | tests/mainwindow.cpp | done |
| T-004 | GREEN: `WorkspaceTab`/`Workspace` structs and `workspaces()`/`setWorkspaces()` in `Settings` per plan §C; `@MX:NOTE` above `setWorkspaces`, `@MX:ANCHOR` at the key layout in `workspaces()` | REQ-WORK-001, REQ-WORK-005 | T-003 | src/app/Settings.h, src/app/Settings.cpp | done |
| T-005 | GREEN: `saveWorkspace` action, `m_workspaces` submenu after Favorites refilled on `aboutToShow`, `fillWorkspaces`/`saveWorkspace`/`applyWorkspace`/`removeWorkspace` per plan §E/§F | REQ-WORK-001..005 | T-004 | src/app/MainWindow.h, src/app/MainWindow.cpp | done |
| T-006 | Gate: clean build, `test_mainwindow` 45/0, `test_panewidget` 43/0, suite 17/17, 5x stability loop over `test_mainwindow` (exit 0 five times), frozen files unchanged, exactly the §L files in `git status` | - | T-002, T-005 | - | done |
