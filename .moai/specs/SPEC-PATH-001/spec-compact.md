# SPEC-PATH-001 (compact)

Full text: `spec.md`, `plan.md`, `acceptance.md`, `research.md`.

## Requirements

- REQ-PATH-001 — When Copy path and name runs while the active pane shows its listing, the pane shall put on the system clipboard as text the full path of each marked row, top to bottom, or of the row under the cursor when nothing is marked, one to a line, no trailing line break, nothing added.
- REQ-PATH-002 — When Copy name runs under the same condition, the pane shall put the names of those rows, same order and form.
- REQ-PATH-003 — When Copy path runs, the pane shall put the folder shown in the active pane on the system clipboard, with or without a row.
- REQ-PATH-004 — While the active pane has nothing marked and no cursor row, or its listing is not that of the folder shown, the window shall keep Copy path and name and Copy name disabled; Copy path stays enabled.
- REQ-PATH-005 — When one of the three writes text to the system clipboard, the `FileClipboard` shall follow REQ-CLIP-013: a copy it holds is dropped, a cut stays with its rows dimmed; the three hand nothing to it and queue no operation.
- REQ-PATH-006 — The window shall offer the three in the Edit menu after Cut, Copy and Paste behind a separator, and in the context menu after Paste; no shortcut, no button, no icon, tool tip equal to the text, menu role `NoRole`; the function-key row shall not change.

## Acceptance criteria

Scope check: the hunks of `plan.md` §E in `git diff -- src tests` (the files are shared with the uncommitted SPEC-CLIP-001, and another session was still writing them during the plan phase: the run waits for it, `plan.md` §0). All tests run offscreen, where the system clipboard lives in the test process.

- AC-001 (REQ-001) `test_panewidget` `copyPathsPutsThePathsOfTheMarkedRowsOnTheClipboard`: two files marked out of order -> both paths in row order, `\n` between, no trailing `\n`, no `\r`; a marked folder -> its own path.
- AC-002 (REQ-001, 002) `test_panewidget` `theRowUnderTheCursorStandsInForTheMarks`: nothing marked, cursor on a row -> its path, then its name.
- AC-003 (REQ-002) `test_panewidget` `copyNamesPutsOnlyTheNamesOnTheClipboard`: `one.txt\nb`; `my file.txt` unquoted.
- AC-004 (REQ-003) `test_mainwindow` `copyPathPutsTheFolderShownInTheActivePaneOnTheClipboard`: the empty active folder, then `a`.
- AC-005 (REQ-004) `test_mainwindow` `withNothingToWorkOnTheTextCopiesAreDisabledButCopyPathIsNot`: two disabled, Copy path enabled; all three after a click; a trigger with nothing writes nothing.
- AC-006 (REQ-006) `test_mainwindow` `theEditMenuAndTheContextMenuOfferTheThreeWithoutKeysOrButtons`: Edit menu `cut, copyToClipboard, paste, separator, copyPathAndName, copyName, copyPath`; the context menu holds a "Copy to clipboard" submenu after `paste`; no shortcut, icon or button; `NoRole`; key row 8 buttons.
- AC-007 (REQ-005) `test_mainwindow` `aCopyOnTheFileClipboardIsDroppedByTheTextAndACutStays`: a copy is dropped (Paste disabled, no URLs), a cut stays (Paste enabled) and its paste still moves the file.
- Edge: AC-001a (row order), AC-005a (nothing written by hand), AC-007a (the cut is moved after the text).

## Files to modify

- [MODIFY] `src/panels/PaneWidget.{h,cpp}` — `copyPaths`, `copyNames`, `copyDirectoryPath`, private `putTextOnClipboard` (names by `QDir::dirName()`).
- [MODIFY] `src/app/MainWindow.{h,cpp}` — three icon-less `NoRole` actions, the "Copy to clipboard" menu (not under the flat alternative of `plan.md` §B), Edit menu, context menu list, `refreshActions`.
- [MODIFY] `tests/panewidget.cpp` (+3), `tests/mainwindow.cpp` (+4, one assertion changed to `mid(0, 3)`).
- Not modified: `src/ops/*`, `FileView.*`, `FileModel.*`, `CMakeLists.txt`, `resources/`, `README.md`.

## Exclusions (What NOT to Build)

- A shortcut, a tool bar button, a key-row button; quoting and shell escaping; CRLF and a second path form; "Copy as text".
- The paths of the folder tree, a tab, a hotlist entry, a search result.
- Any change to `FileClipboard`, `FileOps`, `OperationRunner`, `FileView`, `FileModel`, the tool bar row, `createKeyRow()`.
