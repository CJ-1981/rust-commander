# SPEC-COLS-001 — Compact (for the run phase)

Full text: `spec.md`, `plan.md`. Runs only after SPEC-THUMB-001 has
merged; re-read every cited line on the run's `main` first (plan.md
§0, §L H-1).

## Requirements

- **REQ-COLS-001** — When a folder is listed, the file list shall be able to show a Created column holding the moment each item came into being, read in the same listing pass as the other attributes; when the storage keeps no such moment for an item, that item's cell shall be empty.
- **REQ-COLS-002** — The file list shall be able to show an Extension column holding, for each file, the part of its name after the last dot of that name, spelled exactly as the name spells it; a folder, and a name whose extension is empty (a dot at the start or at the end), shall show an empty cell.
- **REQ-COLS-003** — While a pane is set to hide extensions, it shall show each file's name without its extension and without the dot, names without an extension unchanged, and the hidden part shall still take part in everything the name is used for: opening, renaming, copying, marking by pattern, the live filter, sorting and the quick search.
- **REQ-COLS-004** — When the user opens the column menu on a pane's header, the pane shall let the user show or hide every column other than the Name column and shall offer the hide-extensions choice in the same menu; the Name column shall have no way to be hidden.
- **REQ-COLS-005** — The pane shall let the user change the order of the shown columns from the same header menu, one place at a time; the Name column shall always be the first column and shall not be moved.
- **REQ-COLS-006** — When a pane is too narrow for the chosen columns, it shall hide optional columns — the columns this SPEC adds before the older ones — and shall show them again when the pane widens; the Name column shall always keep room to be read.
- **REQ-COLS-007** — When the user changes the shown columns, their order or the hide-extensions choice of a pane, the change shall be stored for that pane at once and restored on the next start; where nothing is stored, the pane shall start with the Name, Size, Type and Modified columns in that order, extensions shown, as it does today.
- **REQ-COLS-008** — When the user sorts by the Created or the Extension column, the pane shall order the rows by that column — by moment, with entries that have no moment first, and by extension regardless of case — keeping folders first and falling back to today's name order when the column ties.

## Acceptance criteria

Eight, Given-When-Then in `spec.md` §F; plan.md §I maps each to its
slot and milestone.

| AC | Requirement | Test (program) |
|---|---|---|
| AC-001 | REQ-COLS-001 | `theCreatedColumnShowsTheBirthTimes` (fileview) |
| AC-002 | REQ-COLS-002 | `theExtensionColumnAnswersToTheName` (fileview) |
| AC-003 | REQ-COLS-003 | `hiddenExtensionsKeepQuickSearchWorking` (fileview) |
| AC-004 | REQ-COLS-003 | `selectGroupAndRenameKeepTheWholeName` (mainwindow) |
| AC-005 | REQ-COLS-004, REQ-COLS-005 | `theHeaderMenuChoosesHidesAndOrders` (fileview) |
| AC-006 | REQ-COLS-006 | `chosenColumnsGiveWayAndComeBack` (fileview) |
| AC-007 | REQ-COLS-007 | `theColumnChoiceIsStoredAndRestored` (mainwindow) |
| AC-008 | REQ-COLS-008 | `theNewColumnsSortThroughTheProxy` (fileview) |

Expected totals (deltas are the claim; absolutes re-measured at M0):
`test_fileview` +6 slots -> `Totals: 24 passed, 0 failed, 0 skipped`;
`test_mainwindow` +3 slots -> `Totals: 54 passed, 0 failed, 0
skipped` (the run-review regression slot
`aHandEditedColumnListCannotPutNameSecond` is the third);
`test_filemodel` 13 and `test_panewidget` 48 unchanged.
Qt's framework counts `initTestCase` and `cleanupTestCase` beyond the
slots (baselines re-counted on today's `main`: fileview 16 -> 18,
mainwindow 49 -> 51, panewidget 46 -> 48).

## Files to modify

- `[MODIFY] src/panels/FileModel.h`
- `[MODIFY] src/panels/FileModel.cpp`
- `[MODIFY] src/panels/FileView.h`
- `[MODIFY] src/panels/FileView.cpp`
- `[MODIFY] src/panels/FileProxyModel.cpp` (the two sort branches only)
- `[MODIFY] src/app/Settings.h`
- `[MODIFY] src/app/Settings.cpp`
- `[MODIFY] src/app/MainWindow.cpp`
- `[MODIFY] tests/fileview.cpp`
- `[MODIFY] tests/mainwindow.cpp`

Not modified: `PaneWidget.{h,cpp}`, `FileProxyModel.h`, `Theme.cpp`,
`CMakeLists.txt`, resources, `README.md` (sync phase).

## Exclusions

- Dragging header sections to reorder; width persistence; a second
  chooser entry (View menu or dialog); per-tab columns; a kind column.
- Remembering the sort column and direction; a natural-sort choice; an
  empty-folder message (SORT-001).
- Hiding extensions anywhere but a pane's file list; normalising the
  shown extension's case.
- Thumbnails and tile view (THUMB-001); a settings page; undo of a
  column change.
