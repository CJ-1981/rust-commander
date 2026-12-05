# SPEC-COLS-001 — Tasks

Run phase, TDD (RED -> GREEN -> REFACTOR), milestones M0-M4 of plan.md §J.
Every product task rides a failing test written first; the RED evidence
per milestone is in progress.md §E.2. Status at run completion
(2026-12-05): all done.

| Task | Description | Requirement | Depends on | Planned files | Status |
|---|---|---|---|---|---|
| T-001 | M0 probe: re-read every §H citation against the run's tree, check the §B dot rule against `QFileInfo`'s suffix, build, measure the §I baselines | — | — | none (probe, not committed) | done |
| T-002 | M1 RED: `theNewColumnsSortThroughTheProxy`, `theCreatedColumnShowsTheBirthTimes`, `theExtensionColumnAnswersToTheName` written against the new API; build fails on the missing members | AC-001, AC-002, AC-008 | T-001 | tests/fileview.cpp | done |
| T-003 | M1 GREEN model: `created` from `birthTime()` in the listing pass, `CreatedColumn`/`ExtensionColumn` (enum, display, SortRole keys, titles), the shared `fileExtension` rule and the column-id vocabulary beside `humanSize`, the two `lessThan` branches | REQ-COLS-001, REQ-COLS-002, REQ-COLS-008 | T-002 | src/panels/FileModel.h, src/panels/FileModel.cpp, src/panels/FileProxyModel.cpp | done |
| T-004 | M1 GREEN view: the chosen-set state with today's defaults, `setColumnsShown`/`columnsShown` (display order applied, normalised), `updateColumns` walking the chosen set in keep-priority order, the `rowRect` right edge from the visually last section | REQ-COLS-006, REQ-COLS-007 | T-002 | src/panels/FileView.h, src/panels/FileView.cpp | done |
| T-005 | M2 RED: `hiddenExtensionsKeepQuickSearchWorking`, `theHeaderMenuChoosesHidesAndOrders`, `chosenColumnsGiveWayAndComeBack` plus the `ColumnView` builder seam; build fails on the missing `buildHeaderMenu` | AC-003, AC-005, AC-006 | T-003, T-004 | tests/fileview.cpp | done |
| T-006 | M2 GREEN: the paint-path trim in `FileDelegate::paint` (DisplayRole keeps the full name) with the §O @MX:WARN, the header's `CustomContextMenu` + `buildHeaderMenu` (checks, Move left / Move right, Hide extensions), the slots behind it, `setHideExtensions` repaint and the §O @MX:ANCHOR neighbourhood | REQ-COLS-003, REQ-COLS-004, REQ-COLS-005 | T-005 | src/panels/FileView.h, src/panels/FileView.cpp | done |
| T-007 | M3 RED: `selectGroupAndRenameKeepTheWholeName`, `theColumnChoiceIsStoredAndRestored`; build fails on the missing Settings accessors | AC-004, AC-007 | T-006 | tests/mainwindow.cpp | done |
| T-008 | M3 GREEN: the four accessors `columns` / `setColumns` / `extensionsHidden` / `setExtensionsHidden` (written through at once, the §E normalisation in the reader), the save wiring on `columnsChanged` with the pane's index, the restore beside the layout restore at startup | REQ-COLS-007 | T-007 | src/app/Settings.h, src/app/Settings.cpp, src/app/MainWindow.cpp | done |
| T-009 | M4: full suite with `RC_TEST_TRASH=1`, the §I counts, the scope and frozen-code checks, the §O MX tags complete | — | T-008 | src/panels/FileModel.h (the @MX:ANCHOR) | done |
