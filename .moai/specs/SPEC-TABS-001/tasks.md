# SPEC-TABS-001 — Tasks

Scope of this task file: milestones M0-M3 of `plan.md` §I (the menu and
the ticks). M4-M6 (drops and drags on the bar) are a later task file.

| Task ID | Description | Requirement | Dependencies | Planned Files | Status |
|---------|-------------|-------------|--------------|---------------|--------|
| T-001 | M0: probe the drag-out of a movable QTabBar (takeover from mouseMoveEvent, bar health after accepted/cancelled, the base's own shift), the no-url mime against FileView, left-side buttons beside the close button; read the storage shape and fix the tick keys; record in progress.md §E | REQ-TABS-007 (probe) | - | .moai/specs/SPEC-TABS-001/progress.md | done |
| T-002 | RED: `aLockedTabOpensAnotherFolderInANewTab`, `lockingKeepsTheTabOnOneFolder`, `aKeptTabRefusesToClose` in tests/panewidget.cpp; the failures recorded | REQ-TABS-002, REQ-TABS-003 | T-001 | tests/panewidget.cpp | done |
| T-003 | GREEN: `locked`/`kept` on `Tab`; `insertTab(int, ...)` with `addTab` delegating; `setTabLocked`/`setTabKept`; the lock branch in `showFolder`; `closeTab` refuses a kept tab; `setTabStates` rebuilt through `insertTab`; the `@MX:NOTE` on the lock branch | REQ-TABS-002, REQ-TABS-003 | T-002 | src/panels/PaneWidget.h, src/panels/PaneWidget.cpp | done |
| T-004 | GREEN: Lucide `lock.svg` and `pin.svg` downloaded, matched to the house form, listed in resources.qrc; the lock button on the tab's left side and the pin replacing the "×" | REQ-TABS-002, REQ-TABS-003 | T-003 | resources/icons/lock.svg, resources/icons/pin.svg, resources/resources.qrc | done |
| T-005 | M1 gate: build clean, the three tests green, the rest of the suite unchanged; commit | - | T-003, T-004 | - | done |
| T-006 | RED: `theTabMenuTogglesLockAndKeep`, `theTabMenuGreysWhatItCannot`, `closeOthersSparesTheKeptTabs`, `aClosedTabComesBackWithItsNameAndTicks`, `theClosedListHoldsTen`, `aWorkspaceApplyLeavesTheClosedList` (panewidget), `reopenClosedTabHasItsKey` (mainwindow); the failures recorded | REQ-TABS-001, REQ-TABS-004 | T-005 | tests/panewidget.cpp, tests/mainwindow.cpp | done |
| T-007 | GREEN: `src/panels/TabBar.{h,cpp}` with the context menu; PaneWidget uses it; the menu items with ticked/disabled states; `closeOtherTabs`; the closed list (ten deep) and `reopenClosedTab`/`canReopenClosedTab`; `setTabStates` leaves the closed list; the File-menu "Reopen closed tab" `Ctrl+Shift+W` | REQ-TABS-001, REQ-TABS-004 | T-006 | src/panels/TabBar.h, src/panels/TabBar.cpp, src/panels/PaneWidget.h, src/panels/PaneWidget.cpp, src/app/MainWindow.h, src/app/MainWindow.cpp, CMakeLists.txt | pending |
| T-008 | M2 gate: build clean, the seven tests green, the rest unchanged; commit | - | T-007 | - | pending |
| T-009 | RED: `lockedAndKeptTabsSurviveARestart`, `anOldSettingsFileHasNoTicks` in tests/mainwindow.cpp; the failures recorded | REQ-TABS-002, REQ-TABS-003 | T-008 | tests/mainwindow.cpp | pending |
| T-010 | GREEN: `Settings::tabFlags`/`setTabFlags` under `panes/<n>/locked` and `panes/<n>/kept`; saved in `MainWindow::closeEvent`, applied at startup | REQ-TABS-002, REQ-TABS-003 | T-009 | src/app/Settings.h, src/app/Settings.cpp, src/app/MainWindow.cpp | pending |
| T-011 | M3 gate and final: clean build without new warnings, suite 17/17, panewidget 57, mainwindow 54, fileview 18; test_panewidget and test_mainwindow five runs each without a failure; commit | - | T-010 | - | pending |
